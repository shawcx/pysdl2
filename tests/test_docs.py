'''Every public function, type, method and attribute has a docstring, and every
text signature parses: inspect.signature() and help() depend on it.

tools/check_docstrings.py checks the signatures against the C argument
parsing; this checks what the built module actually exposes.'''

import inspect
import types

import pytest

import SDL2

FUNCTIONS = sorted(name for name, obj in vars(SDL2).items()
                   if isinstance(obj, types.BuiltinFunctionType))
TYPES = sorted(name for name, obj in vars(SDL2).items()
               if isinstance(obj, type) and obj.__module__ == 'SDL2'
               and not issubclass(obj, BaseException))


def _check_callable(name, obj):
    doc = obj.__doc__
    assert doc and doc.strip(), '%s has no docstring' % name
    if obj.__text_signature__ is None:
        # A prose call form ("Name(a[, b])") for an argument whose omission no
        # passable default can express.
        assert doc.startswith(name.rsplit('.', 1)[-1] + '('), \
            '%s: docstring has neither a text signature nor a call form' % name
        return
    inspect.signature(obj)   # raises ValueError on a malformed signature


def test_module_doc():
    assert SDL2.__doc__ and 'SDL2.error' in SDL2.__doc__


def test_error_doc():
    assert SDL2.error.__doc__


def test_some_functions_and_types_exist():
    # Guards the parametrised tests below against collecting nothing.
    assert 'Init' in FUNCTIONS and 'Window' in TYPES


@pytest.mark.parametrize('name', FUNCTIONS)
def test_function_doc(name):
    _check_callable(name, getattr(SDL2, name))


@pytest.mark.parametrize('name', TYPES)
def test_type_doc(name):
    cls = getattr(SDL2, name)
    assert cls.__doc__ and cls.__doc__.strip(), '%s has no docstring' % name
    if cls.__text_signature__ is not None:
        inspect.signature(cls)

    for attr, obj in vars(cls).items():
        if attr.startswith('_'):
            continue
        qual = '%s.%s' % (name, attr)
        if isinstance(obj, types.MethodDescriptorType):
            _check_callable(qual, obj)
        elif isinstance(obj, (types.GetSetDescriptorType, types.MemberDescriptorType)):
            assert obj.__doc__, '%s has no docstring' % qual


@pytest.mark.parametrize('name', TYPES)
def test_bound_method_signatures(name):
    '''A bound C method has no __module__, so inspect can resolve a default like
    SDL2.PIXELFORMAT_ARGB8888 only through its qualified name; a bare name would
    break inspect.signature(instance.method) while the unbound one still works.'''
    cls = getattr(SDL2, name)
    try:
        inst = cls()   # every tp_init accepts no arguments (an empty wrapper)
    except Exception:
        pytest.skip('%s() needs arguments' % name)
    for attr, obj in vars(cls).items():
        if isinstance(obj, types.MethodDescriptorType) and not attr.startswith('_') \
                and obj.__text_signature__ is not None:
            inspect.signature(getattr(inst, attr))
