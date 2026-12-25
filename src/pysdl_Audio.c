#include "pysdl.h"

static int        PySDL_Audio_Type_init    (PySDL_Audio*, PyObject*, PyObject*);
static void       PySDL_Audio_Type_dealloc (PySDL_Audio* );

PyObject * PySDL_Audio_getter (PyObject*, void*);
int        PySDL_Audio_setter (PyObject*, PyObject*, void*);

static PyObject * PySDL_Audio_Open         (PySDL_Audio*, PyObject*, PyObject*);
static PyObject * PySDL_Audio_Close        (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_Pause        (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_Lock         (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_Unlock       (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_Queue        (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_Dequeue      (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_GetQueueSize (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_ClearQueued  (PySDL_Audio*, PyObject*);
static PyObject * PySDL_Audio_GetStatus    (PySDL_Audio*, PyObject*);

static PyMethodDef PySDL_Audio_methods[] = {
    { "Open",         (PyCFunction)PySDL_Audio_Open,         METH_VARARGS | METH_KEYWORDS,
      "Open(deviceName=None, capture=0, freq=0, format=0, channels=0,\n"
      "     samples=0, flags=SDL2.AUDIO_ALLOW_ANY_CHANGE[, callback[, userdata]])\n"
      "\n"
      "Open an audio device and return the spec obtained, as\n"
      "(freq, format, channels, samples).\n"
      "\n"
      "deviceName None or \"\" picks the default device; capture true opens\n"
      "a recording device. format is an SDL2.AUDIO_* constant; 0 for freq,\n"
      "format, channels or samples lets SDL choose. flags ORs\n"
      "SDL2.AUDIO_ALLOW_*_CHANGE: what the obtained spec may differ in.\n"
      "ValueError is raised for a negative freq, or a format, channels or\n"
      "samples outside 0..65535, 0..255 and 0..65535.\n"
      "\n"
      "callback runs on SDL's audio thread. For playback it is called as\n"
      "callback(nbytes, userdata) and returns bytes; anything else, or too\n"
      "few bytes, plays silence for the rest. For capture it is called as\n"
      "callback(data, userdata) with the recorded bytes. Exceptions are\n"
      "printed. Without a callback, use Queue / Dequeue. The device starts\n"
      "paused: call Pause(False). Raises SDL2.error if already open." },
    { "Close",        (PyCFunction)PySDL_Audio_Close,        METH_NOARGS,
      "Close($self, /)\n--\n\n"
      "Close the device and release the callback; does nothing if not open.\n"
      "\n"
      "Waits for a running callback to finish (the GIL is released)." },
    { "Pause",        (PyCFunction)PySDL_Audio_Pause,        METH_O,
      "Pause($self, pause_on, /)\n--\n\n"
      "Pause the device if pause_on is true, else start or resume it." },
    { "Lock",         (PyCFunction)PySDL_Audio_Lock,         METH_NOARGS,
      "Lock($self, /)\n--\n\n"
      "Keep the callback from running until Unlock().\n"
      "\n"
      "Waits for a running callback to finish (the GIL is released)." },
    { "Unlock",       (PyCFunction)PySDL_Audio_Unlock,       METH_NOARGS,
      "Unlock($self, /)\n--\n\n"
      "Let the callback run again after Lock()." },
    { "Queue",        (PyCFunction)PySDL_Audio_Queue,        METH_O,
      "Queue($self, data, /)\n--\n\n"
      "Append audio to play on a playback device opened without a callback.\n"
      "\n"
      "data is any bytes-like object in the device's format; it is copied." },
    { "Dequeue",      (PyCFunction)PySDL_Audio_Dequeue,      METH_O,
      "Dequeue($self, length, /)\n--\n\n"
      "Return up to length bytes recorded by a capture device opened\n"
      "without a callback.\n"
      "\n"
      "The result may be shorter, or empty. A negative length raises\n"
      "ValueError." },
    { "GetQueueSize", (PyCFunction)PySDL_Audio_GetQueueSize, METH_NOARGS,
      "GetQueueSize($self, /)\n--\n\n"
      "Return the number of bytes queued: still to play, or recorded and\n"
      "not yet dequeued." },
    { "ClearQueued",  (PyCFunction)PySDL_Audio_ClearQueued,  METH_NOARGS,
      "ClearQueued($self, /)\n--\n\n"
      "Drop all queued audio." },
    { "GetStatus",    (PyCFunction)PySDL_Audio_GetStatus,    METH_NOARGS,
      "GetStatus($self, /)\n--\n\n"
      "Return SDL2.AUDIO_STOPPED, SDL2.AUDIO_PLAYING or SDL2.AUDIO_PAUSED." },
    { NULL }
};

PyTypeObject PySDL_Audio_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Audio",
    .tp_basicsize = sizeof(PySDL_Audio),
    .tp_dealloc   = (destructor)PySDL_Audio_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Audio()\n--\n\n"
                    "An audio device; call Open() to open one.\n"
                    "\n"
                    "Close() or dropping the object closes the device and releases\n"
                    "its callback. One Audio object holds one open device at a time.\n"
                    "Every other method raises SDL2.error while no device is open,\n"
                    "including after audio shuts down (Quit, AudioQuit, AudioInit,\n"
                    "QuitSubSystem(SDL2.INIT_AUDIO)), which closes every device.",
    .tp_methods   = PySDL_Audio_methods,
    .tp_init      = (initproc)PySDL_Audio_Type_init,
    .tp_new       = PyType_GenericNew
};

static void _playback_callback(void *data, Uint8 *stream, int len) {
    PyGILState_STATE gil;

    // Silence is the fallback whenever the Python callback does not deliver a
    // full buffer (error, wrong type, short bytes).
    SDL_memset(stream, 0, len);

    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }

    PyObject *callback = PyTuple_GET_ITEM((PyObject *)data, 0);
    PyObject *userdata = PyTuple_GET_ITEM((PyObject *)data, 1);
    PyObject *size     = PyLong_FromLong(len);

    PyObject *audioData = PyObject_CallFunctionObjArgs(callback, size, userdata, NULL);
    if(NULL == audioData) {
        PyErr_Print();
    } else if(!PyBytes_Check(audioData)) {
        PyErr_Format(PyExc_TypeError, "audio callback must return bytes, not %s", Py_TYPE(audioData)->tp_name);
        PyErr_Print();
        Py_DECREF(audioData);
    } else {
        Py_ssize_t have = PyBytes_GET_SIZE(audioData);
        memcpy(stream, PyBytes_AS_STRING(audioData), have < len ? (size_t)have : (size_t)len);
        Py_DECREF(audioData);
    }

    Py_XDECREF(size);

    PySDL_ThreadLeave(gil);
}

static void _capture_callback(void *data, Uint8 *stream, int len) {
    PyGILState_STATE gil;

    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }

    PyObject *callback = PyTuple_GET_ITEM((PyObject *)data, 0);
    PyObject *userdata = PyTuple_GET_ITEM((PyObject *)data, 1);

    PyObject *audioData = PyBytes_FromStringAndSize((char *)stream, len);
    if(NULL != audioData) {
        PyObject *retval = PyObject_CallFunctionObjArgs(callback, audioData, userdata, NULL);
        if(NULL == retval) {
            PyErr_Print();
        } else {
            Py_DECREF(retval);
        }
        Py_DECREF(audioData);
    } else {
        PyErr_Print();
    }

    PySDL_ThreadLeave(gil);
}

// Every Audio wrapper that has opened a device. When audio shuts down SDL
// closes every device and later hands the same ids out again, so the wrappers'
// ids are zeroed (PySDL_CheckAudioGone) and a zero id never reaches SDL.
static PySDL_Registry _audios;

// tp_new zero-fills the wrapper (no device, no callback); there is nothing to
// set up, so a second __init__ call leaves an open device alone.
static int PySDL_Audio_Type_init(PySDL_Audio *self, PyObject *args, PyObject *kwds) {
    static char *kwlist[] = {NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, ":Audio", kwlist)) {
        return -1;
    }
    return 0;
}

static void PySDL_Audio_Type_dealloc(PySDL_Audio *self) {
    PySDL_RegistryRemove(&_audios, (PyObject *)self);
    if(0 != self->deviceId) {
        Py_BEGIN_ALLOW_THREADS
            SDL_CloseAudioDevice(self->deviceId);
        Py_END_ALLOW_THREADS
        self->deviceId = 0;
    }
    Py_XDECREF(self->pycallback);
    Py_TYPE(self)->tp_free((PyObject*)self);
}

// The open device's id, or 0 with SDL2.error set.
static SDL_AudioDeviceID _dev(PySDL_Audio *self) {
    if(0 == self->deviceId) {
        PyErr_SetString(pysdl_Error, "Audio device is not open");
    }
    return self->deviceId;
}

static PyObject * PySDL_Audio_Open(PySDL_Audio *self, PyObject *args, PyObject *kwds) {
    char *deviceName = NULL;
    int capture = 0;
    int freq = 0, format = 0, channels = 0, samples = 0;
    SDL_AudioSpec want;
    SDL_AudioSpec have;
    int flags = SDL_AUDIO_ALLOW_ANY_CHANGE;
    PyObject *callback = NULL;
    PyObject *userdata = NULL;

    if(0 != self->deviceId) {
        PyErr_SetString(pysdl_Error, "Audio device already open");
        return NULL;
    }

    SDL_memset(&want, 0, sizeof(want));
    SDL_memset(&have, 0, sizeof(have));

    //want.freq     = 48000;
    //want.format   = AUDIO_S16LSB;
    //want.channels = 2;
    //want.samples  = 4096;

    // deviceName defaults to NULL: the system's default output/capture device.
    static char *kwlist[] = {"deviceName", "capture", "freq", "format", "channels", "samples", "flags", "callback", "userdata", NULL};
    // format / channels / samples are Uint16 / Uint8 / Uint16 in the spec:
    // parse ints and range-check them rather than writing ints into them.
    int ok = PyArg_ParseTupleAndKeywords(args, kwds, "|ziiiiiiOO", kwlist,
        &deviceName, &capture, &freq, &format, &channels, &samples, &flags, &callback, &userdata);
    if(!ok) {
        return NULL;
    }
    if(freq < 0) {
        PyErr_SetString(PyExc_ValueError, "freq must be >= 0");
        return NULL;
    }
    if(format < 0 || format > 0xFFFF) {
        PyErr_SetString(PyExc_ValueError, "format must be in 0..65535");
        return NULL;
    }
    if(channels < 0 || channels > 0xFF) {
        PyErr_SetString(PyExc_ValueError, "channels must be in 0..255");
        return NULL;
    }
    if(samples < 0 || samples > 0xFFFF) {
        PyErr_SetString(PyExc_ValueError, "samples must be in 0..65535");
        return NULL;
    }
    want.freq     = freq;
    want.format   = (SDL_AudioFormat)format;
    want.channels = (Uint8)channels;
    want.samples  = (Uint16)samples;
    if(deviceName && deviceName[0] == '\0') {
        deviceName = NULL;  // "" is not a valid device name; treat it as default
    }

    if(0 > PySDL_RegistryAdd(&_audios, (PyObject *)self)) {
        return NULL;
    }

    PyObject *cbtuple = NULL;

    if(NULL != callback) {
        if(!PyCallable_Check(callback)) {
            PyErr_SetString(PyExc_TypeError, "The callback is not a callable object");
            return NULL;
        }

        // set the C callback; the tuple owns the only references SDL's audio
        // thread holds and is released in Close/dealloc.
        want.callback = capture ? _capture_callback : _playback_callback;
        cbtuple = Py_BuildValue("(OO)", callback, userdata ? userdata : Py_None);
        if(NULL == cbtuple) {
            return NULL;
        }
        want.userdata = cbtuple;
    }

    self->deviceId = SDL_OpenAudioDevice(deviceName, capture, &want, &have, flags);
    if(0 == self->deviceId) {
        Py_XDECREF(cbtuple);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    self->pycallback = cbtuple;

    return Py_BuildValue("(iiii)", have.freq, have.format, have.channels, have.samples);
}

static PyObject * PySDL_Audio_Close(PySDL_Audio *self, PyObject *ign) {
    SDL_AudioDeviceID id = self->deviceId;
    if(0 != id) {
        // Drop the GIL: SDL_CloseAudioDevice joins the callback thread, which
        // is itself trying to re-acquire the GIL.
        Py_BEGIN_ALLOW_THREADS
            SDL_CloseAudioDevice(id);
        Py_END_ALLOW_THREADS
        self->deviceId = 0;
    }
    Py_CLEAR(self->pycallback);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Audio_Lock(PySDL_Audio *self, PyObject *ign) {
    SDL_AudioDeviceID id = _dev(self);
    if(0 == id) {
        return NULL;
    }
    Py_BEGIN_ALLOW_THREADS
        SDL_LockAudioDevice(id);
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}

static PyObject * PySDL_Audio_Unlock(PySDL_Audio *self, PyObject *ign) {
    SDL_AudioDeviceID id = _dev(self);
    if(0 == id) {
        return NULL;
    }
    SDL_UnlockAudioDevice(id);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Audio_Pause(PySDL_Audio *self, PyObject *arg) {
    SDL_AudioDeviceID id = _dev(self);
    if(0 == id) {
        return NULL;
    }
    int pause = PyObject_IsTrue(arg);
    if(-1 == pause) {
        return NULL;
    }
    Py_BEGIN_ALLOW_THREADS
        SDL_PauseAudioDevice(id, pause);
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}

static PyObject * PySDL_Audio_Queue(PySDL_Audio *self, PyObject *arg) {
    SDL_AudioDeviceID id = _dev(self);
    if(0 == id) {
        return NULL;
    }
    Py_buffer buffer;
    if(0 > PyObject_GetBuffer(arg, &buffer, PyBUF_SIMPLE)) {
        return NULL;
    }
    int rc = SDL_QueueAudio(id, buffer.buf, (Uint32)buffer.len);
    PyBuffer_Release(&buffer);
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Audio_Dequeue(PySDL_Audio *self, PyObject *arg) {
    SDL_AudioDeviceID id = _dev(self);
    if(0 == id) {
        return NULL;
    }
    long length = PyLong_AsLong(arg);
    if(-1 == length && PyErr_Occurred()) {
        return NULL;
    }
    if(length < 0) {
        PyErr_SetString(PyExc_ValueError, "length must be >= 0");
        return NULL;
    }

    PyObject *buffer = PyBytes_FromStringAndSize(NULL, length);
    if(NULL == buffer) {
        return NULL;
    }
    Uint32 returned = SDL_DequeueAudio(id, PyBytes_AS_STRING(buffer), (Uint32)length);
    if((Uint32)length != returned && 0 > _PyBytes_Resize(&buffer, returned)) {
        return NULL;
    }
    return buffer;
}

static PyObject * PySDL_Audio_GetQueueSize(PySDL_Audio *self, PyObject *ign) {
    SDL_AudioDeviceID id = _dev(self);
    return id ? PyLong_FromUnsignedLong(SDL_GetQueuedAudioSize(id)) : NULL;
}

static PyObject * PySDL_Audio_ClearQueued(PySDL_Audio *self, PyObject *ign) {
    SDL_AudioDeviceID id = _dev(self);
    if(0 == id) {
        return NULL;
    }
    SDL_ClearQueuedAudio(id);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Audio_GetStatus(PySDL_Audio *self, PyObject *ign) {
    SDL_AudioDeviceID id = _dev(self);
    return id ? PyLong_FromLong(SDL_GetAudioDeviceStatus(id)) : NULL;
}

//=========================================================
// module functions
//=========================================================

static PyObject * PySDL_GetNumAudioDrivers(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetNumAudioDrivers());
}

static PyObject * PySDL_GetAudioDriver(PyObject *self, PyObject *arg) {
    long index = PyLong_AsLong(arg);
    if(-1 == index && PyErr_Occurred()) {
        return NULL;
    }
    const char *name = SDL_GetAudioDriver((int)index);
    return PyUnicode_FromString(name ? name : "");
}

static PyObject * PySDL_GetCurrentAudioDriver(PyObject *self, PyObject *ign) {
    const char *name = SDL_GetCurrentAudioDriver();
    if(NULL == name) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(name);
}

// SDL_AudioQuit closes every device, joining its audio thread, which may be
// waiting for the GIL to run a Python callback: so the GIL is released.
static void _audio_quit(void) {
    Py_BEGIN_ALLOW_THREADS
        SDL_AudioQuit();
    Py_END_ALLOW_THREADS
    PySDL_CheckAudioGone();
}

static PyObject * PySDL_AudioInit(PyObject *self, PyObject *arg) {
    const char *driver = PyUnicode_AsUTF8(arg);  // the str (arg) stays alive for the call
    if(NULL == driver) {
        return NULL;
    }
    // SDL_AudioInit first shuts down audio that is running. Do that here, so
    // it happens without the GIL and the old devices' wrappers are dropped.
    if(NULL != SDL_GetCurrentAudioDriver()) {
        _audio_quit();
    }
    int rc;
    Py_BEGIN_ALLOW_THREADS
        rc = SDL_AudioInit(driver);
    Py_END_ALLOW_THREADS
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_AudioQuit(PyObject *self, PyObject *ign) {
    _audio_quit();
    Py_RETURN_NONE;
}

static PyObject * PySDL_LoadWAV(PyObject *self, PyObject *arg) {
    Py_buffer view;
    SDL_RWops *rw = PySDL_RWFromObject(arg, &view);
    if(NULL == rw) {
        return NULL;
    }

    SDL_AudioSpec spec;
    Uint8 *audio = NULL;
    Uint32 length = 0;
    SDL_AudioSpec *result;
    Py_BEGIN_ALLOW_THREADS
        result = SDL_LoadWAV_RW(rw, 1, &spec, &audio, &length);
    Py_END_ALLOW_THREADS
    PyBuffer_Release(&view);
    if(NULL == result) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    PyObject *data = PyBytes_FromStringAndSize((char *)audio, length);
    SDL_FreeWAV(audio);
    if(NULL == data) {
        return NULL;
    }
    return Py_BuildValue("((iiii)N)", spec.freq, spec.format, spec.channels, spec.samples, data);
}

static PyObject * PySDL_MixAudioFormat(PyObject *self, PyObject *args) {
    Py_buffer dst, src;
    int format;
    int volume = SDL_MIX_MAXVOLUME;

    if(!PyArg_ParseTuple(args, "y*y*i|i", &dst, &src, &format, &volume)) {
        return NULL;
    }

    Py_ssize_t length = dst.len < src.len ? dst.len : src.len;
    PyObject *out = PyBytes_FromStringAndSize((const char *)dst.buf, dst.len);
    PyBuffer_Release(&dst);
    if(NULL == out) {
        PyBuffer_Release(&src);
        return NULL;
    }

    SDL_MixAudioFormat((Uint8 *)PyBytes_AS_STRING(out), src.buf,
        (SDL_AudioFormat)format, (Uint32)length, volume);
    PyBuffer_Release(&src);
    return out;
}

#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_GetAudioDeviceSpec(PyObject *self, PyObject *args) {
    int index;
    int iscapture = 0;
    if(!PyArg_ParseTuple(args, "i|p", &index, &iscapture)) {
        return NULL;
    }
    SDL_AudioSpec spec;
    SDL_memset(&spec, 0, sizeof(spec));
    if(0 > SDL_GetAudioDeviceSpec(index, iscapture, &spec)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return Py_BuildValue("(iiii)", spec.freq, spec.format, spec.channels, spec.samples);
}
#endif

#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_GetDefaultAudioInfo(PyObject *self, PyObject *args) {
    int iscapture = 0;
    if(!PyArg_ParseTuple(args, "|p", &iscapture)) {
        return NULL;
    }
    char *name = NULL;
    SDL_AudioSpec spec;
    SDL_memset(&spec, 0, sizeof(spec));
    if(0 > SDL_GetDefaultAudioInfo(&name, &spec, iscapture)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    PyObject *result = Py_BuildValue("(s(iiii))", name ? name : "",
        spec.freq, spec.format, spec.channels, spec.samples);
    SDL_free(name);
    return result;
}
#endif

PyMethodDef pysdl_audio_methods[] = {
    { "GetNumAudioDrivers",   PySDL_GetNumAudioDrivers,   METH_NOARGS,
      "GetNumAudioDrivers($module, /)\n--\n\n"
      "Return the number of audio drivers built into SDL." },
    { "GetAudioDriver",       PySDL_GetAudioDriver,       METH_O,
      "GetAudioDriver($module, index, /)\n--\n\n"
      "Return the name of audio driver index, or \"\" if index is out of\n"
      "range." },
    { "GetCurrentAudioDriver", PySDL_GetCurrentAudioDriver, METH_NOARGS,
      "GetCurrentAudioDriver($module, /)\n--\n\n"
      "Return the name of the audio driver in use, or None if audio is not\n"
      "initialised." },
    { "AudioInit",            PySDL_AudioInit,            METH_O,
      "AudioInit($module, driver_name, /)\n--\n\n"
      "Initialise audio with the named driver (a str).\n"
      "\n"
      "Audio that is already running is shut down first, as by AudioQuit()." },
    { "AudioQuit",            PySDL_AudioQuit,            METH_NOARGS,
      "AudioQuit($module, /)\n--\n\n"
      "Shut down the audio driver, closing every open device.\n"
      "\n"
      "Waits for running callbacks to finish (the GIL is released). Every\n"
      "Audio object is left closed and releases its callback." },
    { "LoadWAV",              PySDL_LoadWAV,              METH_O,
      "LoadWAV($module, src, /)\n--\n\n"
      "Load a WAV file; return ((freq, format, channels, samples), data).\n"
      "\n"
      "src is a path (str or os.PathLike) or the file's contents as a\n"
      "bytes-like object; data is the decoded audio as bytes. The GIL is\n"
      "released while loading." },
    { "MixAudioFormat",       PySDL_MixAudioFormat,       METH_VARARGS,
      "MixAudioFormat($module, dst, src, format, volume=SDL2.MIX_MAXVOLUME, /)\n--\n\n"
      "Return a copy of dst with src mixed into it.\n"
      "\n"
      "dst and src are bytes-like audio in format (an SDL2.AUDIO_* constant);\n"
      "the first min(len(dst), len(src)) bytes are mixed. volume runs from 0\n"
      "to SDL2.MIX_MAXVOLUME (128)." },
#if SDL_VERSION_ATLEAST(2,0,16)
    { "GetAudioDeviceSpec",   PySDL_GetAudioDeviceSpec,   METH_VARARGS,
      "GetAudioDeviceSpec($module, index, iscapture=False, /)\n--\n\n"
      "Return the preferred spec of audio device index as\n"
      "(freq, format, channels, samples).\n"
      "\n"
      "Requires SDL >= 2.0.16." },
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    { "GetDefaultAudioInfo",  PySDL_GetDefaultAudioInfo,  METH_VARARGS,
      "GetDefaultAudioInfo($module, iscapture=False, /)\n--\n\n"
      "Return the default device as (name, (freq, format, channels,\n"
      "samples)); name is \"\" if SDL does not report one.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
#endif
    { NULL }
};


void PySDL_CheckAudioGone(void) {
    if(NULL != SDL_GetCurrentAudioDriver()) {
        return;  // audio still runs (subsystems are refcounted)
    }
    // SDL closed every device and joined its thread: forget the ids (SDL will
    // reuse them) and release the callbacks, which nothing can call any more.
    for(Py_ssize_t idx = 0; idx < _audios.len; ++idx) {
        ((PySDL_Audio *)_audios.items[idx])->deviceId = 0;
    }
    // Releasing a callback can run Python code that drops Audio wrappers (and
    // so edits _audios): take one at a time and rescan.
    for(;;) {
        PyObject *callback = NULL;
        for(Py_ssize_t idx = 0; idx < _audios.len && NULL == callback; ++idx) {
            PySDL_Audio *audio = (PySDL_Audio *)_audios.items[idx];
            callback = audio->pycallback;
            audio->pycallback = NULL;
        }
        if(NULL == callback) {
            break;
        }
        Py_DECREF(callback);
    }
    PySDL_InvalidateAudioStreams();
}
