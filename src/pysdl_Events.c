#include "pysdl.h"

// The event queue: the `_event()` converter (SDL_Event -> (type, data)), the
// pump/poll/wait/peep/push functions, an optional Python event filter, and
// event watchers.
//
// GIL rule: SDL runs the filter and watchers while holding its internal
// watcher lock, and our trampolines then take the GIL. So every call here that
// can take that lock (anything that pushes or pumps events, or (un)registers a
// filter / watch) drops the GIL first; otherwise a watcher fired from an SDL
// thread (audio, hotplug, timer) deadlocks against us.
// Registered in PyInit_SDL2 via PyModule_AddFunctions(module, pysdl_events_methods).

//=========================================================
// SDL_Event -> (type, data)
//=========================================================

// `consume` frees the drop.file string SDL handed us; it must be 0 when the
// event still belongs to SDL (event filter, SDL_PEEKEVENT).
static PyObject * _event(SDL_Event *event, int consume) {
    PyObject *data;

    switch(event->type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
            SDL_KeyboardEvent *e = &event->key;
            data = Py_BuildValue("(iiiiO)", e->state, e->keysym.scancode,
                e->keysym.sym, e->keysym.mod, e->repeat ? Py_True : Py_False);
        }
        break;
    case SDL_TEXTINPUT:
        data = PyUnicode_FromString(event->text.text);
        break;
    case SDL_TEXTEDITING:
        data = Py_BuildValue("(sii)", event->edit.text, event->edit.start, event->edit.length);
        break;
    case SDL_MOUSEMOTION: {
            SDL_MouseMotionEvent *e = &event->motion;
            data = Py_BuildValue("(iiiii)", e->state, e->x, e->y, e->xrel, e->yrel);
        }
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP: {
            SDL_MouseButtonEvent *e = &event->button;
            data = Py_BuildValue("(iiiii)", e->which, e->button, e->state, e->x, e->y);
        }
        break;
    case SDL_MOUSEWHEEL: {
            SDL_MouseWheelEvent *e = &event->wheel;
            data = Py_BuildValue("(iiii)", e->which, e->x, e->y, e->direction);
        }
        break;
    case SDL_JOYAXISMOTION:
        data = Py_BuildValue("(iii)", event->jaxis.which, event->jaxis.axis, event->jaxis.value);
        break;
    case SDL_JOYBALLMOTION:
        data = Py_BuildValue("(iiii)", event->jball.which, event->jball.ball,
            event->jball.xrel, event->jball.yrel);
        break;
    case SDL_JOYHATMOTION:
        data = Py_BuildValue("(iii)", event->jhat.which, event->jhat.hat, event->jhat.value);
        break;
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
        data = Py_BuildValue("(iii)", event->jbutton.which, event->jbutton.button, event->jbutton.state);
        break;
    case SDL_JOYDEVICEADDED:
    case SDL_JOYDEVICEREMOVED:
        data = Py_BuildValue("(i)", event->jdevice.which);
        break;
    case SDL_CONTROLLERAXISMOTION:
        data = Py_BuildValue("(iii)", event->caxis.which, event->caxis.axis, event->caxis.value);
        break;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP:
        data = Py_BuildValue("(iii)", event->cbutton.which, event->cbutton.button, event->cbutton.state);
        break;
    case SDL_CONTROLLERDEVICEADDED:
    case SDL_CONTROLLERDEVICEREMOVED:
    case SDL_CONTROLLERDEVICEREMAPPED:
#if SDL_VERSION_ATLEAST(2,30,0)
    case SDL_CONTROLLERSTEAMHANDLEUPDATED:
#endif
        data = Py_BuildValue("(i)", event->cdevice.which);
        break;
#if SDL_VERSION_ATLEAST(2,0,14)
    case SDL_CONTROLLERTOUCHPADDOWN:
    case SDL_CONTROLLERTOUCHPADMOTION:
    case SDL_CONTROLLERTOUCHPADUP: {
            SDL_ControllerTouchpadEvent *e = &event->ctouchpad;
            data = Py_BuildValue("(iiifff)", e->which, e->touchpad, e->finger, e->x, e->y, e->pressure);
        }
        break;
    case SDL_CONTROLLERSENSORUPDATE: {
            SDL_ControllerSensorEvent *e = &event->csensor;
            data = Py_BuildValue("(ii(fff))", e->which, e->sensor, e->data[0], e->data[1], e->data[2]);
        }
        break;
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    case SDL_JOYBATTERYUPDATED:
        data = Py_BuildValue("(ii)", event->jbattery.which, event->jbattery.level);
        break;
#endif
    case SDL_WINDOWEVENT:
        data = Py_BuildValue("(iiiI)", event->window.event, event->window.data1,
            event->window.data2, event->window.windowID);
        break;
#if SDL_VERSION_ATLEAST(2,0,9)
    case SDL_DISPLAYEVENT:
        data = Py_BuildValue("(iiI)", event->display.event, event->display.data1, event->display.display);
        break;
    case SDL_SENSORUPDATE: {
            const float *v = event->sensor.data;
            data = Py_BuildValue("(i(ffffff))", event->sensor.which,
                v[0], v[1], v[2], v[3], v[4], v[5]);
        }
        break;
#endif
    case SDL_AUDIODEVICEADDED:
    case SDL_AUDIODEVICEREMOVED:
        data = Py_BuildValue("(Ii)", event->adevice.which, event->adevice.iscapture);
        break;
    case SDL_FINGERMOTION:
    case SDL_FINGERDOWN:
    case SDL_FINGERUP: {
            SDL_TouchFingerEvent *e = &event->tfinger;
            data = Py_BuildValue("(LLfffffI)", (long long)e->touchId, (long long)e->fingerId,
                e->x, e->y, e->dx, e->dy, e->pressure, e->windowID);
        }
        break;
    case SDL_MULTIGESTURE: {
            SDL_MultiGestureEvent *e = &event->mgesture;
            data = Py_BuildValue("(Lffffi)", (long long)e->touchId,
                e->dTheta, e->dDist, e->x, e->y, e->numFingers);
        }
        break;
    case SDL_DOLLARGESTURE:
    case SDL_DOLLARRECORD: {
            SDL_DollarGestureEvent *e = &event->dgesture;
            data = Py_BuildValue("(LLifff)", (long long)e->touchId, (long long)e->gestureId,
                e->numFingers, e->error, e->x, e->y);
        }
        break;
    case SDL_DROPFILE:
    case SDL_DROPTEXT:
        data = Py_BuildValue("(sI)", event->drop.file ? event->drop.file : "", event->drop.windowID);
        if(consume) {
            SDL_free(event->drop.file);
        }
        break;
    case SDL_DROPBEGIN:
    case SDL_DROPCOMPLETE:
        data = Py_BuildValue("(I)", event->drop.windowID);
        break;
    case SDL_QUIT:
        data = Py_NewRef(Py_None);
        break;
    default:
        // SDL_USEREVENT .. SDL_LASTEVENT-1 are application / RegisterEvents types.
        if(event->type >= SDL_USEREVENT) {
            data = Py_BuildValue("(iI)", event->user.code, event->user.windowID);
        } else {
            data = Py_NewRef(Py_None);
        }
    }

    if(NULL == data) {
        return NULL;
    }
    return Py_BuildValue("(IN)", event->type, data);
}

//=========================================================
// pump / poll / wait
//=========================================================

static PyObject * PySDL_PumpEvents(PyObject *self, PyObject *ign) {
    Py_BEGIN_ALLOW_THREADS
        SDL_PumpEvents();
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}

static PyObject * PySDL_PollEvent(PyObject *self, PyObject *ign) {
    SDL_Event event;
    int ok;
    Py_BEGIN_ALLOW_THREADS
        ok = SDL_PollEvent(&event);
    Py_END_ALLOW_THREADS
    if(0 == ok) {
        Py_RETURN_NONE;
    }
    return _event(&event, 1);
}

static PyObject * PySDL_WaitEvent(PyObject *self, PyObject *ign) {
    SDL_Event event;
    int ok;
    Py_BEGIN_ALLOW_THREADS
        ok = SDL_WaitEvent(&event);
    Py_END_ALLOW_THREADS
    if(0 == ok) {
        Py_RETURN_NONE;
    }
    return _event(&event, 1);
}

static PyObject * PySDL_WaitEventTimeout(PyObject *self, PyObject *arg) {
    long ms = PyLong_AsLong(arg);
    if(-1 == ms && PyErr_Occurred()) {
        return NULL;
    }
    SDL_Event event;
    int ok;
    Py_BEGIN_ALLOW_THREADS
        ok = SDL_WaitEventTimeout(&event, (int)ms);
    Py_END_ALLOW_THREADS
    if(0 == ok) {
        Py_RETURN_NONE;
    }
    return _event(&event, 1);
}

//=========================================================
// queue manipulation
//=========================================================

static PyObject * PySDL_PushEvent(PyObject *self, PyObject *args, PyObject *kwds) {
    unsigned int type;
    int code = 0;
    unsigned int windowID = 0;

    static char *kwlist[] = {"type", "code", "windowID", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "I|iI", kwlist, &type, &code, &windowID)) {
        return NULL;
    }

    SDL_Event event;
    SDL_memset(&event, 0, sizeof(event));
    event.type = type;
    switch(type) {
    // These carry a pointer or text that PushEvent has no way to supply, and
    // user.windowID / user.code overlap it. SDL copies *syswm.msg as it queues
    // the event; _event() reads and frees drop.file; sdl2-compat crashes
    // converting text events and loses drop.file whatever we put there.
    case SDL_SYSWMEVENT:
    case SDL_TEXTEDITING:
    case SDL_TEXTINPUT:
#if SDL_VERSION_ATLEAST(2,0,22)
    case SDL_TEXTEDITING_EXT:
#endif
    case SDL_DROPFILE:
    case SDL_DROPTEXT:
        PyErr_Format(PyExc_ValueError, "PushEvent cannot make events of type 0x%x", type);
        return NULL;
    case SDL_DROPBEGIN:
    case SDL_DROPCOMPLETE:
        event.drop.windowID = windowID;  // drop.file stays NULL
        break;
    default:
        event.user.code = code;
        event.user.windowID = windowID;
    }

    int rc;
    Py_BEGIN_ALLOW_THREADS
        rc = SDL_PushEvent(&event);
    Py_END_ALLOW_THREADS
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyBool_FromLong(rc);  // 1 pushed, 0 dropped by a filter
}

static PyObject * PySDL_PeepEvents(PyObject *self, PyObject *args) {
    int numevents;
    int action = SDL_PEEKEVENT;
    unsigned int minType = SDL_FIRSTEVENT;
    unsigned int maxType = SDL_LASTEVENT;

    if(!PyArg_ParseTuple(args, "i|iII", &numevents, &action, &minType, &maxType)) {
        return NULL;
    }
    if(SDL_ADDEVENT == action) {
        PyErr_SetString(PyExc_ValueError, "PeepEvents cannot ADD - use PushEvent");
        return NULL;
    }
    if(numevents <= 0) {
        return PyList_New(0);
    }

    SDL_Event *events = PyMem_New(SDL_Event, numevents);
    if(NULL == events) {
        return PyErr_NoMemory();
    }

    int got;
    Py_BEGIN_ALLOW_THREADS
        got = SDL_PeepEvents(events, numevents, (SDL_eventaction)action, minType, maxType);
    Py_END_ALLOW_THREADS
    if(0 > got) {
        PyMem_Free(events);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    PyObject *list = PyList_New(got);
    if(NULL == list) {
        PyMem_Free(events);
        return NULL;
    }
    for(int idx = 0; idx < got; ++idx) {
        PyObject *item = _event(&events[idx], SDL_GETEVENT == action);
        if(NULL == item) {
            Py_DECREF(list);
            PyMem_Free(events);
            return NULL;
        }
        PyList_SET_ITEM(list, idx, item);
    }
    PyMem_Free(events);
    return list;
}

static PyObject * PySDL_FlushEvent(PyObject *self, PyObject *arg) {
    long type = PyLong_AsLong(arg);
    if(-1 == type && PyErr_Occurred()) {
        return NULL;
    }
    SDL_FlushEvent((Uint32)type);
    Py_RETURN_NONE;
}

static PyObject * PySDL_FlushEvents(PyObject *self, PyObject *args) {
    unsigned int minType = SDL_FIRSTEVENT;
    unsigned int maxType = SDL_LASTEVENT;
    if(!PyArg_ParseTuple(args, "|II", &minType, &maxType)) {
        return NULL;
    }
    SDL_FlushEvents(minType, maxType);
    Py_RETURN_NONE;
}

static PyObject * PySDL_HasEvent(PyObject *self, PyObject *arg) {
    long type = PyLong_AsLong(arg);
    if(-1 == type && PyErr_Occurred()) {
        return NULL;
    }
    return PyBool_FromLong(SDL_HasEvent((Uint32)type));
}

static PyObject * PySDL_HasEvents(PyObject *self, PyObject *args) {
    unsigned int minType = SDL_FIRSTEVENT;
    unsigned int maxType = SDL_LASTEVENT;
    if(!PyArg_ParseTuple(args, "|II", &minType, &maxType)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_HasEvents(minType, maxType));
}

static PyObject * PySDL_RegisterEvents(PyObject *self, PyObject *arg) {
    long numevents = PyLong_AsLong(arg);
    if(-1 == numevents && PyErr_Occurred()) {
        return NULL;
    }
    Uint32 base = SDL_RegisterEvents((int)numevents);
    if((Uint32)-1 == base) {
        PyErr_SetString(pysdl_Error, "could not register events (queue full)");
        return NULL;
    }
    return PyLong_FromUnsignedLong(base);
}

static PyObject * PySDL_EventState(PyObject *self, PyObject *args) {
    unsigned int type;
    int state;
    if(!PyArg_ParseTuple(args, "Ii", &type, &state)) {
        return NULL;
    }
    return PyLong_FromLong(SDL_EventState(type, state));
}

static PyObject * PySDL_GetEventState(PyObject *self, PyObject *arg) {
    long type = PyLong_AsLong(arg);
    if(-1 == type && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLong(SDL_EventState((Uint32)type, SDL_QUERY));
}

static PyObject * PySDL_QuitRequested(PyObject *self, PyObject *ign) {
    SDL_bool quit;
    Py_BEGIN_ALLOW_THREADS
        quit = SDL_QuitRequested();
    Py_END_ALLOW_THREADS
    return PyBool_FromLong(quit);
}

//=========================================================
// event filter (optional / advanced)
//=========================================================

static PyObject *_py_event_filter = NULL;

// Run `callable` on the converted event; returns 1 to keep the event, 0 to drop.
static int _run_filter(PyObject *callable, SDL_Event *event) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return 1;  // interpreter gone: keep the event, do nothing
    }

    // Hold our own reference: the callable may unregister itself mid-call.
    Py_INCREF(callable);
    int keep = 1;
    PyObject *converted = _event(event, 0);
    if(NULL == converted) {
        PyErr_Print();
    } else {
        PyObject *result = PyObject_CallFunctionObjArgs(callable, converted, NULL);
        Py_DECREF(converted);
        if(NULL == result) {
            PyErr_Print();
        } else {
            keep = PyObject_IsTrue(result);
            Py_DECREF(result);
            if(-1 == keep) {
                PyErr_Print();
                keep = 1;
            }
        }
    }

    Py_DECREF(callable);
    PySDL_ThreadLeave(gil);
    return keep;
}

// userdata is the callable itself: SDL hands each call the filter it was
// registered with, so swapping filters can't race a call already in flight.
static int SDLCALL _c_event_filter(void *userdata, SDL_Event *event) {
    return _run_filter((PyObject *)userdata, event);
}

static PyObject * PySDL_SetEventFilter(PyObject *self, PyObject *arg) {
    if(arg != Py_None && !PyCallable_Check(arg)) {
        PyErr_SetString(PyExc_TypeError, "expected a callable or None");
        return NULL;
    }
    PyObject *old = _py_event_filter;
    _py_event_filter = (arg == Py_None) ? NULL : Py_NewRef(arg);
    // SDL takes the watcher lock, so once this returns no call to `old` is
    // running and it is safe to release.
    Py_BEGIN_ALLOW_THREADS
        if(NULL == _py_event_filter) {
            SDL_SetEventFilter(NULL, NULL);
        } else {
            SDL_SetEventFilter(_c_event_filter, _py_event_filter);
        }
    Py_END_ALLOW_THREADS
    Py_XDECREF(old);
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetEventFilter(PyObject *self, PyObject *ign) {
    if(NULL == _py_event_filter) {
        Py_RETURN_NONE;
    }
    return Py_NewRef(_py_event_filter);
}

static PyObject * PySDL_FilterEvents(PyObject *self, PyObject *arg) {
    if(!PyCallable_Check(arg)) {
        PyErr_SetString(PyExc_TypeError, "expected a callable");
        return NULL;
    }
    SDL_FilterEvents(_c_event_filter, arg);  // synchronous; arg stays alive
    Py_RETURN_NONE;
}

//=========================================================
// event watchers
//=========================================================

// Registered watch callables, in order; each is also the SDL userdata, so the
// list holds the only reference SDL relies on.
static PyObject *_py_event_watches = NULL;

// Watchers see each event as it is pushed, after the filter (so not the ones
// it drops), before it is queued; their return value is ignored.
static int SDLCALL _c_event_watch(void *userdata, SDL_Event *event) {
    _run_filter((PyObject *)userdata, event);
    return 0;
}

// AddEventWatch(callback): callback(event) runs for every pushed event, on
// whichever thread pushed it.
static PyObject * PySDL_AddEventWatch(PyObject *self, PyObject *arg) {
    if(!PyCallable_Check(arg)) {
        PyErr_SetString(PyExc_TypeError, "expected a callable");
        return NULL;
    }
    if(NULL == _py_event_watches && NULL == (_py_event_watches = PyList_New(0))) {
        return NULL;
    }
    if(0 > PyList_Append(_py_event_watches, arg)) {
        return NULL;
    }
    Py_BEGIN_ALLOW_THREADS
        SDL_AddEventWatch(_c_event_watch, arg);
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}

// Index of the last registration of `callable` (by identity), or -1.
static Py_ssize_t _watch_index(PyObject *callable) {
    Py_ssize_t count = _py_event_watches ? PyList_GET_SIZE(_py_event_watches) : 0;
    for(Py_ssize_t idx = count - 1; idx >= 0; --idx) {
        if(PyList_GET_ITEM(_py_event_watches, idx) == callable) {
            return idx;
        }
    }
    return -1;
}

// DelEventWatch(callback): remove one registration of callback (by identity).
static PyObject * PySDL_DelEventWatch(PyObject *self, PyObject *arg) {
    if(0 > _watch_index(arg)) {
        PyErr_SetString(PyExc_ValueError, "callback is not a registered event watch");
        return NULL;
    }
    // Waits (without the GIL) for any in-flight call to finish. SDL removes
    // one matching registration, so drop one list entry to match; look it up
    // again since the list may have changed while the GIL was released.
    Py_BEGIN_ALLOW_THREADS
        SDL_DelEventWatch(_c_event_watch, arg);
    Py_END_ALLOW_THREADS
    Py_ssize_t idx = _watch_index(arg);
    if(idx >= 0 && 0 > PySequence_DelItem(_py_event_watches, idx)) {
        return NULL;
    }
    Py_RETURN_NONE;
}

PyMethodDef pysdl_events_methods[] = {
    { "PumpEvents",        PySDL_PumpEvents,        METH_NOARGS,
      "PumpEvents($module, /)\n--\n\n"
      "Gather pending input from the OS into the event queue.\n"
      "\n"
      "PollEvent and WaitEvent do this themselves; PeepEvents, HasEvent(s)\n"
      "and GetKeyState do not. The GIL is released while it runs." },
    { "PollEvent",         PySDL_PollEvent,         METH_NOARGS,
      "PollEvent($module, /)\n--\n\n"
      "Remove and return the next event as (type, data), or None if the\n"
      "queue is empty.\n"
      "\n"
      "type is an event-type constant (SDL2.QUIT, SDL2.KEYDOWN, ...). data\n"
      "is a tuple of the event's fields for structured events, a str for\n"
      "TEXTINPUT, and None for QUIT and unknown types.\n"
      "\n"
      "Pumps events first, with the GIL released." },
    { "WaitEvent",         PySDL_WaitEvent,         METH_NOARGS,
      "WaitEvent($module, /)\n--\n\n"
      "Wait for the next event; remove and return it as (type, data), or\n"
      "None if waiting failed.\n"
      "\n"
      "type is an event-type constant (SDL2.QUIT, SDL2.KEYDOWN, ...). data\n"
      "is a tuple of the event's fields for structured events, a str for\n"
      "TEXTINPUT, and None for QUIT and unknown types.\n"
      "\n"
      "The GIL is released while waiting." },
    { "WaitEventTimeout",  PySDL_WaitEventTimeout,  METH_O,
      "WaitEventTimeout($module, timeout, /)\n--\n\n"
      "Wait up to timeout milliseconds for an event; remove and return it as\n"
      "(type, data), or None on timeout.\n"
      "\n"
      "type is an event-type constant (SDL2.QUIT, SDL2.KEYDOWN, ...). data\n"
      "is a tuple of the event's fields for structured events, a str for\n"
      "TEXTINPUT, and None for QUIT and unknown types.\n"
      "\n"
      "The GIL is released while waiting." },
    { "PushEvent",         (PyCFunction)PySDL_PushEvent, METH_VARARGS | METH_KEYWORDS,
      "PushEvent($module, type, code=0, windowID=0)\n--\n\n"
      "Push a user event onto the queue; return True, or False if the event\n"
      "filter dropped it.\n"
      "\n"
      "type is SDL2.USEREVENT or a type from RegisterEvents; such events come\n"
      "back with data (code, windowID). Other types get code and windowID in\n"
      "the same place, except DROPBEGIN / DROPCOMPLETE, which take windowID\n"
      "only. Types whose data PushEvent can't fill in (SYSWMEVENT,\n"
      "TEXTINPUT, TEXTEDITING, TEXTEDITING_EXT, DROPFILE, DROPTEXT) raise\n"
      "ValueError. Safe to call from any thread; the filter and event\n"
      "watches run before it returns, with the GIL released." },
    { "PeepEvents",        PySDL_PeepEvents,        METH_VARARGS,
      "PeepEvents($module, numevents, action=SDL2.PEEKEVENT, minType=SDL2.FIRSTEVENT, maxType=SDL2.LASTEVENT, /)\n--\n\n"
      "Return up to numevents queued events with types in minType..maxType,\n"
      "as a list of (type, data).\n"
      "\n"
      "action SDL2.PEEKEVENT leaves them queued, SDL2.GETEVENT removes them;\n"
      "SDL2.ADDEVENT raises ValueError (use PushEvent). Does not pump events.\n"
      "\n"
      "type is an event-type constant (SDL2.QUIT, SDL2.KEYDOWN, ...). data\n"
      "is a tuple of the event's fields for structured events, a str for\n"
      "TEXTINPUT, and None for QUIT and unknown types." },
    { "FlushEvent",        PySDL_FlushEvent,        METH_O,
      "FlushEvent($module, type, /)\n--\n\n"
      "Remove every queued event of this type." },
    { "FlushEvents",       PySDL_FlushEvents,       METH_VARARGS,
      "FlushEvents($module, minType=SDL2.FIRSTEVENT, maxType=SDL2.LASTEVENT, /)\n--\n\n"
      "Remove every queued event with a type in minType..maxType." },
    { "HasEvent",          PySDL_HasEvent,          METH_O,
      "HasEvent($module, type, /)\n--\n\n"
      "Return True if an event of this type is queued." },
    { "HasEvents",         PySDL_HasEvents,         METH_VARARGS,
      "HasEvents($module, minType=SDL2.FIRSTEVENT, maxType=SDL2.LASTEVENT, /)\n--\n\n"
      "Return True if an event with a type in minType..maxType is queued." },
    { "RegisterEvents",    PySDL_RegisterEvents,    METH_O,
      "RegisterEvents($module, numevents, /)\n--\n\n"
      "Reserve numevents consecutive user event types; return the first.\n"
      "\n"
      "Raises SDL2.error if not enough types are left." },
    { "EventState",        PySDL_EventState,        METH_VARARGS,
      "EventState($module, type, state, /)\n--\n\n"
      "Enable or disable processing of an event type; return the state it\n"
      "had before.\n"
      "\n"
      "state is SDL2.ENABLE, SDL2.DISABLE (also drops queued events of that\n"
      "type) or SDL2.QUERY. The result is SDL2.ENABLE or SDL2.DISABLE." },
    { "GetEventState",     PySDL_GetEventState,     METH_O,
      "GetEventState($module, type, /)\n--\n\n"
      "Return SDL2.ENABLE or SDL2.DISABLE: whether an event type is\n"
      "processed." },
    { "QuitRequested",     PySDL_QuitRequested,     METH_NOARGS,
      "QuitRequested($module, /)\n--\n\n"
      "Pump events and return True if a QUIT event is queued.\n"
      "\n"
      "The GIL is released while events are pumped." },
    { "SetEventFilter",    PySDL_SetEventFilter,    METH_O,
      "SetEventFilter($module, callback, /)\n--\n\n"
      "Install callback as the event filter; None removes it.\n"
      "\n"
      "callback(event) gets each event as (type, data) before it is queued\n"
      "and returns true to keep it or false to drop it. It runs on whichever\n"
      "thread pushed the event, with SDL's event-watch lock held. If it\n"
      "raises, the exception is printed and the event kept." },
    { "GetEventFilter",    PySDL_GetEventFilter,    METH_NOARGS,
      "GetEventFilter($module, /)\n--\n\n"
      "Return the callable installed by SetEventFilter, or None." },
    { "FilterEvents",      PySDL_FilterEvents,      METH_O,
      "FilterEvents($module, callback, /)\n--\n\n"
      "Call callback(event) on every queued event, now and on this thread,\n"
      "and remove those it returns false for.\n"
      "\n"
      "Events are (type, data), as from PollEvent. If callback raises, the\n"
      "exception is printed and the event kept." },
    { "AddEventWatch",     PySDL_AddEventWatch,     METH_O,
      "AddEventWatch($module, callback, /)\n--\n\n"
      "Call callback(event) for every event as it is queued.\n"
      "\n"
      "Events are (type, data), seen after the event filter (so not those it\n"
      "drops); the return value is ignored. It runs on whichever thread\n"
      "pushed the event, with SDL's event-watch lock held. A callable added\n"
      "twice is called twice." },
    { "DelEventWatch",     PySDL_DelEventWatch,     METH_O,
      "DelEventWatch($module, callback, /)\n--\n\n"
      "Remove one registration of callback (matched by identity).\n"
      "\n"
      "Waits, with the GIL released, for a call already running. Raises\n"
      "ValueError if callback is not registered." },
    { NULL }
};
