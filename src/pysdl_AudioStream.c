#include "pysdl.h"

static int        PySDL_AudioStream_Type_init    (PySDL_AudioStream*, PyObject*, PyObject*);
static void       PySDL_AudioStream_Type_dealloc (PySDL_AudioStream*);

static PyObject * PySDL_AudioStream_Put       (PySDL_AudioStream*, PyObject*);
static PyObject * PySDL_AudioStream_Get       (PySDL_AudioStream*, PyObject*);
static PyObject * PySDL_AudioStream_Available (PySDL_AudioStream*, PyObject*);
static PyObject * PySDL_AudioStream_Flush     (PySDL_AudioStream*, PyObject*);
static PyObject * PySDL_AudioStream_Clear     (PySDL_AudioStream*, PyObject*);

static PyMethodDef PySDL_AudioStream_methods[] = {
    { "Put",       (PyCFunction)PySDL_AudioStream_Put,       METH_O,
      "Put($self, data, /)\n--\n\n"
      "Feed audio in the source format into the stream.\n"
      "\n"
      "data is any bytes-like object; it is copied." },
    { "Get",       (PyCFunction)PySDL_AudioStream_Get,       METH_O,
      "Get($self, length, /)\n--\n\n"
      "Read up to length bytes of converted audio, as bytes.\n"
      "\n"
      "The result may be shorter than length (empty when nothing is\n"
      "ready). A negative length raises ValueError." },
    { "Available", (PyCFunction)PySDL_AudioStream_Available, METH_NOARGS,
      "Available($self, /)\n--\n\n"
      "Return the number of converted bytes ready to Get." },
    { "Flush",     (PyCFunction)PySDL_AudioStream_Flush,     METH_NOARGS,
      "Flush($self, /)\n--\n\n"
      "Convert all audio still buffered so Get can return it.\n"
      "\n"
      "Call it after the last Put; audio put after a flush may leave a gap\n"
      "in the output." },
    { "Clear",     (PyCFunction)PySDL_AudioStream_Clear,     METH_NOARGS,
      "Clear($self, /)\n--\n\n"
      "Discard all audio in the stream, converted or not." },
    { NULL }
};

PyTypeObject PySDL_AudioStream_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.AudioStream",
    .tp_basicsize = sizeof(PySDL_AudioStream),
    .tp_dealloc   = (destructor)PySDL_AudioStream_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "AudioStream(src_format, src_channels, src_rate, dst_format, dst_channels, dst_rate)\n--\n\n"
                    "An audio format / channel / rate converter (SDL_NewAudioStream).\n"
                    "\n"
                    "Formats are SDL2.AUDIO_* constants. Put() audio in the source\n"
                    "format and Get() it back in the destination format. Freed when the\n"
                    "object is dropped.\n"
                    "\n"
                    "When SDL_AUDIO_RESAMPLING_MODE asks for libsamplerate, SDL loads it\n"
                    "at audio init and unloads it when audio shuts down. A stream that\n"
                    "converts between rates, made while audio runs with that hint set,\n"
                    "may use it: once audio shuts down, its methods raise SDL2.error and\n"
                    "it is leaked rather than freed. Under sdl2-compat (SDL2 on SDL3),\n"
                    "audio shutdown destroys every stream, whose methods then raise\n"
                    "SDL2.error.",
    .tp_methods   = PySDL_AudioStream_methods,
    .tp_init      = (initproc)PySDL_AudioStream_Type_init,
    .tp_new       = PyType_GenericNew
};

// Streams that may resample with libsamplerate. SDL loads it at audio init
// when SDL_HINT_AUDIO_RESAMPLING_MODE is set to anything but "default"/"0",
// for streams whose rates differ, and unloads it when audio shuts down (also
// on AudioInit, which restarts audio): such a stream can then be neither used
// nor freed, since SDL calls through function pointers it has nulled. SDL
// reads the hint at audio init; reading it when the stream is made is the
// nearest the binding can get. Any other value counts too (SDL would ignore
// it), which errs on the safe side.
static PySDL_Registry _src_streams;

static int _may_use_libsamplerate(int src_rate, int dst_rate) {
    if(src_rate == dst_rate || NULL == SDL_GetCurrentAudioDriver()) {
        return 0;
    }
    const char *hint = SDL_GetHint(SDL_HINT_AUDIO_RESAMPLING_MODE);
    return NULL != hint && '\0' != hint[0] && '0' != hint[0] && 0 != SDL_strcasecmp(hint, "default");
}

// SDL before 2.24 frees its built-in resampler's filter table in
// SDL_AudioQuit and rebuilds it only when a stream that converts rates is made,
// so every existing such stream would then read through a NULL table on its
// next Put (a crash). Making and freeing a throwaway one rebuilds the table, and
// the streams carry on. Checked against the SDL actually loaded, not the
// headers. The table is gone between SDL_AudioQuit and this call: a stream used
// meanwhile from another thread can still crash.
static void _restore_resample_filter(void) {
    SDL_version linked;
    SDL_GetVersion(&linked);
    if(SDL_VERSIONNUM(linked.major, linked.minor, linked.patch) >= SDL_VERSIONNUM(2, 24, 0)) {
        return;
    }
    SDL_AudioStream *probe = SDL_NewAudioStream(AUDIO_S16SYS, 1, 22050, AUDIO_S16SYS, 1, 44100);
    if(NULL != probe) {
        SDL_FreeAudioStream(probe);
    }
}

// Audio has shut down (PySDL_CheckAudioGone): drop the streams that may hold
// libsamplerate state, without freeing them, and give the others back the
// resampler table older SDL freed.
void PySDL_InvalidateAudioStreams(void) {
    for(Py_ssize_t idx = 0; idx < _src_streams.len; ++idx) {
        ((PySDL_AudioStream *)_src_streams.items[idx])->stream = NULL;
    }
    _src_streams.len = 0;
    _restore_resample_filter();
}

static int PySDL_AudioStream_Type_init(PySDL_AudioStream *self, PyObject *args, PyObject *kwds) {
    int src_format = 0, src_channels = 0, src_rate = 0;
    int dst_format = 0, dst_channels = 0, dst_rate = 0;

    static char *kwlist[] = {"src_format", "src_channels", "src_rate",
                             "dst_format", "dst_channels", "dst_rate", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|iiiiii", kwlist,
        &src_format, &src_channels, &src_rate, &dst_format, &dst_channels, &dst_rate)) {
        return -1;
    }

    // A second __init__: the old stream is either untracked or from this audio
    // session, so it can still be freed.
    PySDL_RegistryRemove(&_src_streams, (PyObject *)self);
    if(NULL != self->stream) {
        SDL_FreeAudioStream(self->stream);
        self->stream = NULL;
    }
    if(src_rate > 0 && dst_rate > 0) {
        int tracked = _may_use_libsamplerate(src_rate, dst_rate);
        if(tracked && 0 > PySDL_RegistryAdd(&_src_streams, (PyObject *)self)) {
            return -1;
        }
        self->stream = SDL_NewAudioStream(
            (SDL_AudioFormat)src_format, (Uint8)src_channels, src_rate,
            (SDL_AudioFormat)dst_format, (Uint8)dst_channels, dst_rate);
        if(NULL == self->stream) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
    }
    return 0;
}

static void PySDL_AudioStream_Type_dealloc(PySDL_AudioStream *self) {
    PySDL_RegistryRemove(&_src_streams, (PyObject *)self);
    if(NULL != self->stream) {
        SDL_FreeAudioStream(self->stream);
        self->stream = NULL;
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static SDL_AudioStream * _stream(PySDL_AudioStream *self) {
    if(NULL == self->stream) {
        PyErr_SetString(pysdl_Error, "AudioStream is not initialized (or audio shut down since)");
        return NULL;
    }
    return self->stream;
}

static PyObject * PySDL_AudioStream_Put(PySDL_AudioStream *self, PyObject *arg) {
    SDL_AudioStream *stream = _stream(self);
    if(NULL == stream) {
        return NULL;
    }

    Py_buffer buffer;
    if(0 > PyObject_GetBuffer(arg, &buffer, PyBUF_SIMPLE)) {
        return NULL;
    }
    int rc = SDL_AudioStreamPut(stream, buffer.buf, (int)buffer.len);
    PyBuffer_Release(&buffer);
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_AudioStream_Get(PySDL_AudioStream *self, PyObject *arg) {
    SDL_AudioStream *stream = _stream(self);
    long want = PyLong_AsLong(arg);
    if(NULL == stream || (-1 == want && PyErr_Occurred())) {
        return NULL;
    }
    if(want < 0) {
        PyErr_SetString(PyExc_ValueError, "length must be >= 0");
        return NULL;
    }

    PyObject *out = PyBytes_FromStringAndSize(NULL, want);
    if(NULL == out) {
        return NULL;
    }
    int got = SDL_AudioStreamGet(stream, PyBytes_AS_STRING(out), (int)want);
    if(0 > got) {
        Py_DECREF(out);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    if(got != want && 0 > _PyBytes_Resize(&out, got)) {
        return NULL;
    }
    return out;
}

static PyObject * PySDL_AudioStream_Available(PySDL_AudioStream *self, PyObject *ign) {
    SDL_AudioStream *stream = _stream(self);
    return stream ? PyLong_FromLong(SDL_AudioStreamAvailable(stream)) : NULL;
}

static PyObject * PySDL_AudioStream_Flush(PySDL_AudioStream *self, PyObject *ign) {
    SDL_AudioStream *stream = _stream(self);
    if(NULL == stream) {
        return NULL;
    }
    if(0 > SDL_AudioStreamFlush(stream)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_AudioStream_Clear(PySDL_AudioStream *self, PyObject *ign) {
    SDL_AudioStream *stream = _stream(self);
    if(NULL == stream) {
        return NULL;
    }
    SDL_AudioStreamClear(stream);
    Py_RETURN_NONE;
}
