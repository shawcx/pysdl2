#include "pysdl.h"

#ifdef PYSDL_HAVE_MIXER

// SDL_mixer: the SDL2.Chunk (sample) and SDL2.Music types plus the Mix_*
// module functions (registered in PyInit_SDL2 via
// PyModule_AddFunctions(module, pysdl_mixer_methods)). Built only when setup.py
// finds SDL2_mixer. SDL functions whose first argument is a chunk / music become
// methods (Mix_VolumeChunk -> Chunk.Volume, Mix_PlayMusic -> Music.Play);
// everything else keeps the Mix_ prefix, as IMG_ / TTF_ do.
//
// GIL rule: SDL_mixer runs its channel-finished / music-finished / post-mix /
// music-hook / effect callbacks on the audio thread *with the audio device
// locked*, and those take the GIL. So every Mix_* call that can lock the
// device runs with the GIL released (UNLOCKED below) - in practice almost all
// of them - or a callback firing at the same moment deadlocks against us.
// Nothing inside an UNLOCKED block may touch a Python object.
//
// Lifetimes:
// - A chunk / music that is playing is kept alive by the binding (one
//   reference per channel, one for the current music), so dropping the last
//   Python reference doesn't cut the sound off. The reference is replaced when
//   the channel is reused and released when audio is fully closed.
// - Music streams from its source for its whole life, so bytes-backed Music
//   pins the buffer (like Font). Mix_QuickLoad_RAW chunks pin theirs.
// - Mix_Quit may unload codec libraries, so Music from before the last
//   Mix_Quit (an older session) raises on use and is never freed (leaked, like
//   Font after TTF_Quit).
// - Mix_QuickLoad_WAV is not wrapped: it takes no length and trusts the WAV
//   header, so a short buffer reads out of bounds. SDL2.Chunk(bytes) is the
//   safe equivalent.
//
// Channel numbers are checked here, not left to SDL_mixer (see "channel
// arguments" below): with audio closed there are no channels.

#define UNLOCKED(stmt) do { Py_BEGIN_ALLOW_THREADS stmt; Py_END_ALLOW_THREADS } while(0)

static unsigned _session = 1;          // advances on every Mix_Quit
static PyObject *_channel_chunks;      // list: channel -> Chunk playing (or last played) there
static PyObject *_playing_music;       // Music last started with Play / FadeIn

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, Mix_GetError());
    return NULL;
}

static int _int_arg(PyObject *arg, int *out) {
    long value = PyLong_AsLong(arg);
    if(-1 == value && PyErr_Occurred()) {
        return 0;
    }
    *out = (int)value;
    return 1;
}

//=========================================================
// channel arguments
//=========================================================

// SDL_mixer indexes its channel array after checking most channel numbers
// only against the channel count (Mix_Volume, Mix_HaltChannel, Mix_Pause,
// Mix_Playing, Mix_ExpireChannel, ...: -5 reads or writes before the array);
// Mix_GroupChannel also accepts the count itself; Mix_PlayChannel returns a
// channel past the end as if it had played there; Mix_Volume(-1) divides by
// the count; and Mix_CloseAudio frees the array but keeps the count, so after
// it every channel call reads freed memory. So the binding checks channels
// itself, and calls that would name a channel that doesn't exist return what
// SDL_mixer returns for one past the end, without calling it.

// The channels that exist now: none while audio is closed. Neither call takes
// the audio lock.
static int _num_channels(void) {
    return Mix_QuerySpec(NULL, NULL, NULL) ? Mix_AllocateChannels(-1) : 0;
}

// True if SDL_mixer must not see `which`: neither an existing channel nor -1
// ("every channel") while there is at least one channel.
static int _no_channel(int which) {
    int count = _num_channels();
    return (-1 == which) ? 0 == count : (which < 0 || which >= count);
}

// Mix_Paused takes any negative channel as "every channel".
static int _no_channel_paused(int which) {
    return _no_channel(which < 0 ? -1 : which);
}

// For the group (tag) calls, which walk every channel.
static int _no_channels(int tag) {
    return 0 == _num_channels();
}

// Mix_ReserveChannels: SDL_mixer < 2.6 stores a negative count, and the next
// play on channel -1 then reads before the channel array.
static int _reserve_channels(int num) {
    return Mix_ReserveChannels(num < 0 ? 0 : num);
}

// Effects take an existing channel or MIX_CHANNEL_POST. SDL_mixer checks that
// itself, but against the stale count after Mix_CloseAudio, and the positional
// effects (Mix_SetPanning, ...) first grow a table to the channel number and
// take any negative one as MIX_CHANNEL_POST. Sets the error SDL_mixer would.
static int _effect_channel(int channel) {
    if(MIX_CHANNEL_POST != channel && (channel < 0 || channel >= _num_channels())) {
        PyErr_SetString(pysdl_Error, "Invalid channel number");
        return 0;
    }
    return 1;
}

// The positional effects also read the device format, which SDL_mixer leaves
// unset while audio is closed.
static int _position_channel(int channel) {
    if(!Mix_QuerySpec(NULL, NULL, NULL)) {
        PyErr_SetString(pysdl_Error, "audio is not open (call SDL2.Mix_OpenAudio)");
        return 0;
    }
    return _effect_channel(channel);
}

// Mix_PlayChannel / Mix_FadeInChannel: `which` must exist, or be -1 with audio
// open. Sets SDL2.error and returns 0 otherwise.
static int _play_channel(int which) {
    if(!Mix_QuerySpec(NULL, NULL, NULL)) {
        PyErr_SetString(pysdl_Error, "audio is not open (call SDL2.Mix_OpenAudio)");
        return 0;
    }
    if(-1 != which && (which < 0 || which >= Mix_AllocateChannels(-1))) {
        PyErr_Format(pysdl_Error, "Invalid channel number %d", which);
        return 0;
    }
    return 1;
}

// The channel Mix_PlayChannel(-1, ...) picked does not exist when fewer
// channels are left than Mix_ReserveChannels reserved: SDL_mixer then returns
// the reserved count without playing anything.
static int _played_on(int used) {
    if(used >= Mix_AllocateChannels(-1)) {
        PyErr_SetString(pysdl_Error, "No free channels available");
        return 0;
    }
    return 1;
}

//=========================================================
// keeping playing objects alive
//=========================================================

static int _remember_chunk(int channel, PyObject *chunk) {
    if(channel < 0) {
        return 0;
    }
    if(NULL == _channel_chunks && NULL == (_channel_chunks = PyList_New(0))) {
        return -1;
    }
    while(PyList_GET_SIZE(_channel_chunks) <= channel) {
        if(0 > PyList_Append(_channel_chunks, Py_None)) {
            return -1;
        }
    }
    return PyList_SetItem(_channel_chunks, channel, Py_NewRef(chunk));
}

// Channels beyond `count` no longer exist (AllocateChannels shrank, or audio
// closed with count 0): SDL halted them, so their chunks can go.
static void _forget_chunks_from(int count) {
    if(NULL != _channel_chunks && PyList_GET_SIZE(_channel_chunks) > count) {
        PyList_SetSlice(_channel_chunks, count, PY_SSIZE_T_MAX, NULL);
    }
}

//=========================================================
// Chunk
//=========================================================

static Mix_Chunk * _chunk(PySDL_Chunk *self) {
    if(NULL == self->chunk) {
        PyErr_SetString(pysdl_Error, "Chunk is not loaded");
    }
    return self->chunk;
}

static void _free_chunk(PySDL_Chunk *self) {
    if(NULL != self->chunk) {
        Mix_Chunk *chunk = self->chunk;
        self->chunk = NULL;
        UNLOCKED(Mix_FreeChunk(chunk));  // halts any channel playing it
    }
    if(NULL != self->data.obj) {
        PyBuffer_Release(&self->data);
        self->data.obj = NULL;
    }
}

// SDL2.Chunk(src): a sample decoded into the open device's format; `src` is a
// path or the file's bytes (any format SDL_mixer's chunk decoders know).
static int PySDL_Chunk_Type_init(PySDL_Chunk *self, PyObject *args, PyObject *kwds) {
    PyObject *src = Py_None;
    static char *kwlist[] = {"src", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|O", kwlist, &src)) {
        return -1;
    }
    _free_chunk(self);
    if(src == Py_None) {
        return 0;  // internal allocation
    }

    Py_buffer view;
    SDL_RWops *rw = PySDL_RWFromObject(src, &view);
    if(NULL == rw) {
        return -1;
    }
    Mix_Chunk *chunk;
    UNLOCKED(chunk = Mix_LoadWAV_RW(rw, 1));  // decodes (copies) the data
    PyBuffer_Release(&view);
    if(NULL == chunk) {
        _raise();
        return -1;
    }
    self->chunk = chunk;
    return 0;
}

static void PySDL_Chunk_Type_dealloc(PySDL_Chunk *self) {
    _free_chunk(self);
    Py_TYPE(self)->tp_free((PyObject *)self);
}

// Volume(volume=-1) -> previous volume (0..MIX_MAX_VOLUME); -1 only queries.
static PyObject * PySDL_Chunk_Volume(PySDL_Chunk *self, PyObject *args) {
    int volume = -1;
    Mix_Chunk *chunk = _chunk(self);
    if(NULL == chunk || !PyArg_ParseTuple(args, "|i", &volume)) {
        return NULL;
    }
    int previous;
    UNLOCKED(previous = Mix_VolumeChunk(chunk, volume));
    return PyLong_FromLong(previous);
}

static PyObject * PySDL_Chunk_Free(PySDL_Chunk *self, PyObject *ign) {
    _free_chunk(self);
    Py_RETURN_NONE;
}

static PyMethodDef PySDL_Chunk_methods[] = {
    { "Volume", (PyCFunction)PySDL_Chunk_Volume, METH_VARARGS,
      "Volume($self, volume=-1, /)\n--\n\n"
      "Set the chunk's volume and return the previous one.\n"
      "\n"
      "volume runs from 0 to SDL2.MIX_MAX_VOLUME; -1 only queries." },
    { "Free",   (PyCFunction)PySDL_Chunk_Free,   METH_NOARGS,
      "Free($self, /)\n--\n\n"
      "Free the sample now, halting any channel playing it.\n"
      "\n"
      "Safe to call more than once; the Chunk then raises on use. A buffer\n"
      "pinned by Mix_QuickLoad_RAW() is released." },
    { NULL }
};

PyTypeObject PySDL_Chunk_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Chunk",
    .tp_basicsize = sizeof(PySDL_Chunk),
    .tp_dealloc   = (destructor)PySDL_Chunk_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Chunk(src)\n--\n\n"
                    "A sound sample, decoded into the open audio device's format.\n"
                    "\n"
                    "src is a path (str or os.PathLike) or the file's bytes, in any\n"
                    "format a chunk decoder handles (Mix_GetChunkDecoder()). The samples\n"
                    "are copied, so nothing stays pinned. Audio must be open\n"
                    "(Mix_OpenAudio()). Mix_QuickLoad_RAW() also returns a Chunk.\n"
                    "\n"
                    "While a Chunk plays, the binding holds a reference to it until its\n"
                    "channel is reused or audio is fully closed, so a temporary passed\n"
                    "to Mix_PlayChannel() plays to the end. Free(), or dropping the last\n"
                    "reference, frees the sample.",
    .tp_methods   = PySDL_Chunk_methods,
    .tp_init      = (initproc)PySDL_Chunk_Type_init,
    .tp_new       = PyType_GenericNew
};

static PySDL_Chunk * _chunk_arg(PyObject *obj) {
    if(!PyObject_TypeCheck(obj, &PySDL_Chunk_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Chunk");
        return NULL;
    }
    return _chunk((PySDL_Chunk *)obj) ? (PySDL_Chunk *)obj : NULL;
}

// Mix_QuickLoad_RAW(data) -> Chunk playing `data` in place: raw samples already
// in the device's format. The buffer is pinned for the Chunk's lifetime.
static PyObject * PySDL_Mix_QuickLoad_RAW(PyObject *self, PyObject *arg) {
    PySDL_Chunk *wrapper = (PySDL_Chunk *)PySDL_New(&PySDL_Chunk_Type);
    if(NULL == wrapper) {
        return NULL;
    }
    if(0 > PyObject_GetBuffer(arg, &wrapper->data, PyBUF_SIMPLE)) {
        wrapper->data.obj = NULL;
        Py_DECREF(wrapper);
        return NULL;
    }
    if(wrapper->data.len > (Py_ssize_t)0xFFFFFFFF) {
        Py_DECREF(wrapper);
        PyErr_SetString(PyExc_OverflowError, "sample data too large");
        return NULL;
    }
    Mix_Chunk *chunk;
    Uint8 *mem = wrapper->data.buf;
    Uint32 len = (Uint32)wrapper->data.len;
    UNLOCKED(chunk = Mix_QuickLoad_RAW(mem, len));
    if(NULL == chunk) {
        Py_DECREF(wrapper);  // releases the pinned buffer
        return _raise();
    }
    wrapper->chunk = chunk;
    return (PyObject *)wrapper;
}

//=========================================================
// Music
//=========================================================

static int _music_alive(PySDL_Music *self) {
    return NULL != self->music && self->session == _session;
}

static Mix_Music * _music(PySDL_Music *self) {
    if(NULL == self->music) {
        PyErr_SetString(pysdl_Error, "Music is not loaded");
        return NULL;
    }
    if(self->session != _session) {
        PyErr_SetString(pysdl_Error, "Music is no longer valid: SDL2.Mix_Quit() was called");
        return NULL;
    }
    return self->music;
}

static void _free_music(PySDL_Music *self) {
    if(_music_alive(self)) {
        Mix_Music *music = self->music;
        self->music = NULL;
        UNLOCKED(Mix_FreeMusic(music));  // halts it if playing; closes its RWops
    } else if(NULL != self->music) {
        // From before a Mix_Quit: its decoder may be gone, so leak it - and
        // keep the buffer pinned, since the leaked music still points into it.
        self->music = NULL;
        self->data.obj = NULL;
    }
    if(NULL != self->data.obj) {
        PyBuffer_Release(&self->data);
        self->data.obj = NULL;
    }
}

// SDL2.Music(src, type=MUS_NONE): `src` is a path or the file's bytes (pinned:
// music is decoded as it plays). `type` forces a decoder (MUS_OGG, ...);
// MUS_NONE detects it, from the file extension too for a path.
static int PySDL_Music_Type_init(PySDL_Music *self, PyObject *args, PyObject *kwds) {
    PyObject *src = Py_None;
    int type = MUS_NONE;
    static char *kwlist[] = {"src", "type", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|Oi", kwlist, &src, &type)) {
        return -1;
    }
    _free_music(self);
    self->session = _session;
    if(src == Py_None) {
        return 0;
    }

    Mix_Music *music;
    if(MUS_NONE == type && PyUnicode_Check(src)) {
        const char *path = PyUnicode_AsUTF8(src);
        if(NULL == path) {
            return -1;
        }
        UNLOCKED(music = Mix_LoadMUS(path));
    } else {
        SDL_RWops *rw = PySDL_RWFromObject(src, &self->data);
        if(NULL == rw) {
            return -1;
        }
        UNLOCKED(music = Mix_LoadMUSType_RW(rw, (Mix_MusicType)type, 1));
    }
    if(NULL == music) {
        if(NULL != self->data.obj) {
            PyBuffer_Release(&self->data);
            self->data.obj = NULL;
        }
        _raise();
        return -1;
    }
    self->music = music;
    return 0;
}

static void PySDL_Music_Type_dealloc(PySDL_Music *self) {
    _free_music(self);
    Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject * PySDL_Music_Free(PySDL_Music *self, PyObject *ign) {
    _free_music(self);
    Py_RETURN_NONE;
}

// Play(loops=0): -1 loops forever. Replaces whatever music is playing.
static PyObject * PySDL_Music_Play(PySDL_Music *self, PyObject *args) {
    int loops = 0;
    Mix_Music *music = _music(self);
    if(NULL == music || !PyArg_ParseTuple(args, "|i", &loops)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_PlayMusic(music, loops));
    if(0 > rc) {
        return _raise();
    }
    Py_XSETREF(_playing_music, Py_NewRef((PyObject *)self));
    Py_RETURN_NONE;
}

// FadeIn(ms, loops=0, position=0.0): fade in over `ms`, starting at `position`
// seconds (Mix_FadeInMusicPos).
static PyObject * PySDL_Music_FadeIn(PySDL_Music *self, PyObject *args, PyObject *kwds) {
    int ms, loops = 0;
    double position = 0.0;
    static char *kwlist[] = {"ms", "loops", "position", NULL};
    Mix_Music *music = _music(self);
    if(NULL == music || !PyArg_ParseTupleAndKeywords(args, kwds, "i|id", kwlist, &ms, &loops, &position)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_FadeInMusicPos(music, loops, ms, position));
    if(0 > rc) {
        return _raise();
    }
    Py_XSETREF(_playing_music, Py_NewRef((PyObject *)self));
    Py_RETURN_NONE;
}

static PyObject * PySDL_Music_GetType(PySDL_Music *self, PyObject *ign) {
    Mix_Music *music = _music(self);
    if(NULL == music) return NULL;
    Mix_MusicType type;
    UNLOCKED(type = Mix_GetMusicType(music));
    return PyLong_FromLong(type);
}

#if SDL_MIXER_VERSION_ATLEAST(2,6,0)
#define MUSIC_STR(NAME, CALL) \
    static PyObject * PySDL_Music_##NAME(PySDL_Music *self, PyObject *ign) { \
        Mix_Music *music = _music(self); \
        if(NULL == music) return NULL; \
        const char *text; \
        UNLOCKED(text = CALL(music)); \
        return PyUnicode_FromString(text ? text : ""); \
    }

MUSIC_STR(GetTitle,        Mix_GetMusicTitle)
MUSIC_STR(GetTitleTag,     Mix_GetMusicTitleTag)
MUSIC_STR(GetArtistTag,    Mix_GetMusicArtistTag)
MUSIC_STR(GetAlbumTag,     Mix_GetMusicAlbumTag)
MUSIC_STR(GetCopyrightTag, Mix_GetMusicCopyrightTag)

// Times in seconds; -1.0 means unknown / not supported by the format.
#define MUSIC_TIME(NAME, CALL) \
    static PyObject * PySDL_Music_##NAME(PySDL_Music *self, PyObject *ign) { \
        Mix_Music *music = _music(self); \
        if(NULL == music) return NULL; \
        double seconds; \
        UNLOCKED(seconds = CALL(music)); \
        return PyFloat_FromDouble(seconds); \
    }

MUSIC_TIME(Duration,          Mix_MusicDuration)
MUSIC_TIME(GetPosition,       Mix_GetMusicPosition)
MUSIC_TIME(GetLoopStartTime,  Mix_GetMusicLoopStartTime)
MUSIC_TIME(GetLoopEndTime,    Mix_GetMusicLoopEndTime)
MUSIC_TIME(GetLoopLengthTime, Mix_GetMusicLoopLengthTime)

static PyObject * PySDL_Music_GetVolume(PySDL_Music *self, PyObject *ign) {
    Mix_Music *music = _music(self);
    if(NULL == music) return NULL;
    int volume;
    UNLOCKED(volume = Mix_GetMusicVolume(music));
    return PyLong_FromLong(volume);
}
#endif

#if SDL_MIXER_VERSION_ATLEAST(2,8,0)
static PyObject * PySDL_Music_StartTrack(PySDL_Music *self, PyObject *arg) {
    int track;
    Mix_Music *music = _music(self);
    if(NULL == music || !_int_arg(arg, &track)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_StartTrack(music, track));
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Music_GetNumTracks(PySDL_Music *self, PyObject *ign) {
    Mix_Music *music = _music(self);
    if(NULL == music) return NULL;
    int count;
    UNLOCKED(count = Mix_GetNumTracks(music));
    return PyLong_FromLong(count);
}
#endif

static PyMethodDef PySDL_Music_methods[] = {
    { "Free",    (PyCFunction)PySDL_Music_Free,    METH_NOARGS,
      "Free($self, /)\n--\n\n"
      "Free the music now, halting it if it is playing.\n"
      "\n"
      "Safe to call more than once; the Music then raises on use. A pinned\n"
      "buffer is released, except for Music from before Mix_Quit(), which\n"
      "is leaked together with its buffer." },
    { "Play",    (PyCFunction)PySDL_Music_Play,    METH_VARARGS,
      "Play($self, loops=0, /)\n--\n\n"
      "Start playing this music, replacing any music already playing.\n"
      "\n"
      "loops 0 plays it once; -1 loops forever. If the current music is\n"
      "fading out, this waits (GIL released) for the fade to finish." },
    { "FadeIn",  (PyCFunction)PySDL_Music_FadeIn,  METH_VARARGS | METH_KEYWORDS,
      "FadeIn($self, ms, loops=0, position=0.0)\n--\n\n"
      "Start playing this music, fading in over ms milliseconds.\n"
      "\n"
      "position is where to start, in seconds (Mix_FadeInMusicPos). loops\n"
      "and the replacing of current music work as in Play()." },
    { "GetType", (PyCFunction)PySDL_Music_GetType, METH_NOARGS,
      "GetType($self, /)\n--\n\n"
      "Return the music's decoder type, an SDL2.MUS_* value." },
#if SDL_MIXER_VERSION_ATLEAST(2,6,0)
    { "GetTitle",          (PyCFunction)PySDL_Music_GetTitle,          METH_NOARGS,
      "GetTitle($self, /)\n--\n\n"
      "Return the title tag, else the file name, else ''.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetTitleTag",       (PyCFunction)PySDL_Music_GetTitleTag,       METH_NOARGS,
      "GetTitleTag($self, /)\n--\n\n"
      "Return the title tag, or '' if there is none.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetArtistTag",      (PyCFunction)PySDL_Music_GetArtistTag,      METH_NOARGS,
      "GetArtistTag($self, /)\n--\n\n"
      "Return the artist tag, or '' if there is none.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetAlbumTag",       (PyCFunction)PySDL_Music_GetAlbumTag,       METH_NOARGS,
      "GetAlbumTag($self, /)\n--\n\n"
      "Return the album tag, or '' if there is none.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetCopyrightTag",   (PyCFunction)PySDL_Music_GetCopyrightTag,   METH_NOARGS,
      "GetCopyrightTag($self, /)\n--\n\n"
      "Return the copyright tag, or '' if there is none.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "Duration",          (PyCFunction)PySDL_Music_Duration,          METH_NOARGS,
      "Duration($self, /)\n--\n\n"
      "Return the music's length in seconds, or -1.0 if unknown.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetPosition",       (PyCFunction)PySDL_Music_GetPosition,       METH_NOARGS,
      "GetPosition($self, /)\n--\n\n"
      "Return the playback position in seconds, or -1.0 if unsupported.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetLoopStartTime",  (PyCFunction)PySDL_Music_GetLoopStartTime,  METH_NOARGS,
      "GetLoopStartTime($self, /)\n--\n\n"
      "Return the loop start in seconds, or -1.0 if there is no loop.\n"
      "\n"
      "-1.0 also means the format does not report loop points.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetLoopEndTime",    (PyCFunction)PySDL_Music_GetLoopEndTime,    METH_NOARGS,
      "GetLoopEndTime($self, /)\n--\n\n"
      "Return the loop end in seconds, or -1.0 if there is no loop.\n"
      "\n"
      "-1.0 also means the format does not report loop points.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetLoopLengthTime", (PyCFunction)PySDL_Music_GetLoopLengthTime, METH_NOARGS,
      "GetLoopLengthTime($self, /)\n--\n\n"
      "Return the loop length in seconds, or -1.0 if there is no loop.\n"
      "\n"
      "-1.0 also means the format does not report loop points.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "GetVolume",         (PyCFunction)PySDL_Music_GetVolume,         METH_NOARGS,
      "GetVolume($self, /)\n--\n\n"
      "Return this music's volume, 0 to SDL2.MIX_MAX_VOLUME.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
#endif
#if SDL_MIXER_VERSION_ATLEAST(2,8,0)
    { "StartTrack",   (PyCFunction)PySDL_Music_StartTrack,   METH_O,
      "StartTrack($self, track, /)\n--\n\n"
      "Start playing track number track (0 is the first) of this music.\n"
      "\n"
      "Only GME formats have tracks.\n"
      "\n"
      "Requires SDL_mixer >= 2.8.0." },
    { "GetNumTracks", (PyCFunction)PySDL_Music_GetNumTracks, METH_NOARGS,
      "GetNumTracks($self, /)\n--\n\n"
      "Return the number of tracks, or -1 if the format has none.\n"
      "\n"
      "Only GME formats have tracks.\n"
      "\n"
      "Requires SDL_mixer >= 2.8.0." },
#endif
    { NULL }
};

PyTypeObject PySDL_Music_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Music",
    .tp_basicsize = sizeof(PySDL_Music),
    .tp_dealloc   = (destructor)PySDL_Music_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Music(src, type=SDL2.MUS_NONE)\n--\n\n"
                    "Music for SDL_mixer's single music stream, decoded as it plays.\n"
                    "\n"
                    "src is a path (str or os.PathLike) or the file's bytes. Music reads\n"
                    "its source for its whole life, so bytes are pinned until the Music\n"
                    "is freed. type forces a decoder (SDL2.MUS_OGG, ...); SDL2.MUS_NONE\n"
                    "detects it from the data and, for a str path, the file extension.\n"
                    "\n"
                    "Play() and FadeIn() make the binding hold a reference until other\n"
                    "music starts or audio is fully closed. Free(), or dropping the last\n"
                    "reference, frees it (halting it if it plays). Mix_Quit() may unload\n"
                    "its decoder, so Music loaded before a Mix_Quit() raises on every use\n"
                    "and is leaked rather than freed.",
    .tp_methods   = PySDL_Music_methods,
    .tp_init      = (initproc)PySDL_Music_Type_init,
    .tp_new       = PyType_GenericNew
};

//=========================================================
// init / device
//=========================================================

// Mix_Init(flags=0) -> the decoder flags now loaded; raises if any requested
// one could not be (0 just queries).
static PyObject * PySDL_Mix_Init(PyObject *self, PyObject *args) {
    int flags = 0;
    if(!PyArg_ParseTuple(args, "|i", &flags)) {
        return NULL;
    }
    int got;
    UNLOCKED(got = Mix_Init(flags));
    if((got & flags) != flags) {
        return _raise();
    }
    return PyLong_FromLong(got);
}

// Unloads decoder libraries: Music loaded before this becomes invalid.
static PyObject * PySDL_Mix_Quit(PyObject *self, PyObject *ign) {
    UNLOCKED(Mix_Quit());
    ++_session;
    Py_RETURN_NONE;
}

static PyObject * PySDL_Mix_Linked_Version(PyObject *self, PyObject *ign) {
    const SDL_version *v = Mix_Linked_Version();
    return Py_BuildValue("(iii)", v->major, v->minor, v->patch);
}

// Mix_OpenAudio(frequency=MIX_DEFAULT_FREQUENCY, format=MIX_DEFAULT_FORMAT,
//               channels=2, chunksize=2048, device=None, allowed_changes=0)
static PyObject * PySDL_Mix_OpenAudio(PyObject *self, PyObject *args, PyObject *kwds) {
    int frequency = MIX_DEFAULT_FREQUENCY, channels = MIX_DEFAULT_CHANNELS, chunksize = 2048;
    int allowed_changes = 0;
    unsigned int format = MIX_DEFAULT_FORMAT;
    const char *device = NULL;
    static char *kwlist[] = {"frequency", "format", "channels", "chunksize", "device", "allowed_changes", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|iIiizi", kwlist,
        &frequency, &format, &channels, &chunksize, &device, &allowed_changes)) {
        return NULL;
    }
    int rc;
#if SDL_MIXER_VERSION_ATLEAST(2,0,2)
    UNLOCKED(rc = Mix_OpenAudioDevice(frequency, (Uint16)format, channels, chunksize, device, allowed_changes));
#else
    UNLOCKED(rc = Mix_OpenAudio(frequency, (Uint16)format, channels, chunksize));
#endif
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

// Opens are counted; once the last one closes, playing objects are released.
static PyObject * PySDL_Mix_CloseAudio(PyObject *self, PyObject *ign) {
    int still_open;
    UNLOCKED(Mix_CloseAudio(); still_open = Mix_QuerySpec(NULL, NULL, NULL));
    if(!still_open) {
        _forget_chunks_from(0);
        Py_CLEAR(_playing_music);
    }
    Py_RETURN_NONE;
}

// -> (frequency, format, channels) of the open device
static PyObject * PySDL_Mix_QuerySpec(PyObject *self, PyObject *ign) {
    int frequency = 0, channels = 0;
    Uint16 format = 0;
    int opened;
    UNLOCKED(opened = Mix_QuerySpec(&frequency, &format, &channels));
    if(0 == opened) {
        PyErr_SetString(pysdl_Error, "audio is not open (call SDL2.Mix_OpenAudio)");
        return NULL;
    }
    return Py_BuildValue("(iii)", frequency, format, channels);
}

#if SDL_MIXER_VERSION_ATLEAST(2,8,0)
static PyObject * PySDL_Mix_PauseAudio(PyObject *self, PyObject *arg) {
    int pause = PyObject_IsTrue(arg);
    if(-1 == pause) {
        return NULL;
    }
    UNLOCKED(Mix_PauseAudio(pause));
    Py_RETURN_NONE;
}
#endif

// Mix_AllocateChannels(count=-1) -> the number of channels (-1 only queries).
static PyObject * PySDL_Mix_AllocateChannels(PyObject *self, PyObject *args) {
    int count = -1;
    if(!PyArg_ParseTuple(args, "|i", &count)) {
        return NULL;
    }
    if(!Mix_QuerySpec(NULL, NULL, NULL)) {
        // No channels; and after Mix_CloseAudio SDL_mixer would halt the
        // channels of its freed array. Mix_OpenAudio sets 8 channels anyway.
        if(count < 0) {
            return PyLong_FromLong(0);
        }
        PyErr_SetString(pysdl_Error, "audio is not open (call SDL2.Mix_OpenAudio)");
        return NULL;
    }
    int now;
    UNLOCKED(now = Mix_AllocateChannels(count));
    _forget_chunks_from(now);
    return PyLong_FromLong(now);
}

//=========================================================
// decoders / sound fonts / misc
//=========================================================

#define DECODER_FUNCS(KIND) \
    static PyObject * PySDL_Mix_GetNum##KIND##Decoders(PyObject *self, PyObject *ign) { \
        return PyLong_FromLong(Mix_GetNum##KIND##Decoders()); \
    } \
    static PyObject * PySDL_Mix_Get##KIND##Decoder(PyObject *self, PyObject *arg) { \
        int index; \
        if(!_int_arg(arg, &index)) return NULL; \
        const char *name = Mix_Get##KIND##Decoder(index); \
        if(NULL == name) Py_RETURN_NONE; \
        return PyUnicode_FromString(name); \
    }

DECODER_FUNCS(Chunk)
DECODER_FUNCS(Music)

#if SDL_MIXER_VERSION_ATLEAST(2,0,2)
static PyObject * PySDL_Mix_HasChunkDecoder(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    return name ? PyBool_FromLong(Mix_HasChunkDecoder(name)) : NULL;
}
#endif

#if SDL_MIXER_VERSION_ATLEAST(2,6,0)
static PyObject * PySDL_Mix_HasMusicDecoder(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    return name ? PyBool_FromLong(Mix_HasMusicDecoder(name)) : NULL;
}
#endif

// Mix_SetSoundFonts(paths): a ';'-separated list for MIDI, or None to reset.
static PyObject * PySDL_Mix_SetSoundFonts(PyObject *self, PyObject *arg) {
    const char *paths = NULL;
    if(arg != Py_None && NULL == (paths = PyUnicode_AsUTF8(arg))) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_SetSoundFonts(paths));
    if(!ok) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Mix_GetSoundFonts(PyObject *self, PyObject *ign) {
    const char *paths = Mix_GetSoundFonts();
    if(NULL == paths) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(paths);
}

static int SDLCALL _c_each_soundfont(const char *path, void *data) {
    // Synchronous, on the calling thread, which holds the GIL.
    PyObject *result = PyObject_CallFunction((PyObject *)data, "s", path);
    if(NULL == result) {
        return 1;  // stop; the exception propagates
    }
    int stop = PyObject_IsTrue(result);
    Py_DECREF(result);
    return stop != 0;  // -1 (error) also stops
}

// Mix_EachSoundFont(callback): callback(path) for each sound font until it
// returns true; -> whether it ever did.
static PyObject * PySDL_Mix_EachSoundFont(PyObject *self, PyObject *arg) {
    if(!PyCallable_Check(arg)) {
        PyErr_SetString(PyExc_TypeError, "expected a callable");
        return NULL;
    }
    int found = Mix_EachSoundFont(_c_each_soundfont, arg);
    if(PyErr_Occurred()) {
        return NULL;
    }
    return PyBool_FromLong(found);
}

#if SDL_MIXER_VERSION_ATLEAST(2,6,0)
static PyObject * PySDL_Mix_SetTimidityCfg(PyObject *self, PyObject *arg) {
    const char *path = PyUnicode_AsUTF8(arg);
    if(NULL == path) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_SetTimidityCfg(path));
    if(!ok) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Mix_GetTimidityCfg(PyObject *self, PyObject *ign) {
    const char *path = Mix_GetTimidityCfg();
    if(NULL == path) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(path);
}
#endif

// Mix_SetMusicCMD(command): play music through an external command, or None.
static PyObject * PySDL_Mix_SetMusicCMD(PyObject *self, PyObject *arg) {
    const char *command = NULL;
    if(arg != Py_None && NULL == (command = PyUnicode_AsUTF8(arg))) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_SetMusicCMD(command));
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Mix_SetSynchroValue(PyObject *self, PyObject *arg) {
    int value;
    if(!_int_arg(arg, &value)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_SetSynchroValue(value));
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Mix_GetSynchroValue(PyObject *self, PyObject *ign) {
    int value;
    UNLOCKED(value = Mix_GetSynchroValue());
    return PyLong_FromLong(value);
}

//=========================================================
// channels
//=========================================================

// Mix_PlayChannel(channel, chunk, loops=0, ticks=-1) -> the channel used
// (channel -1 picks a free one). ticks limits the play time in ms.
static PyObject * PySDL_Mix_PlayChannel(PyObject *self, PyObject *args, PyObject *kwds) {
    int channel, loops = 0, ticks = -1;
    PyObject *chunk_py;
    static char *kwlist[] = {"channel", "chunk", "loops", "ticks", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "iO|ii", kwlist, &channel, &chunk_py, &loops, &ticks)) {
        return NULL;
    }
    PySDL_Chunk *chunk = _chunk_arg(chunk_py);
    if(NULL == chunk || !_play_channel(channel)) {
        return NULL;
    }
    Mix_Chunk *mc = chunk->chunk;
    int used;
    UNLOCKED(used = Mix_PlayChannelTimed(channel, mc, loops, ticks));
    if(0 > used) {
        return _raise();
    }
    if(!_played_on(used) || 0 > _remember_chunk(used, chunk_py)) {
        return NULL;
    }
    return PyLong_FromLong(used);
}

// Mix_FadeInChannel(channel, chunk, loops, ms, ticks=-1) -> the channel used
static PyObject * PySDL_Mix_FadeInChannel(PyObject *self, PyObject *args, PyObject *kwds) {
    int channel, loops, ms, ticks = -1;
    PyObject *chunk_py;
    static char *kwlist[] = {"channel", "chunk", "loops", "ms", "ticks", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "iOii|i", kwlist, &channel, &chunk_py, &loops, &ms, &ticks)) {
        return NULL;
    }
    PySDL_Chunk *chunk = _chunk_arg(chunk_py);
    if(NULL == chunk || !_play_channel(channel)) {
        return NULL;
    }
    Mix_Chunk *mc = chunk->chunk;
    int used;
    UNLOCKED(used = Mix_FadeInChannelTimed(channel, mc, loops, ms, ticks));
    if(0 > used) {
        return _raise();
    }
    if(!_played_on(used) || 0 > _remember_chunk(used, chunk_py)) {
        return NULL;
    }
    return PyLong_FromLong(used);
}

// Mix_GetChunk(channel) -> the Chunk playing (or last played) there, or None
static PyObject * PySDL_Mix_GetChunk(PyObject *self, PyObject *arg) {
    int channel;
    if(!_int_arg(arg, &channel)) {
        return NULL;
    }
    if(-1 == channel || _no_channel(channel)) {
        Py_RETURN_NONE;
    }
    Mix_Chunk *chunk;
    UNLOCKED(chunk = Mix_GetChunk(channel));
    if(NULL != chunk && NULL != _channel_chunks && channel >= 0 && channel < PyList_GET_SIZE(_channel_chunks)) {
        PyObject *known = PyList_GET_ITEM(_channel_chunks, channel);
        if(known != Py_None && ((PySDL_Chunk *)known)->chunk == chunk) {
            return Py_NewRef(known);
        }
    }
    Py_RETURN_NONE;
}

// Mix_Volume(channel, volume=-1) -> previous volume (channel -1: average of all)
static PyObject * PySDL_Mix_Volume(PyObject *self, PyObject *args) {
    int channel, volume = -1;
    if(!PyArg_ParseTuple(args, "i|i", &channel, &volume)) {
        return NULL;
    }
    if(_no_channel(channel)) {
        return PyLong_FromLong(0);
    }
    int previous;
    UNLOCKED(previous = Mix_Volume(channel, volume));
    return PyLong_FromLong(previous);
}

// One-int-argument channel / group calls returning an int. If SKIP(value),
// the channel doesn't exist: return NONE (what SDL_mixer returns for a
// channel past the end) without calling SDL_mixer.
#define INT_FUNC(NAME, CALL, SKIP, NONE) \
    static PyObject * PySDL_##NAME(PyObject *self, PyObject *arg) { \
        int value; \
        if(!_int_arg(arg, &value)) return NULL; \
        if(SKIP(value)) return PyLong_FromLong(NONE); \
        int result; \
        UNLOCKED(result = CALL(value)); \
        return PyLong_FromLong(result); \
    }

#define NEVER(value) 0

INT_FUNC(Mix_Playing,         Mix_Playing,        _no_channel,         0)
INT_FUNC(Mix_Paused,          Mix_Paused,         _no_channel_paused,  0)
INT_FUNC(Mix_FadingChannel,   Mix_FadingChannel,  _no_channel,         MIX_NO_FADING)
INT_FUNC(Mix_ReserveChannels, _reserve_channels,  NEVER,               0)
INT_FUNC(Mix_GroupAvailable,  Mix_GroupAvailable, _no_channels,        -1)
INT_FUNC(Mix_GroupCount,      Mix_GroupCount,     _no_channels,        0)
INT_FUNC(Mix_GroupOldest,     Mix_GroupOldest,    _no_channels,        -1)
INT_FUNC(Mix_GroupNewer,      Mix_GroupNewer,     _no_channels,        -1)
INT_FUNC(Mix_HaltGroup,       Mix_HaltGroup,      _no_channels,        0)

#define VOID_FUNC(NAME, CALL) \
    static PyObject * PySDL_##NAME(PyObject *self, PyObject *arg) { \
        int value; \
        if(!_int_arg(arg, &value)) return NULL; \
        if(_no_channel(value)) Py_RETURN_NONE; \
        UNLOCKED(CALL(value)); \
        Py_RETURN_NONE; \
    }

VOID_FUNC(Mix_HaltChannel, Mix_HaltChannel)
VOID_FUNC(Mix_Pause,       Mix_Pause)
VOID_FUNC(Mix_Resume,      Mix_Resume)

// Two-int-argument calls returning an int; SKIP / NONE as for INT_FUNC.
#define INT2_FUNC(NAME, CALL, SKIP) \
    static PyObject * PySDL_##NAME(PyObject *self, PyObject *args) { \
        int a, b; \
        if(!PyArg_ParseTuple(args, "ii", &a, &b)) return NULL; \
        if(SKIP(a)) return PyLong_FromLong(0); \
        int result; \
        UNLOCKED(result = CALL(a, b)); \
        return PyLong_FromLong(result); \
    }

INT2_FUNC(Mix_ExpireChannel,  Mix_ExpireChannel,  _no_channel)   // (channel, ticks)
INT2_FUNC(Mix_FadeOutChannel, Mix_FadeOutChannel, _no_channel)   // (channel, ms)
INT2_FUNC(Mix_FadeOutGroup,   Mix_FadeOutGroup,   _no_channels)  // (tag, ms)

static PyObject * PySDL_Mix_GroupChannel(PyObject *self, PyObject *args) {
    int which, tag;
    if(!PyArg_ParseTuple(args, "ii", &which, &tag)) {
        return NULL;
    }
    if(-1 == which || _no_channel(which)) {
        Py_RETURN_FALSE;
    }
    int ok;
    UNLOCKED(ok = Mix_GroupChannel(which, tag));
    return PyBool_FromLong(ok);
}

// -> the number of channels tagged. The range is clipped to the channels that
// exist: SDL_mixer tags one past the end, and loops over the whole range.
static PyObject * PySDL_Mix_GroupChannels(PyObject *self, PyObject *args) {
    int from, to, tag;
    if(!PyArg_ParseTuple(args, "iii", &from, &to, &tag)) {
        return NULL;
    }
    int last = _num_channels() - 1;
    if(from < 0) {
        from = 0;
    }
    if(to > last) {
        to = last;
    }
    if(from > to) {
        return PyLong_FromLong(0);
    }
    int count;
    UNLOCKED(count = Mix_GroupChannels(from, to, tag));
    return PyLong_FromLong(count);
}

//=========================================================
// positional effects
//=========================================================

static PyObject * _effect_result(int ok) {
    if(!ok) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Mix_SetPanning(PyObject *self, PyObject *args) {
    int channel, left, right;
    if(!PyArg_ParseTuple(args, "iii", &channel, &left, &right) || !_position_channel(channel)) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_SetPanning(channel, (Uint8)left, (Uint8)right));
    return _effect_result(ok);
}

// Mix_SetPosition(channel, angle, distance): angle in degrees (0 = front),
// distance 0 (near) .. 255 (far).
static PyObject * PySDL_Mix_SetPosition(PyObject *self, PyObject *args) {
    int channel, angle, distance;
    if(!PyArg_ParseTuple(args, "iii", &channel, &angle, &distance) || !_position_channel(channel)) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_SetPosition(channel, (Sint16)angle, (Uint8)distance));
    return _effect_result(ok);
}

static PyObject * PySDL_Mix_SetDistance(PyObject *self, PyObject *args) {
    int channel, distance;
    if(!PyArg_ParseTuple(args, "ii", &channel, &distance) || !_position_channel(channel)) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_SetDistance(channel, (Uint8)distance));
    return _effect_result(ok);
}

static PyObject * PySDL_Mix_SetReverseStereo(PyObject *self, PyObject *args) {
    int channel, flip;
    if(!PyArg_ParseTuple(args, "ip", &channel, &flip) || !_position_channel(channel)) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_SetReverseStereo(channel, flip));
    return _effect_result(ok);
}

//=========================================================
// music (global)
//=========================================================

static PyObject * PySDL_Mix_VolumeMusic(PyObject *self, PyObject *args) {
    int volume = -1;
    if(!PyArg_ParseTuple(args, "|i", &volume)) {
        return NULL;
    }
    int previous;
    UNLOCKED(previous = Mix_VolumeMusic(volume));
    return PyLong_FromLong(previous);
}

#if SDL_MIXER_VERSION_ATLEAST(2,6,0)
static PyObject * PySDL_Mix_MasterVolume(PyObject *self, PyObject *args) {
    int volume = -1;
    if(!PyArg_ParseTuple(args, "|i", &volume)) {
        return NULL;
    }
    int previous;
    UNLOCKED(previous = Mix_MasterVolume(volume));
    return PyLong_FromLong(previous);
}

static PyObject * PySDL_Mix_ModMusicJumpToOrder(PyObject *self, PyObject *arg) {
    int order;
    if(!_int_arg(arg, &order)) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_ModMusicJumpToOrder(order));
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}
#endif

#define NOARG_INT_FUNC(NAME, CALL) \
    static PyObject * PySDL_##NAME(PyObject *self, PyObject *ign) { \
        int result; \
        UNLOCKED(result = CALL()); \
        return PyLong_FromLong(result); \
    }

NOARG_INT_FUNC(Mix_HaltMusic,    Mix_HaltMusic)
NOARG_INT_FUNC(Mix_FadingMusic,  Mix_FadingMusic)
NOARG_INT_FUNC(Mix_PausedMusic,  Mix_PausedMusic)
NOARG_INT_FUNC(Mix_PlayingMusic, Mix_PlayingMusic)

#define NOARG_VOID_FUNC(NAME, CALL) \
    static PyObject * PySDL_##NAME(PyObject *self, PyObject *ign) { \
        UNLOCKED(CALL()); \
        Py_RETURN_NONE; \
    }

NOARG_VOID_FUNC(Mix_PauseMusic,  Mix_PauseMusic)
NOARG_VOID_FUNC(Mix_ResumeMusic, Mix_ResumeMusic)
NOARG_VOID_FUNC(Mix_RewindMusic, Mix_RewindMusic)

static PyObject * PySDL_Mix_FadeOutMusic(PyObject *self, PyObject *arg) {
    int ms;
    if(!_int_arg(arg, &ms)) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_FadeOutMusic(ms));
    return PyBool_FromLong(ok);
}

// Mix_SetMusicPosition(position): seconds for most formats (pattern order for MOD)
static PyObject * PySDL_Mix_SetMusicPosition(PyObject *self, PyObject *arg) {
    double position = PyFloat_AsDouble(arg);
    if(-1.0 == position && PyErr_Occurred()) {
        return NULL;
    }
    int rc;
    UNLOCKED(rc = Mix_SetMusicPosition(position));
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

//=========================================================
// callbacks (audio thread)
//=========================================================

static PyObject *_channel_finished;  // callback(channel)
static PyObject *_music_finished;    // callback()
static PyObject *_postmix;           // callback(data: bytes) -> bytes | None
static PyObject *_music_hook;        // callback(nbytes) -> bytes

// Call `slot`'s callable with a reference of our own (it may replace itself).
static PyObject * _call_slot(PyObject *slot, PyObject *args) {
    Py_INCREF(slot);
    PyObject *result = PyObject_CallObject(slot, args);
    Py_DECREF(slot);
    return result;
}

// Copy a callback's bytes result over `stream` when it is exactly `len` long.
static void _copy_back(PyObject *result, Uint8 *stream, int len, const char *who) {
    if(result == Py_None) {
        return;
    }
    if(PyBytes_Check(result) && PyBytes_GET_SIZE(result) == len) {
        SDL_memcpy(stream, PyBytes_AS_STRING(result), (size_t)len);
    } else {
        PyErr_Format(PyExc_ValueError, "%s must return None or bytes of the same length (%d)", who, len);
        PyErr_Print();
    }
}

static void SDLCALL _c_channel_finished(int channel) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    if(NULL != _channel_finished) {
        PyObject *args = Py_BuildValue("(i)", channel);
        PyObject *result = args ? _call_slot(_channel_finished, args) : NULL;
        Py_XDECREF(args);
        if(NULL == result) {
            PyErr_Print();
        }
        Py_XDECREF(result);
    }
    PySDL_ThreadLeave(gil);
}

static void SDLCALL _c_music_finished(void) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    if(NULL != _music_finished) {
        PyObject *result = _call_slot(_music_finished, NULL);
        if(NULL == result) {
            PyErr_Print();
        }
        Py_XDECREF(result);
    }
    PySDL_ThreadLeave(gil);
}

static void SDLCALL _c_postmix(void *udata, Uint8 *stream, int len) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    if(NULL != _postmix) {
        PyObject *args = Py_BuildValue("(y#)", (const char *)stream, (Py_ssize_t)len);
        PyObject *result = args ? _call_slot(_postmix, args) : NULL;
        Py_XDECREF(args);
        if(NULL == result) {
            PyErr_Print();
        } else {
            _copy_back(result, stream, len, "post-mix callback");
            Py_DECREF(result);
        }
    }
    PySDL_ThreadLeave(gil);
}

// The stream arrives pre-filled with silence; a short result leaves the rest silent.
static void SDLCALL _c_music_hook(void *udata, Uint8 *stream, int len) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    if(NULL != _music_hook) {
        PyObject *args = Py_BuildValue("(i)", len);
        PyObject *result = args ? _call_slot(_music_hook, args) : NULL;
        Py_XDECREF(args);
        if(NULL == result) {
            PyErr_Print();
        } else {
            if(PyBytes_Check(result)) {
                Py_ssize_t n = PyBytes_GET_SIZE(result);
                SDL_memcpy(stream, PyBytes_AS_STRING(result), (size_t)(n < len ? n : len));
            } else if(result != Py_None) {
                PyErr_SetString(PyExc_TypeError, "music hook must return bytes");
                PyErr_Print();
            }
            Py_DECREF(result);
        }
    }
    PySDL_ThreadLeave(gil);
}

// Store `arg` (a callable or None) in *slot, then install / remove the C
// trampoline with the GIL released: SDL_mixer takes the audio lock to swap it,
// so once `install` returns no call to the old callable is in flight and it
// can be released.
static PyObject * _set_callback(PyObject **slot, PyObject *arg, void (*install)(int on)) {
    if(arg != Py_None && !PyCallable_Check(arg)) {
        PyErr_SetString(PyExc_TypeError, "expected a callable or None");
        return NULL;
    }
    PyObject *old = *slot;
    *slot = (arg == Py_None) ? NULL : Py_NewRef(arg);
    int on = (NULL != *slot);
    UNLOCKED(install(on));
    Py_XDECREF(old);
    Py_RETURN_NONE;
}

static void _install_channel_finished(int on) { Mix_ChannelFinished(on ? _c_channel_finished : NULL); }
static void _install_music_finished(int on)   { Mix_HookMusicFinished(on ? _c_music_finished : NULL); }
static void _install_postmix(int on)          { Mix_SetPostMix(on ? _c_postmix : NULL, NULL); }
static void _install_music_hook(int on)       { Mix_HookMusic(on ? _c_music_hook : NULL, NULL); }

// Mix_ChannelFinished(callback): callback(channel) when a channel stops
// (on the audio thread, or on the thread that halted it).
static PyObject * PySDL_Mix_ChannelFinished(PyObject *self, PyObject *arg) {
    return _set_callback(&_channel_finished, arg, _install_channel_finished);
}

static PyObject * PySDL_Mix_HookMusicFinished(PyObject *self, PyObject *arg) {
    return _set_callback(&_music_finished, arg, _install_music_finished);
}

// Mix_SetPostMix(callback): callback(data) sees every final mixed buffer and
// may return replacement bytes of the same length.
static PyObject * PySDL_Mix_SetPostMix(PyObject *self, PyObject *arg) {
    return _set_callback(&_postmix, arg, _install_postmix);
}

// Mix_HookMusic(callback): replace music playback with callback(nbytes) ->
// bytes of samples in the device format.
static PyObject * PySDL_Mix_HookMusic(PyObject *self, PyObject *arg) {
    return _set_callback(&_music_hook, arg, _install_music_hook);
}

// The callable installed by Mix_HookMusic, or None.
static PyObject * PySDL_Mix_GetMusicHookData(PyObject *self, PyObject *ign) {
    return Py_NewRef(_music_hook ? _music_hook : Py_None);
}

//=========================================================
// custom effects
//=========================================================

// SDL_mixer can only unregister an effect by its C function, and every Python
// effect shares one. So each channel with Python effects gets a single
// trampoline registration that runs the channel's list (a dict entry:
// channel -> [(effect, done), ...]) in order. SDL_mixer drops a channel's
// effects when it stops playing; the done trampoline then empties the list.
static PyObject *_effects;

static PyObject * _effect_list(int channel, int create) {
    if(NULL == _effects) {
        if(!create || NULL == (_effects = PyDict_New())) {
            return NULL;
        }
    }
    PyObject *key = PyLong_FromLong(channel);
    if(NULL == key) {
        return NULL;
    }
    PyObject *list = PyDict_GetItemWithError(_effects, key);
    if(NULL == list && create && !PyErr_Occurred()) {
        list = PyList_New(0);
        if(NULL != list && 0 > PyDict_SetItem(_effects, key, list)) {
            Py_CLEAR(list);
        }
        Py_XDECREF(list);  // the dict holds it
    }
    Py_DECREF(key);
    return list;  // borrowed
}

static void SDLCALL _c_effect(int channel, void *stream, int len, void *udata) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    PyObject *list = _effect_list(channel, 0);
    PyObject *snapshot = list ? PySequence_List(list) : NULL;  // effects may unregister themselves
    for(Py_ssize_t idx = 0; snapshot && idx < PyList_GET_SIZE(snapshot); ++idx) {
        PyObject *fn = PyTuple_GET_ITEM(PyList_GET_ITEM(snapshot, idx), 0);
        PyObject *result = PyObject_CallFunction(fn, "iy#", channel, (const char *)stream, (Py_ssize_t)len);
        if(NULL == result) {
            PyErr_Print();
            continue;
        }
        _copy_back(result, stream, len, "effect callback");
        Py_DECREF(result);
    }
    Py_XDECREF(snapshot);
    if(PyErr_Occurred()) {
        PyErr_Print();
    }
    PySDL_ThreadLeave(gil);
}

// SDL_mixer removed this channel's effects (it stopped, or UnregisterAllEffects).
static void SDLCALL _c_effect_done(int channel, void *udata) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    PyObject *list = _effect_list(channel, 0);
    PyObject *snapshot = list ? PySequence_List(list) : NULL;
    if(NULL != list) {
        PyList_SetSlice(list, 0, PY_SSIZE_T_MAX, NULL);
    }
    for(Py_ssize_t idx = 0; snapshot && idx < PyList_GET_SIZE(snapshot); ++idx) {
        PyObject *done = PyTuple_GET_ITEM(PyList_GET_ITEM(snapshot, idx), 1);
        if(done != Py_None) {
            PyObject *result = PyObject_CallFunction(done, "i", channel);
            if(NULL == result) {
                PyErr_Print();
            }
            Py_XDECREF(result);
        }
    }
    Py_XDECREF(snapshot);
    if(PyErr_Occurred()) {
        PyErr_Print();
    }
    PySDL_ThreadLeave(gil);
}

// Mix_RegisterEffect(channel, effect, done=None): effect(channel, data) ->
// bytes | None runs on every buffer of that channel (MIX_CHANNEL_POST: the final
// mix); done(channel) when the effect is removed. Effects are dropped when the
// channel stops.
static PyObject * PySDL_Mix_RegisterEffect(PyObject *self, PyObject *args, PyObject *kwds) {
    int channel;
    PyObject *effect, *done = Py_None;
    static char *kwlist[] = {"channel", "effect", "done", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "iO|O", kwlist, &channel, &effect, &done)) {
        return NULL;
    }
    if(!PyCallable_Check(effect) || (done != Py_None && !PyCallable_Check(done))) {
        PyErr_SetString(PyExc_TypeError, "effect (and done, if given) must be callable");
        return NULL;
    }
    if(!_effect_channel(channel)) {  // before _effects gets an entry for it
        return NULL;
    }
    PyObject *list = _effect_list(channel, 1);
    if(NULL == list) {
        return NULL;
    }
    PyObject *entry = PyTuple_Pack(2, effect, done);
    if(NULL == entry || 0 > PyList_Append(list, entry)) {
        Py_XDECREF(entry);
        return NULL;
    }
    Py_DECREF(entry);
    if(1 == PyList_GET_SIZE(list)) {  // first Python effect here: hook the channel
        int ok;
        UNLOCKED(ok = Mix_RegisterEffect(channel, _c_effect, _c_effect_done, NULL));
        if(!ok) {
            PyList_SetSlice(list, 0, PY_SSIZE_T_MAX, NULL);
            return _raise();
        }
    }
    Py_RETURN_NONE;
}

// Mix_UnregisterEffect(channel, effect): remove one registration (by identity);
// its done(channel) runs now.
static PyObject * PySDL_Mix_UnregisterEffect(PyObject *self, PyObject *args) {
    int channel;
    PyObject *effect;
    if(!PyArg_ParseTuple(args, "iO", &channel, &effect)) {
        return NULL;
    }
    PyObject *list = _effect_list(channel, 0);
    Py_ssize_t count = list ? PyList_GET_SIZE(list) : 0;
    for(Py_ssize_t idx = 0; idx < count; ++idx) {
        PyObject *entry = PyList_GET_ITEM(list, idx);
        if(PyTuple_GET_ITEM(entry, 0) != effect) {
            continue;
        }
        Py_INCREF(entry);
        PySequence_DelItem(list, idx);
        // (A channel that no longer exists already lost its SDL_mixer effects.)
        if(0 == PyList_GET_SIZE(list) && (MIX_CHANNEL_POST == channel || (channel >= 0 && channel < _num_channels()))) {
            int ok;
            UNLOCKED(ok = Mix_UnregisterEffect(channel, _c_effect));  // its done sees an empty list
            (void)ok;
        }
        PyObject *done = PyTuple_GET_ITEM(entry, 1);
        PyObject *result = (done != Py_None) ? PyObject_CallFunction(done, "i", channel) : Py_NewRef(Py_None);
        Py_DECREF(entry);
        if(NULL == result) {
            return NULL;
        }
        Py_DECREF(result);
        Py_RETURN_NONE;
    }
    PyErr_SetString(PyExc_ValueError, "effect is not registered on that channel");
    return NULL;
}

// Mix_UnregisterAllEffects(channel): every effect on the channel, including the
// positional ones (panning, position, distance, reverse stereo).
static PyObject * PySDL_Mix_UnregisterAllEffects(PyObject *self, PyObject *arg) {
    int channel;
    if(!_int_arg(arg, &channel) || !_effect_channel(channel)) {
        return NULL;
    }
    int ok;
    UNLOCKED(ok = Mix_UnregisterAllEffects(channel));
    if(!ok) {
        return _raise();
    }
    Py_RETURN_NONE;
}

//=========================================================
// method table
//=========================================================

PyMethodDef pysdl_mixer_methods[] = {
    { "Mix_Init",               PySDL_Mix_Init,               METH_VARARGS,
      "Mix_Init($module, flags=0, /)\n--\n\n"
      "Load the decoders named by flags and return the flags now loaded.\n"
      "\n"
      "flags is an OR of SDL2.MIX_INIT_* values; 0 only queries. Raises\n"
      "SDL2.error if any requested decoder could not be loaded." },
    { "Mix_Quit",               PySDL_Mix_Quit,               METH_NOARGS,
      "Mix_Quit($module, /)\n--\n\n"
      "Unload the decoder libraries loaded by Mix_Init().\n"
      "\n"
      "Every existing Music object becomes invalid: it raises on use and is\n"
      "leaked rather than freed. Load music again afterwards." },
    { "Mix_Linked_Version",     PySDL_Mix_Linked_Version,     METH_NOARGS,
      "Mix_Linked_Version($module, /)\n--\n\n"
      "Return the SDL_mixer version in use as (major, minor, patch)." },
    { "Mix_OpenAudio",          (PyCFunction)PySDL_Mix_OpenAudio, METH_VARARGS | METH_KEYWORDS,
      "Mix_OpenAudio($module, frequency=SDL2.MIX_DEFAULT_FREQUENCY, "
      "format=SDL2.MIX_DEFAULT_FORMAT, channels=SDL2.MIX_DEFAULT_CHANNELS, "
      "chunksize=2048, device=None, allowed_changes=0)\n--\n\n"
      "Open the audio device for mixing (Mix_OpenAudioDevice).\n"
      "\n"
      "format is an SDL2.AUDIO_* sample format and chunksize the buffer\n"
      "size in sample frames. device names an output device (None: the\n"
      "default) and allowed_changes is an OR of SDL2.AUDIO_ALLOW_* flags;\n"
      "both are ignored before SDL_mixer 2.0.2. Opens are counted: call\n"
      "Mix_CloseAudio() once for each." },
    { "Mix_CloseAudio",         PySDL_Mix_CloseAudio,         METH_NOARGS,
      "Mix_CloseAudio($module, /)\n--\n\n"
      "Undo one Mix_OpenAudio(); the device closes with the last one.\n"
      "\n"
      "Once it is closed, the binding drops the references it held to\n"
      "playing Chunk and Music objects." },
    { "Mix_QuerySpec",          PySDL_Mix_QuerySpec,          METH_NOARGS,
      "Mix_QuerySpec($module, /)\n--\n\n"
      "Return the open device's (frequency, format, channels).\n"
      "\n"
      "format is an SDL2.AUDIO_* value. Raises SDL2.error if audio is not\n"
      "open." },
    { "Mix_AllocateChannels",   PySDL_Mix_AllocateChannels,   METH_VARARGS,
      "Mix_AllocateChannels($module, count=-1, /)\n--\n\n"
      "Set the number of mixing channels; return how many there are now.\n"
      "\n"
      "-1 only queries. Shrinking halts the channels removed, and the\n"
      "binding drops its references to their chunks. With audio closed\n"
      "there are no channels: a query returns 0 and setting a count raises\n"
      "SDL2.error (Mix_OpenAudio() starts with 8 channels)." },
    { "Mix_ReserveChannels",    PySDL_Mix_ReserveChannels,    METH_O,
      "Mix_ReserveChannels($module, num, /)\n--\n\n"
      "Reserve channels 0 to num - 1; return how many were reserved.\n"
      "\n"
      "Playing on channel -1 never picks a reserved channel. 0 (or a\n"
      "negative num) reserves none; num is capped at the channel count." },
    { "Mix_QuickLoad_RAW",      PySDL_Mix_QuickLoad_RAW,      METH_O,
      "Mix_QuickLoad_RAW($module, data, /)\n--\n\n"
      "Return a Chunk that plays data in place, without copying it.\n"
      "\n"
      "data is any bytes-like object of raw samples already in the open\n"
      "device's format (Mix_QuerySpec()). The buffer stays pinned for the\n"
      "Chunk's lifetime. Raises OverflowError for 4 GiB or more." },

    { "Mix_GetNumChunkDecoders", PySDL_Mix_GetNumChunkDecoders, METH_NOARGS,
      "Mix_GetNumChunkDecoders($module, /)\n--\n\n"
      "Return the number of chunk (sample) decoders available." },
    { "Mix_GetChunkDecoder",     PySDL_Mix_GetChunkDecoder,     METH_O,
      "Mix_GetChunkDecoder($module, index, /)\n--\n\n"
      "Return the name of chunk decoder index (e.g. 'WAVE'), or None." },
    { "Mix_GetNumMusicDecoders", PySDL_Mix_GetNumMusicDecoders, METH_NOARGS,
      "Mix_GetNumMusicDecoders($module, /)\n--\n\n"
      "Return the number of music decoders available." },
    { "Mix_GetMusicDecoder",     PySDL_Mix_GetMusicDecoder,     METH_O,
      "Mix_GetMusicDecoder($module, index, /)\n--\n\n"
      "Return the name of music decoder index (e.g. 'OGG'), or None." },
    { "Mix_SetSoundFonts",      PySDL_Mix_SetSoundFonts,      METH_O,
      "Mix_SetSoundFonts($module, paths, /)\n--\n\n"
      "Set the MIDI sound fonts: a ';'-separated str of paths, or None.\n"
      "\n"
      "None forgets the paths set before, so the default search applies." },
    { "Mix_GetSoundFonts",      PySDL_Mix_GetSoundFonts,      METH_NOARGS,
      "Mix_GetSoundFonts($module, /)\n--\n\n"
      "Return the sound font paths in use as a ';'-separated str, or None.\n"
      "\n"
      "These are the paths set by Mix_SetSoundFonts(), else the\n"
      "SDL_SOUNDFONTS environment variable, else fonts SDL_mixer finds in\n"
      "common locations." },
    { "Mix_EachSoundFont",      PySDL_Mix_EachSoundFont,      METH_O,
      "Mix_EachSoundFont($module, callback, /)\n--\n\n"
      "Call callback(path) for each sound font path until one returns true.\n"
      "\n"
      "Return True if a call returned true, else False (also when there are\n"
      "no paths). Runs on the calling thread; an exception from callback\n"
      "stops the iteration and propagates." },
    { "Mix_SetMusicCMD",        PySDL_Mix_SetMusicCMD,        METH_O,
      "Mix_SetMusicCMD($module, command, /)\n--\n\n"
      "Play music through an external command, or stop doing so (None).\n"
      "\n"
      "Halts the current music. It applies to Music loaded afterwards from\n"
      "a str path with type SDL2.MUS_NONE: command runs with the file name\n"
      "as its last argument and makes the sound itself, outside the mixer." },
    { "Mix_SetSynchroValue",    PySDL_Mix_SetSynchroValue,    METH_O,
      "Mix_SetSynchroValue($module, value, /)\n--\n\n"
      "Obsolete: no SDL_mixer decoder supports a synchro value.\n"
      "\n"
      "SDL_mixer ignores value and reports failure, so this always raises\n"
      "SDL2.error." },
    { "Mix_GetSynchroValue",    PySDL_Mix_GetSynchroValue,    METH_NOARGS,
      "Mix_GetSynchroValue($module, /)\n--\n\n"
      "Return the synchro value: -1, since no decoder supports one." },

    { "Mix_PlayChannel",        (PyCFunction)PySDL_Mix_PlayChannel,   METH_VARARGS | METH_KEYWORDS,
      "Mix_PlayChannel($module, channel, chunk, loops=0, ticks=-1)\n--\n\n"
      "Play chunk on channel and return the channel used.\n"
      "\n"
      "channel -1 picks the first free unreserved channel; a given channel\n"
      "stops what it was playing. loops is the number of extra repeats (-1:\n"
      "loop forever) and ticks caps the play time in milliseconds (-1: no\n"
      "limit). The binding holds a reference to chunk until the channel is\n"
      "reused or audio is fully closed. Raises SDL2.error if channel does\n"
      "not exist, no channel is free, or audio is not open." },
    { "Mix_FadeInChannel",      (PyCFunction)PySDL_Mix_FadeInChannel, METH_VARARGS | METH_KEYWORDS,
      "Mix_FadeInChannel($module, channel, chunk, loops, ms, ticks=-1)\n--\n\n"
      "Play chunk on channel, fading in over ms milliseconds.\n"
      "\n"
      "Return the channel used. channel, loops and ticks work as in\n"
      "Mix_PlayChannel(), and chunk is kept alive (and errors raised) the\n"
      "same way." },
    { "Mix_GetChunk",           PySDL_Mix_GetChunk,           METH_O,
      "Mix_GetChunk($module, channel, /)\n--\n\n"
      "Return the Chunk playing (or last played) on channel, or None.\n"
      "\n"
      "None also for a channel that does not exist." },
    { "Mix_Volume",             PySDL_Mix_Volume,             METH_VARARGS,
      "Mix_Volume($module, channel, volume=-1, /)\n--\n\n"
      "Set a channel's volume and return its previous volume.\n"
      "\n"
      "volume runs from 0 to SDL2.MIX_MAX_VOLUME; -1 only queries. Channel\n"
      "-1 sets every channel and returns their average previous volume. A\n"
      "channel that does not exist (any, while audio is closed) is ignored\n"
      "and 0 returned." },
    { "Mix_HaltChannel",        PySDL_Mix_HaltChannel,        METH_O,
      "Mix_HaltChannel($module, channel, /)\n--\n\n"
      "Stop channel now; -1 stops every channel.\n"
      "\n"
      "A Mix_ChannelFinished() callback runs on this thread before this\n"
      "returns. A channel that does not exist is ignored." },
    { "Mix_ExpireChannel",      PySDL_Mix_ExpireChannel,      METH_VARARGS,
      "Mix_ExpireChannel($module, channel, ticks, /)\n--\n\n"
      "Stop channel after ticks milliseconds; return how many changed.\n"
      "\n"
      "ticks <= 0 cancels a pending expiry. Channel -1 sets every channel;\n"
      "one that does not exist is ignored (0 is returned)." },
    { "Mix_FadeOutChannel",     PySDL_Mix_FadeOutChannel,     METH_VARARGS,
      "Mix_FadeOutChannel($module, channel, ms, /)\n--\n\n"
      "Fade channel out over ms milliseconds, then stop it.\n"
      "\n"
      "Return how many channels started fading. Channel -1 fades every\n"
      "channel; one that does not exist is ignored (0 is returned)." },
    { "Mix_FadingChannel",      PySDL_Mix_FadingChannel,      METH_O,
      "Mix_FadingChannel($module, channel, /)\n--\n\n"
      "Return the channel's fade state, an SDL2.MIX_* fading constant.\n"
      "\n"
      "That is SDL2.MIX_NO_FADING (also for a channel that does not\n"
      "exist), SDL2.MIX_FADING_OUT or SDL2.MIX_FADING_IN." },
    { "Mix_Pause",              PySDL_Mix_Pause,              METH_O,
      "Mix_Pause($module, channel, /)\n--\n\n"
      "Pause channel; -1 pauses every channel.\n"
      "\n"
      "A channel that does not exist is ignored." },
    { "Mix_Resume",             PySDL_Mix_Resume,             METH_O,
      "Mix_Resume($module, channel, /)\n--\n\n"
      "Resume a paused channel; -1 resumes every channel.\n"
      "\n"
      "A channel that does not exist is ignored." },
    { "Mix_Paused",             PySDL_Mix_Paused,             METH_O,
      "Mix_Paused($module, channel, /)\n--\n\n"
      "Return 1 if channel is paused, else 0; -1 counts paused channels.\n"
      "\n"
      "Any negative channel counts them too; one past the last returns 0." },
    { "Mix_Playing",            PySDL_Mix_Playing,            METH_O,
      "Mix_Playing($module, channel, /)\n--\n\n"
      "Return 1 if channel is playing, else 0; -1 counts playing channels.\n"
      "\n"
      "A paused channel counts as playing; one that does not exist returns 0." },

    { "Mix_GroupChannel",       PySDL_Mix_GroupChannel,       METH_VARARGS,
      "Mix_GroupChannel($module, channel, tag, /)\n--\n\n"
      "Put channel in group tag; return False if there is no such channel.\n"
      "\n"
      "A channel has one tag; -1, the default, is the group of all\n"
      "channels." },
    { "Mix_GroupChannels",      PySDL_Mix_GroupChannels,      METH_VARARGS,
      "Mix_GroupChannels($module, first, last, tag, /)\n--\n\n"
      "Put channels first to last (inclusive) in group tag.\n"
      "\n"
      "Return how many channels were tagged: the range is clipped to the\n"
      "channels that exist." },
    { "Mix_GroupAvailable",     PySDL_Mix_GroupAvailable,     METH_O,
      "Mix_GroupAvailable($module, tag, /)\n--\n\n"
      "Return the first channel in group tag that is not playing, or -1.\n"
      "\n"
      "Tag -1 searches every channel. Like every group call, it sees no\n"
      "channels while audio is closed." },
    { "Mix_GroupCount",         PySDL_Mix_GroupCount,         METH_O,
      "Mix_GroupCount($module, tag, /)\n--\n\n"
      "Return the number of channels in group tag; -1 counts them all." },
    { "Mix_GroupOldest",        PySDL_Mix_GroupOldest,        METH_O,
      "Mix_GroupOldest($module, tag, /)\n--\n\n"
      "Return the longest-playing channel in group tag, or -1 if none plays." },
    { "Mix_GroupNewer",         PySDL_Mix_GroupNewer,         METH_O,
      "Mix_GroupNewer($module, tag, /)\n--\n\n"
      "Return the most recently started channel in group tag, or -1.\n"
      "\n"
      "-1 means no channel in the group is playing." },
    { "Mix_HaltGroup",          PySDL_Mix_HaltGroup,          METH_O,
      "Mix_HaltGroup($module, tag, /)\n--\n\n"
      "Stop every channel in group tag; always return 0.\n"
      "\n"
      "Mix_ChannelFinished() callbacks run on this thread before this\n"
      "returns." },
    { "Mix_FadeOutGroup",       PySDL_Mix_FadeOutGroup,       METH_VARARGS,
      "Mix_FadeOutGroup($module, tag, ms, /)\n--\n\n"
      "Fade out every channel in group tag over ms milliseconds.\n"
      "\n"
      "Each stops when its fade ends. Return how many channels started\n"
      "fading." },

    { "Mix_SetPanning",         PySDL_Mix_SetPanning,         METH_VARARGS,
      "Mix_SetPanning($module, channel, left, right, /)\n--\n\n"
      "Pan channel by setting its left and right volumes, 0 to 255.\n"
      "\n"
      "Values are taken modulo 256; 255, 255 removes the effect. Channel\n"
      "SDL2.MIX_CHANNEL_POST pans the final mix. Like every effect, it is\n"
      "dropped when the channel stops. Raises SDL2.error for any other\n"
      "channel that does not exist, or if audio is not open." },
    { "Mix_SetPosition",        PySDL_Mix_SetPosition,        METH_VARARGS,
      "Mix_SetPosition($module, channel, angle, distance, /)\n--\n\n"
      "Place channel's sound around the listener.\n"
      "\n"
      "angle is in degrees, clockwise from 0 (straight ahead); distance\n"
      "runs from 0 (at the listener) to 255 (far). 0, 0 removes the effect.\n"
      "Channel SDL2.MIX_CHANNEL_POST positions the final mix. Like every\n"
      "effect, it is dropped when the channel stops. Channel and audio are\n"
      "checked as in Mix_SetPanning()." },
    { "Mix_SetDistance",        PySDL_Mix_SetDistance,        METH_VARARGS,
      "Mix_SetDistance($module, channel, distance, /)\n--\n\n"
      "Attenuate channel as if at distance, 0 (near) to 255 (far).\n"
      "\n"
      "0 removes the effect. Channel SDL2.MIX_CHANNEL_POST applies it to\n"
      "the final mix. Like every effect, it is dropped when the channel\n"
      "stops. Channel and audio are checked as in Mix_SetPanning()." },
    { "Mix_SetReverseStereo",   PySDL_Mix_SetReverseStereo,   METH_VARARGS,
      "Mix_SetReverseStereo($module, channel, flip, /)\n--\n\n"
      "Swap channel's left and right outputs if flip is true.\n"
      "\n"
      "A false flip removes the effect. Channel SDL2.MIX_CHANNEL_POST\n"
      "applies it to the final mix. Like every effect, it is dropped when\n"
      "the channel stops. Channel and audio are checked as in\n"
      "Mix_SetPanning()." },
    { "Mix_RegisterEffect",     (PyCFunction)PySDL_Mix_RegisterEffect, METH_VARARGS | METH_KEYWORDS,
      "Mix_RegisterEffect($module, channel, effect, done=None)\n--\n\n"
      "Run effect(channel, data) on every buffer that channel mixes.\n"
      "\n"
      "data is the channel's audio as bytes in the device format. effect\n"
      "returns None to leave it, or bytes of the same length to replace it;\n"
      "any other result is reported and ignored. Channel\n"
      "SDL2.MIX_CHANNEL_POST runs it on the final mix. A channel's effects\n"
      "run in registration order, on the audio thread with the device\n"
      "locked, and exceptions are printed.\n"
      "\n"
      "done(channel), if given, runs once the effect is removed. SDL_mixer\n"
      "removes all of a channel's effects when it stops; done then runs on\n"
      "the audio thread, or on the thread that stopped the channel.\n"
      "Mix_UnregisterEffect() and Mix_UnregisterAllEffects() run it on the\n"
      "calling thread. Raises SDL2.error if channel is neither\n"
      "SDL2.MIX_CHANNEL_POST nor an existing channel." },
    { "Mix_UnregisterEffect",   PySDL_Mix_UnregisterEffect,   METH_VARARGS,
      "Mix_UnregisterEffect($module, channel, effect, /)\n--\n\n"
      "Remove the first registration of effect (by identity) from channel.\n"
      "\n"
      "Its done(channel) runs before this returns. Raises ValueError if\n"
      "effect is not registered on that channel." },
    { "Mix_UnregisterAllEffects", PySDL_Mix_UnregisterAllEffects, METH_O,
      "Mix_UnregisterAllEffects($module, channel, /)\n--\n\n"
      "Remove every effect from channel, positional ones included.\n"
      "\n"
      "That covers Mix_RegisterEffect() effects, whose done callbacks run\n"
      "before this returns, and the panning, position, distance and\n"
      "reverse-stereo effects. Raises SDL2.error if channel is neither\n"
      "SDL2.MIX_CHANNEL_POST nor an existing channel." },

    { "Mix_VolumeMusic",        PySDL_Mix_VolumeMusic,        METH_VARARGS,
      "Mix_VolumeMusic($module, volume=-1, /)\n--\n\n"
      "Set the music volume and return the previous one.\n"
      "\n"
      "volume runs from 0 to SDL2.MIX_MAX_VOLUME; -1 only queries." },
    { "Mix_HaltMusic",          PySDL_Mix_HaltMusic,          METH_NOARGS,
      "Mix_HaltMusic($module, /)\n--\n\n"
      "Stop the music now; always return 0.\n"
      "\n"
      "If music was playing, a Mix_HookMusicFinished() callback runs on\n"
      "this thread before this returns." },
    { "Mix_FadeOutMusic",       PySDL_Mix_FadeOutMusic,       METH_O,
      "Mix_FadeOutMusic($module, ms, /)\n--\n\n"
      "Fade the music out over ms milliseconds, then stop it.\n"
      "\n"
      "Return True if the fade started (ms <= 0 stops the music at once),\n"
      "False if no music is playing or audio is not open." },
    { "Mix_FadingMusic",        PySDL_Mix_FadingMusic,        METH_NOARGS,
      "Mix_FadingMusic($module, /)\n--\n\n"
      "Return the music's fade state, an SDL2.MIX_* fading constant.\n"
      "\n"
      "That is SDL2.MIX_NO_FADING (also when no music is playing),\n"
      "SDL2.MIX_FADING_OUT or SDL2.MIX_FADING_IN." },
    { "Mix_PauseMusic",         PySDL_Mix_PauseMusic,         METH_NOARGS,
      "Mix_PauseMusic($module, /)\n--\n\n"
      "Pause the music." },
    { "Mix_ResumeMusic",        PySDL_Mix_ResumeMusic,        METH_NOARGS,
      "Mix_ResumeMusic($module, /)\n--\n\n"
      "Resume paused music." },
    { "Mix_RewindMusic",        PySDL_Mix_RewindMusic,        METH_NOARGS,
      "Mix_RewindMusic($module, /)\n--\n\n"
      "Rewind the music to its start." },
    { "Mix_PausedMusic",        PySDL_Mix_PausedMusic,        METH_NOARGS,
      "Mix_PausedMusic($module, /)\n--\n\n"
      "Return 1 if the music is paused, else 0." },
    { "Mix_PlayingMusic",       PySDL_Mix_PlayingMusic,       METH_NOARGS,
      "Mix_PlayingMusic($module, /)\n--\n\n"
      "Return 1 if music is playing, else 0.\n"
      "\n"
      "Paused music counts as playing." },
    { "Mix_SetMusicPosition",   PySDL_Mix_SetMusicPosition,   METH_O,
      "Mix_SetMusicPosition($module, position, /)\n--\n\n"
      "Seek the playing music to position.\n"
      "\n"
      "position is in seconds for most formats and the pattern order for\n"
      "MOD music. Not every format can seek." },

    { "Mix_ChannelFinished",    PySDL_Mix_ChannelFinished,    METH_O,
      "Mix_ChannelFinished($module, callback, /)\n--\n\n"
      "Call callback(channel) whenever a channel stops; None removes it.\n"
      "\n"
      "It runs when a channel finishes, expires, fades out or is halted: on\n"
      "the audio thread with the device locked, or on the thread whose call\n"
      "(Mix_HaltChannel(), ...) stopped the channel, before that call\n"
      "returns. Its return value is ignored and exceptions are printed. A\n"
      "new callback replaces the previous one." },
    { "Mix_HookMusicFinished",  PySDL_Mix_HookMusicFinished,  METH_O,
      "Mix_HookMusicFinished($module, callback, /)\n--\n\n"
      "Call callback() whenever the music stops; None removes it.\n"
      "\n"
      "It runs when the music ends or is halted: on the audio thread with\n"
      "the device locked, or on the thread whose call (Mix_HaltMusic(),\n"
      "...) stopped it, before that call returns. Its return value is\n"
      "ignored and exceptions are printed. A new callback replaces the\n"
      "previous one." },
    { "Mix_SetPostMix",         PySDL_Mix_SetPostMix,         METH_O,
      "Mix_SetPostMix($module, callback, /)\n--\n\n"
      "Call callback(data) on every final mixed buffer; None removes it.\n"
      "\n"
      "data is the buffer as bytes in the device format. The callback\n"
      "returns None to leave it or bytes of the same length to replace it;\n"
      "anything else is reported and ignored. It runs on the audio thread\n"
      "with the device locked, and exceptions are printed. A new callback\n"
      "replaces the previous one." },
    { "Mix_HookMusic",          PySDL_Mix_HookMusic,          METH_O,
      "Mix_HookMusic($module, callback, /)\n--\n\n"
      "Make the music with callback(nbytes); None restores normal music.\n"
      "\n"
      "While a hook is set, no Music plays: the callback returns up to\n"
      "nbytes bytes of samples in the device format, and the chunks are\n"
      "mixed over them. A short result (or None) leaves the rest silent;\n"
      "extra bytes are dropped. It runs on the audio thread with the device\n"
      "locked, and exceptions are printed. Mix_GetMusicHookData() returns\n"
      "the callable." },
    { "Mix_GetMusicHookData",   PySDL_Mix_GetMusicHookData,   METH_NOARGS,
      "Mix_GetMusicHookData($module, /)\n--\n\n"
      "Return the callable set by Mix_HookMusic(), or None." },
#if SDL_MIXER_VERSION_ATLEAST(2,0,2)
    { "Mix_HasChunkDecoder",    PySDL_Mix_HasChunkDecoder,    METH_O,
      "Mix_HasChunkDecoder($module, name, /)\n--\n\n"
      "Return True if the chunk decoder name (e.g. 'MP3') is available.\n"
      "\n"
      "Requires SDL_mixer >= 2.0.2." },
#endif
#if SDL_MIXER_VERSION_ATLEAST(2,6,0)
    { "Mix_HasMusicDecoder",    PySDL_Mix_HasMusicDecoder,    METH_O,
      "Mix_HasMusicDecoder($module, name, /)\n--\n\n"
      "Return True if the music decoder name (e.g. 'OGG') is available.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "Mix_MasterVolume",       PySDL_Mix_MasterVolume,       METH_VARARGS,
      "Mix_MasterVolume($module, volume=-1, /)\n--\n\n"
      "Set the master volume for all channels and return the previous one.\n"
      "\n"
      "volume runs from 0 to SDL2.MIX_MAX_VOLUME; -1 only queries. It does\n"
      "not affect music.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "Mix_ModMusicJumpToOrder", PySDL_Mix_ModMusicJumpToOrder, METH_O,
      "Mix_ModMusicJumpToOrder($module, order, /)\n--\n\n"
      "Jump to pattern order in the playing MOD music.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "Mix_SetTimidityCfg",     PySDL_Mix_SetTimidityCfg,     METH_O,
      "Mix_SetTimidityCfg($module, path, /)\n--\n\n"
      "Set the Timidity configuration file used to play MIDI.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
    { "Mix_GetTimidityCfg",     PySDL_Mix_GetTimidityCfg,     METH_NOARGS,
      "Mix_GetTimidityCfg($module, /)\n--\n\n"
      "Return the Timidity configuration file path, or None if not set.\n"
      "\n"
      "Requires SDL_mixer >= 2.6.0." },
#endif
#if SDL_MIXER_VERSION_ATLEAST(2,8,0)
    { "Mix_PauseAudio",         PySDL_Mix_PauseAudio,         METH_O,
      "Mix_PauseAudio($module, pause_on, /)\n--\n\n"
      "Pause all mixing if pause_on is true, or resume it if false.\n"
      "\n"
      "Requires SDL_mixer >= 2.8.0." },
#endif
    { NULL }
};

#endif // PYSDL_HAVE_MIXER
