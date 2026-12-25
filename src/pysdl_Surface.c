#include "pysdl.h"

static int        PySDL_Surface_Type_init    (PySDL_Surface*, PyObject*, PyObject*);
static void       PySDL_Surface_Type_dealloc (PySDL_Surface*);

static PyObject * PySDL_Surface_LockSurface   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_UnlockSurface (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SaveBMP       (PySDL_Surface*, PyObject*, PyObject*);
static PyObject * PySDL_Surface_SavePNG       (PySDL_Surface*, PyObject*, PyObject*);
static PyObject * PySDL_Surface_SaveJPG       (PySDL_Surface*, PyObject*, PyObject*);

static PyObject * PySDL_Surface_Blit          (PySDL_Surface*, PyObject*, PyObject*);
static PyObject * PySDL_Surface_BlitScaled    (PySDL_Surface*, PyObject*, PyObject*);
static PyObject * PySDL_Surface_SoftStretch   (PySDL_Surface*, PyObject*, PyObject*);
static PyObject * PySDL_Surface_FillRect      (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_FillRects     (PySDL_Surface*, PyObject*);

static PyObject * PySDL_Surface_MapRGB        (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_MapRGBA       (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_GetPixelFormat(PySDL_Surface*, PyObject*);

static PyObject * PySDL_Surface_SetColorKey   (PySDL_Surface*, PyObject*, PyObject*);
static PyObject * PySDL_Surface_GetColorKey   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SetBlendMode  (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_GetBlendMode  (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SetColorMod   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_GetColorMod   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SetAlphaMod   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_GetAlphaMod   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SetClipRect   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_GetClipRect   (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SetRLE        (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_SetPalette    (PySDL_Surface*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,9)
static PyObject * PySDL_Surface_HasColorKey   (PySDL_Surface*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_Surface_HasRLE        (PySDL_Surface*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_Surface_SoftStretchLinear (PySDL_Surface*, PyObject*, PyObject*);
#endif

static PyObject * PySDL_Surface_Convert       (PySDL_Surface*, PyObject*);
static PyObject * PySDL_Surface_Duplicate     (PySDL_Surface*, PyObject*);

static PyMethodDef PySDL_Surface_methods[] = {
    { "LockSurface",    (PyCFunction)PySDL_Surface_LockSurface,    METH_NOARGS,
      "LockSurface($self, /)\n--\n\n"
      "Lock the surface for direct access to its pixels.\n"
      "\n"
      "Only an RLE-accelerated surface (SetRLE()) needs it. Locks nest:\n"
      "match each call with UnlockSurface()." },
    { "UnlockSurface",  (PyCFunction)PySDL_Surface_UnlockSurface,  METH_NOARGS,
      "UnlockSurface($self, /)\n--\n\n"
      "Release a lock taken with LockSurface()." },
    { "SaveBMP",        (PyCFunction)PySDL_Surface_SaveBMP,        METH_VARARGS | METH_KEYWORDS,
      "SaveBMP($self, path=None)\n--\n\n"
      "Write the surface to path (a str) as a BMP file, or with no path\n"
      "return the BMP file as bytes." },
    { "SavePNG",        (PyCFunction)PySDL_Surface_SavePNG,        METH_VARARGS | METH_KEYWORDS,
      "SavePNG($self, path=None)\n--\n\n"
      "Write the surface to path (a str) as a PNG file, or with no path\n"
      "return the PNG file as bytes (SDL_image)." },
    { "SaveJPG",        (PyCFunction)PySDL_Surface_SaveJPG,        METH_VARARGS | METH_KEYWORDS,
      "SaveJPG($self, path=None, quality=90)\n--\n\n"
      "Write the surface to path (a str) as a JPEG file, or with no path\n"
      "return the JPEG file as bytes (SDL_image).\n"
      "\n"
      "quality runs from 0 to 100." },

    { "Blit",           (PyCFunction)PySDL_Surface_Blit,           METH_VARARGS | METH_KEYWORDS,
      "Blit($self, src, srcrect=None, dstrect=None)\n--\n\n"
      "Copy the Surface src, or srcrect (x, y, w, h) of it, onto this\n"
      "surface at the position of dstrect.\n"
      "\n"
      "dstrect is (x, y) or (x, y, w, h); its size is ignored, and None means\n"
      "(0, 0). No scaling: use BlitScaled() for that. src's blend mode,\n"
      "colour key and colour / alpha modulation apply, and the result is\n"
      "clipped to this surface's clip rectangle." },
    { "BlitScaled",     (PyCFunction)PySDL_Surface_BlitScaled,     METH_VARARGS | METH_KEYWORDS,
      "BlitScaled($self, src, srcrect=None, dstrect=None)\n--\n\n"
      "Copy the Surface src, or srcrect (x, y, w, h) of it, scaled to fill\n"
      "dstrect (x, y, w, h) of this surface.\n"
      "\n"
      "None for srcrect means all of src, for dstrect all of this surface.\n"
      "Blending and clipping are as for Blit()." },
    { "SoftStretch",    (PyCFunction)PySDL_Surface_SoftStretch,    METH_VARARGS | METH_KEYWORDS,
      "SoftStretch($self, src, srcrect=None, dstrect=None)\n--\n\n"
      "Copy the Surface src, or srcrect (x, y, w, h) of it, stretched to\n"
      "dstrect (x, y, w, h) of this surface with nearest-neighbour scaling.\n"
      "\n"
      "None for srcrect means all of src, for dstrect all of this surface.\n"
      "Both surfaces must have the same pixel format. No blending." },
    { "FillRect",       (PyCFunction)PySDL_Surface_FillRect,       METH_VARARGS,
      "FillRect($self, rect, color, /)\n--\n\n"
      "Fill rect (x, y, w, h) with color; None fills the clip rectangle\n"
      "(by default the whole surface).\n"
      "\n"
      "color is a pixel value (int) or (r, g, b[, a]), mapped to this\n"
      "surface's format. The fill is clipped to the clip rectangle and does\n"
      "not blend." },
    { "FillRects",      (PyCFunction)PySDL_Surface_FillRects,      METH_VARARGS,
      "FillRects($self, rects, color, /)\n--\n\n"
      "Fill each (x, y, w, h) rect in a list with color.\n"
      "\n"
      "color is as for FillRect()." },

    { "MapRGB",         (PyCFunction)PySDL_Surface_MapRGB,         METH_O,
      "MapRGB($self, color, /)\n--\n\n"
      "Return the pixel value of an opaque colour in this surface's format.\n"
      "\n"
      "color is (r, g, b[, a]); any alpha is ignored." },
    { "MapRGBA",        (PyCFunction)PySDL_Surface_MapRGBA,        METH_O,
      "MapRGBA($self, color, /)\n--\n\n"
      "Return the pixel value of a colour in this surface's format.\n"
      "\n"
      "color is (r, g, b[, a]); alpha defaults to 255." },
    { "GetPixelFormat", (PyCFunction)PySDL_Surface_GetPixelFormat, METH_NOARGS,
      "GetPixelFormat($self, /)\n--\n\n"
      "Return a new PixelFormat for this surface's pixel format.\n"
      "\n"
      "It is a standalone copy made from the format enum: it has no palette,\n"
      "even when the surface has one." },

    { "SetColorKey",    (PyCFunction)PySDL_Surface_SetColorKey,    METH_VARARGS | METH_KEYWORDS,
      "SetColorKey($self, key, enable=True)\n--\n\n"
      "Make pixels of colour key transparent when this surface is blitted,\n"
      "or with enable=False turn the colour key off.\n"
      "\n"
      "key is a pixel value (int) or (r, g, b[, a]), mapped to this\n"
      "surface's format." },
    { "GetColorKey",    (PyCFunction)PySDL_Surface_GetColorKey,    METH_NOARGS,
      "GetColorKey($self, /)\n--\n\n"
      "Return the colour key as a pixel value, or None if none is set." },
    { "SetBlendMode",   (PyCFunction)PySDL_Surface_SetBlendMode,   METH_O,
      "SetBlendMode($self, mode, /)\n--\n\n"
      "Set the blend mode (SDL2.BLENDMODE_*) used when this surface is\n"
      "blitted." },
    { "GetBlendMode",   (PyCFunction)PySDL_Surface_GetBlendMode,   METH_NOARGS,
      "GetBlendMode($self, /)\n--\n\n"
      "Return the blend mode (SDL2.BLENDMODE_*)." },
    { "SetColorMod",    (PyCFunction)PySDL_Surface_SetColorMod,    METH_VARARGS,
      "SetColorMod($self, r, g, b, /)\n--\n\n"
      "Set the colour multiplied into blits from this surface; each 0-255." },
    { "GetColorMod",    (PyCFunction)PySDL_Surface_GetColorMod,    METH_NOARGS,
      "GetColorMod($self, /)\n--\n\n"
      "Return the colour modulation as (r, g, b)." },
    { "SetAlphaMod",    (PyCFunction)PySDL_Surface_SetAlphaMod,    METH_O,
      "SetAlphaMod($self, alpha, /)\n--\n\n"
      "Set the alpha multiplied into blits from this surface, 0-255." },
    { "GetAlphaMod",    (PyCFunction)PySDL_Surface_GetAlphaMod,    METH_NOARGS,
      "GetAlphaMod($self, /)\n--\n\n"
      "Return the alpha modulation, 0-255." },
    { "SetClipRect",    (PyCFunction)PySDL_Surface_SetClipRect,    METH_O,
      "SetClipRect($self, rect, /)\n--\n\n"
      "Clip blits and fills into this surface to rect (x, y, w, h), or to\n"
      "the whole surface if rect is None.\n"
      "\n"
      "Return False if rect misses the surface (everything is then\n"
      "clipped away), else True." },
    { "GetClipRect",    (PyCFunction)PySDL_Surface_GetClipRect,    METH_NOARGS,
      "GetClipRect($self, /)\n--\n\n"
      "Return the clip rectangle as (x, y, w, h)." },
    { "SetRLE",         (PyCFunction)PySDL_Surface_SetRLE,         METH_O,
      "SetRLE($self, enable, /)\n--\n\n"
      "Turn RLE acceleration of blits from this surface on or off.\n"
      "\n"
      "It speeds up colour-keyed and alpha blits; the surface must then be\n"
      "locked (LockSurface()) for direct pixel access." },
    { "SetPalette",     (PyCFunction)PySDL_Surface_SetPalette,     METH_O,
      "SetPalette($self, palette, /)\n--\n\n"
      "Use an SDL2.Palette for this indexed surface.\n"
      "\n"
      "SDL counts its own reference to the palette, so the Palette object\n"
      "may be dropped afterwards. Raises TypeError for anything else, and\n"
      "SDL2.error for an empty Palette (SDL2.Palette() or ncolors <= 0)." },
#if SDL_VERSION_ATLEAST(2,0,9)
    { "HasColorKey",    (PyCFunction)PySDL_Surface_HasColorKey,    METH_NOARGS,
      "HasColorKey($self, /)\n--\n\n"
      "Return True if the surface has a colour key.\n"
      "\n"
      "Requires SDL >= 2.0.9." },
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
    { "HasRLE",         (PyCFunction)PySDL_Surface_HasRLE,         METH_NOARGS,
      "HasRLE($self, /)\n--\n\n"
      "Return True if RLE acceleration is enabled.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
    { "SoftStretchLinear", (PyCFunction)PySDL_Surface_SoftStretchLinear, METH_VARARGS | METH_KEYWORDS,
      "SoftStretchLinear($self, src, srcrect=None, dstrect=None)\n--\n\n"
      "Copy the Surface src, or srcrect (x, y, w, h) of it, stretched to\n"
      "dstrect (x, y, w, h) of this surface with bilinear filtering.\n"
      "\n"
      "None for srcrect means all of src, for dstrect all of this surface.\n"
      "Both surfaces must have the same 32-bit pixel format. No blending.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
#endif

    { "Convert",        (PyCFunction)PySDL_Surface_Convert,        METH_VARARGS,
      "Convert($self, format, flags=0, /)\n--\n\n"
      "Return a new Surface holding this one converted to format.\n"
      "\n"
      "format is an SDL2.PIXELFORMAT_* int or a PixelFormat (whose palette,\n"
      "if any, is used). flags is unused by SDL; leave it 0. Raises\n"
      "TypeError for any other format." },
    { "Duplicate",      (PyCFunction)PySDL_Surface_Duplicate,      METH_NOARGS,
      "Duplicate($self, /)\n--\n\n"
      "Return a new Surface holding a copy of this one." },
    { NULL }
};

#define PySDL_SURFACE_WIDTH  0
#define PySDL_SURFACE_HEIGHT 1
#define PySDL_SURFACE_BPP    2
#define PySDL_SURFACE_FORMAT 3
#define PySDL_SURFACE_PIXELS 4
#define PySDL_SURFACE_PITCH  5

static PyObject * PySDL_Surface_getter (PyObject*, void*);
static int        PySDL_Surface_setter (PyObject*, PyObject*, void*);

static PyGetSetDef PySDL_Surface_getset[] = {
    { "w",      PySDL_Surface_getter, NULL,                 "Width in pixels.", (void*)PySDL_SURFACE_WIDTH  },
    { "h",      PySDL_Surface_getter, NULL,                 "Height in pixels.", (void*)PySDL_SURFACE_HEIGHT },
    { "bpp",    PySDL_Surface_getter, NULL,                 "Bits per pixel.", (void*)PySDL_SURFACE_BPP    },
    { "pitch",  PySDL_Surface_getter, NULL,                 "Length of a row of pixels in bytes.", (void*)PySDL_SURFACE_PITCH  },
    { "format", PySDL_Surface_getter, NULL,                 "The pixel-format enum (SDL2.PIXELFORMAT_*).", (void*)PySDL_SURFACE_FORMAT },
    { "pixels", PySDL_Surface_getter, PySDL_Surface_setter,
      "The pixel data: a bytes copy of pitch * h bytes, read under a lock\n"
      "if the surface is RLE-accelerated.\n"
      "\n"
      "Assigning bytes (not another buffer type) copies them to the start of\n"
      "the pixel data under a lock; more than pitch * h bytes raises\n"
      "ValueError. It can't be deleted.", (void*)PySDL_SURFACE_PIXELS },
    { NULL }
};

PyTypeObject PySDL_Surface_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Surface",
    .tp_basicsize = sizeof(PySDL_Surface),
    .tp_dealloc   = (destructor)PySDL_Surface_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "A block of pixels in memory (SDL_Surface), drawn on by the CPU.\n"
                    "\n"
                    "Surfaces are not constructed directly (SDL2.Surface() gives an empty\n"
                    "object whose methods and attributes raise SDL2.error). They come from\n"
                    "SDL2.LoadBMP(), SDL2.LoadImage() and the other SDL_image loaders, the\n"
                    "SDL2.CreateRGBSurface*() functions, Convert(), Duplicate(),\n"
                    "Window.GetWindowSurface(), Texture.LockToSurface() and the Font\n"
                    "render methods.\n"
                    "\n"
                    "A surface made by the binding is freed when the object is dropped;\n"
                    "a ...From surface also keeps the caller's buffer alive until then.\n"
                    "A window surface or locked-texture surface belongs to SDL: when SDL\n"
                    "frees it (after a window resize, on Quit, on Texture.Unlock()) the\n"
                    "object is emptied to a 0x0 surface rather than left dangling, and a\n"
                    "software Renderer drawing into it is destroyed.",
    .tp_methods   = PySDL_Surface_methods,
    .tp_getset    = PySDL_Surface_getset,
    .tp_init      = (initproc)PySDL_Surface_Type_init,
    .tp_new       = PyType_GenericNew
};

static int PySDL_Surface_Type_init(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    // tp_new zeroes the fields. A repeated __init__() must not drop what the
    // object already holds: a window surface would stay registered after the
    // object is freed, and a ...From buffer would stay pinned.
    if(NULL == self->surface) {
        self->shouldFree = 1;
    }
    return 0;
}

void PySDL_SurfaceDetach(PySDL_Surface *self) {
    PySDL_RendererSurfaceGone(self);  // a software renderer must not draw into it any more
    // The old surface is SDL's to free (or already freed): don't touch it.
    self->surface = SDL_CreateRGBSurfaceWithFormat(0, 0, 0, 32, SDL_PIXELFORMAT_RGBA32);
    self->shouldFree = 1;
    self->window_id = 0;
}

static void PySDL_Surface_Type_dealloc(PySDL_Surface *self) {
    if(0 != self->window_id) {
        PySDL_WindowSurfaceForget(self);
    }
    if(NULL != self->surface) {
        if(self->shouldFree) {
            SDL_FreeSurface(self->surface);
        }
        self->surface = NULL;
    }
    if(NULL != self->pixels.obj) {
        PyBuffer_Release(&self->pixels);
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, SDL_GetError());
    return NULL;
}

// Every method and attribute goes through this: SDL2.Surface() from Python
// (and a failed PySDL_SurfaceDetach) leaves a NULL surface, which most SDL
// surface functions dereference.
static SDL_Surface * _surf(PySDL_Surface *self) {
    if(NULL == self->surface) {
        PyErr_SetString(pysdl_Error, "Surface is not initialised");
        return NULL;
    }
    return self->surface;
}

// Wrap a freshly created SDL_Surface (ownership transferred).
static PyObject * _wrap(SDL_Surface *surface) {
    if(NULL == surface) {
        return _raise();
    }
    PySDL_Surface *wrapper = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == wrapper) {
        SDL_FreeSurface(surface);
        return NULL;
    }
    wrapper->surface = surface;
    return (PyObject *)wrapper;
}

//=========================================================
// attributes
//=========================================================

static PyObject * PySDL_Surface_getter(PyObject *self, void *param) {
    SDL_Surface *surface = _surf((PySDL_Surface *)self);
    if(NULL == surface) {
        return NULL;
    }

    switch((long)param) {
    case PySDL_SURFACE_WIDTH:  return PyLong_FromLong(surface->w);
    case PySDL_SURFACE_HEIGHT: return PyLong_FromLong(surface->h);
    case PySDL_SURFACE_BPP:    return PyLong_FromLong(surface->format->BitsPerPixel);
    case PySDL_SURFACE_PITCH:  return PyLong_FromLong(surface->pitch);
    case PySDL_SURFACE_FORMAT: return PyLong_FromUnsignedLong(surface->format->format);
    case PySDL_SURFACE_PIXELS: {
        // An RLE surface keeps its pixels encoded (or freed) until locked.
        int lock = SDL_MUSTLOCK(surface);
        if(lock && 0 > SDL_LockSurface(surface)) {
            return _raise();
        }
        PyObject *pixels = PyBytes_FromStringAndSize(surface->pixels,
            surface->pixels ? (Py_ssize_t)surface->pitch * surface->h : 0);
        if(lock) {
            SDL_UnlockSurface(surface);
        }
        return pixels;
    }
    }

    Py_RETURN_NONE;
}

static int PySDL_Surface_setter(PyObject *self, PyObject *value, void *param) {
    char *buff;
    Py_ssize_t len;

    if((long)param != PySDL_SURFACE_PIXELS) {
        return 0;
    }
    if(NULL == value) {
        PyErr_SetString(PyExc_AttributeError, "cannot delete the pixels attribute");
        return -1;
    }
    SDL_Surface *surface = _surf((PySDL_Surface *)self);
    if(NULL == surface) {
        return -1;
    }

    if(0 > PyBytes_AsStringAndSize(value, &buff, &len)) {
        return -1;
    }

    Py_ssize_t size = (Py_ssize_t)surface->pitch * surface->h;
    if(len > size) {
        PyErr_SetString(PyExc_ValueError, "too many bytes for this surface");
        return -1;
    }

    if(0 > SDL_LockSurface(surface)) {
        _raise();
        return -1;
    }
    memcpy(surface->pixels, buff, len);
    SDL_UnlockSurface(surface);
    return 0;
}

//=========================================================
// locking / saving
//=========================================================

static PyObject * PySDL_Surface_LockSurface(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    if(0 > SDL_LockSurface(surface)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_UnlockSurface(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    SDL_UnlockSurface(surface);
    Py_RETURN_NONE;
}

// SaveBMP(path=None) / SavePNG(path=None) / SaveJPG(path=None, quality=90):
// write the file, or with no path return the encoded image as bytes.
enum { SAVE_PNG, SAVE_JPG, SAVE_BMP };

static PyObject * _save_image(PySDL_Surface *self, const char *path, int kind, int quality) {
    SDL_Surface *surface = _surf(self);  // before the file is created
    if(NULL == surface) {
        return NULL;
    }
    SDL_RWops *rw = path ? SDL_RWFromFile(path, "wb") : PySDL_RWBuffer();
    if(NULL == rw) {
        return PyErr_Occurred() ? NULL : _raise();
    }
    int rc = (SAVE_JPG == kind) ? IMG_SaveJPG_RW(surface, rw, 0, quality)
           : (SAVE_BMP == kind) ? SDL_SaveBMP_RW(surface, rw, 0)
           : IMG_SavePNG_RW(surface, rw, 0);
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());  // IMG_GetError is SDL_GetError
        SDL_RWclose(rw);
        return NULL;
    }
    if(NULL == path) {
        return PySDL_RWBufferBytes(rw);
    }
    if(0 > SDL_RWclose(rw)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_SavePNG(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    const char *path = NULL;
    static char *kwlist[] = {"path", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|z", kwlist, &path)) {
        return NULL;
    }
    return _save_image(self, path, SAVE_PNG, 0);
}

static PyObject * PySDL_Surface_SaveBMP(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    const char *path = NULL;
    static char *kwlist[] = {"path", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|z", kwlist, &path)) {
        return NULL;
    }
    return _save_image(self, path, SAVE_BMP, 0);
}

static PyObject * PySDL_Surface_SaveJPG(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    const char *path = NULL;
    int quality = 90;
    static char *kwlist[] = {"path", "quality", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|zi", kwlist, &path, &quality)) {
        return NULL;
    }
    return _save_image(self, path, SAVE_JPG, quality);
}

//=========================================================
// blitting
//=========================================================

// Shared parser for the (src, srcrect, dstrect) blit signature: the SDL
// surfaces of src and of self (dst), and the rects (NULL for None).
static int _blit_args(PySDL_Surface *self, PyObject *args, PyObject *kwds, SDL_Surface **src, SDL_Surface **dst,
                      SDL_Rect *srcrect, SDL_Rect **sr, SDL_Rect *dstrect, SDL_Rect **dr) {
    PySDL_Surface *src_py;
    PyObject *srcrect_py = NULL;
    PyObject *dstrect_py = NULL;
    static char *kwlist[] = {"src", "srcrect", "dstrect", NULL};

    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O!|OO", kwlist,
        &PySDL_Surface_Type, &src_py, &srcrect_py, &dstrect_py)) {
        return 0;
    }
    if(NULL == (*src = _surf(src_py)) || NULL == (*dst = _surf(self))) {
        return 0;
    }

    *sr = NULL;
    *dr = NULL;
    if(srcrect_py && srcrect_py != Py_None) {
        if(!PyToRect(srcrect_py, srcrect)) {
            return 0;
        }
        *sr = srcrect;
    }
    if(dstrect_py && dstrect_py != Py_None) {
        if(!PyToRect(dstrect_py, dstrect)) {
            return 0;
        }
        *dr = dstrect;
    }
    return 1;
}

static PyObject * PySDL_Surface_Blit(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    SDL_Surface *src, *dst;
    SDL_Rect srcrect, dstrect;
    SDL_Rect *sr, *dr;

    if(!_blit_args(self, args, kwds, &src, &dst, &srcrect, &sr, &dstrect, &dr)) {
        return NULL;
    }
    if(0 > SDL_BlitSurface(src, sr, dst, dr)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_BlitScaled(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    SDL_Surface *src, *dst;
    SDL_Rect srcrect, dstrect;
    SDL_Rect *sr, *dr;

    if(!_blit_args(self, args, kwds, &src, &dst, &srcrect, &sr, &dstrect, &dr)) {
        return NULL;
    }
    if(0 > SDL_BlitScaled(src, sr, dst, dr)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_SoftStretch(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    SDL_Surface *src, *dst;
    SDL_Rect srcrect, dstrect;
    SDL_Rect *sr, *dr;

    if(!_blit_args(self, args, kwds, &src, &dst, &srcrect, &sr, &dstrect, &dr)) {
        return NULL;
    }
    if(0 > SDL_SoftStretch(src, sr, dst, dr)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

#if SDL_VERSION_ATLEAST(2,0,16)
// Bilinear-filtered SoftStretch; both surfaces must share a 32-bit format.
static PyObject * PySDL_Surface_SoftStretchLinear(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    SDL_Surface *src, *dst;
    SDL_Rect srcrect, dstrect;
    SDL_Rect *sr, *dr;

    if(!_blit_args(self, args, kwds, &src, &dst, &srcrect, &sr, &dstrect, &dr)) {
        return NULL;
    }
    if(0 > SDL_SoftStretchLinear(src, sr, dst, dr)) {
        return _raise();
    }
    Py_RETURN_NONE;
}
#endif

static PyObject * PySDL_Surface_FillRect(PySDL_Surface *self, PyObject *args) {
    PyObject *rect_py;
    PyObject *color_py;
    if(!PyArg_ParseTuple(args, "OO", &rect_py, &color_py)) {
        return NULL;
    }
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }

    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(rect_py != Py_None) {
        if(!PyToRect(rect_py, &rect)) {
            return NULL;
        }
        rp = &rect;
    }

    Uint32 color;
    if(!PyToPixel(color_py, surface->format, &color)) {
        return NULL;
    }
    if(0 > SDL_FillRect(surface, rp, color)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_FillRects(PySDL_Surface *self, PyObject *args) {
    PyObject *rects_py;
    PyObject *color_py;
    if(!PyArg_ParseTuple(args, "OO", &rects_py, &color_py)) {
        return NULL;
    }
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }

    PyObject *fast = PySequence_Fast(rects_py, "expected a list of (x, y, w, h) rects");
    if(NULL == fast) {
        return NULL;
    }
    Py_ssize_t n = PySequence_Fast_GET_SIZE(fast);
    SDL_Rect *rects = PyMem_New(SDL_Rect, n > 0 ? n : 1);
    if(NULL == rects) {
        Py_DECREF(fast);
        return PyErr_NoMemory();
    }
    for(Py_ssize_t idx = 0; idx < n; ++idx) {
        if(!PyToRect(PySequence_Fast_GET_ITEM(fast, idx), &rects[idx])) {
            PyMem_Free(rects);
            Py_DECREF(fast);
            return NULL;
        }
    }
    Py_DECREF(fast);

    Uint32 color;
    if(!PyToPixel(color_py, surface->format, &color)) {
        PyMem_Free(rects);
        return NULL;
    }

    int rc = SDL_FillRects(surface, rects, (int)n, color);
    PyMem_Free(rects);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

//=========================================================
// pixel format
//=========================================================

static PyObject * PySDL_Surface_MapRGB(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    SDL_Color c;
    if(NULL == surface || !PyToColor(arg, &c)) {
        return NULL;
    }
    return PyLong_FromUnsignedLong(SDL_MapRGB(surface->format, c.r, c.g, c.b));
}

static PyObject * PySDL_Surface_MapRGBA(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    SDL_Color c;
    if(NULL == surface || !PyToColor(arg, &c)) {
        return NULL;
    }
    return PyLong_FromUnsignedLong(SDL_MapRGBA(surface->format, c.r, c.g, c.b, c.a));
}

static PyObject * PySDL_Surface_GetPixelFormat(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    // A standalone copy of the format enum (no shared palette).
    SDL_PixelFormat *format = SDL_AllocFormat(surface->format->format);
    if(NULL == format) {
        return _raise();
    }
    PySDL_PixelFormat *wrapper = (PySDL_PixelFormat *)PySDL_New(&PySDL_PixelFormat_Type);
    if(NULL == wrapper) {
        SDL_FreeFormat(format);
        return NULL;
    }
    wrapper->format = format;
    return (PyObject *)wrapper;
}

//=========================================================
// surface state
//=========================================================

static PyObject * PySDL_Surface_SetColorKey(PySDL_Surface *self, PyObject *args, PyObject *kwds) {
    PyObject *key_py;
    int enable = 1;

    static char *kwlist[] = {"key", "enable", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O|p", kwlist, &key_py, &enable)) {
        return NULL;
    }
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }

    Uint32 key;
    if(!PyToPixel(key_py, surface->format, &key)) {
        return NULL;
    }
    if(0 > SDL_SetColorKey(surface, enable ? SDL_TRUE : SDL_FALSE, key)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_GetColorKey(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    Uint32 key = 0;
    if(0 > SDL_GetColorKey(surface, &key)) {
        SDL_ClearError();  // "surface doesn't have a colorkey" is not an error here
        Py_RETURN_NONE;
    }
    return PyLong_FromUnsignedLong(key);
}

#if SDL_VERSION_ATLEAST(2,0,9)
static PyObject * PySDL_Surface_HasColorKey(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    return PyBool_FromLong(SDL_HasColorKey(surface));
}
#endif

static PyObject * PySDL_Surface_SetBlendMode(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    long mode = PyLong_AsLong(arg);
    if(-1 == mode && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetSurfaceBlendMode(surface, (SDL_BlendMode)mode)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_GetBlendMode(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    SDL_BlendMode mode = SDL_BLENDMODE_NONE;
    if(0 > SDL_GetSurfaceBlendMode(surface, &mode)) {
        return _raise();
    }
    return PyLong_FromLong(mode);
}

static PyObject * PySDL_Surface_SetColorMod(PySDL_Surface *self, PyObject *args) {
    unsigned char r, g, b;
    if(!PyArg_ParseTuple(args, "bbb", &r, &g, &b)) {
        return NULL;
    }
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    if(0 > SDL_SetSurfaceColorMod(surface, r, g, b)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_GetColorMod(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    Uint8 r = 0, g = 0, b = 0;
    if(0 > SDL_GetSurfaceColorMod(surface, &r, &g, &b)) {
        return _raise();
    }
    return Py_BuildValue("(iii)", r, g, b);
}

static PyObject * PySDL_Surface_SetAlphaMod(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    long a = PyLong_AsLong(arg);
    if(-1 == a && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetSurfaceAlphaMod(surface, (Uint8)a)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_GetAlphaMod(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    Uint8 a = 0;
    if(0 > SDL_GetSurfaceAlphaMod(surface, &a)) {
        return _raise();
    }
    return PyLong_FromLong(a);
}

static PyObject * PySDL_Surface_SetClipRect(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    return PyBool_FromLong(SDL_SetClipRect(surface, rp));
}

static PyObject * PySDL_Surface_GetClipRect(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    SDL_Rect rect;
    SDL_GetClipRect(surface, &rect);
    return RectToPy(&rect);
}

#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_Surface_HasRLE(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    return PyBool_FromLong(SDL_HasSurfaceRLE(surface));
}
#endif

static PyObject * PySDL_Surface_SetRLE(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    int enable = PyObject_IsTrue(arg);
    if(-1 == enable) {
        return NULL;
    }
    if(0 > SDL_SetSurfaceRLE(surface, enable)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Surface_SetPalette(PySDL_Surface *self, PyObject *arg) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    if(!PyObject_TypeCheck(arg, &PySDL_Palette_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Palette");
        return NULL;
    }
    // A NULL palette would make SDL silently drop the surface's palette.
    SDL_Palette *palette = ((PySDL_Palette *)arg)->palette;
    if(NULL == palette) {
        PyErr_SetString(pysdl_Error, "Palette is not initialized");
        return NULL;
    }
    if(0 > SDL_SetSurfacePalette(surface, palette)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

//=========================================================
// conversion
//=========================================================

static PyObject * PySDL_Surface_Convert(PySDL_Surface *self, PyObject *args) {
    PyObject *format_py;
    unsigned int flags = 0;
    if(!PyArg_ParseTuple(args, "O|I", &format_py, &flags)) {
        return NULL;
    }
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }

    SDL_Surface *converted = NULL;
    if(PyObject_TypeCheck(format_py, &PySDL_PixelFormat_Type)) {
        converted = SDL_ConvertSurface(surface, ((PySDL_PixelFormat *)format_py)->format, flags);
    } else if(PyLong_Check(format_py)) {
        unsigned long format = PyLong_AsUnsignedLong(format_py);
        if((unsigned long)-1 == format && PyErr_Occurred()) {
            return NULL;
        }
        converted = SDL_ConvertSurfaceFormat(surface, (Uint32)format, flags);
    } else {
        PyErr_SetString(PyExc_TypeError, "expected a pixel-format enum int or SDL2.PixelFormat");
        return NULL;
    }
    return _wrap(converted);
}

static PyObject * PySDL_Surface_Duplicate(PySDL_Surface *self, PyObject *ign) {
    SDL_Surface *surface = _surf(self);
    if(NULL == surface) {
        return NULL;
    }
    return _wrap(SDL_DuplicateSurface(surface));
}
