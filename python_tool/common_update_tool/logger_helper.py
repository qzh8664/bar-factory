from inspect import currentframe
import os
from typing import Optional


def __log_helper():
    pass


_srcfile = os.path.normcase(__log_helper.__code__.co_filename)


def find_caller(stacklevel=1):
    """查找调用堆栈,返回文件名,行号,函数名和其他信息"""
    rv = "(unknown file)", 0, "(unknown function)", None
    f = currentframe()
    try:
        if f is not None:
            f = f.f_back
        orig_f = f
        while f and stacklevel > 1:
            orig_f = f
            f = f.f_back
            stacklevel -= 1
        if not f:
            f = orig_f

        while hasattr(f, "f_code"):
            co = f.f_code
            fn = os.path.normcase(co.co_filename)
            if fn == _srcfile:
                f = f.f_back
                continue
            rv = (os.path.basename(co.co_filename), f.f_lineno, co.co_name, None)
            break
        return rv
    except Exception as ex:
        print(f"find_caller exception {ex}")
        return rv


def log_make_record(
    name: str, fn: str, lno: int, func: str, msg: str, sinfo: Optional[str] = None
):
    """日志格式化,
    name: 模块名
    fn: 文件名,
    lno: 行号,
    func: 函数名,
    msg: 日志主体,
    sinfo: 堆栈信息
    """
    if sinfo is None:
        return f"{name}[ {fn}:{lno} {func} ] - {msg}"
    else:
        return f"{name}[ {fn}:{lno} {func} ] - {msg} \n {sinfo}"
