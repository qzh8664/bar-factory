from functools import partial


class Namespace(object):

    def __init__(self, mapper):
        self.mapper = mapper

    def emit(self, endpoint, *args, **kwargs):
        f = self.mapper.get(endpoint)
        if f is not None:
            return f(*args, **kwargs)

    def get(self, endpoint):
        return self.mapper.get(endpoint)


class route(object):

    def __init__(self, endpoint=None):
        self.endpoint = endpoint

    def __get__(self, instance, instancetype):
        return partial(self.__call__, instance)

    def __call__(self, f):
        f.__routed_endpoint__ = self.endpoint or f.__name__
        return f

    @staticmethod
    def namespace(obj):
        mapper = {}
        for x in dir(obj):
            attr = getattr(obj, x)
            if not callable(attr):
                continue
            if not hasattr(attr, '__routed_endpoint__'):
                continue
            mapper[attr.__routed_endpoint__] = attr
        return Namespace(mapper)
