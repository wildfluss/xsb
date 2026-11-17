"""Resources used to detect traceback retention across the Janus boundary."""
import gc
import weakref

references = []
active = set()
serial = 0

class Resource:
    pass

def fail():
    resource = Resource()
    references.append(weakref.ref(resource))
    raise ValueError("janus lifecycle injected error: 100%")

def retained():
    gc.collect()
    return sum(reference() is not None for reference in references)

def acquire():
    global serial
    serial += 1
    active.add(serial)
    return serial

def release(token):
    active.remove(token)
    return True


def identity():
    import sys
    return [id(active), id(sys.modules)]
