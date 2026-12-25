#include "pysdl.h"

static int        PySDL_Texture_Type_init    (PySDL_Texture*, PyObject*, PyObject*);
static void       PySDL_Texture_Type_dealloc (PySDL_Texture*);

static PyObject * PySDL_Texture_Query        (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_Update       (PySDL_Texture*, PyObject*, PyObject*);
static PyObject * PySDL_Texture_UpdateYUV    (PySDL_Texture*, PyObject*, PyObject*);
static PyObject * PySDL_Texture_Lock         (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_Unlock       (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_SetColorMod  (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_GetColorMod  (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_SetAlphaMod  (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_GetAlphaMod  (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_SetBlendMode (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_GetBlendMode (PySDL_Texture*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_Texture_SetScaleMode (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_GetScaleMode (PySDL_Texture*, PyObject*);
#endif
static PyObject * PySDL_Texture_GL_Bind      (PySDL_Texture*, PyObject*);
static PyObject * PySDL_Texture_GL_Unbind    (PySDL_Texture*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_Texture_LockToSurface (PySDL_Texture*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_Texture_UpdateNV      (PySDL_Texture*, PyObject*, PyObject*);
#endif

static PyMethodDef PySDL_Texture_methods[] = {
    { "Query",        (PyCFunction)PySDL_Texture_Query,        METH_NOARGS,
      "Query($self, /)\n--\n\n"
      "Return (format, access, w, h): the pixel format, SDL2.TEXTUREACCESS_*\n"
      "access and size of the texture." },
    { "Update",       (PyCFunction)PySDL_Texture_Update,       METH_VARARGS | METH_KEYWORDS,
      "Update($self, pixels, rect=None, pitch=0)\n--\n\n"
      "Replace the pixels of the texture, or of rect (x, y, w, h), with a\n"
      "bytes-like object in the texture's pixel format.\n"
      "\n"
      "pitch is the length of a row in bytes; 0 or less means packed rows:\n"
      "the width of rect (or of the texture) times the bytes per pixel.\n"
      "Raises ValueError if pitch is shorter than a row of pixels, or if\n"
      "pixels holds less than h rows of pitch bytes (the last row needs\n"
      "only its pixels; a planar YUV texture also needs its chroma planes,\n"
      "of (h + 1) // 2 rows each, after the h rows of Y)." },
    { "UpdateYUV",    (PyCFunction)PySDL_Texture_UpdateYUV,    METH_VARARGS | METH_KEYWORDS,
      "UpdateYUV($self, yplane, ypitch, uplane, upitch, vplane, vpitch, rect=None)\n--\n\n"
      "Replace the pixels of a planar YV12 or IYUV texture, or of rect\n"
      "(x, y, w, h), from separate Y, U and V planes.\n"
      "\n"
      "Each plane is a bytes-like object and each pitch its row length in\n"
      "bytes. Raises ValueError if a plane is shorter than h rows (Y) or\n"
      "(h + 1) // 2 rows (U and V) of its pitch." },
    { "Lock",         (PyCFunction)PySDL_Texture_Lock,         METH_VARARGS,
      "Lock($self, rect=None, /)\n--\n\n"
      "Lock a TEXTUREACCESS_STREAMING texture, or rect (x, y, w, h) of it,\n"
      "for writing. Return (pixels, pitch).\n"
      "\n"
      "pixels is a writable memoryview, pitch * h bytes, of a copy of the\n"
      "locked region: row r starts at byte r * pitch and its first w\n"
      "pixels are the texture's; bytes past them are ignored. The copy is\n"
      "of SDL's locked memory, which is write-only: it need not hold the\n"
      "texture's current contents. Unlock() copies the rows back and\n"
      "uploads them; writes to the view after that go nowhere.\n"
      "\n"
      "rect must lie inside the texture with w and h > 0 (ValueError\n"
      "otherwise). Raises SDL2.error if the texture is already locked." },
    { "Unlock",       (PyCFunction)PySDL_Texture_Unlock,       METH_NOARGS,
      "Unlock($self, /)\n--\n\n"
      "Unlock the texture and upload the changes made since Lock() or\n"
      "LockToSurface().\n"
      "\n"
      "The view from Lock() is copied back first; later writes to it go\n"
      "nowhere. A Surface returned by LockToSurface() is emptied (0x0)\n"
      "here." },
    { "SetColorMod",  (PyCFunction)PySDL_Texture_SetColorMod,  METH_VARARGS,
      "SetColorMod($self, r, g, b, /)\n--\n\n"
      "Set the colour multiplied into copies of the texture; each 0-255." },
    { "GetColorMod",  (PyCFunction)PySDL_Texture_GetColorMod,  METH_NOARGS,
      "GetColorMod($self, /)\n--\n\n"
      "Return the colour modulation as (r, g, b)." },
    { "SetAlphaMod",  (PyCFunction)PySDL_Texture_SetAlphaMod,  METH_O,
      "SetAlphaMod($self, alpha, /)\n--\n\n"
      "Set the alpha multiplied into copies of the texture, 0-255." },
    { "GetAlphaMod",  (PyCFunction)PySDL_Texture_GetAlphaMod,  METH_NOARGS,
      "GetAlphaMod($self, /)\n--\n\n"
      "Return the alpha modulation, 0-255." },
    { "SetBlendMode", (PyCFunction)PySDL_Texture_SetBlendMode, METH_O,
      "SetBlendMode($self, mode, /)\n--\n\n"
      "Set the blend mode (SDL2.BLENDMODE_*) used when copying the texture." },
    { "GetBlendMode", (PyCFunction)PySDL_Texture_GetBlendMode, METH_NOARGS,
      "GetBlendMode($self, /)\n--\n\n"
      "Return the blend mode (SDL2.BLENDMODE_*)." },
#if SDL_VERSION_ATLEAST(2,0,12)
    { "SetScaleMode", (PyCFunction)PySDL_Texture_SetScaleMode, METH_O,
      "SetScaleMode($self, mode, /)\n--\n\n"
      "Set the filter (SDL2.SCALEMODE_*) used when the texture is scaled.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
    { "GetScaleMode", (PyCFunction)PySDL_Texture_GetScaleMode, METH_NOARGS,
      "GetScaleMode($self, /)\n--\n\n"
      "Return the scale mode (SDL2.SCALEMODE_*).\n"
      "\n"
      "Requires SDL >= 2.0.12." },
#endif
    { "GL_Bind",      (PyCFunction)PySDL_Texture_GL_Bind,      METH_NOARGS,
      "GL_Bind($self, /)\n--\n\n"
      "Bind the texture in the current OpenGL context. Return (texw, texh).\n"
      "\n"
      "texw and texh are the GL texture coordinates of the texture's far\n"
      "corner, which are not always 1.0. Only for an OpenGL renderer." },
    { "GL_Unbind",    (PyCFunction)PySDL_Texture_GL_Unbind,    METH_NOARGS,
      "GL_Unbind($self, /)\n--\n\n"
      "Unbind a texture bound with GL_Bind()." },
#if SDL_VERSION_ATLEAST(2,0,12)
    { "LockToSurface", (PyCFunction)PySDL_Texture_LockToSurface, METH_VARARGS,
      "LockToSurface($self, rect=None, /)\n--\n\n"
      "Lock a TEXTUREACCESS_STREAMING texture, or rect (x, y, w, h) of it,\n"
      "and return a Surface over the locked pixels.\n"
      "\n"
      "Draw into the Surface (it is write-only: it need not hold the current\n"
      "contents), then call Unlock() to upload. The Surface belongs to the\n"
      "texture: Unlock(), dropping the texture or destroying its Renderer\n"
      "empties it (0x0). SDL clips rect to the texture; a rect of negative\n"
      "size (or a 2-item rect) raises ValueError. Raises SDL2.error if the\n"
      "texture is already locked.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
    { "UpdateNV",     (PyCFunction)PySDL_Texture_UpdateNV,     METH_VARARGS | METH_KEYWORDS,
      "UpdateNV($self, yplane, ypitch, uvplane, uvpitch, rect=None)\n--\n\n"
      "Replace the pixels of an NV12 or NV21 texture, or of rect\n"
      "(x, y, w, h), from a Y plane and an interleaved UV plane.\n"
      "\n"
      "Each plane is a bytes-like object and each pitch its row length in\n"
      "bytes. Raises ValueError if a plane is shorter than h rows (Y) or\n"
      "(h + 1) // 2 rows (UV) of its pitch.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
#endif
    { NULL }
};

PyTypeObject PySDL_Texture_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Texture",
    .tp_basicsize = sizeof(PySDL_Texture),
    .tp_dealloc   = (destructor)PySDL_Texture_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Texture(renderer, format=SDL2.PIXELFORMAT_RGBA8888, access=SDL2.TEXTUREACCESS_STATIC, size=(0, 0))\n--\n\n"
                    "A texture of size (w, h) owned by a Renderer.\n"
                    "\n"
                    "access is SDL2.TEXTUREACCESS_STATIC (changed with Update()),\n"
                    "TEXTUREACCESS_STREAMING (also Lock() and LockToSurface()) or\n"
                    "TEXTUREACCESS_TARGET (for Renderer.SetRenderTarget()). size must be\n"
                    "given: SDL rejects 0x0. Renderer.CreateTextureFromSurface() and\n"
                    "Renderer.LoadTexture() also return textures.\n"
                    "\n"
                    "The texture is destroyed when the object is dropped. Destroying\n"
                    "its Renderer frees it first; the object then stays but its methods\n"
                    "raise.",
    .tp_methods   = PySDL_Texture_methods,
    .tp_init      = (initproc)PySDL_Texture_Type_init,
    .tp_new       = PyType_GenericNew
};

static void _detach_locked(PySDL_Texture *self);
static void _drop_lock(PySDL_Texture *self, int commit);

static int PySDL_Texture_Type_init(PySDL_Texture *self, PyObject *args, PyObject *kwds) {
    PyObject *renderer = NULL;
    unsigned int format = SDL_PIXELFORMAT_RGBA8888;
    int access = SDL_TEXTUREACCESS_STATIC;
    int w = 0;
    int h = 0;

    static char *kwlist[] = {"renderer", "format", "access", "size", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|OIi(ii)", kwlist,
        &renderer, &format, &access, &w, &h)) {
        return -1;
    }

    // A repeated __init__ abandons the old texture: let go of its locks first
    // (no-ops on a fresh object, which tp_new zeroes).
    _detach_locked(self);
    _drop_lock(self, 0);
    self->texture = NULL;
    self->renderer = NULL;

    // No renderer: internal allocation; the caller fills in ->texture.
    if(renderer && renderer != Py_None) {
        if(!PyObject_TypeCheck(renderer, &PySDL_Renderer_Type)) {
            PyErr_SetString(PyExc_TypeError, "renderer must be an SDL2.Renderer");
            return -1;
        }
        SDL_Renderer *owner = ((PySDL_Renderer *)renderer)->renderer;
        self->texture = SDL_CreateTexture(owner, format, access, w, h);
        if(NULL != self->texture && 0 > PySDL_TextureTrack(self, owner)) {
            return -1;  // dealloc destroys the texture
        }
        if(NULL == self->texture) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
    }

    return 0;
}

// SDL frees the LockToSurface surface on unlock: point the Python Surface at
// an empty 0x0 surface of its own first, so later use is harmless.
static void _detach_locked(PySDL_Texture *self) {
    if(NULL == self->locked) {
        return;
    }
    PySDL_SurfaceDetach((PySDL_Surface *)self->locked);
    Py_CLEAR(self->locked);
}

// Let go of Lock()'s buffer, first copying its rows into SDL's locked memory
// if `commit`. The view handed out still works but writes go nowhere.
static void _drop_lock(PySDL_Texture *self, int commit) {
    if(NULL == self->lockbuf.obj) {
        return;
    }
    if(commit) {
        const Uint8 *src = self->lockbuf.buf;
        for(int row = 0; row < self->lockrows; ++row) {
            memcpy(self->lockpixels + (size_t)row * self->lockpitch,
                   src + (size_t)row * self->lockpitch, (size_t)self->lockrowlen);
        }
    }
    PyBuffer_Release(&self->lockbuf);
    self->lockpixels = NULL;
}

// The owning renderer is being destroyed and will free this texture: drop the
// pointer (methods then raise "Invalid texture"), empty any locked Surface and
// drop Lock()'s buffer without copying it into the doomed texture.
void PySDL_TextureInvalidate(PySDL_Texture *self) {
    _detach_locked(self);
    _drop_lock(self, 0);
    self->texture = NULL;
    self->renderer = NULL;
}

static void PySDL_Texture_Type_dealloc(PySDL_Texture *self) {
    PySDL_TextureForget(self);
    _detach_locked(self);
    _drop_lock(self, 0);  // the texture is destroyed below: nothing to upload
    if(NULL != self->texture) {
        SDL_DestroyTexture(self->texture);
        self->texture = NULL;
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, SDL_GetError());
    return NULL;
}

// Bytes in a row of w pixels of format (packed YUV comes in 4-byte pairs).
static Sint64 _row_bytes(Uint32 format, int w) {
    switch(format) {
    case SDL_PIXELFORMAT_YUY2:
    case SDL_PIXELFORMAT_UYVY:
    case SDL_PIXELFORMAT_YVYU:
        return 4 * (((Sint64)w + 1) / 2);
    }
    return (Sint64)w * SDL_BYTESPERPIXEL(format);
}

static PyObject * PySDL_Texture_Query(PySDL_Texture *self, PyObject *ign) {
    Uint32 format = 0;
    int access = 0;
    int width  = 0;
    int height = 0;
    if(0 > SDL_QueryTexture(self->texture, &format, &access, &width, &height)) {
        return _raise();
    }
    return Py_BuildValue("(Iiii)", format, access, width, height);
}

static PyObject * PySDL_Texture_Update(PySDL_Texture *self, PyObject *args, PyObject *kwds) {
    Py_buffer pixels;
    PyObject *rect_py = NULL;
    int pitch = 0;

    static char *kwlist[] = {"pixels", "rect", "pitch", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "y*|Oi", kwlist, &pixels, &rect_py, &pitch)) {
        return NULL;
    }

    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(rect_py && rect_py != Py_None) {
        if(!PyToRect(rect_py, &rect)) {
            PyBuffer_Release(&pixels);
            return NULL;
        }
        rp = &rect;
    }

    Uint32 format = 0;
    int w = 0;
    int h = 0;
    if(0 > SDL_QueryTexture(self->texture, &format, NULL, &w, &h)) {
        PyBuffer_Release(&pixels);
        return _raise();
    }
    if(rp) {
        w = rect.w;
        h = rect.h;
    }
    Sint64 row = _row_bytes(format, w);
    if(pitch <= 0) {
        pitch = (row > INT_MAX) ? INT_MAX : (int)row;
    }

    // SDL reads h rows from pixels, pitch apart, without knowing its length
    // (it clips rect to the texture first, which only reads less).
    if(w > 0 && h > 0) {
        Sint64 need = (Sint64)pitch * (h - 1) + row;
        switch(format) {
        case SDL_PIXELFORMAT_YV12:
        case SDL_PIXELFORMAT_IYUV:
        case SDL_PIXELFORMAT_NV12:
        case SDL_PIXELFORMAT_NV21:
            // h full rows of Y, then 2x2-subsampled chroma: two planes of
            // (pitch + 1) // 2 per row, or one interleaved plane of twice that.
            need = (Sint64)pitch * h + 2 * (Sint64)((pitch + 1) / 2) * ((h + 1) / 2);
            break;
        }
        if(pitch < row) {
            PyBuffer_Release(&pixels);
            PyErr_Format(PyExc_ValueError, "pitch %d is shorter than a row of %lld bytes", pitch, (long long)row);
            return NULL;
        }
        if(pixels.len < need) {
            PyBuffer_Release(&pixels);
            PyErr_Format(PyExc_ValueError, "pixels holds %zd bytes, needs %lld", pixels.len, (long long)need);
            return NULL;
        }
    }

    int rc = SDL_UpdateTexture(self->texture, rp, pixels.buf, pitch);
    PyBuffer_Release(&pixels);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Texture_UpdateYUV(PySDL_Texture *self, PyObject *args, PyObject *kwds) {
    Py_buffer yplane, uplane, vplane;
    int ypitch, upitch, vpitch;
    PyObject *rect_py = NULL;

    static char *kwlist[] = {"yplane", "ypitch", "uplane", "upitch", "vplane", "vpitch", "rect", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "y*iy*iy*i|O", kwlist,
        &yplane, &ypitch, &uplane, &upitch, &vplane, &vpitch, &rect_py)) {
        return NULL;
    }

    PyObject *result = NULL;
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    int h = 0;
    if(rect_py && rect_py != Py_None) {
        if(!PyToRect(rect_py, &rect)) {
            goto done;
        }
        rp = &rect;
        h = rect.h;
    } else if(0 > SDL_QueryTexture(self->texture, NULL, NULL, NULL, &h)) {
        result = _raise();
        goto done;
    }

    // SDL reads h rows of Y and (h+1)/2 rows of each chroma plane: check the
    // buffers hold that much rather than let it read past their end.
    if(ypitch <= 0 || upitch <= 0 || vpitch <= 0
        || yplane.len < (Py_ssize_t)ypitch * h
        || uplane.len < (Py_ssize_t)upitch * ((h + 1) / 2)
        || vplane.len < (Py_ssize_t)vpitch * ((h + 1) / 2)) {
        PyErr_SetString(PyExc_ValueError, "plane buffers are too small for the pitches and height");
        goto done;
    }
    if(0 > SDL_UpdateYUVTexture(self->texture, rp,
            yplane.buf, ypitch, uplane.buf, upitch, vplane.buf, vpitch)) {
        result = _raise();
        goto done;
    }
    result = Py_NewRef(Py_None);

done:
    PyBuffer_Release(&yplane);
    PyBuffer_Release(&uplane);
    PyBuffer_Release(&vplane);
    return result;
}

// Lock(rect=None) -> (view, pitch). SDL's locked memory can go away on Unlock
// (D3D11, Metal) and goes away with the texture, so Python never sees it: the
// view is over a bytearray holding a copy of the locked rows, which Unlock
// copies back. A view kept after that writes into memory nobody reads.
static PyObject * PySDL_Texture_Lock(PySDL_Texture *self, PyObject *args) {
    PyObject *rect_py = NULL;
    if(!PyArg_ParseTuple(args, "|O", &rect_py)) {
        return NULL;
    }
    if(NULL != self->lockbuf.obj || NULL != self->locked) {
        PyErr_SetString(pysdl_Error, "Texture is already locked");
        return NULL;
    }

    Uint32 format = 0;
    SDL_Rect rect = {0, 0, 0, 0};
    if(0 > SDL_QueryTexture(self->texture, &format, NULL, &rect.w, &rect.h)) {
        return _raise();
    }
    SDL_Rect *rp = NULL;
    if(rect_py && rect_py != Py_None) {
        int tw = rect.w;
        int th = rect.h;
        if(!PyToRect(rect_py, &rect)) {
            return NULL;
        }
        // SDL doesn't check the rect: outside the texture it would hand back
        // a pointer outside the texture's memory.
        if(rect.w <= 0 || rect.h <= 0 || rect.x < 0 || rect.y < 0
            || rect.x > tw - rect.w || rect.y > th - rect.h) {
            PyErr_SetString(PyExc_ValueError, "rect must be (x, y, w, h) inside the texture, with w and h > 0");
            return NULL;
        }
        rp = &rect;
    }

    void *pixels = NULL;
    int pitch = 0;
    if(0 > SDL_LockTexture(self->texture, rp, &pixels, &pitch)) {
        return _raise();
    }

    // h rows, pitch apart, as before the copy: the view is pitch * h bytes.
    // Only each row's w pixels go to and from SDL's memory (past the last
    // row's pixels may be the end of the texture's memory).
    int rowlen = rect.w * SDL_BYTESPERPIXEL(format);
    Sint64 size = (Sint64)pitch * rect.h;
    PyObject *buffer = (size > PY_SSIZE_T_MAX)
        ? PyErr_NoMemory() : PyByteArray_FromStringAndSize(NULL, (Py_ssize_t)size);
    if(NULL == buffer) {
        SDL_UnlockTexture(self->texture);
        return NULL;
    }
    Uint8 *copy = (Uint8 *)PyByteArray_AS_STRING(buffer);
    memset(copy, 0, (size_t)size);  // the bytes between rows are not part of the lock
    for(int row = 0; row < rect.h; ++row) {
        memcpy(copy + (size_t)row * pitch, (Uint8 *)pixels + (size_t)row * pitch, (size_t)rowlen);
    }

    // Our own export pins the bytearray's size until Unlock copies from it.
    PyObject *view = NULL;
    if(0 > PyObject_GetBuffer(buffer, &self->lockbuf, PyBUF_SIMPLE)
        || NULL == (view = PyMemoryView_FromObject(buffer))) {
        if(NULL != self->lockbuf.obj) {
            PyBuffer_Release(&self->lockbuf);
        }
        Py_DECREF(buffer);
        SDL_UnlockTexture(self->texture);
        return NULL;
    }
    Py_DECREF(buffer);
    self->lockpixels = pixels;
    self->lockpitch = pitch;
    self->lockrows = rect.h;
    self->lockrowlen = rowlen;

    return Py_BuildValue("(Ni)", view, pitch);
}

static PyObject * PySDL_Texture_Unlock(PySDL_Texture *self, PyObject *ign) {
    _detach_locked(self);
    _drop_lock(self, 1);  // into SDL's memory before it uploads it
    SDL_UnlockTexture(self->texture);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Texture_SetColorMod(PySDL_Texture *self, PyObject *args) {
    unsigned char r, g, b;
    if(!PyArg_ParseTuple(args, "bbb", &r, &g, &b)) {
        return NULL;
    }
    if(0 > SDL_SetTextureColorMod(self->texture, r, g, b)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Texture_GetColorMod(PySDL_Texture *self, PyObject *ign) {
    Uint8 r = 0, g = 0, b = 0;
    if(0 > SDL_GetTextureColorMod(self->texture, &r, &g, &b)) {
        return _raise();
    }
    return Py_BuildValue("(iii)", r, g, b);
}

static PyObject * PySDL_Texture_SetAlphaMod(PySDL_Texture *self, PyObject *arg) {
    long a = PyLong_AsLong(arg);
    if(-1 == a && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetTextureAlphaMod(self->texture, (Uint8)a)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Texture_GetAlphaMod(PySDL_Texture *self, PyObject *ign) {
    Uint8 a = 0;
    if(0 > SDL_GetTextureAlphaMod(self->texture, &a)) {
        return _raise();
    }
    return PyLong_FromLong(a);
}

static PyObject * PySDL_Texture_SetBlendMode(PySDL_Texture *self, PyObject *arg) {
    long mode = PyLong_AsLong(arg);
    if(-1 == mode && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetTextureBlendMode(self->texture, (SDL_BlendMode)mode)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Texture_GetBlendMode(PySDL_Texture *self, PyObject *ign) {
    SDL_BlendMode mode = SDL_BLENDMODE_NONE;
    if(0 > SDL_GetTextureBlendMode(self->texture, &mode)) {
        return _raise();
    }
    return PyLong_FromLong(mode);
}

#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_Texture_SetScaleMode(PySDL_Texture *self, PyObject *arg) {
    long mode = PyLong_AsLong(arg);
    if(-1 == mode && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetTextureScaleMode(self->texture, (SDL_ScaleMode)mode)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Texture_GetScaleMode(PySDL_Texture *self, PyObject *ign) {
    SDL_ScaleMode mode = SDL_ScaleModeNearest;
    if(0 > SDL_GetTextureScaleMode(self->texture, &mode)) {
        return _raise();
    }
    return PyLong_FromLong(mode);
}
#endif

static PyObject * PySDL_Texture_GL_Bind(PySDL_Texture *self, PyObject *ign) {
    float w = 0;
    float h = 0;
    if(0 > SDL_GL_BindTexture(self->texture, &w, &h)) {
        return _raise();
    }
    return Py_BuildValue("(ff)", w, h);
}

static PyObject * PySDL_Texture_GL_Unbind(PySDL_Texture *self, PyObject *ign) {
    if(0 > SDL_GL_UnbindTexture(self->texture)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

#if SDL_VERSION_ATLEAST(2,0,12)
// LockToSurface(rect=None) -> Surface over the locked (write-only) region of a
// TEXTUREACCESS_STREAMING texture. Draw into it, then Unlock() to upload; after
// that the Surface is empty (0x0) rather than dangling.
static PyObject * PySDL_Texture_LockToSurface(PySDL_Texture *self, PyObject *args) {
    PyObject *rect_py = NULL;
    if(!PyArg_ParseTuple(args, "|O", &rect_py)) {
        return NULL;
    }
    if(NULL != self->locked || NULL != self->lockbuf.obj) {
        PyErr_SetString(pysdl_Error, "Texture is already locked");
        return NULL;
    }

    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(rect_py && rect_py != Py_None) {
        if(!PyToRect(rect_py, &rect)) {
            return NULL;
        }
        // SDL clips the rect to the texture, which turns a 2-item rect (w and
        // h of -1) into a silent 0x0 lock.
        if(rect.w < 0 || rect.h < 0) {
            PyErr_SetString(PyExc_ValueError, "rect must be (x, y, w, h) with w and h >= 0");
            return NULL;
        }
        rp = &rect;
    }

    SDL_Surface *locked = NULL;
    if(0 > SDL_LockTextureToSurface(self->texture, rp, &locked)) {
        return _raise();
    }
    PySDL_Surface *wrapper = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == wrapper) {
        SDL_UnlockTexture(self->texture);
        return NULL;
    }
    wrapper->surface = locked;  // owned by the texture until Unlock
    wrapper->shouldFree = 0;
    self->locked = Py_NewRef((PyObject *)wrapper);
    return (PyObject *)wrapper;
}
#endif

#if SDL_VERSION_ATLEAST(2,0,16)
// UpdateNV(yplane, ypitch, uvplane, uvpitch, rect=None) for NV12 / NV21 textures.
static PyObject * PySDL_Texture_UpdateNV(PySDL_Texture *self, PyObject *args, PyObject *kwds) {
    Py_buffer yplane, uvplane;
    int ypitch, uvpitch;
    PyObject *rect_py = NULL;

    static char *kwlist[] = {"yplane", "ypitch", "uvplane", "uvpitch", "rect", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "y*iy*i|O", kwlist,
        &yplane, &ypitch, &uvplane, &uvpitch, &rect_py)) {
        return NULL;
    }

    PyObject *result = NULL;
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    int h = 0;
    if(rect_py && rect_py != Py_None) {
        if(!PyToRect(rect_py, &rect)) {
            goto done;
        }
        rp = &rect;
        h = rect.h;
    } else if(0 > SDL_QueryTexture(self->texture, NULL, NULL, NULL, &h)) {
        result = _raise();
        goto done;
    }

    // SDL reads h rows of Y and (h+1)/2 rows of interleaved UV.
    if(ypitch <= 0 || uvpitch <= 0
        || yplane.len < (Py_ssize_t)ypitch * h
        || uvplane.len < (Py_ssize_t)uvpitch * ((h + 1) / 2)) {
        PyErr_SetString(PyExc_ValueError, "plane buffers are too small for the pitches and height");
        goto done;
    }
    if(0 > SDL_UpdateNVTexture(self->texture, rp, yplane.buf, ypitch, uvplane.buf, uvpitch)) {
        result = _raise();
        goto done;
    }
    result = Py_NewRef(Py_None);

done:
    PyBuffer_Release(&yplane);
    PyBuffer_Release(&uvplane);
    return result;
}
#endif
