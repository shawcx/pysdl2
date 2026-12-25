#include "pysdl.h"

static int        PySDL_Sensor_Type_init    (PySDL_Sensor*, PyObject*, PyObject*);
static void       PySDL_Sensor_Type_dealloc (PySDL_Sensor*);

static PyObject * PySDL_Sensor_GetName           (PySDL_Sensor*, PyObject*);
static PyObject * PySDL_Sensor_GetType           (PySDL_Sensor*, PyObject*);
static PyObject * PySDL_Sensor_GetNonPortableType(PySDL_Sensor*, PyObject*);
static PyObject * PySDL_Sensor_GetInstanceID     (PySDL_Sensor*, PyObject*);
static PyObject * PySDL_Sensor_GetData           (PySDL_Sensor*, PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,26,0)
static PyObject * PySDL_Sensor_GetDataWithTimestamp (PySDL_Sensor*, PyObject*, PyObject*);
#endif
static PyObject * PySDL_Sensor_Close             (PySDL_Sensor*, PyObject*);

static PyMethodDef PySDL_Sensor_methods[] = {
    { "GetName",            (PyCFunction)PySDL_Sensor_GetName,            METH_NOARGS,
      "GetName($self, /)\n--\n\n"
      "Return the sensor's name, or \"\" if it has none." },
    { "GetType",            (PyCFunction)PySDL_Sensor_GetType,            METH_NOARGS,
      "GetType($self, /)\n--\n\n"
      "Return the sensor type, an SDL2.SENSOR_* constant." },
    { "GetNonPortableType", (PyCFunction)PySDL_Sensor_GetNonPortableType, METH_NOARGS,
      "GetNonPortableType($self, /)\n--\n\n"
      "Return the platform-dependent sensor type, an int." },
    { "GetInstanceID",      (PyCFunction)PySDL_Sensor_GetInstanceID,      METH_NOARGS,
      "GetInstanceID($self, /)\n--\n\n"
      "Return the sensor's instance id, as used in SENSORUPDATE events." },
    { "GetData",            (PyCFunction)PySDL_Sensor_GetData,            METH_VARARGS | METH_KEYWORDS,
      "GetData($self, count=6)\n--\n\n"
      "Return the latest reading as a tuple of `count` floats.\n"
      "\n"
      "count must be 1 to 16 (ValueError otherwise); values the sensor\n"
      "doesn't provide are 0.0. An accelerometer gives (x, y, z) in m/s^2,\n"
      "a gyroscope (x, y, z) in radians per second." },
#if SDL_VERSION_ATLEAST(2,26,0)
    { "GetDataWithTimestamp", (PyCFunction)PySDL_Sensor_GetDataWithTimestamp, METH_VARARGS | METH_KEYWORDS,
      "GetDataWithTimestamp($self, count=6)\n--\n\n"
      "Return (timestamp_us, values): the latest reading and its time.\n"
      "\n"
      "timestamp_us is in microseconds; values is a tuple of `count`\n"
      "floats as in GetData() (count 1 to 16, ValueError otherwise).\n"
      "\n"
      "Requires SDL >= 2.26.0." },
#endif
    { "Close",              (PyCFunction)PySDL_Sensor_Close,              METH_NOARGS,
      "Close($self, /)\n--\n\n"
      "Close the sensor; other methods then raise SDL2.error.\n"
      "\n"
      "Safe to call more than once. Dropping the object also closes it." },
    { NULL }
};

PyTypeObject PySDL_Sensor_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Sensor",
    .tp_basicsize = sizeof(PySDL_Sensor),
    .tp_dealloc   = (destructor)PySDL_Sensor_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Sensor(device_index, /)\n--\n\n"
                    "Open sensor number device_index (0 to NumSensors() - 1).\n"
                    "\n"
                    "SensorFromInstanceID() also returns one. The sensor is closed by\n"
                    "Close() or when the object is dropped, and stopping the sensor\n"
                    "subsystem (Quit(), QuitSubSystem()) closes every Sensor; other\n"
                    "methods then raise SDL2.error.",
    .tp_methods   = PySDL_Sensor_methods,
    .tp_init      = (initproc)PySDL_Sensor_Type_init,
    .tp_new       = PyType_GenericNew
};

// GIL rule: SDL pushes sensor events (which reach Python event watchers) while
// holding its sensor lock, and most sensor calls take that lock (all of them
// under sdl2-compat), so they run with the GIL released (UNLOCKED), or a thread
// updating sensors deadlocks against us. Nothing inside an UNLOCKED block may
// touch a Python object; a string SDL returns is copied before it ends.
#define UNLOCKED(stmt) do { Py_BEGIN_ALLOW_THREADS stmt; Py_END_ALLOW_THREADS } while(0)

// Every live Sensor wrapper. When the sensor subsystem stops, SDL closes and
// frees every sensor, so PySDL_CheckSensorsGone() nulls them all.
static PySDL_Registry _sensors;

// A copy of a string SDL returned, or NULL.
static char * _dup(const char *text) {
    return text ? SDL_strdup(text) : NULL;
}

// A _dup'd name -> str (freed), or "" for NULL.
static PyObject * _take_name(char *name) {
    if(NULL == name) {
        return PyUnicode_FromString("");
    }
    PyObject *result = PyUnicode_FromString(name);
    SDL_free(name);
    return result;
}

static int PySDL_Sensor_Type_init(PySDL_Sensor *self, PyObject *args, PyObject *kwds) {
    int index = -1;
    if(!PyArg_ParseTuple(args, "|i", &index)) {
        return -1;
    }
    self->sensor = NULL;
    if(0 > PySDL_RegistryAdd(&_sensors, (PyObject *)self)) {
        return -1;
    }
    if(index >= 0) {
        SDL_Sensor *sensor;
        UNLOCKED(sensor = SDL_SensorOpen(index));
        if(NULL == sensor) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
        self->sensor = sensor;
    }
    return 0;
}

// Close self's sensor, if open, with the GIL released.
static void _close(PySDL_Sensor *self) {
    SDL_Sensor *sensor = self->sensor;
    self->sensor = NULL;
    if(NULL != sensor) {
        UNLOCKED(SDL_SensorClose(sensor));
    }
}

static void PySDL_Sensor_Type_dealloc(PySDL_Sensor *self) {
    PySDL_RegistryRemove(&_sensors, (PyObject *)self);
    _close(self);
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static SDL_Sensor * _s(PySDL_Sensor *self) {
    if(NULL == self->sensor) {
        PyErr_SetString(pysdl_Error, "Sensor is not open");
        return NULL;
    }
    return self->sensor;
}

static PyObject * PySDL_Sensor_GetName(PySDL_Sensor *self, PyObject *ign) {
    SDL_Sensor *s = _s(self);
    if(NULL == s) return NULL;
    char *name;
    UNLOCKED(name = _dup(SDL_SensorGetName(s)));
    return _take_name(name);
}

static PyObject * PySDL_Sensor_GetType(PySDL_Sensor *self, PyObject *ign) {
    SDL_Sensor *s = _s(self);
    if(NULL == s) return NULL;
    SDL_SensorType type;
    UNLOCKED(type = SDL_SensorGetType(s));
    return PyLong_FromLong(type);
}

static PyObject * PySDL_Sensor_GetNonPortableType(PySDL_Sensor *self, PyObject *ign) {
    SDL_Sensor *s = _s(self);
    if(NULL == s) return NULL;
    int type;
    UNLOCKED(type = SDL_SensorGetNonPortableType(s));
    return PyLong_FromLong(type);
}

static PyObject * PySDL_Sensor_GetInstanceID(PySDL_Sensor *self, PyObject *ign) {
    SDL_Sensor *s = _s(self);
    if(NULL == s) return NULL;
    SDL_SensorID id;
    UNLOCKED(id = SDL_SensorGetInstanceID(s));
    return PyLong_FromLong(id);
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

// SDL copies only the values the sensor has, so the rest of `values` must
// start at 0.0.
static PyObject * PySDL_Sensor_GetData(PySDL_Sensor *self, PyObject *args, PyObject *kwds) {
    int count = 6;
    SDL_Sensor *s = _s(self);
    static char *kwlist[] = {"count", NULL};
    if(NULL == s || !PyArg_ParseTupleAndKeywords(args, kwds, "|i", kwlist, &count)) {
        return NULL;
    }
    if(count < 1 || count > 16) {
        PyErr_SetString(PyExc_ValueError, "count must be 1..16");
        return NULL;
    }

    float values[16] = { 0 };
    int rc;
    UNLOCKED(rc = SDL_SensorGetData(s, values, count));
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return _floats_to_tuple(values, count);
}

#if SDL_VERSION_ATLEAST(2,26,0)
// GetDataWithTimestamp(count=6) -> (timestamp_us, (floats...))
static PyObject * PySDL_Sensor_GetDataWithTimestamp(PySDL_Sensor *self, PyObject *args, PyObject *kwds) {
    int count = 6;
    SDL_Sensor *s = _s(self);
    static char *kwlist[] = {"count", NULL};
    if(NULL == s || !PyArg_ParseTupleAndKeywords(args, kwds, "|i", kwlist, &count)) {
        return NULL;
    }
    if(count < 1 || count > 16) {
        PyErr_SetString(PyExc_ValueError, "count must be 1..16");
        return NULL;
    }
    float values[16] = { 0 };
    Uint64 timestamp = 0;
    int rc;
    UNLOCKED(rc = SDL_SensorGetDataWithTimestamp(s, &timestamp, values, count));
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

static PyObject * PySDL_Sensor_Close(PySDL_Sensor *self, PyObject *ign) {
    _close(self);
    Py_RETURN_NONE;
}

//=========================================================
// module functions
//=========================================================

static int _index_arg(PyObject *arg, int *out) {
    long value = PyLong_AsLong(arg);
    if(-1 == value && PyErr_Occurred()) {
        return 0;
    }
    *out = (int)value;
    return 1;
}

static PyObject * PySDL_NumSensors(PyObject *self, PyObject *ign) {
    int count;
    UNLOCKED(count = SDL_NumSensors());
    return PyLong_FromLong(count);
}

static PyObject * PySDL_SensorGetDeviceName(PyObject *self, PyObject *arg) {
    int index;
    if(!_index_arg(arg, &index)) {
        return NULL;
    }
    char *name;
    UNLOCKED(name = _dup(SDL_SensorGetDeviceName(index)));
    return _take_name(name);
}

static PyObject * PySDL_SensorGetDeviceType(PyObject *self, PyObject *arg) {
    int index;
    if(!_index_arg(arg, &index)) {
        return NULL;
    }
    SDL_SensorType type;
    UNLOCKED(type = SDL_SensorGetDeviceType(index));
    return PyLong_FromLong(type);
}

static PyObject * PySDL_SensorGetDeviceInstanceID(PyObject *self, PyObject *arg) {
    int index;
    if(!_index_arg(arg, &index)) {
        return NULL;
    }
    SDL_SensorID id;
    UNLOCKED(id = SDL_SensorGetDeviceInstanceID(index));
    return PyLong_FromLong(id);
}

static PyObject * PySDL_SensorUpdate(PyObject *self, PyObject *ign) {
    UNLOCKED(SDL_SensorUpdate());
    Py_RETURN_NONE;
}

#if SDL_VERSION_ATLEAST(2,0,9)
static PyObject * PySDL_SensorGetDeviceNonPortableType(PyObject *self, PyObject *arg) {
    int index;
    if(!_index_arg(arg, &index)) {
        return NULL;
    }
    int type;
    UNLOCKED(type = SDL_SensorGetDeviceNonPortableType(index));
    return PyLong_FromLong(type);
}

// SensorFromInstanceID(id) -> a new, owned Sensor for an already-open one
// (re-opening by device index bumps SDL's refcount), or None.
static PyObject * PySDL_SensorFromInstanceID(PyObject *self, PyObject *arg) {
    int id;
    if(!_index_arg(arg, &id)) {
        return NULL;
    }
    PySDL_Sensor *wrapper = (PySDL_Sensor *)PySDL_New(&PySDL_Sensor_Type);
    if(NULL == wrapper) {
        return NULL;
    }
    int index = -1;
    SDL_Sensor *opened = NULL;
    UNLOCKED(
        if(NULL != SDL_SensorFromInstanceID((SDL_SensorID)id)) {
            int count = SDL_NumSensors();
            for(int idx = 0; idx < count; ++idx) {
                if(SDL_SensorGetDeviceInstanceID(idx) == (SDL_SensorID)id) {
                    index = idx;
                    break;
                }
            }
        }
        opened = (0 <= index) ? SDL_SensorOpen(index) : NULL);
    if(NULL == opened) {
        Py_DECREF(wrapper);
        if(0 > index) {
            SDL_ClearError();
            Py_RETURN_NONE;
        }
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    wrapper->sensor = opened;
    return (PyObject *)wrapper;
}
#endif

#if SDL_VERSION_ATLEAST(2,0,14)
// Wait for the lock with the GIL released: a thread holding it may be pushing
// a sensor event to an event watcher that needs the GIL.
static PyObject * PySDL_LockSensors(PyObject *self, PyObject *ign) {
    UNLOCKED(SDL_LockSensors());
    Py_RETURN_NONE;
}

static PyObject * PySDL_UnlockSensors(PyObject *self, PyObject *ign) {
    SDL_UnlockSensors();
    Py_RETURN_NONE;
}
#endif

PyMethodDef pysdl_sensor_methods[] = {
    { "NumSensors",                 PySDL_NumSensors,                 METH_NOARGS,
      "NumSensors($module, /)\n--\n\n"
      "Return the number of sensors attached." },
    { "SensorGetDeviceName",        PySDL_SensorGetDeviceName,        METH_O,
      "SensorGetDeviceName($module, device_index, /)\n--\n\n"
      "Return the name of a sensor by device index, or \"\" if it has none\n"
      "or the index is invalid." },
    { "SensorGetDeviceType",        PySDL_SensorGetDeviceType,        METH_O,
      "SensorGetDeviceType($module, device_index, /)\n--\n\n"
      "Return a sensor's type by device index, an SDL2.SENSOR_* constant.\n"
      "\n"
      "An invalid index returns SDL2.SENSOR_INVALID instead of raising." },
    { "SensorGetDeviceInstanceID",  PySDL_SensorGetDeviceInstanceID,  METH_O,
      "SensorGetDeviceInstanceID($module, device_index, /)\n--\n\n"
      "Return the instance id of a sensor by device index.\n"
      "\n"
      "An invalid index returns -1 instead of raising." },
    { "SensorUpdate",               PySDL_SensorUpdate,               METH_NOARGS,
      "SensorUpdate($module, /)\n--\n\n"
      "Update the readings of every open sensor.\n"
      "\n"
      "The event loop does this already while sensor events are enabled." },
#if SDL_VERSION_ATLEAST(2,0,9)
    { "SensorGetDeviceNonPortableType", PySDL_SensorGetDeviceNonPortableType, METH_O,
      "SensorGetDeviceNonPortableType($module, device_index, /)\n--\n\n"
      "Return the platform-dependent type of a sensor by device index.\n"
      "\n"
      "An invalid index returns -1 instead of raising.\n"
      "\n"
      "Requires SDL >= 2.0.9." },
    { "SensorFromInstanceID",       PySDL_SensorFromInstanceID,       METH_O,
      "SensorFromInstanceID($module, instance_id, /)\n--\n\n"
      "Return a new, owned Sensor for an open sensor's instance id, or None.\n"
      "\n"
      "The sensor is reopened by device index, so closing the result\n"
      "leaves other Sensor objects for it open.\n"
      "\n"
      "Requires SDL >= 2.0.9." },
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
    { "LockSensors",                PySDL_LockSensors,                METH_NOARGS,
      "LockSensors($module, /)\n--\n\n"
      "Lock the sensor subsystem against SDL's other threads.\n"
      "\n"
      "Pair every call with UnlockSensors(). The GIL is released while\n"
      "waiting for the lock.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "UnlockSensors",              PySDL_UnlockSensors,              METH_NOARGS,
      "UnlockSensors($module, /)\n--\n\n"
      "Release the lock taken by LockSensors().\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
    { NULL }
};

// SDL_SensorQuit closes and frees every sensor; SDL2 checks a sensor handle
// only for NULL, so a stale one would be used after free.
void PySDL_CheckSensorsGone(void) {
    if(SDL_WasInit(SDL_INIT_SENSOR)) {
        return;
    }
    for(Py_ssize_t idx = 0; idx < _sensors.len; ++idx) {
        ((PySDL_Sensor *)_sensors.items[idx])->sensor = NULL;
    }
}
