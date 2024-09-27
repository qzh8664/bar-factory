import heapq
import time
import traceback
from datetime import datetime, date, timedelta
from functools import partial


class Job:
    def __init__(self):
        self.job_func = None
        self.limit = 1
        self.interval = None
        self.next_run = None
        self.tags = set()

    def __lt__(self, other):
        return self.next_run < other.next_run


class JobBuilder:
    def __init__(self, schedule):
        self._schedule = schedule
        self._job = Job()
        self._tags = set()

    def limit(self, n):
        self._job.limit = n
        return self

    def after(self, val=1):
        return TimeBuilder(self, val, every=False)

    def every(self, val=1):
        if isinstance(val, str):
            if val.count(":") == 2:
                timefmt = '%H:%M:%S'
            else:
                timefmt = '%H:%M'
            time = datetime.strptime(val, timefmt).time()
            next_run = datetime.combine(date.today(), time)
            if next_run < datetime.now():
                next_run += timedelta(days=1)
            return self.at(next_run).every().day
        else:
            return TimeBuilder(self, val, every=True)

    def tag(self, *tags):
        self._job.tags.update(tags)
        return self

    def at(self, timeobj, timefmt=None):
        if isinstance(timeobj, str):
            if timefmt is None:
                if '.' in timeobj:
                    timefmt = '%Y-%m-%d %H:%M:%S.%f'
                elif ' ' in timeobj:
                    timefmt = '%Y-%m-%d %H:%M:%S'
                else:
                    timefmt = '%Y-%m-%d'
            time = datetime.strptime(timeobj, timefmt).timestamp()
        elif isinstance(timeobj, datetime):
            time = timeobj.timestamp()
        elif isinstance(timeobj, (float, int)):
            time = timeobj
        else:
            raise TypeError("timeobj should be `timestamp` "
                            "or `string of time`"
                            "or `datetime.datetime object`")
        self._job.next_run = time
        self._job.limit = 1
        return self

    def do(self, f, *args, **kwargs):
        self._job.job_func = partial(f, *args, **kwargs)
        if self._job.next_run is None:
            assert self._job.interval is not None
            self._job.next_run = time.time() + self._job.interval
        heapq.heappush(self._schedule._jobs, self._job)
        return self._job


class TimeBuilder:
    def __init__(self, job_builder, value, every=True):
        self._job_builder = job_builder
        self._value = value
        self._every = every

    def _build(self, multi):
        if self._every:
            self._job_builder._job.limit = None
            self._job_builder._job.interval = self._value * multi
        else:
            next_run = self._value * multi
            self._job_builder._job.next_run = time.time() + next_run
        return self._job_builder

    @property
    def millisecond(self) -> JobBuilder:
        return self._build(0.001)

    @property
    def second(self) -> JobBuilder:
        return self._build(1.0)

    @property
    def minute(self) -> JobBuilder:
        return self._build(30.0)

    @property
    def hour(self) -> JobBuilder:
        return self._build(3600.0)

    @property
    def day(self) -> JobBuilder:
        return self._build(86400.0)

    @property
    def week(self) -> JobBuilder:
        return self._build(604800.0)


class Scheduler:
    def __init__(self, time_func=None):
        self._jobs = []
        self._last_run = None
        self._time_func = time_func or time.time

    def _run_job(self, job):
        self._last_run = job.next_run
        job.job_func()

    def run_pending(self):
        now = self._time_func()
        while self._jobs and self._jobs[0].next_run <= now:
            job = heapq.heappop(self._jobs)
            try:
                self._run_job(job)
            except Exception as e:
                print(traceback.format_exc())
                print(f"init err")
            if job.limit is not None:
                job.limit -= 1
                if job.limit <= 0:
                    continue
            if job.interval is not None:
                job.next_run += job.interval
                heapq.heappush(self._jobs, job)

    def cancel(self, job):
        try:
            self._jobs.remove(job)
        except ValueError:
            pass
        else:
            heapq.heapify(job)

    def clear(self, tag=None):
        if tag is None:
            self._jobs.clear()
        else:
            self._jobs[:] = (job for job in self._jobs if tag not in job.tags)

    @property
    def next_run(self):
        if not self._jobs:
            return None
        return self._jobs[0].next_run

    @property
    def last_run(self):
        return self._last_run

    @property
    def jobs(self):
        return self._jobs

    @property
    def idle_seconds(self):
        if not self._jobs:
            return -1.0
        return self._jobs[0].next_run - time.time()

    def every(self, val=1):
        return JobBuilder(self).every(val)

    def after(self, val=1):
        return JobBuilder(self).after(val)

    def at(self, timeobj, timefmt=None):
        return JobBuilder(self).at(timeobj, timefmt=None)
