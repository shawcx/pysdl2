#include "pysdl.h"

static int        PySDL_Haptic_Type_init    (PySDL_Haptic*, PyObject*, PyObject*);
static void       PySDL_Haptic_Type_dealloc (PySDL_Haptic*);

static PyObject * PySDL_Haptic_Index             (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_Query             (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_NumAxes           (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_NumEffects        (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_NumEffectsPlaying (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_RumbleSupported   (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_RumbleInit        (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_RumblePlay        (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_RumbleStop        (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_SetGain           (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_SetAutocenter     (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_Pause             (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_Unpause           (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_StopAll           (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_EffectSupported   (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_NewEffect         (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_UpdateEffect      (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_RunEffect         (PySDL_Haptic*, PyObject*, PyObject*);
static PyObject * PySDL_Haptic_StopEffect        (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_DestroyEffect     (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_GetEffectStatus   (PySDL_Haptic*, PyObject*);
static PyObject * PySDL_Haptic_Close             (PySDL_Haptic*, PyObject*);

static PyMethodDef PySDL_Haptic_methods[] = {
    { "Index",             (PyCFunction)PySDL_Haptic_Index,             METH_NOARGS,
      "Index($self, /)\n--\n\n"
      "Return the device index this haptic device was opened from." },
    { "Query",             (PyCFunction)PySDL_Haptic_Query,             METH_NOARGS,
      "Query($self, /)\n--\n\n"
      "Return the supported features as a bitmask of SDL2.HAPTIC_* flags.\n"
      "\n"
      "The effect types (SDL2.HAPTIC_SINE, ...) plus SDL2.HAPTIC_GAIN,\n"
      "SDL2.HAPTIC_AUTOCENTER, SDL2.HAPTIC_STATUS and SDL2.HAPTIC_PAUSE." },
    { "NumAxes",           (PyCFunction)PySDL_Haptic_NumAxes,           METH_NOARGS,
      "NumAxes($self, /)\n--\n\n"
      "Return the number of axes the device has." },
    { "NumEffects",        (PyCFunction)PySDL_Haptic_NumEffects,        METH_NOARGS,
      "NumEffects($self, /)\n--\n\n"
      "Return how many effects the device can store." },
    { "NumEffectsPlaying", (PyCFunction)PySDL_Haptic_NumEffectsPlaying, METH_NOARGS,
      "NumEffectsPlaying($self, /)\n--\n\n"
      "Return how many effects the device can play at the same time." },
    { "RumbleSupported",   (PyCFunction)PySDL_Haptic_RumbleSupported,   METH_NOARGS,
      "RumbleSupported($self, /)\n--\n\n"
      "Return True if the device supports simple rumble playback." },
    { "RumbleInit",        (PyCFunction)PySDL_Haptic_RumbleInit,        METH_NOARGS,
      "RumbleInit($self, /)\n--\n\n"
      "Prepare the device for simple rumble; call before RumblePlay()." },
    { "RumblePlay",        (PyCFunction)PySDL_Haptic_RumblePlay,        METH_VARARGS,
      "RumblePlay($self, strength, length, /)\n--\n\n"
      "Rumble at `strength` (0.0 to 1.0) for `length` milliseconds.\n"
      "\n"
      "Call RumbleInit() first." },
    { "RumbleStop",        (PyCFunction)PySDL_Haptic_RumbleStop,        METH_NOARGS,
      "RumbleStop($self, /)\n--\n\n"
      "Stop the rumble started by RumblePlay()." },
    { "SetGain",           (PyCFunction)PySDL_Haptic_SetGain,           METH_O,
      "SetGain($self, gain, /)\n--\n\n"
      "Set the overall gain, 0 to 100, applied to every effect.\n"
      "\n"
      "Needs the SDL2.HAPTIC_GAIN feature (see Query())." },
    { "SetAutocenter",     (PyCFunction)PySDL_Haptic_SetAutocenter,     METH_O,
      "SetAutocenter($self, autocenter, /)\n--\n\n"
      "Set the autocenter strength, 0 to 100; 0 turns autocenter off.\n"
      "\n"
      "Needs the SDL2.HAPTIC_AUTOCENTER feature (see Query())." },
    { "Pause",             (PyCFunction)PySDL_Haptic_Pause,             METH_NOARGS,
      "Pause($self, /)\n--\n\n"
      "Pause every effect on the device until Unpause().\n"
      "\n"
      "Don't create or change effects while paused. Needs the\n"
      "SDL2.HAPTIC_PAUSE feature (see Query())." },
    { "Unpause",           (PyCFunction)PySDL_Haptic_Unpause,           METH_NOARGS,
      "Unpause($self, /)\n--\n\n"
      "Resume a device paused with Pause()." },
    { "StopAll",           (PyCFunction)PySDL_Haptic_StopAll,           METH_NOARGS,
      "StopAll($self, /)\n--\n\n"
      "Stop every effect playing on the device." },
    { "EffectSupported",   (PyCFunction)PySDL_Haptic_EffectSupported,   METH_O,
      "EffectSupported($self, effect, /)\n--\n\n"
      "Return True if the device can play `effect`, an effect dict.\n"
      "\n"
      "See NewEffect() for the dict's keys." },
    { "NewEffect",         (PyCFunction)PySDL_Haptic_NewEffect,         METH_O,
      "NewEffect($self, effect, /)\n--\n\n"
      "Upload an effect to the device and return its effect id (an int).\n"
      "\n"
      "`effect` is a dict. Its 'type' key is required and must be\n"
      "SDL2.HAPTIC_LEFTRIGHT, SDL2.HAPTIC_CONSTANT, SDL2.HAPTIC_SINE,\n"
      "SDL2.HAPTIC_TRIANGLE, SDL2.HAPTIC_SAWTOOTHUP or\n"
      "SDL2.HAPTIC_SAWTOOTHDOWN; any other type raises SDL2.error. A\n"
      "non-dict raises TypeError and a missing 'type' KeyError. The other\n"
      "keys are ints; a key that is missing or not an int takes its\n"
      "default, and unknown keys are ignored. Times are in milliseconds.\n"
      "\n"
      "LEFTRIGHT: length=1000, large_magnitude=0, small_magnitude=0.\n"
      "CONSTANT: direction=0, length=1000, delay=0, level=16384,\n"
      "attack_length=0, attack_level=0, fade_length=0, fade_level=0.\n"
      "SINE / TRIANGLE / SAWTOOTH*: direction=0, length=1000, delay=0,\n"
      "period=100, magnitude=16384, offset=0, phase=0, attack_length=0,\n"
      "attack_level=0, fade_length=0, fade_level=0.\n"
      "\n"
      "direction is a polar angle in hundredths of a degree." },
    { "UpdateEffect",      (PyCFunction)PySDL_Haptic_UpdateEffect,      METH_VARARGS,
      "UpdateEffect($self, effect_id, effect, /)\n--\n\n"
      "Replace the parameters of an uploaded effect with an effect dict.\n"
      "\n"
      "The effect's type cannot change. See NewEffect() for the dict." },
    { "RunEffect",         (PyCFunction)PySDL_Haptic_RunEffect,         METH_VARARGS | METH_KEYWORDS,
      "RunEffect($self, effect_id, iterations=1)\n--\n\n"
      "Play an uploaded effect `iterations` times.\n"
      "\n"
      "SDL2.HAPTIC_INFINITY repeats it until it is stopped." },
    { "StopEffect",        (PyCFunction)PySDL_Haptic_StopEffect,        METH_O,
      "StopEffect($self, effect_id, /)\n--\n\n"
      "Stop a playing effect; it stays uploaded and can be run again." },
    { "DestroyEffect",     (PyCFunction)PySDL_Haptic_DestroyEffect,     METH_O,
      "DestroyEffect($self, effect_id, /)\n--\n\n"
      "Stop an effect and free it on the device.\n"
      "\n"
      "An unknown effect id is ignored rather than raising." },
    { "GetEffectStatus",   (PyCFunction)PySDL_Haptic_GetEffectStatus,   METH_O,
      "GetEffectStatus($self, effect_id, /)\n--\n\n"
      "Return True while the effect is playing.\n"
      "\n"
      "Needs the SDL2.HAPTIC_STATUS feature (see Query())." },
    { "Close",             (PyCFunction)PySDL_Haptic_Close,             METH_NOARGS,
      "Close($self, /)\n--\n\n"
      "Close the device; other methods then raise SDL2.error.\n"
      "\n"
      "Safe to call more than once. Dropping the object also closes it." },
    { NULL }
};

PyTypeObject PySDL_Haptic_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Haptic",
    .tp_basicsize = sizeof(PySDL_Haptic),
    .tp_dealloc   = (destructor)PySDL_Haptic_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Haptic(device_index, /)\n--\n\n"
                    "Open haptic (force-feedback) device number device_index.\n"
                    "\n"
                    "device_index runs from 0 to NumHaptics() - 1. HapticOpenFromMouse()\n"
                    "and HapticOpenFromJoystick() also return one. The device is closed\n"
                    "by Close() or when the object is dropped, and stopping the haptic\n"
                    "subsystem (Quit(), QuitSubSystem()) closes every Haptic; other\n"
                    "methods then raise SDL2.error.",
    .tp_methods   = PySDL_Haptic_methods,
    .tp_init      = (initproc)PySDL_Haptic_Type_init,
    .tp_new       = PyType_GenericNew
};

// Every live Haptic wrapper. When the haptic subsystem stops, SDL closes and
// frees every haptic device, so PySDL_CheckHapticsGone() nulls them all.
static PySDL_Registry _haptics;

static int PySDL_Haptic_Type_init(PySDL_Haptic *self, PyObject *args, PyObject *kwds) {
    int index = -1;
    if(!PyArg_ParseTuple(args, "|i", &index)) {
        return -1;
    }
    self->haptic = NULL;
    if(0 > PySDL_RegistryAdd(&_haptics, (PyObject *)self)) {
        return -1;
    }
    if(index >= 0) {
        self->haptic = SDL_HapticOpen(index);
        if(NULL == self->haptic) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
    }
    return 0;
}

static void PySDL_Haptic_Type_dealloc(PySDL_Haptic *self) {
    PySDL_RegistryRemove(&_haptics, (PyObject *)self);
    if(NULL != self->haptic) {
        SDL_HapticClose(self->haptic);
        self->haptic = NULL;
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static SDL_Haptic * _h(PySDL_Haptic *self) {
    if(NULL == self->haptic) {
        PyErr_SetString(pysdl_Error, "Haptic device is not open");
        return NULL;
    }
    return self->haptic;
}

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, SDL_GetError());
    return NULL;
}

// dict -> SDL_HapticEffect for the LEFTRIGHT / CONSTANT / periodic families.
static long _get(PyObject *d, const char *key, long fallback) {
    PyObject *v = PyDict_GetItemString(d, key);  // borrowed, no exception if missing
    if(NULL == v) {
        return fallback;
    }
    long n = PyLong_AsLong(v);
    if(-1 == n && PyErr_Occurred()) {
        PyErr_Clear();
        return fallback;
    }
    return n;
}

static int _dict_to_effect(PyObject *dict, SDL_HapticEffect *effect) {
    if(!PyDict_Check(dict)) {
        PyErr_SetString(PyExc_TypeError, "effect must be a dict with a 'type' key");
        return 0;
    }
    PyObject *type_obj = PyDict_GetItemString(dict, "type");
    if(NULL == type_obj) {
        PyErr_SetString(PyExc_KeyError, "effect dict needs a 'type'");
        return 0;
    }
    long type = PyLong_AsLong(type_obj);
    if(-1 == type && PyErr_Occurred()) {
        return 0;
    }

    SDL_memset(effect, 0, sizeof(*effect));

    switch(type) {
    case SDL_HAPTIC_LEFTRIGHT:
        effect->leftright.type = SDL_HAPTIC_LEFTRIGHT;
        effect->leftright.length          = (Uint32)_get(dict, "length", 1000);
        effect->leftright.large_magnitude = (Uint16)_get(dict, "large_magnitude", 0);
        effect->leftright.small_magnitude = (Uint16)_get(dict, "small_magnitude", 0);
        return 1;

    case SDL_HAPTIC_CONSTANT:
        effect->constant.type = SDL_HAPTIC_CONSTANT;
        effect->constant.direction.type = SDL_HAPTIC_POLAR;
        effect->constant.direction.dir[0] = _get(dict, "direction", 0);
        effect->constant.length        = (Uint32)_get(dict, "length", 1000);
        effect->constant.delay         = (Uint16)_get(dict, "delay", 0);
        effect->constant.level         = (Sint16)_get(dict, "level", 0x4000);
        effect->constant.attack_length = (Uint16)_get(dict, "attack_length", 0);
        effect->constant.attack_level  = (Uint16)_get(dict, "attack_level", 0);
        effect->constant.fade_length   = (Uint16)_get(dict, "fade_length", 0);
        effect->constant.fade_level    = (Uint16)_get(dict, "fade_level", 0);
        return 1;

    case SDL_HAPTIC_SINE:
    case SDL_HAPTIC_TRIANGLE:
    case SDL_HAPTIC_SAWTOOTHUP:
    case SDL_HAPTIC_SAWTOOTHDOWN:
        effect->periodic.type = (Uint16)type;
        effect->periodic.direction.type = SDL_HAPTIC_POLAR;
        effect->periodic.direction.dir[0] = _get(dict, "direction", 0);
        effect->periodic.length        = (Uint32)_get(dict, "length", 1000);
        effect->periodic.delay         = (Uint16)_get(dict, "delay", 0);
        effect->periodic.period        = (Uint16)_get(dict, "period", 100);
        effect->periodic.magnitude     = (Sint16)_get(dict, "magnitude", 0x4000);
        effect->periodic.offset        = (Sint16)_get(dict, "offset", 0);
        effect->periodic.phase         = (Uint16)_get(dict, "phase", 0);
        effect->periodic.attack_length = (Uint16)_get(dict, "attack_length", 0);
        effect->periodic.attack_level  = (Uint16)_get(dict, "attack_level", 0);
        effect->periodic.fade_length   = (Uint16)_get(dict, "fade_length", 0);
        effect->periodic.fade_level    = (Uint16)_get(dict, "fade_level", 0);
        return 1;
    }

    PyErr_SetString(pysdl_Error, "effect type not supported (LEFTRIGHT / CONSTANT / SINE / TRIANGLE / SAWTOOTH* only)");
    return 0;
}

static PyObject * PySDL_Haptic_Index(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    return h ? PyLong_FromLong(SDL_HapticIndex(h)) : NULL;
}

static PyObject * PySDL_Haptic_Query(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    return h ? PyLong_FromUnsignedLong(SDL_HapticQuery(h)) : NULL;
}

static PyObject * PySDL_Haptic_NumAxes(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    return h ? PyLong_FromLong(SDL_HapticNumAxes(h)) : NULL;
}

static PyObject * PySDL_Haptic_NumEffects(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    return h ? PyLong_FromLong(SDL_HapticNumEffects(h)) : NULL;
}

static PyObject * PySDL_Haptic_NumEffectsPlaying(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    return h ? PyLong_FromLong(SDL_HapticNumEffectsPlaying(h)) : NULL;
}

static PyObject * PySDL_Haptic_RumbleSupported(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    return h ? PyBool_FromLong(SDL_HapticRumbleSupported(h) == SDL_TRUE) : NULL;
}

static PyObject * PySDL_Haptic_RumbleInit(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    if(0 > SDL_HapticRumbleInit(h)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_RumblePlay(PySDL_Haptic *self, PyObject *args) {
    float strength;
    unsigned int length;
    SDL_Haptic *h = _h(self);
    if(NULL == h || !PyArg_ParseTuple(args, "fI", &strength, &length)) {
        return NULL;
    }
    if(0 > SDL_HapticRumblePlay(h, strength, length)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_RumbleStop(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    if(0 > SDL_HapticRumbleStop(h)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_SetGain(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    long gain = PyLong_AsLong(arg);
    if(-1 == gain && PyErr_Occurred()) return NULL;
    if(0 > SDL_HapticSetGain(h, (int)gain)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_SetAutocenter(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    long pct = PyLong_AsLong(arg);
    if(-1 == pct && PyErr_Occurred()) return NULL;
    if(0 > SDL_HapticSetAutocenter(h, (int)pct)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_Pause(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    if(0 > SDL_HapticPause(h)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_Unpause(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    if(0 > SDL_HapticUnpause(h)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_StopAll(PySDL_Haptic *self, PyObject *ign) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    if(0 > SDL_HapticStopAll(h)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_EffectSupported(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    SDL_HapticEffect effect;
    if(!_dict_to_effect(arg, &effect)) return NULL;
    int rc = SDL_HapticEffectSupported(h, &effect);
    if(0 > rc) return _raise();
    return PyBool_FromLong(rc == SDL_TRUE);
}

static PyObject * PySDL_Haptic_NewEffect(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    SDL_HapticEffect effect;
    if(!_dict_to_effect(arg, &effect)) return NULL;
    int id = SDL_HapticNewEffect(h, &effect);
    if(0 > id) return _raise();
    return PyLong_FromLong(id);
}

static PyObject * PySDL_Haptic_UpdateEffect(PySDL_Haptic *self, PyObject *args) {
    int effect_id;
    PyObject *dict;
    SDL_Haptic *h = _h(self);
    if(NULL == h || !PyArg_ParseTuple(args, "iO", &effect_id, &dict)) {
        return NULL;
    }
    SDL_HapticEffect effect;
    if(!_dict_to_effect(dict, &effect)) return NULL;
    if(0 > SDL_HapticUpdateEffect(h, effect_id, &effect)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_RunEffect(PySDL_Haptic *self, PyObject *args, PyObject *kwds) {
    int effect_id;
    unsigned int iterations = 1;
    SDL_Haptic *h = _h(self);
    static char *kwlist[] = {"effect_id", "iterations", NULL};
    if(NULL == h || !PyArg_ParseTupleAndKeywords(args, kwds, "i|I", kwlist, &effect_id, &iterations)) {
        return NULL;
    }
    if(0 > SDL_HapticRunEffect(h, effect_id, iterations)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_StopEffect(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    long effect_id = PyLong_AsLong(arg);
    if(-1 == effect_id && PyErr_Occurred()) return NULL;
    if(0 > SDL_HapticStopEffect(h, (int)effect_id)) return _raise();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_DestroyEffect(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    long effect_id = PyLong_AsLong(arg);
    if(-1 == effect_id && PyErr_Occurred()) return NULL;
    SDL_HapticDestroyEffect(h, (int)effect_id);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Haptic_GetEffectStatus(PySDL_Haptic *self, PyObject *arg) {
    SDL_Haptic *h = _h(self);
    if(NULL == h) return NULL;
    long effect_id = PyLong_AsLong(arg);
    if(-1 == effect_id && PyErr_Occurred()) return NULL;
    int rc = SDL_HapticGetEffectStatus(h, (int)effect_id);
    if(0 > rc) return _raise();
    return PyBool_FromLong(rc);
}

static PyObject * PySDL_Haptic_Close(PySDL_Haptic *self, PyObject *ign) {
    if(NULL != self->haptic) {
        SDL_HapticClose(self->haptic);
        self->haptic = NULL;
    }
    Py_RETURN_NONE;
}

//=========================================================
// module functions
//=========================================================

static PyObject * PySDL_NumHaptics(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_NumHaptics());
}

static PyObject * PySDL_HapticName(PyObject *self, PyObject *arg) {
    long index = PyLong_AsLong(arg);
    if(-1 == index && PyErr_Occurred()) {
        return NULL;
    }
    const char *name = SDL_HapticName((int)index);
    return PyUnicode_FromString(name ? name : "");
}

// HapticOpened(device_index) -> whether that device is currently open.
static PyObject * PySDL_HapticOpened(PyObject *self, PyObject *arg) {
    long index = PyLong_AsLong(arg);
    if(-1 == index && PyErr_Occurred()) {
        return NULL;
    }
    return PyBool_FromLong(1 == SDL_HapticOpened((int)index));
}

static PyObject * PySDL_MouseIsHaptic(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_MouseIsHaptic() == SDL_TRUE);
}

static PyObject * PySDL_HapticOpenFromMouse(PyObject *self, PyObject *ign) {
    PySDL_Haptic *wrapper = (PySDL_Haptic *)PySDL_New(&PySDL_Haptic_Type);
    if(NULL == wrapper) return NULL;
    wrapper->haptic = SDL_HapticOpenFromMouse();
    if(NULL == wrapper->haptic) {
        Py_DECREF(wrapper);
        return _raise();
    }
    return (PyObject *)wrapper;
}

// These two take SDL's joystick lock (SDL >= 2.26), so like the joystick calls
// they run with the GIL released (see pysdl_Joystick.c).
static PyObject * PySDL_JoystickIsHaptic(PyObject *self, PyObject *arg) {
    if(!PyObject_TypeCheck(arg, &PySDL_Joystick_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Joystick");
        return NULL;
    }
    SDL_Joystick *js = ((PySDL_Joystick *)arg)->joystick;
    int rc;
    Py_BEGIN_ALLOW_THREADS
    rc = SDL_JoystickIsHaptic(js);
    Py_END_ALLOW_THREADS
    return PyBool_FromLong(rc == SDL_TRUE);
}

static PyObject * PySDL_HapticOpenFromJoystick(PyObject *self, PyObject *arg) {
    if(!PyObject_TypeCheck(arg, &PySDL_Joystick_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Joystick");
        return NULL;
    }
    PySDL_Haptic *wrapper = (PySDL_Haptic *)PySDL_New(&PySDL_Haptic_Type);
    if(NULL == wrapper) return NULL;
    SDL_Joystick *js = ((PySDL_Joystick *)arg)->joystick;
    SDL_Haptic *haptic;
    Py_BEGIN_ALLOW_THREADS
    haptic = SDL_HapticOpenFromJoystick(js);
    Py_END_ALLOW_THREADS
    wrapper->haptic = haptic;
    if(NULL == wrapper->haptic) {
        Py_DECREF(wrapper);
        return _raise();
    }
    return (PyObject *)wrapper;
}

PyMethodDef pysdl_haptic_methods[] = {
    { "NumHaptics",              PySDL_NumHaptics,              METH_NOARGS,
      "NumHaptics($module, /)\n--\n\n"
      "Return the number of haptic devices attached." },
    { "HapticName",              PySDL_HapticName,              METH_O,
      "HapticName($module, device_index, /)\n--\n\n"
      "Return the name of a haptic device, or \"\" if it has none or the\n"
      "index is invalid." },
    { "HapticOpened",            PySDL_HapticOpened,            METH_O,
      "HapticOpened($module, device_index, /)\n--\n\n"
      "Return True if that haptic device is currently open." },
    { "MouseIsHaptic",           PySDL_MouseIsHaptic,           METH_NOARGS,
      "MouseIsHaptic($module, /)\n--\n\n"
      "Return True if the current mouse has haptic support." },
    { "HapticOpenFromMouse",     PySDL_HapticOpenFromMouse,     METH_NOARGS,
      "HapticOpenFromMouse($module, /)\n--\n\n"
      "Open the mouse's haptic device and return a new, owned Haptic." },
    { "JoystickIsHaptic",        PySDL_JoystickIsHaptic,        METH_O,
      "JoystickIsHaptic($module, joystick, /)\n--\n\n"
      "Return True if an SDL2.Joystick has haptic support.\n"
      "\n"
      "Anything but a Joystick raises TypeError." },
    { "HapticOpenFromJoystick",  PySDL_HapticOpenFromJoystick,  METH_O,
      "HapticOpenFromJoystick($module, joystick, /)\n--\n\n"
      "Open a joystick's haptic device and return a new, owned Haptic.\n"
      "\n"
      "`joystick` is an SDL2.Joystick (anything else raises TypeError).\n"
      "Close the Haptic before the joystick: on some platforms closing the\n"
      "joystick first leaves the haptic device unusable." },
    { NULL }
};

// SDL_HapticQuit closes and frees every haptic device.
void PySDL_CheckHapticsGone(void) {
    if(SDL_WasInit(SDL_INIT_HAPTIC)) {
        return;
    }
    for(Py_ssize_t idx = 0; idx < _haptics.len; ++idx) {
        ((PySDL_Haptic *)_haptics.items[idx])->haptic = NULL;
    }
}
