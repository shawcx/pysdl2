#include "pysdl.h"

static int        PySDL_GameController_Type_init    (PySDL_GameController*, PyObject*, PyObject*);
static void       PySDL_GameController_Type_dealloc (PySDL_GameController*);

static PyObject * PySDL_GameController_Name           (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_Attached       (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetAxis        (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetButton      (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_Mapping        (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetJoystick    (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetBindForAxis   (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetBindForButton (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_Rumble         (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetVendor         (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetProduct        (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetProductVersion (PySDL_GameController*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,9)
static PyObject * PySDL_GameController_GetPlayerIndex (PySDL_GameController*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_GameController_SetPlayerIndex (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetType        (PySDL_GameController*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_GameController_RumbleTriggers (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_SetLED         (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_HasLED         (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_HasAxis        (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_HasButton      (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetSerial      (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_HasSensor        (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_SetSensorEnabled (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_IsSensorEnabled  (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetSensorData    (PySDL_GameController*, PyObject*, PyObject*);
static PyObject * PySDL_GameController_GetNumTouchpads       (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetNumTouchpadFingers (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetTouchpadFinger     (PySDL_GameController*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_GameController_GetSensorDataRate (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_SendEffect     (PySDL_GameController*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_GameController_HasRumble         (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_HasRumbleTriggers (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetAppleSFSymbolsNameForButton (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_GetAppleSFSymbolsNameForAxis   (PySDL_GameController*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_GameController_GetFirmwareVersion (PySDL_GameController*, PyObject*);
static PyObject * PySDL_GameController_Path           (PySDL_GameController*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,26,0)
static PyObject * PySDL_GameController_GetSensorDataWithTimestamp (PySDL_GameController*, PyObject*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,30,0)
static PyObject * PySDL_GameController_GetSteamHandle (PySDL_GameController*, PyObject*);
#endif
static PyObject * PySDL_GameController_Close          (PySDL_GameController*, PyObject*);

static PyMethodDef PySDL_GameController_methods[] = {
    { "Name",           (PyCFunction)PySDL_GameController_Name,           METH_NOARGS,
      "Name($self, /)\n--\n\n"
      "Return the controller's name, or '' if it has none." },
    { "Attached",       (PyCFunction)PySDL_GameController_Attached,       METH_NOARGS,
      "Attached($self, /)\n--\n\n"
      "Return True if the controller is still connected.\n"
      "\n"
      "False, not an exception, once it is closed." },
    { "GetAxis",        (PyCFunction)PySDL_GameController_GetAxis,        METH_O,
      "GetAxis($self, axis, /)\n--\n\n"
      "Return the position of an SDL2.CONTROLLER_AXIS_* axis.\n"
      "\n"
      "Sticks give -32768 to 32767, triggers 0 to 32767." },
    { "GetButton",      (PyCFunction)PySDL_GameController_GetButton,      METH_O,
      "GetButton($self, button, /)\n--\n\n"
      "Return True if an SDL2.CONTROLLER_BUTTON_* button is pressed." },
    { "Mapping",        (PyCFunction)PySDL_GameController_Mapping,        METH_NOARGS,
      "Mapping($self, /)\n--\n\n"
      "Return the controller's mapping string, or None if it has none." },
    { "GetJoystick",    (PyCFunction)PySDL_GameController_GetJoystick,    METH_NOARGS,
      "GetJoystick($self, /)\n--\n\n"
      "Return a Joystick for the controller's device, or None if the device\n"
      "is no longer attached.\n"
      "\n"
      "The device is opened again, so the Joystick is an owned handle that\n"
      "stays valid after the controller is closed." },
    { "GetBindForAxis",   (PyCFunction)PySDL_GameController_GetBindForAxis,   METH_O,
      "GetBindForAxis($self, axis, /)\n--\n\n"
      "Return what an SDL2.CONTROLLER_AXIS_* axis is bound to on the joystick.\n"
      "\n"
      "None if unbound, else (SDL2.CONTROLLER_BINDTYPE_BUTTON, button),\n"
      "(SDL2.CONTROLLER_BINDTYPE_AXIS, axis) or\n"
      "(SDL2.CONTROLLER_BINDTYPE_HAT, hat, hat_mask)." },
    { "GetBindForButton", (PyCFunction)PySDL_GameController_GetBindForButton, METH_O,
      "GetBindForButton($self, button, /)\n--\n\n"
      "Return what an SDL2.CONTROLLER_BUTTON_* button is bound to on the\n"
      "joystick.\n"
      "\n"
      "None if unbound, else (SDL2.CONTROLLER_BINDTYPE_BUTTON, button),\n"
      "(SDL2.CONTROLLER_BINDTYPE_AXIS, axis) or\n"
      "(SDL2.CONTROLLER_BINDTYPE_HAT, hat, hat_mask)." },
    { "Rumble",         (PyCFunction)PySDL_GameController_Rumble,         METH_VARARGS,
      "Rumble($self, low_frequency, high_frequency, duration_ms, /)\n--\n\n"
      "Start a rumble effect; return True if the controller took it.\n"
      "\n"
      "Intensities are 0 to 65535. Each call replaces the running effect;\n"
      "intensities of 0 stop it. Returns False, not an exception, when the\n"
      "controller can't rumble." },
    { "GetVendor",         (PyCFunction)PySDL_GameController_GetVendor,         METH_NOARGS,
      "GetVendor($self, /)\n--\n\n"
      "Return the USB vendor id, or 0 if unknown." },
    { "GetProduct",        (PyCFunction)PySDL_GameController_GetProduct,        METH_NOARGS,
      "GetProduct($self, /)\n--\n\n"
      "Return the USB product id, or 0 if unknown." },
    { "GetProductVersion", (PyCFunction)PySDL_GameController_GetProductVersion, METH_NOARGS,
      "GetProductVersion($self, /)\n--\n\n"
      "Return the product version, or 0 if unknown." },
#if SDL_VERSION_ATLEAST(2,0,9)
    { "GetPlayerIndex", (PyCFunction)PySDL_GameController_GetPlayerIndex, METH_NOARGS,
      "GetPlayerIndex($self, /)\n--\n\n"
      "Return the player index, or -1 if none is set.\n"
      "\n"
      "Requires SDL >= 2.0.9." },
#endif
#if SDL_VERSION_ATLEAST(2,0,12)
    { "SetPlayerIndex", (PyCFunction)PySDL_GameController_SetPlayerIndex, METH_O,
      "SetPlayerIndex($self, player_index, /)\n--\n\n"
      "Set the player index; -1 clears it.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
    { "GetType",        (PyCFunction)PySDL_GameController_GetType,        METH_NOARGS,
      "GetType($self, /)\n--\n\n"
      "Return the controller type as an SDL2.CONTROLLER_TYPE_* value.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
    { "RumbleTriggers", (PyCFunction)PySDL_GameController_RumbleTriggers, METH_VARARGS,
      "RumbleTriggers($self, left_rumble, right_rumble, duration_ms, /)\n--\n\n"
      "Start a trigger rumble effect; return True if the controller took it.\n"
      "\n"
      "Intensities are 0 to 65535. Each call replaces the running effect;\n"
      "intensities of 0 stop it. Returns False, not an exception, when the\n"
      "triggers can't rumble.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "SetLED",         (PyCFunction)PySDL_GameController_SetLED,         METH_VARARGS,
      "SetLED($self, red, green, blue, /)\n--\n\n"
      "Set the LED colour (each component 0 to 255); return True on success.\n"
      "\n"
      "Returns False, not an exception, when there is no settable LED.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "HasLED",         (PyCFunction)PySDL_GameController_HasLED,         METH_NOARGS,
      "HasLED($self, /)\n--\n\n"
      "Return True if the controller has an LED SetLED() can change.\n"
      "\n"
      "False, not an exception, once it is closed.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "HasAxis",        (PyCFunction)PySDL_GameController_HasAxis,        METH_O,
      "HasAxis($self, axis, /)\n--\n\n"
      "Return True if the controller has an SDL2.CONTROLLER_AXIS_* axis.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "HasButton",      (PyCFunction)PySDL_GameController_HasButton,      METH_O,
      "HasButton($self, button, /)\n--\n\n"
      "Return True if the controller has an SDL2.CONTROLLER_BUTTON_* button.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "GetSerial",      (PyCFunction)PySDL_GameController_GetSerial,      METH_NOARGS,
      "GetSerial($self, /)\n--\n\n"
      "Return the serial number, or None if unavailable.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "HasSensor",        (PyCFunction)PySDL_GameController_HasSensor,        METH_O,
      "HasSensor($self, type, /)\n--\n\n"
      "Return True if the controller has an SDL2.SENSOR_* sensor.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "SetSensorEnabled", (PyCFunction)PySDL_GameController_SetSensorEnabled, METH_VARARGS,
      "SetSensorEnabled($self, type, enabled, /)\n--\n\n"
      "Turn reporting of an SDL2.SENSOR_* sensor on or off.\n"
      "\n"
      "enabled is taken for its truth value.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "IsSensorEnabled",  (PyCFunction)PySDL_GameController_IsSensorEnabled,  METH_O,
      "IsSensorEnabled($self, type, /)\n--\n\n"
      "Return True if reporting of an SDL2.SENSOR_* sensor is on.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "GetSensorData",    (PyCFunction)PySDL_GameController_GetSensorData,    METH_VARARGS | METH_KEYWORDS,
      "GetSensorData($self, type, count=3)\n--\n\n"
      "Return the latest reading of an SDL2.SENSOR_* sensor as a tuple of\n"
      "count floats.\n"
      "\n"
      "count is 1 to 16 (ValueError otherwise); accelerometer and gyro give\n"
      "3 values, and values past what the sensor has are 0.0. Readings only\n"
      "update while the sensor is enabled (see SetSensorEnabled()).\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "GetNumTouchpads",       (PyCFunction)PySDL_GameController_GetNumTouchpads,       METH_NOARGS,
      "GetNumTouchpads($self, /)\n--\n\n"
      "Return the number of touchpads.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "GetNumTouchpadFingers", (PyCFunction)PySDL_GameController_GetNumTouchpadFingers, METH_O,
      "GetNumTouchpadFingers($self, touchpad, /)\n--\n\n"
      "Return how many fingers a touchpad tracks at once.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "GetTouchpadFinger",     (PyCFunction)PySDL_GameController_GetTouchpadFinger,     METH_VARARGS,
      "GetTouchpadFinger($self, touchpad, finger, /)\n--\n\n"
      "Return (state, x, y, pressure) for a finger slot on a touchpad.\n"
      "\n"
      "state is 1 while the finger is down, else 0; x and y are normalised\n"
      "to 0.0 to 1.0.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
    { "GetSensorDataRate", (PyCFunction)PySDL_GameController_GetSensorDataRate, METH_O,
      "GetSensorDataRate($self, type, /)\n--\n\n"
      "Return an SDL2.SENSOR_* sensor's rate in readings per second, or 0.0\n"
      "if unknown.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
    { "SendEffect",     (PyCFunction)PySDL_GameController_SendEffect,     METH_O,
      "SendEffect($self, data, /)\n--\n\n"
      "Send a device-specific effect packet; return True on success.\n"
      "\n"
      "data is any bytes-like object. Returns False, not an exception, when\n"
      "the controller doesn't take effects.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
#endif
#if SDL_VERSION_ATLEAST(2,0,18)
    { "HasRumble",         (PyCFunction)PySDL_GameController_HasRumble,         METH_NOARGS,
      "HasRumble($self, /)\n--\n\n"
      "Return True if the controller supports Rumble().\n"
      "\n"
      "False, not an exception, once it is closed.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "HasRumbleTriggers", (PyCFunction)PySDL_GameController_HasRumbleTriggers, METH_NOARGS,
      "HasRumbleTriggers($self, /)\n--\n\n"
      "Return True if the controller supports RumbleTriggers().\n"
      "\n"
      "False, not an exception, once it is closed.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "GetAppleSFSymbolsNameForButton", (PyCFunction)PySDL_GameController_GetAppleSFSymbolsNameForButton, METH_O,
      "GetAppleSFSymbolsNameForButton($self, button, /)\n--\n\n"
      "Return the SF Symbols name for an SDL2.CONTROLLER_BUTTON_* button's\n"
      "glyph, or None.\n"
      "\n"
      "Apple platforms only; None elsewhere.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "GetAppleSFSymbolsNameForAxis",   (PyCFunction)PySDL_GameController_GetAppleSFSymbolsNameForAxis,   METH_O,
      "GetAppleSFSymbolsNameForAxis($self, axis, /)\n--\n\n"
      "Return the SF Symbols name for an SDL2.CONTROLLER_AXIS_* axis's\n"
      "glyph, or None.\n"
      "\n"
      "Apple platforms only; None elsewhere.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    { "GetFirmwareVersion", (PyCFunction)PySDL_GameController_GetFirmwareVersion, METH_NOARGS,
      "GetFirmwareVersion($self, /)\n--\n\n"
      "Return the firmware version, or 0 if unknown.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
    { "Path",           (PyCFunction)PySDL_GameController_Path,           METH_NOARGS,
      "Path($self, /)\n--\n\n"
      "Return the device's OS-specific path, or None if unavailable.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
#endif
#if SDL_VERSION_ATLEAST(2,26,0)
    { "GetSensorDataWithTimestamp", (PyCFunction)PySDL_GameController_GetSensorDataWithTimestamp, METH_VARARGS | METH_KEYWORDS,
      "GetSensorDataWithTimestamp($self, type, count=3)\n--\n\n"
      "Return (timestamp_us, values) for an SDL2.SENSOR_* sensor's latest\n"
      "reading.\n"
      "\n"
      "values is a tuple of count floats as in GetSensorData(), count 1 to\n"
      "16 (ValueError otherwise); timestamp_us is in microseconds.\n"
      "\n"
      "Requires SDL >= 2.26.0." },
#endif
#if SDL_VERSION_ATLEAST(2,30,0)
    { "GetSteamHandle", (PyCFunction)PySDL_GameController_GetSteamHandle, METH_NOARGS,
      "GetSteamHandle($self, /)\n--\n\n"
      "Return the Steam Input handle, or 0 if Steam isn't driving the\n"
      "controller.\n"
      "\n"
      "Requires SDL >= 2.30.0." },
#endif
    { "Close",          (PyCFunction)PySDL_GameController_Close,          METH_NOARGS,
      "Close($self, /)\n--\n\n"
      "Close the controller. Safe to call more than once.\n"
      "\n"
      "Other methods then raise SDL2.error, except Attached(), HasLED(),\n"
      "HasRumble() and HasRumbleTriggers(), which return False." },
    { NULL }
};

PyTypeObject PySDL_GameController_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.GameController",
    .tp_basicsize = sizeof(PySDL_GameController),
    .tp_dealloc   = (destructor)PySDL_GameController_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "GameController(device_index, /)\n--\n\n"
                    "Open the joystick at device_index as a game controller.\n"
                    "\n"
                    "device_index is 0 to NumJoysticks() - 1, for a device\n"
                    "IsGameController() accepts. An owned handle: Close() or dropping\n"
                    "the object closes it. SDL counts opens, so several handles to one\n"
                    "device (see GameControllerFromInstanceID(), GetJoystick()) are\n"
                    "independent. Stopping the game-controller or joystick subsystem\n"
                    "(Quit(), QuitSubSystem()) closes every GameController. Once\n"
                    "closed, methods raise SDL2.error, except Attached(), HasLED(),\n"
                    "HasRumble() and HasRumbleTriggers(), which return False.",
    .tp_methods   = PySDL_GameController_methods,
    .tp_init      = (initproc)PySDL_GameController_Type_init,
    .tp_new       = PyType_GenericNew
};

// GIL rule (see pysdl_Joystick.c): game-controller calls take SDL's joystick
// lock, which SDL holds while calling virtual-joystick callbacks and pushing
// events that reach Python, so they run with the GIL released (UNLOCKED).
// Nothing inside an UNLOCKED block may touch a Python object, and a string SDL
// returns is copied (_dup) before the block ends.
#define UNLOCKED(stmt) do { Py_BEGIN_ALLOW_THREADS stmt; Py_END_ALLOW_THREADS } while(0)

// Every live GameController wrapper. When the game-controller subsystem stops
// (or the joystick subsystem under it), SDL frees every controller, so
// PySDL_CheckGameControllersGone() nulls them all.
static PySDL_Registry _controllers;

// A copy of a string SDL returned, or NULL.
static char * _dup(const char *text) {
    return text ? SDL_strdup(text) : NULL;
}

// Close self's controller, if open, with the GIL released.
static void _close(PySDL_GameController *self) {
    SDL_GameController *gc = self->controller;
    self->controller = NULL;
    if(NULL != gc) {
        UNLOCKED(SDL_GameControllerClose(gc));
    }
}

static int PySDL_GameController_Type_init(PySDL_GameController *self, PyObject *args, PyObject *kwds) {
    int index = -1;
    if(!PyArg_ParseTuple(args, "|i", &index)) {
        return -1;
    }

    self->controller = NULL;
    if(0 > PySDL_RegistryAdd(&_controllers, (PyObject *)self)) {
        return -1;
    }

    if(index >= 0) {
        SDL_GameController *gc;
        UNLOCKED(gc = SDL_GameControllerOpen(index));
        if(NULL == gc) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
        self->controller = gc;
    }
    return 0;
}

static void PySDL_GameController_Type_dealloc(PySDL_GameController *self) {
    PySDL_RegistryRemove(&_controllers, (PyObject *)self);
    _close(self);
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static SDL_GameController * _gc(PySDL_GameController *self) {
    if(NULL == self->controller) {
        PyErr_SetString(pysdl_Error, "GameController is not open");
        return NULL;
    }
    return self->controller;
}

// Parse a METH_O int argument after the open-controller guard (which, if it
// fails, has already set the exception).
static SDL_GameController * _gc_int(PySDL_GameController *self, PyObject *arg, int *out) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) {
        return NULL;
    }
    long value = PyLong_AsLong(arg);
    if(-1 == value && PyErr_Occurred()) {
        return NULL;
    }
    *out = (int)value;
    return gc;
}

// A const char* SDL may return as NULL -> str or None.
static PyObject * _str_or_none(const char *text) {
    if(NULL == text) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(text);
}

// An SDL_malloc'd string (a mapping, or a _dup copy) -> str (freed) or None.
static PyObject * _take_mapping(char *mapping) {
    if(NULL == mapping) {
        Py_RETURN_NONE;
    }
    PyObject *result = PyUnicode_FromString(mapping);
    SDL_free(mapping);
    return result;
}

static PyObject * PySDL_GameController_Name(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    char *name;
    UNLOCKED(name = _dup(SDL_GameControllerName(gc)));
    return name ? _take_mapping(name) : PyUnicode_FromString("");
}

static PyObject * PySDL_GameController_Attached(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = self->controller;
    SDL_bool attached = SDL_FALSE;
    if(NULL != gc) {
        UNLOCKED(attached = SDL_GameControllerGetAttached(gc));
    }
    return PyBool_FromLong(attached);
}

static PyObject * PySDL_GameController_GetAxis(PySDL_GameController *self, PyObject *arg) {
    int axis;
    SDL_GameController *gc = _gc_int(self, arg, &axis);
    if(NULL == gc) return NULL;
    Sint16 value;
    UNLOCKED(value = SDL_GameControllerGetAxis(gc, (SDL_GameControllerAxis)axis));
    return PyLong_FromLong(value);
}

static PyObject * PySDL_GameController_GetButton(PySDL_GameController *self, PyObject *arg) {
    int button;
    SDL_GameController *gc = _gc_int(self, arg, &button);
    if(NULL == gc) return NULL;
    Uint8 pressed;
    UNLOCKED(pressed = SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)button));
    return PyBool_FromLong(pressed);
}

static PyObject * PySDL_GameController_Mapping(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    char *mapping;
    UNLOCKED(mapping = SDL_GameControllerMapping(gc));
    return _take_mapping(mapping);
}

// The controller's joystick as a new, owned Joystick: re-opening it by device
// index bumps SDL's refcount, so it stays valid after the controller is closed
// (a borrowed pointer would dangle). The lookup and the open share one hold of
// the joystick lock, so the index can't shift in between. None if the device
// is no longer attached.
static PyObject * _reopen_joystick(SDL_GameController *controller) {
    PySDL_Joystick *wrapper = (PySDL_Joystick *)PySDL_New(&PySDL_Joystick_Type);
    if(NULL == wrapper) {
        return NULL;
    }
    int index = -1;
    SDL_Joystick *opened = NULL;
    UNLOCKED(
        SDL_LockJoysticks();
        SDL_Joystick *joystick = SDL_GameControllerGetJoystick(controller);
        index = joystick ? PySDL_JoystickIndexForInstance(SDL_JoystickInstanceID(joystick)) : -1;
        opened = (0 <= index) ? SDL_JoystickOpen(index) : NULL;
        SDL_UnlockJoysticks());
    if(NULL == opened) {
        Py_DECREF(wrapper);
        if(0 > index) {
            SDL_ClearError();
            Py_RETURN_NONE;
        }
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    wrapper->joystick = opened;
    return (PyObject *)wrapper;
}

static PyObject * PySDL_GameController_GetJoystick(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    return _reopen_joystick(gc);
}

// -> None (unbound), (BINDTYPE_BUTTON, button), (BINDTYPE_AXIS, axis) or
//    (BINDTYPE_HAT, hat, hat_mask)
static PyObject * _bind_to_py(SDL_GameControllerButtonBind bind) {
    switch(bind.bindType) {
    case SDL_CONTROLLER_BINDTYPE_BUTTON:
        return Py_BuildValue("(ii)", bind.bindType, bind.value.button);
    case SDL_CONTROLLER_BINDTYPE_AXIS:
        return Py_BuildValue("(ii)", bind.bindType, bind.value.axis);
    case SDL_CONTROLLER_BINDTYPE_HAT:
        return Py_BuildValue("(iii)", bind.bindType, bind.value.hat.hat, bind.value.hat.hat_mask);
    default:
        Py_RETURN_NONE;
    }
}

static PyObject * PySDL_GameController_GetBindForAxis(PySDL_GameController *self, PyObject *arg) {
    int axis;
    SDL_GameController *gc = _gc_int(self, arg, &axis);
    if(NULL == gc) return NULL;
    SDL_GameControllerButtonBind bind;
    UNLOCKED(bind = SDL_GameControllerGetBindForAxis(gc, (SDL_GameControllerAxis)axis));
    return _bind_to_py(bind);
}

static PyObject * PySDL_GameController_GetBindForButton(PySDL_GameController *self, PyObject *arg) {
    int button;
    SDL_GameController *gc = _gc_int(self, arg, &button);
    if(NULL == gc) return NULL;
    SDL_GameControllerButtonBind bind;
    UNLOCKED(bind = SDL_GameControllerGetBindForButton(gc, (SDL_GameControllerButton)button));
    return _bind_to_py(bind);
}

static PyObject * PySDL_GameController_Rumble(PySDL_GameController *self, PyObject *args) {
    unsigned int low, high, ms;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !PyArg_ParseTuple(args, "III", &low, &high, &ms)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = SDL_GameControllerRumble(gc, (Uint16)low, (Uint16)high, ms));
    return PyBool_FromLong(0 == rc);
}

static PyObject * PySDL_GameController_GetVendor(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    Uint16 value;
    UNLOCKED(value = SDL_GameControllerGetVendor(gc));
    return PyLong_FromLong(value);
}

static PyObject * PySDL_GameController_GetProduct(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    Uint16 value;
    UNLOCKED(value = SDL_GameControllerGetProduct(gc));
    return PyLong_FromLong(value);
}

static PyObject * PySDL_GameController_GetProductVersion(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    Uint16 value;
    UNLOCKED(value = SDL_GameControllerGetProductVersion(gc));
    return PyLong_FromLong(value);
}

#if SDL_VERSION_ATLEAST(2,0,9)
static PyObject * PySDL_GameController_GetPlayerIndex(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    int player;
    UNLOCKED(player = SDL_GameControllerGetPlayerIndex(gc));
    return PyLong_FromLong(player);
}
#endif

#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_GameController_SetPlayerIndex(PySDL_GameController *self, PyObject *arg) {
    int player;
    SDL_GameController *gc = _gc_int(self, arg, &player);
    if(NULL == gc) return NULL;
    UNLOCKED(SDL_GameControllerSetPlayerIndex(gc, player));
    Py_RETURN_NONE;
}

static PyObject * PySDL_GameController_GetType(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    SDL_GameControllerType type;
    UNLOCKED(type = SDL_GameControllerGetType(gc));
    return PyLong_FromLong(type);
}
#endif

#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_GameController_RumbleTriggers(PySDL_GameController *self, PyObject *args) {
    unsigned int left, right, ms;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !PyArg_ParseTuple(args, "III", &left, &right, &ms)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = SDL_GameControllerRumbleTriggers(gc, (Uint16)left, (Uint16)right, ms));
    return PyBool_FromLong(0 == rc);
}

static PyObject * PySDL_GameController_SetLED(PySDL_GameController *self, PyObject *args) {
    unsigned char r, g, b;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !PyArg_ParseTuple(args, "bbb", &r, &g, &b)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = SDL_GameControllerSetLED(gc, r, g, b));
    return PyBool_FromLong(0 == rc);
}

static PyObject * PySDL_GameController_HasLED(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = self->controller;
    SDL_bool has = SDL_FALSE;
    if(NULL != gc) {
        UNLOCKED(has = SDL_GameControllerHasLED(gc));
    }
    return PyBool_FromLong(has);
}

static PyObject * PySDL_GameController_HasAxis(PySDL_GameController *self, PyObject *arg) {
    int axis;
    SDL_GameController *gc = _gc_int(self, arg, &axis);
    if(NULL == gc) return NULL;
    SDL_bool has;
    UNLOCKED(has = SDL_GameControllerHasAxis(gc, (SDL_GameControllerAxis)axis));
    return PyBool_FromLong(has);
}

static PyObject * PySDL_GameController_HasButton(PySDL_GameController *self, PyObject *arg) {
    int button;
    SDL_GameController *gc = _gc_int(self, arg, &button);
    if(NULL == gc) return NULL;
    SDL_bool has;
    UNLOCKED(has = SDL_GameControllerHasButton(gc, (SDL_GameControllerButton)button));
    return PyBool_FromLong(has);
}

static PyObject * PySDL_GameController_GetSerial(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    char *serial;
    UNLOCKED(serial = _dup(SDL_GameControllerGetSerial(gc)));
    return _take_mapping(serial);
}

static PyObject * PySDL_GameController_HasSensor(PySDL_GameController *self, PyObject *arg) {
    int type;
    SDL_GameController *gc = _gc_int(self, arg, &type);
    if(NULL == gc) return NULL;
    SDL_bool has;
    UNLOCKED(has = SDL_GameControllerHasSensor(gc, (SDL_SensorType)type));
    return PyBool_FromLong(has);
}

static PyObject * PySDL_GameController_SetSensorEnabled(PySDL_GameController *self, PyObject *args) {
    int type, enabled;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !PyArg_ParseTuple(args, "ip", &type, &enabled)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = SDL_GameControllerSetSensorEnabled(gc, (SDL_SensorType)type, enabled ? SDL_TRUE : SDL_FALSE));
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_GameController_IsSensorEnabled(PySDL_GameController *self, PyObject *arg) {
    int type;
    SDL_GameController *gc = _gc_int(self, arg, &type);
    if(NULL == gc) return NULL;
    SDL_bool enabled;
    UNLOCKED(enabled = SDL_GameControllerIsSensorEnabled(gc, (SDL_SensorType)type));
    return PyBool_FromLong(enabled);
}

static PyObject * _floats_to_tuple(const float *values, int count) {
    PyObject *tuple = PyTuple_New(count);
    if(NULL == tuple) {
        return NULL;
    }
    for(int idx = 0; idx < count; ++idx) {
        PyObject *f = PyFloat_FromDouble(values[idx]);
        if(NULL == f) {
            Py_DECREF(tuple);
            return NULL;
        }
        PyTuple_SET_ITEM(tuple, idx, f);
    }
    return tuple;
}

static int _sensor_args(PyObject *args, PyObject *kwds, int *type, int *count) {
    static char *kwlist[] = {"type", "count", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "i|i", kwlist, type, count)) {
        return 0;
    }
    if(*count < 1 || *count > 16) {
        PyErr_SetString(PyExc_ValueError, "count must be 1..16");
        return 0;
    }
    return 1;
}

// GetSensorData(type, count=3) -> tuple of `count` floats. SDL copies only the
// values the sensor has (3 for a controller's), so the rest stay 0.0.
static PyObject * PySDL_GameController_GetSensorData(PySDL_GameController *self, PyObject *args, PyObject *kwds) {
    int type, count = 3;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !_sensor_args(args, kwds, &type, &count)) {
        return NULL;
    }
    float values[16] = { 0 };
    int rc;
    UNLOCKED(rc = SDL_GameControllerGetSensorData(gc, (SDL_SensorType)type, values, count));
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return _floats_to_tuple(values, count);
}

static PyObject * PySDL_GameController_GetNumTouchpads(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    int count;
    UNLOCKED(count = SDL_GameControllerGetNumTouchpads(gc));
    return PyLong_FromLong(count);
}

static PyObject * PySDL_GameController_GetNumTouchpadFingers(PySDL_GameController *self, PyObject *arg) {
    int touchpad;
    SDL_GameController *gc = _gc_int(self, arg, &touchpad);
    if(NULL == gc) return NULL;
    int count;
    UNLOCKED(count = SDL_GameControllerGetNumTouchpadFingers(gc, touchpad));
    if(0 > count) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyLong_FromLong(count);
}

// GetTouchpadFinger(touchpad, finger) -> (state, x, y, pressure)
static PyObject * PySDL_GameController_GetTouchpadFinger(PySDL_GameController *self, PyObject *args) {
    int touchpad, finger;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !PyArg_ParseTuple(args, "ii", &touchpad, &finger)) {
        return NULL;
    }
    Uint8 state = 0;
    float x = 0, y = 0, pressure = 0;
    int rc;
    UNLOCKED(rc = SDL_GameControllerGetTouchpadFinger(gc, touchpad, finger, &state, &x, &y, &pressure));
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return Py_BuildValue("(ifff)", state, x, y, pressure);
}
#endif

#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_GameController_GetSensorDataRate(PySDL_GameController *self, PyObject *arg) {
    int type;
    SDL_GameController *gc = _gc_int(self, arg, &type);
    if(NULL == gc) return NULL;
    float rate;
    UNLOCKED(rate = SDL_GameControllerGetSensorDataRate(gc, (SDL_SensorType)type));
    return PyFloat_FromDouble(rate);
}

static PyObject * PySDL_GameController_SendEffect(PySDL_GameController *self, PyObject *arg) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    Py_buffer data;
    if(0 > PyObject_GetBuffer(arg, &data, PyBUF_SIMPLE)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = SDL_GameControllerSendEffect(gc, data.buf, (int)data.len));
    PyBuffer_Release(&data);
    return PyBool_FromLong(0 == rc);
}
#endif

#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_GameController_HasRumble(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = self->controller;
    SDL_bool has = SDL_FALSE;
    if(NULL != gc) {
        UNLOCKED(has = SDL_GameControllerHasRumble(gc));
    }
    return PyBool_FromLong(has);
}

static PyObject * PySDL_GameController_HasRumbleTriggers(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = self->controller;
    SDL_bool has = SDL_FALSE;
    if(NULL != gc) {
        UNLOCKED(has = SDL_GameControllerHasRumbleTriggers(gc));
    }
    return PyBool_FromLong(has);
}

// Apple platforms only; None elsewhere.
static PyObject * PySDL_GameController_GetAppleSFSymbolsNameForButton(PySDL_GameController *self, PyObject *arg) {
    int button;
    SDL_GameController *gc = _gc_int(self, arg, &button);
    if(NULL == gc) return NULL;
    char *name;
    UNLOCKED(name = _dup(SDL_GameControllerGetAppleSFSymbolsNameForButton(gc, (SDL_GameControllerButton)button)));
    return _take_mapping(name);
}

static PyObject * PySDL_GameController_GetAppleSFSymbolsNameForAxis(PySDL_GameController *self, PyObject *arg) {
    int axis;
    SDL_GameController *gc = _gc_int(self, arg, &axis);
    if(NULL == gc) return NULL;
    char *name;
    UNLOCKED(name = _dup(SDL_GameControllerGetAppleSFSymbolsNameForAxis(gc, (SDL_GameControllerAxis)axis)));
    return _take_mapping(name);
}
#endif

#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_GameController_GetFirmwareVersion(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    Uint16 value;
    UNLOCKED(value = SDL_GameControllerGetFirmwareVersion(gc));
    return PyLong_FromLong(value);
}

static PyObject * PySDL_GameController_Path(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    char *path;
    UNLOCKED(path = _dup(SDL_GameControllerPath(gc)));
    return _take_mapping(path);
}
#endif

#if SDL_VERSION_ATLEAST(2,26,0)
// GetSensorDataWithTimestamp(type, count=3) -> (timestamp_us, (floats...));
// values the sensor doesn't have are 0.0, as in GetSensorData().
static PyObject * PySDL_GameController_GetSensorDataWithTimestamp(PySDL_GameController *self, PyObject *args, PyObject *kwds) {
    int type, count = 3;
    SDL_GameController *gc = _gc(self);
    if(NULL == gc || !_sensor_args(args, kwds, &type, &count)) {
        return NULL;
    }
    float values[16] = { 0 };
    Uint64 timestamp = 0;
    int rc;
    UNLOCKED(rc = SDL_GameControllerGetSensorDataWithTimestamp(gc, (SDL_SensorType)type, &timestamp, values, count));
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    PyObject *data = _floats_to_tuple(values, count);
    if(NULL == data) {
        return NULL;
    }
    return Py_BuildValue("(KN)", (unsigned long long)timestamp, data);
}
#endif

#if SDL_VERSION_ATLEAST(2,30,0)
// The Steam Input handle (an InputHandle_t), or 0 when not driven by Steam.
static PyObject * PySDL_GameController_GetSteamHandle(PySDL_GameController *self, PyObject *ign) {
    SDL_GameController *gc = _gc(self);
    if(NULL == gc) return NULL;
    Uint64 handle;
    UNLOCKED(handle = SDL_GameControllerGetSteamHandle(gc));
    return PyLong_FromUnsignedLongLong(handle);
}
#endif

static PyObject * PySDL_GameController_Close(PySDL_GameController *self, PyObject *ign) {
    _close(self);
    Py_RETURN_NONE;
}

//=========================================================
// module functions
//=========================================================

static int _int_arg(PyObject *arg, int *out) {
    long value = PyLong_AsLong(arg);
    if(-1 == value && PyErr_Occurred()) {
        return 0;
    }
    *out = (int)value;
    return 1;
}

// SDL's lookups of an open controller, called under the joystick lock.
static SDL_GameController * _by_instance(int id) {
    return SDL_GameControllerFromInstanceID(id);
}

#if SDL_VERSION_ATLEAST(2,0,12)
static SDL_GameController * _by_player(int player) {
    return SDL_GameControllerFromPlayerIndex(player);
}
#endif

// A new, owned wrapper for the open controller `lookup(key)` finds (re-opening
// by device index bumps SDL's refcount), or None when nothing is found. The
// lookup and the open share one hold of the joystick lock, so the controller
// found can't be closed, or the index shift, in between.
static PyObject * _reopen_controller(SDL_GameController * (*lookup)(int), int key) {
    PySDL_GameController *wrapper = (PySDL_GameController *)PySDL_New(&PySDL_GameController_Type);
    if(NULL == wrapper) {
        return NULL;
    }
    int index = -1;
    SDL_GameController *opened = NULL;
    UNLOCKED(
        SDL_LockJoysticks();
        SDL_GameController *found = lookup(key);
        SDL_Joystick *joystick = found ? SDL_GameControllerGetJoystick(found) : NULL;
        index = joystick ? PySDL_JoystickIndexForInstance(SDL_JoystickInstanceID(joystick)) : -1;
        opened = (0 <= index) ? SDL_GameControllerOpen(index) : NULL;
        SDL_UnlockJoysticks());
    if(NULL == opened) {
        Py_DECREF(wrapper);
        if(0 > index) {
            Py_RETURN_NONE;
        }
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    wrapper->controller = opened;
    return (PyObject *)wrapper;
}

static PyObject * PySDL_IsGameController(PyObject *self, PyObject *arg) {
    int index;
    if(!_int_arg(arg, &index)) {
        return NULL;
    }
    SDL_bool is_controller;
    UNLOCKED(is_controller = SDL_IsGameController(index));
    return PyBool_FromLong(is_controller);
}

static PyObject * PySDL_GameControllerNameForIndex(PyObject *self, PyObject *arg) {
    int index;
    if(!_int_arg(arg, &index)) {
        return NULL;
    }
    char *name;
    UNLOCKED(name = _dup(SDL_GameControllerNameForIndex(index)));
    return name ? _take_mapping(name) : PyUnicode_FromString("");
}

static PyObject * PySDL_GameControllerAddMapping(PyObject *self, PyObject *arg) {
    const char *mapping = PyUnicode_AsUTF8(arg);
    if(NULL == mapping) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = SDL_GameControllerAddMapping(mapping));
    if(-1 == rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyLong_FromLong(rc);  // 1 added, 0 updated
}

// Takes a path (str) or the file's contents (bytes) -> number of mappings added.
static PyObject * PySDL_GameControllerAddMappingsFromFile(PyObject *self, PyObject *arg) {
    int rc;
    if(PyBytes_Check(arg) || PyByteArray_Check(arg)) {
        Py_buffer buffer;
        if(0 > PyObject_GetBuffer(arg, &buffer, PyBUF_SIMPLE)) {
            return NULL;
        }
        UNLOCKED(
            SDL_RWops *rw = SDL_RWFromConstMem(buffer.buf, (int)buffer.len);
            rc = rw ? SDL_GameControllerAddMappingsFromRW(rw, 1) : -1);
        PyBuffer_Release(&buffer);
    } else {
        const char *path = PyUnicode_AsUTF8(arg);
        if(NULL == path) {
            return NULL;
        }
        UNLOCKED(rc = SDL_GameControllerAddMappingsFromFile(path));
    }
    if(-1 == rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyLong_FromLong(rc);
}

static PyObject * PySDL_GameControllerUpdate(PyObject *self, PyObject *ign) {
    UNLOCKED(SDL_GameControllerUpdate());
    Py_RETURN_NONE;
}

static PyObject * PySDL_GameControllerEventState(PyObject *self, PyObject *args) {
    int state = SDL_QUERY;
    if(!PyArg_ParseTuple(args, "|i", &state)) {
        return NULL;
    }
    UNLOCKED(state = SDL_GameControllerEventState(state));  // can flush the event queue
    return PyLong_FromLong(state);
}

static PyObject * PySDL_GameControllerFromInstanceID(PyObject *self, PyObject *arg) {
    int id;
    return _int_arg(arg, &id) ? _reopen_controller(_by_instance, id) : NULL;
}

static PyObject * PySDL_GameControllerMappingForGUID(PyObject *self, PyObject *arg) {
    SDL_JoystickGUID guid;
    if(!PyToGUID(arg, &guid)) {
        return NULL;
    }
    char *mapping;
    UNLOCKED(mapping = SDL_GameControllerMappingForGUID(guid));
    return _take_mapping(mapping);
}

static PyObject * PySDL_GameControllerNumMappings(PyObject *self, PyObject *ign) {
    int count;
    UNLOCKED(count = SDL_GameControllerNumMappings());
    return PyLong_FromLong(count);
}

static PyObject * PySDL_GameControllerMappingForIndex(PyObject *self, PyObject *arg) {
    int index;
    if(!_int_arg(arg, &index)) {
        return NULL;
    }
    char *mapping;
    UNLOCKED(mapping = SDL_GameControllerMappingForIndex(index));
    return _take_mapping(mapping);
}

static PyObject * PySDL_GameControllerGetAxisFromString(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    return name ? PyLong_FromLong(SDL_GameControllerGetAxisFromString(name)) : NULL;
}

static PyObject * PySDL_GameControllerGetButtonFromString(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    return name ? PyLong_FromLong(SDL_GameControllerGetButtonFromString(name)) : NULL;
}

static PyObject * PySDL_GameControllerGetStringForAxis(PyObject *self, PyObject *arg) {
    int axis;
    return _int_arg(arg, &axis) ? _str_or_none(SDL_GameControllerGetStringForAxis((SDL_GameControllerAxis)axis)) : NULL;
}

static PyObject * PySDL_GameControllerGetStringForButton(PyObject *self, PyObject *arg) {
    int button;
    return _int_arg(arg, &button) ? _str_or_none(SDL_GameControllerGetStringForButton((SDL_GameControllerButton)button)) : NULL;
}

#if SDL_VERSION_ATLEAST(2,0,9)
static PyObject * PySDL_GameControllerMappingForDeviceIndex(PyObject *self, PyObject *arg) {
    int index;
    if(!_int_arg(arg, &index)) {
        return NULL;
    }
    char *mapping;
    UNLOCKED(mapping = SDL_GameControllerMappingForDeviceIndex(index));
    return _take_mapping(mapping);
}
#endif

#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_GameControllerFromPlayerIndex(PyObject *self, PyObject *arg) {
    int player;
    return _int_arg(arg, &player) ? _reopen_controller(_by_player, player) : NULL;
}

static PyObject * PySDL_GameControllerTypeForIndex(PyObject *self, PyObject *arg) {
    int index;
    if(!_int_arg(arg, &index)) {
        return NULL;
    }
    SDL_GameControllerType type;
    UNLOCKED(type = SDL_GameControllerTypeForIndex(index));
    return PyLong_FromLong(type);
}
#endif

#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_GameControllerPathForIndex(PyObject *self, PyObject *arg) {
    int index;
    if(!_int_arg(arg, &index)) {
        return NULL;
    }
    char *path;
    UNLOCKED(path = _dup(SDL_GameControllerPathForIndex(index)));
    return _take_mapping(path);
}
#endif

PyMethodDef pysdl_gamecontroller_methods[] = {
    { "IsGameController",                 PySDL_IsGameController,                 METH_O,
      "IsGameController($module, device_index, /)\n--\n\n"
      "Return True if the joystick at device_index has a game-controller\n"
      "mapping, so GameController(device_index) can open it." },
    { "GameControllerNameForIndex",       PySDL_GameControllerNameForIndex,       METH_O,
      "GameControllerNameForIndex($module, device_index, /)\n--\n\n"
      "Return the controller name of the device at device_index without\n"
      "opening it.\n"
      "\n"
      "'' if it has none or the device isn't a game controller." },
    { "GameControllerAddMapping",         PySDL_GameControllerAddMapping,         METH_O,
      "GameControllerAddMapping($module, mapping, /)\n--\n\n"
      "Add or replace a mapping string; return 1 if added, 0 if updated." },
    { "GameControllerAddMappingsFromFile", PySDL_GameControllerAddMappingsFromFile, METH_O,
      "GameControllerAddMappingsFromFile($module, source, /)\n--\n\n"
      "Load a gamecontrollerdb-style mapping file; return the number of\n"
      "mappings added.\n"
      "\n"
      "source is a path (str) or the file's contents (bytes or bytearray)." },
    { "GameControllerUpdate",             PySDL_GameControllerUpdate,             METH_NOARGS,
      "GameControllerUpdate($module, /)\n--\n\n"
      "Update the state of every open game controller.\n"
      "\n"
      "The event loop does this already unless controller events are off\n"
      "(see GameControllerEventState())." },
    { "GameControllerEventState",         PySDL_GameControllerEventState,         METH_VARARGS,
      "GameControllerEventState($module, state=SDL2.QUERY, /)\n--\n\n"
      "Turn game-controller events on or off, or query them; return the\n"
      "state.\n"
      "\n"
      "state is SDL2.ENABLE, SDL2.DISABLE or SDL2.QUERY. Returns SDL2.ENABLE\n"
      "or SDL2.DISABLE: the setting after the call." },
    { "GameControllerFromInstanceID",     PySDL_GameControllerFromInstanceID,     METH_O,
      "GameControllerFromInstanceID($module, instance_id, /)\n--\n\n"
      "Return a new GameController for an open controller, or None if no\n"
      "open controller has that instance id.\n"
      "\n"
      "The device is opened again, so the result is an owned handle: closing\n"
      "it or the original doesn't affect the other." },
    { "GameControllerMappingForGUID",     PySDL_GameControllerMappingForGUID,     METH_O,
      "GameControllerMappingForGUID($module, guid, /)\n--\n\n"
      "Return the mapping string for a joystick GUID, or None.\n"
      "\n"
      "guid is a 32-digit hex str or the raw 16 bytes." },
    { "GameControllerNumMappings",        PySDL_GameControllerNumMappings,        METH_NOARGS,
      "GameControllerNumMappings($module, /)\n--\n\n"
      "Return the number of mappings SDL knows." },
    { "GameControllerMappingForIndex",    PySDL_GameControllerMappingForIndex,    METH_O,
      "GameControllerMappingForIndex($module, index, /)\n--\n\n"
      "Return mapping number index (0 to GameControllerNumMappings() - 1),\n"
      "or None if out of range." },
    { "GameControllerGetAxisFromString",  PySDL_GameControllerGetAxisFromString,  METH_O,
      "GameControllerGetAxisFromString($module, name, /)\n--\n\n"
      "Return the SDL2.CONTROLLER_AXIS_* value for a mapping name such as\n"
      "'leftx', or SDL2.CONTROLLER_AXIS_INVALID." },
    { "GameControllerGetButtonFromString", PySDL_GameControllerGetButtonFromString, METH_O,
      "GameControllerGetButtonFromString($module, name, /)\n--\n\n"
      "Return the SDL2.CONTROLLER_BUTTON_* value for a mapping name such as\n"
      "'a', or SDL2.CONTROLLER_BUTTON_INVALID." },
    { "GameControllerGetStringForAxis",   PySDL_GameControllerGetStringForAxis,   METH_O,
      "GameControllerGetStringForAxis($module, axis, /)\n--\n\n"
      "Return the mapping name of an SDL2.CONTROLLER_AXIS_* axis, or None." },
    { "GameControllerGetStringForButton", PySDL_GameControllerGetStringForButton, METH_O,
      "GameControllerGetStringForButton($module, button, /)\n--\n\n"
      "Return the mapping name of an SDL2.CONTROLLER_BUTTON_* button, or\n"
      "None." },
#if SDL_VERSION_ATLEAST(2,0,9)
    { "GameControllerMappingForDeviceIndex", PySDL_GameControllerMappingForDeviceIndex, METH_O,
      "GameControllerMappingForDeviceIndex($module, device_index, /)\n--\n\n"
      "Return the mapping string of the device at device_index, or None.\n"
      "\n"
      "Requires SDL >= 2.0.9." },
#endif
#if SDL_VERSION_ATLEAST(2,0,12)
    { "GameControllerFromPlayerIndex",    PySDL_GameControllerFromPlayerIndex,    METH_O,
      "GameControllerFromPlayerIndex($module, player_index, /)\n--\n\n"
      "Return a new GameController for the open controller with that player\n"
      "index, or None.\n"
      "\n"
      "The device is opened again, so the result is an owned handle: closing\n"
      "it or the original doesn't affect the other.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
    { "GameControllerTypeForIndex",       PySDL_GameControllerTypeForIndex,       METH_O,
      "GameControllerTypeForIndex($module, device_index, /)\n--\n\n"
      "Return the type of the device at device_index as an\n"
      "SDL2.CONTROLLER_TYPE_* value.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    { "GameControllerPathForIndex",       PySDL_GameControllerPathForIndex,       METH_O,
      "GameControllerPathForIndex($module, device_index, /)\n--\n\n"
      "Return the OS-specific path of the device at device_index, or None.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
#endif
    { NULL }
};

// SDL_GameControllerQuit closes and frees every controller. Quitting only the
// joystick subsystem under a running game-controller one is possible too, and
// frees the joysticks the controllers sit on, so either one stopping counts.
void PySDL_CheckGameControllersGone(void) {
    if(SDL_WasInit(SDL_INIT_GAMECONTROLLER) && SDL_WasInit(SDL_INIT_JOYSTICK)) {
        return;
    }
    for(Py_ssize_t idx = 0; idx < _controllers.len; ++idx) {
        ((PySDL_GameController *)_controllers.items[idx])->controller = NULL;
    }
}
