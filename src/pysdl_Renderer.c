#include "pysdl.h"

static int        PySDL_Renderer_Type_init    (PySDL_Renderer*, PyObject*, PyObject*);
static void       PySDL_Renderer_Type_dealloc (PySDL_Renderer*);

static PyObject * PySDL_Renderer_CreateTextureFromSurface (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_LoadTexture              (PySDL_Renderer*, PyObject*, PyObject*);

static PyObject * PySDL_Renderer_Clear             (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_Present           (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_Flush             (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_Copy              (PySDL_Renderer*, PyObject*, PyObject*);
static PyObject * PySDL_Renderer_CopyEx            (PySDL_Renderer*, PyObject*, PyObject*);
static PyObject * PySDL_Renderer_CopyF             (PySDL_Renderer*, PyObject*, PyObject*);
static PyObject * PySDL_Renderer_CopyExF           (PySDL_Renderer*, PyObject*, PyObject*);

static PyObject * PySDL_Renderer_DrawPoint         (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_DrawPoints        (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_DrawLine          (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_DrawLines         (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_DrawRect          (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_DrawRects         (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_FillRect          (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_FillRects         (PySDL_Renderer*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Renderer_RenderGeometry    (PySDL_Renderer*, PyObject*, PyObject*);
#endif

static PyObject * PySDL_Renderer_SetRenderDrawColor     (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetRenderDrawColor     (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_SetRenderDrawBlendMode (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetRenderDrawBlendMode (PySDL_Renderer*, PyObject*);

static PyObject * PySDL_Renderer_SetViewport       (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetViewport       (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_SetClipRect       (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetClipRect       (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_IsClipEnabled     (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_SetScale          (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetScale          (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_SetLogicalSize    (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetLogicalSize    (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_SetIntegerScale   (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetIntegerScale   (PySDL_Renderer*, PyObject*);

static PyObject * PySDL_Renderer_SetRenderTarget      (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetRenderTarget      (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_RenderTargetSupported(PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_ReadPixels           (PySDL_Renderer*, PyObject*, PyObject*);

static PyObject * PySDL_Renderer_GetRendererInfo       (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_GetRendererOutputSize (PySDL_Renderer*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,8)
static PyObject * PySDL_Renderer_RenderGetMetalLayer          (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_RenderGetMetalCommandEncoder (PySDL_Renderer*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Renderer_RenderSetVSync         (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_RenderWindowToLogical  (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_RenderLogicalToWindow  (PySDL_Renderer*, PyObject*);
static PyObject * PySDL_Renderer_RenderGeometryRaw      (PySDL_Renderer*, PyObject*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,22)
static PyObject * PySDL_Renderer_RenderGetWindow        (PySDL_Renderer*, PyObject*);
#endif

static PyMethodDef PySDL_Renderer_methods[] = {
    { "CreateTextureFromSurface", (PyCFunction)PySDL_Renderer_CreateTextureFromSurface, METH_O,
      "CreateTextureFromSurface($self, surface, /)\n--\n\n"
      "Return a new static Texture holding a copy of a Surface's pixels.\n"
      "\n"
      "Raises TypeError for anything but a Surface." },
    { "LoadTexture",              (PyCFunction)PySDL_Renderer_LoadTexture,              METH_VARARGS | METH_KEYWORDS,
      "LoadTexture($self, src, type=None)\n--\n\n"
      "Load an image file into a new Texture (SDL_image).\n"
      "\n"
      "src is a path (str or os.PathLike) or the file's contents as a\n"
      "bytes-like object. type names the format, such as \"TGA\", for a file\n"
      "SDL_image can't identify from its contents. The GIL is released while\n"
      "loading." },

    { "Clear",                    (PyCFunction)PySDL_Renderer_Clear,                    METH_NOARGS,
      "Clear($self, /)\n--\n\n"
      "Fill the whole target with the draw colour, ignoring the viewport and\n"
      "clip rectangle." },
    { "Present",                  (PyCFunction)PySDL_Renderer_Present,                  METH_NOARGS,
      "Present($self, /)\n--\n\n"
      "Show on the window everything drawn since the last Present()." },
    { "RenderFlush",              (PyCFunction)PySDL_Renderer_Flush,                    METH_NOARGS,
      "RenderFlush($self, /)\n--\n\n"
      "Send queued drawing commands to the graphics API now.\n"
      "\n"
      "Only needed when mixing SDL rendering with direct graphics-API calls.\n"
      "Does nothing when built against SDL older than 2.0.10." },
    { "Copy",                     (PyCFunction)PySDL_Renderer_Copy,                     METH_VARARGS | METH_KEYWORDS,
      "Copy($self, texture, src=None, dst=None)\n--\n\n"
      "Draw a Texture, or src (x, y, w, h) of it, scaled into dst\n"
      "(x, y, w, h) of the target.\n"
      "\n"
      "None for src means the whole texture, for dst the whole target. The\n"
      "rects are integers; CopyF() takes a float dst." },
    { "CopyEx",                   (PyCFunction)PySDL_Renderer_CopyEx,                   METH_VARARGS | METH_KEYWORDS,
      "CopyEx($self, texture, src=None, dst=None, angle=0.0, center=None, flip=SDL2.FLIP_NONE)\n--\n\n"
      "As Copy(), rotated and flipped.\n"
      "\n"
      "angle is in degrees, clockwise, about center: an (x, y) point\n"
      "relative to dst, or None for the middle of dst. flip is\n"
      "SDL2.FLIP_NONE, SDL2.FLIP_HORIZONTAL, SDL2.FLIP_VERTICAL or both of\n"
      "the last two or-ed together." },
    { "CopyF",                    (PyCFunction)PySDL_Renderer_CopyF,                    METH_VARARGS | METH_KEYWORDS,
      "CopyF($self, texture, src=None, dst=None)\n--\n\n"
      "As Copy(), with a float dst (x, y, w, h) for sub-pixel placement.\n"
      "\n"
      "src stays an integer rect." },
    { "CopyExF",                  (PyCFunction)PySDL_Renderer_CopyExF,                  METH_VARARGS | METH_KEYWORDS,
      "CopyExF($self, texture, src=None, dst=None, angle=0.0, center=None, flip=SDL2.FLIP_NONE)\n--\n\n"
      "As CopyEx(), with a float dst (x, y, w, h) and a float center (x, y).\n"
      "\n"
      "src stays an integer rect." },

    { "DrawPoint",                (PyCFunction)PySDL_Renderer_DrawPoint,                METH_VARARGS,
      "DrawPoint($self, x, y, /)\n--\n\n"
      "Draw a point in the draw colour.\n"
      "\n"
      "Like every Draw / Fill method this takes int or float coordinates and\n"
      "uses the draw colour and draw blend mode." },
    { "DrawPoints",               (PyCFunction)PySDL_Renderer_DrawPoints,               METH_O,
      "DrawPoints($self, points, /)\n--\n\n"
      "Draw each (x, y) point in a list." },
    { "DrawLine",                 (PyCFunction)PySDL_Renderer_DrawLine,                 METH_VARARGS,
      "DrawLine($self, x1, y1, x2, y2, /)\n--\n\n"
      "Draw a line from (x1, y1) to (x2, y2)." },
    { "DrawLines",                (PyCFunction)PySDL_Renderer_DrawLines,                METH_O,
      "DrawLines($self, points, /)\n--\n\n"
      "Draw connected lines through a list of (x, y) points." },
    { "DrawRect",                 (PyCFunction)PySDL_Renderer_DrawRect,                 METH_O,
      "DrawRect($self, rect, /)\n--\n\n"
      "Draw the outline of rect (x, y, w, h), or of the whole target if rect\n"
      "is None." },
    { "DrawRects",                (PyCFunction)PySDL_Renderer_DrawRects,                METH_O,
      "DrawRects($self, rects, /)\n--\n\n"
      "Draw the outline of each (x, y, w, h) rect in a list." },
    { "FillRect",                 (PyCFunction)PySDL_Renderer_FillRect,                 METH_O,
      "FillRect($self, rect, /)\n--\n\n"
      "Fill rect (x, y, w, h), or the whole target if rect is None." },
    { "FillRects",                (PyCFunction)PySDL_Renderer_FillRects,                METH_O,
      "FillRects($self, rects, /)\n--\n\n"
      "Fill each (x, y, w, h) rect in a list." },
#if SDL_VERSION_ATLEAST(2,0,18)
    { "RenderGeometry",           (PyCFunction)PySDL_Renderer_RenderGeometry,           METH_VARARGS | METH_KEYWORDS,
      "RenderGeometry($self, texture, vertices, indices=None)\n--\n\n"
      "Draw triangles from a list of vertices, textured with a Texture or\n"
      "untextured if texture is None.\n"
      "\n"
      "Each vertex is (position, color[, tex_coord]): position (x, y) in\n"
      "floats, color (r, g, b[, a]) and tex_coord (u, v) from 0.0 to 1.0,\n"
      "default (0, 0). Without indices each three vertices make a triangle;\n"
      "indices is a list of ints into vertices, three per triangle. Raises\n"
      "ValueError for a vertex of the wrong length.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif

    { "SetRenderDrawColor",       (PyCFunction)PySDL_Renderer_SetRenderDrawColor,       METH_VARARGS,
      "SetRenderDrawColor($self, r, g, b, a=255, /)\n--\n\n"
      "Set the colour used by Clear() and the Draw / Fill methods; each\n"
      "0-255." },
    { "GetRenderDrawColor",       (PyCFunction)PySDL_Renderer_GetRenderDrawColor,       METH_NOARGS,
      "GetRenderDrawColor($self, /)\n--\n\n"
      "Return the draw colour as (r, g, b, a)." },
    { "SetRenderDrawBlendMode",   (PyCFunction)PySDL_Renderer_SetRenderDrawBlendMode,   METH_O,
      "SetRenderDrawBlendMode($self, mode, /)\n--\n\n"
      "Set the blend mode (SDL2.BLENDMODE_*) of the Draw / Fill methods." },
    { "GetRenderDrawBlendMode",   (PyCFunction)PySDL_Renderer_GetRenderDrawBlendMode,   METH_NOARGS,
      "GetRenderDrawBlendMode($self, /)\n--\n\n"
      "Return the draw blend mode (SDL2.BLENDMODE_*)." },

    { "RenderSetViewport",        (PyCFunction)PySDL_Renderer_SetViewport,              METH_O,
      "RenderSetViewport($self, rect, /)\n--\n\n"
      "Draw into rect (x, y, w, h) of the target, with coordinates relative\n"
      "to its corner; None means the whole target." },
    { "RenderGetViewport",        (PyCFunction)PySDL_Renderer_GetViewport,              METH_NOARGS,
      "RenderGetViewport($self, /)\n--\n\n"
      "Return the viewport as (x, y, w, h)." },
    { "RenderSetClipRect",        (PyCFunction)PySDL_Renderer_SetClipRect,              METH_O,
      "RenderSetClipRect($self, rect, /)\n--\n\n"
      "Clip drawing to rect (x, y, w, h), relative to the viewport, or turn\n"
      "clipping off with None." },
    { "RenderGetClipRect",        (PyCFunction)PySDL_Renderer_GetClipRect,              METH_NOARGS,
      "RenderGetClipRect($self, /)\n--\n\n"
      "Return the clip rectangle as (x, y, w, h); (0, 0, 0, 0) when\n"
      "clipping is off." },
    { "RenderIsClipEnabled",      (PyCFunction)PySDL_Renderer_IsClipEnabled,            METH_NOARGS,
      "RenderIsClipEnabled($self, /)\n--\n\n"
      "Return True if clipping is on." },
    { "RenderSetScale",           (PyCFunction)PySDL_Renderer_SetScale,                 METH_VARARGS,
      "RenderSetScale($self, scale_x, scale_y, /)\n--\n\n"
      "Scale all drawing coordinates by scale_x and scale_y." },
    { "RenderGetScale",           (PyCFunction)PySDL_Renderer_GetScale,                 METH_NOARGS,
      "RenderGetScale($self, /)\n--\n\n"
      "Return the drawing scale as (scale_x, scale_y)." },
    { "RenderSetLogicalSize",     (PyCFunction)PySDL_Renderer_SetLogicalSize,           METH_VARARGS,
      "RenderSetLogicalSize($self, w, h, /)\n--\n\n"
      "Draw at a resolution of w x h, scaled and letterboxed to fit the\n"
      "output; (0, 0) turns it off.\n"
      "\n"
      "This sets the scale and viewport." },
    { "RenderGetLogicalSize",     (PyCFunction)PySDL_Renderer_GetLogicalSize,           METH_NOARGS,
      "RenderGetLogicalSize($self, /)\n--\n\n"
      "Return the logical size as (w, h); (0, 0) if none is set." },
    { "RenderSetIntegerScale",    (PyCFunction)PySDL_Renderer_SetIntegerScale,          METH_O,
      "RenderSetIntegerScale($self, enable, /)\n--\n\n"
      "Scale a logical size by whole numbers only (enable is any truthy\n"
      "value)." },
    { "RenderGetIntegerScale",    (PyCFunction)PySDL_Renderer_GetIntegerScale,          METH_NOARGS,
      "RenderGetIntegerScale($self, /)\n--\n\n"
      "Return True if integer scaling is on." },

    { "SetRenderTarget",          (PyCFunction)PySDL_Renderer_SetRenderTarget,          METH_O,
      "SetRenderTarget($self, texture, /)\n--\n\n"
      "Draw into a Texture made with SDL2.TEXTUREACCESS_TARGET, or into the\n"
      "window again with None.\n"
      "\n"
      "The Renderer keeps a reference to the texture while it is the\n"
      "target. Raises TypeError for anything but a Texture or None." },
    { "GetRenderTarget",          (PyCFunction)PySDL_Renderer_GetRenderTarget,          METH_NOARGS,
      "GetRenderTarget($self, /)\n--\n\n"
      "Return the target Texture, or None when drawing to the window.\n"
      "\n"
      "Only a texture set with this object's SetRenderTarget() is returned;\n"
      "any other target also gives None." },
    { "RenderTargetSupported",    (PyCFunction)PySDL_Renderer_RenderTargetSupported,    METH_NOARGS,
      "RenderTargetSupported($self, /)\n--\n\n"
      "Return True if the renderer can draw into textures." },
    { "RenderReadPixels",         (PyCFunction)PySDL_Renderer_ReadPixels,               METH_VARARGS | METH_KEYWORDS,
      "RenderReadPixels($self, rect=None, format=SDL2.PIXELFORMAT_ARGB8888)\n--\n\n"
      "Return the pixels of rect (x, y, w, h) of the target, or of the whole\n"
      "output if rect is None, as bytes in format.\n"
      "\n"
      "The rows are packed: w times the bytes per pixel each. SDL reads only\n"
      "what lies inside the viewport; the rest of the result is zero bytes.\n"
      "Raises ValueError for a rect of negative size (or a 2-item rect) and\n"
      "for format 0, a YUV format or one of under 8 bits per pixel; convert\n"
      "the result with SDL2.ConvertPixels() instead. Slow; meant for\n"
      "screenshots and tests, not every frame." },

    { "GetRendererInfo",          (PyCFunction)PySDL_Renderer_GetRendererInfo,          METH_NOARGS,
      "GetRendererInfo($self, /)\n--\n\n"
      "Return (name, flags, formats, max_texture_width, max_texture_height).\n"
      "\n"
      "name is the driver name, flags its SDL2.RENDERER_* bits and formats a\n"
      "list of the SDL2.PIXELFORMAT_* values its textures support." },
    { "GetRendererOutputSize",    (PyCFunction)PySDL_Renderer_GetRendererOutputSize,    METH_NOARGS,
      "GetRendererOutputSize($self, /)\n--\n\n"
      "Return the size in pixels of what the renderer draws into (the target\n"
      "texture, else the window or surface) as (w, h).\n"
      "\n"
      "On a high-DPI display this can exceed the window's size." },
#if SDL_VERSION_ATLEAST(2,0,8)
    { "RenderGetMetalLayer",      (PyCFunction)PySDL_Renderer_RenderGetMetalLayer,      METH_NOARGS,
      "RenderGetMetalLayer($self, /)\n--\n\n"
      "Return the CAMetalLayer of a Metal renderer as an int address, or None\n"
      "for any other renderer.\n"
      "\n"
      "Requires SDL >= 2.0.8." },
    { "RenderGetMetalCommandEncoder", (PyCFunction)PySDL_Renderer_RenderGetMetalCommandEncoder, METH_NOARGS,
      "RenderGetMetalCommandEncoder($self, /)\n--\n\n"
      "Return the current Metal render command encoder as an int address, or\n"
      "None for any other renderer.\n"
      "\n"
      "Requires SDL >= 2.0.8." },
#endif
#if SDL_VERSION_ATLEAST(2,0,18)
    { "RenderSetVSync",           (PyCFunction)PySDL_Renderer_RenderSetVSync,           METH_O,
      "RenderSetVSync($self, vsync, /)\n--\n\n"
      "Turn vsync on or off (vsync is any truthy value).\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "RenderWindowToLogical",    (PyCFunction)PySDL_Renderer_RenderWindowToLogical,    METH_O,
      "RenderWindowToLogical($self, point, /)\n--\n\n"
      "Convert a window point (x, y) in ints to drawing coordinates; return\n"
      "(x, y) in floats.\n"
      "\n"
      "Accounts for the logical size, scale and viewport, e.g. to find what\n"
      "the mouse is over.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "RenderLogicalToWindow",    (PyCFunction)PySDL_Renderer_RenderLogicalToWindow,    METH_O,
      "RenderLogicalToWindow($self, point, /)\n--\n\n"
      "Convert a drawing point (x, y) in floats to window coordinates;\n"
      "return (x, y) in ints.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "RenderGeometryRaw",        (PyCFunction)PySDL_Renderer_RenderGeometryRaw,        METH_VARARGS | METH_KEYWORDS,
      "RenderGeometryRaw($self, texture, xy, color, uv=None, indices=None, *, num_vertices=-1, xy_stride=8, color_stride=4, uv_stride=8, index_size=4)\n--\n\n"
      "Draw triangles straight from buffers (bytes, array, numpy, ...),\n"
      "without copying them.\n"
      "\n"
      "texture is a Texture or None. xy holds float32 (x, y) positions, color\n"
      "RGBA bytes (color_stride=0: one colour for every vertex), uv float32\n"
      "(u, v) texture coordinates and indices unsigned ints of index_size\n"
      "(1, 2 or 4) bytes; without indices each three vertices make a\n"
      "triangle. Each stride is the byte distance from one vertex to the\n"
      "next. num_vertices < 0 means len(xy) // xy_stride. Raises ValueError\n"
      "if a buffer is too short or misaligned (xy and uv need 4-byte\n"
      "alignment, indices index_size) or a stride is invalid.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif
#if SDL_VERSION_ATLEAST(2,0,22)
    { "RenderGetWindow",          (PyCFunction)PySDL_Renderer_RenderGetWindow,          METH_NOARGS,
      "RenderGetWindow($self, /)\n--\n\n"
      "Return the Window this renderer draws into, or None for a software\n"
      "renderer.\n"
      "\n"
      "The result is a new borrowed wrapper: dropping it does not destroy the\n"
      "window, and it is invalidated when the owning Window is dropped.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
#endif

    { NULL }
};

PyTypeObject PySDL_Renderer_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Renderer",
    .tp_basicsize = sizeof(PySDL_Renderer),
    .tp_dealloc   = (destructor)PySDL_Renderer_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Renderer(window, index=-1, flags=0)\n--\n\n"
                    "A 2D renderer that draws into a Window, usually on the GPU.\n"
                    "\n"
                    "index picks the render driver (-1: the first that supports flags);\n"
                    "flags is SDL2.RENDERER_* bits or-ed together. Window.CreateRenderer(),\n"
                    "SDL2.CreateWindowAndRenderer() and SDL2.CreateSoftwareRenderer() (into\n"
                    "a Surface) also return one.\n"
                    "\n"
                    "The renderer is destroyed when this object is dropped, and that frees\n"
                    "every Texture made from it: those Texture objects stay but raise.\n"
                    "Window.GetRenderer() returns a borrowed wrapper that does not\n"
                    "destroy the renderer and is invalidated along with it.",
    .tp_methods   = PySDL_Renderer_methods,
    .tp_init      = (initproc)PySDL_Renderer_Type_init,
    .tp_new       = PyType_GenericNew,
};

//=========================================================
// renderer / texture tracking
//=========================================================

// Every live Renderer wrapper (owned or borrowed) and every Texture wrapper
// holding a texture, as borrowed pointers. SDL_DestroyRenderer frees all of a
// renderer's textures, so before the owning Renderer destroys it, every
// Texture of it and every other (borrowed) wrapper of it is invalidated.
static PySDL_Registry _renderers;
static PySDL_Registry _textures;

int PySDL_TextureTrack(PySDL_Texture *texture, SDL_Renderer *renderer) {
    texture->renderer = renderer;
    return PySDL_RegistryAdd(&_textures, (PyObject *)texture);
}

void PySDL_TextureForget(PySDL_Texture *texture) {
    PySDL_RegistryRemove(&_textures, (PyObject *)texture);
}

static void _invalidate_renderer(SDL_Renderer *renderer, PySDL_Renderer *owner) {
    // Invalidating a texture empties its LockToSurface Surface, which can
    // destroy a software renderer drawing into that (PySDL_RendererSurfaceGone)
    // and so shrink _textures under this loop: recheck the bound every time.
    for(Py_ssize_t idx = _textures.len - 1; idx >= 0; --idx) {
        if(idx >= _textures.len) {
            continue;
        }
        PySDL_Texture *texture = (PySDL_Texture *)_textures.items[idx];
        if(texture->renderer == renderer) {
            PySDL_RegistryRemove(&_textures, (PyObject *)texture);
            PySDL_TextureInvalidate(texture);
        }
    }
    for(Py_ssize_t idx = 0; idx < _renderers.len; ++idx) {
        PySDL_Renderer *other = (PySDL_Renderer *)_renderers.items[idx];
        if(other != owner && other->renderer == renderer) {
            other->renderer = NULL;
        }
    }
}

// SDL has freed, or is about to free, the SDL surface behind `surface` (see
// PySDL_SurfaceDetach: a window surface after a resize or with its window or
// video, a LockToSurface surface on unlock). A software renderer drawing into
// it would draw into freed memory from now on, so destroy it now rather than
// in its owner's dealloc: its textures and wrappers are invalidated as there.
void PySDL_RendererSurfaceGone(PySDL_Surface *surface) {
    for(Py_ssize_t idx = 0; idx < _renderers.len; ++idx) {
        PySDL_Renderer *owner = (PySDL_Renderer *)_renderers.items[idx];
        if(owner->surface == (PyObject *)surface && NULL != owner->renderer && owner->shouldFree) {
            SDL_Renderer *renderer = owner->renderer;
            _invalidate_renderer(renderer, NULL);  // nulls owner->renderer as well
            SDL_DestroyRenderer(renderer);
        }
    }
}

// A Texture argument's SDL texture, raising if its renderer has been destroyed
// (a NULL texture would otherwise mean "none" to some SDL calls).
static int _texture_arg(PyObject *obj, SDL_Texture **out) {
    SDL_Texture *texture = ((PySDL_Texture *)obj)->texture;
    if(NULL == texture) {
        PyErr_SetString(pysdl_Error, "Texture is no longer valid: its Renderer was destroyed");
        return 0;
    }
    *out = texture;
    return 1;
}

static int PySDL_Renderer_Type_init(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PyObject *window = NULL;
    int index = -1;
    unsigned int flags = 0;

    static char *kwlist[] = {"window", "index", "flags", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|OiI", kwlist, &window, &index, &flags)) {
        return -1;
    }

    self->renderer = NULL;
    self->target = NULL;
    self->shouldFree = 1;
    self->surface = NULL;  // a repeated __init__ leaks it, like target: the old renderer may still use it
    if(0 > PySDL_RegistryAdd(&_renderers, (PyObject *)self)) {
        return -1;
    }

    // No window: internal allocation (Window.CreateRenderer, CreateSoftwareRenderer)
    // fills in ->renderer afterwards.
    if(window && window != Py_None) {
        if(!PyObject_TypeCheck(window, &PySDL_Window_Type)) {
            PyErr_SetString(PyExc_TypeError, "window must be an SDL2.Window");
            return -1;
        }
        self->renderer = SDL_CreateRenderer(((PySDL_Window *)window)->window, index, flags);
        if(NULL == self->renderer) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
    }

    return 0;
}

static void PySDL_Renderer_Type_dealloc(PySDL_Renderer *self) {
    PySDL_RegistryRemove(&_renderers, (PyObject *)self);
    Py_XDECREF(self->target);
    if(NULL != self->renderer) {
        if(self->shouldFree) {
            _invalidate_renderer(self->renderer, self);  // SDL frees its textures
            SDL_DestroyRenderer(self->renderer);
        }
        self->renderer = NULL;
    }
    Py_XDECREF(self->surface);  // only now: destroying the renderer may still draw into it
    Py_TYPE(self)->tp_free((PyObject*)self);
}

//=========================================================
// helpers
//=========================================================

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, SDL_GetError());
    return NULL;
}

// tuple/list of (x, y) -> malloc'd SDL_FPoint[]; caller PyMem_Free()s.
static SDL_FPoint * _fpoints(PyObject *seq, int *count) {
    PyObject *fast = PySequence_Fast(seq, "expected a list of (x, y) points");
    if(NULL == fast) {
        return NULL;
    }
    Py_ssize_t n = PySequence_Fast_GET_SIZE(fast);
    SDL_FPoint *pts = PyMem_New(SDL_FPoint, n > 0 ? n : 1);
    if(NULL == pts) {
        Py_DECREF(fast);
        PyErr_NoMemory();
        return NULL;
    }
    for(Py_ssize_t idx = 0; idx < n; ++idx) {
        if(!PyToFPoint(PySequence_Fast_GET_ITEM(fast, idx), &pts[idx])) {
            PyMem_Free(pts);
            Py_DECREF(fast);
            return NULL;
        }
    }
    Py_DECREF(fast);
    *count = (int)n;
    return pts;
}

// tuple/list of (x, y, w, h) -> malloc'd SDL_FRect[]; caller PyMem_Free()s.
static SDL_FRect * _frects(PyObject *seq, int *count) {
    PyObject *fast = PySequence_Fast(seq, "expected a list of (x, y, w, h) rects");
    if(NULL == fast) {
        return NULL;
    }
    Py_ssize_t n = PySequence_Fast_GET_SIZE(fast);
    SDL_FRect *rects = PyMem_New(SDL_FRect, n > 0 ? n : 1);
    if(NULL == rects) {
        Py_DECREF(fast);
        PyErr_NoMemory();
        return NULL;
    }
    for(Py_ssize_t idx = 0; idx < n; ++idx) {
        if(!PyToFRect(PySequence_Fast_GET_ITEM(fast, idx), &rects[idx])) {
            PyMem_Free(rects);
            Py_DECREF(fast);
            return NULL;
        }
    }
    Py_DECREF(fast);
    *count = (int)n;
    return rects;
}

//=========================================================
// textures
//=========================================================

static PyObject * PySDL_Renderer_CreateTextureFromSurface(PySDL_Renderer *self, PyObject *arg) {
    if(!PyObject_TypeCheck(arg, &PySDL_Surface_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Surface");
        return NULL;
    }
    if(NULL == ((PySDL_Surface *)arg)->surface) {
        PyErr_SetString(pysdl_Error, "Surface is not initialised");
        return NULL;
    }

    PySDL_Texture *pysdl_Texture = (PySDL_Texture *)PySDL_New(&PySDL_Texture_Type);
    if(NULL == pysdl_Texture) {
        return NULL;
    }

    pysdl_Texture->texture = SDL_CreateTextureFromSurface(self->renderer, ((PySDL_Surface *)arg)->surface);
    if(NULL != pysdl_Texture->texture && 0 > PySDL_TextureTrack(pysdl_Texture, self->renderer)) {
        Py_DECREF(pysdl_Texture);
        return NULL;
    }
    if(NULL == pysdl_Texture->texture) {
        Py_DECREF(pysdl_Texture);
        return _raise();
    }

    return (PyObject *)pysdl_Texture;
}

// LoadTexture(src, type=None): `src` is a path or the file's bytes; `type`
// names a magic-less format ("TGA"), as for LoadImage.
static PyObject * PySDL_Renderer_LoadTexture(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PyObject *src;
    const char *type = NULL;
    static char *kwlist[] = {"src", "type", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O|z", kwlist, &src, &type)) {
        return NULL;
    }

    SDL_Texture *texture = NULL;
    if(NULL == type && PyUnicode_Check(src)) {
        const char *path = PyUnicode_AsUTF8(src);
        if(NULL == path) {
            return NULL;
        }
        Py_BEGIN_ALLOW_THREADS
            texture = IMG_LoadTexture(self->renderer, path);
        Py_END_ALLOW_THREADS
    } else {
        Py_buffer view;
        SDL_RWops *rw = PySDL_RWFromObject(src, &view);
        if(NULL == rw) {
            return NULL;
        }
        Py_BEGIN_ALLOW_THREADS
            texture = IMG_LoadTextureTyped_RW(self->renderer, rw, 1, type);
        Py_END_ALLOW_THREADS
        PyBuffer_Release(&view);
    }

    if(NULL == texture) {
        PyErr_SetString(pysdl_Error, IMG_GetError());
        return NULL;
    }
    PySDL_Texture *wrapper = (PySDL_Texture *)PySDL_New(&PySDL_Texture_Type);
    if(NULL == wrapper) {
        SDL_DestroyTexture(texture);
        return NULL;
    }
    wrapper->texture = texture;
    if(0 > PySDL_TextureTrack(wrapper, self->renderer)) {
        Py_DECREF(wrapper);
        return NULL;
    }
    return (PyObject *)wrapper;
}

//=========================================================
// frame
//=========================================================

static PyObject * PySDL_Renderer_Clear(PySDL_Renderer *self, PyObject *ign) {
    if(0 > SDL_RenderClear(self->renderer)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_Present(PySDL_Renderer *self, PyObject *ign) {
    SDL_RenderPresent(self->renderer);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_Flush(PySDL_Renderer *self, PyObject *ign) {
#if SDL_VERSION_ATLEAST(2,0,10)
    if(0 > SDL_RenderFlush(self->renderer)) {
        return _raise();
    }
#endif
    Py_RETURN_NONE;
}

//=========================================================
// copy
//=========================================================

static PyObject * PySDL_Renderer_Copy(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PySDL_Texture *texture = NULL;
    PyObject *src_py = NULL;
    PyObject *dst_py = NULL;
    SDL_Rect src_rect;
    SDL_Rect dst_rect;
    SDL_Rect *src = NULL;
    SDL_Rect *dst = NULL;

    static char *kwlist[] = {"texture", "src", "dst", NULL};

    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O!|OO", kwlist,
        &PySDL_Texture_Type, &texture, &src_py, &dst_py)) {
        return NULL;
    }

    if(src_py && src_py != Py_None) {
        if(!PyToRect(src_py, &src_rect)) {
            return NULL;
        }
        src = &src_rect;
    }
    if(dst_py && dst_py != Py_None) {
        if(!PyToRect(dst_py, &dst_rect)) {
            return NULL;
        }
        dst = &dst_rect;
    }

    if(0 > SDL_RenderCopy(self->renderer, texture->texture, src, dst)) {
        return _raise();
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_CopyEx(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PySDL_Texture *texture = NULL;
    PyObject *src_py = NULL;
    PyObject *dst_py = NULL;
    PyObject *center_py = NULL;
    SDL_Rect src_rect;
    SDL_Rect dst_rect;
    SDL_Rect *src = NULL;
    SDL_Rect *dst = NULL;
    SDL_Point center_point;
    SDL_Point *center = NULL;
    double angle = 0.0;
    unsigned int flip = SDL_FLIP_NONE;

    static char *kwlist[] = {"texture", "src", "dst", "angle", "center", "flip", NULL};

    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O!|OOdOI", kwlist,
        &PySDL_Texture_Type, &texture, &src_py, &dst_py, &angle, &center_py, &flip)) {
        return NULL;
    }

    if(src_py && src_py != Py_None) {
        if(!PyToRect(src_py, &src_rect)) {
            return NULL;
        }
        src = &src_rect;
    }
    if(dst_py && dst_py != Py_None) {
        if(!PyToRect(dst_py, &dst_rect)) {
            return NULL;
        }
        dst = &dst_rect;
    }
    if(center_py && center_py != Py_None) {
        if(!PyToPoint(center_py, &center_point)) {
            return NULL;
        }
        center = &center_point;
    }

    if(0 > SDL_RenderCopyEx(self->renderer, texture->texture, src, dst, angle, center, (SDL_RendererFlip)flip)) {
        return _raise();
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_CopyF(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PySDL_Texture *texture = NULL;
    PyObject *src_py = NULL;
    PyObject *dst_py = NULL;
    SDL_Rect src_rect;
    SDL_Rect *src = NULL;
    SDL_FRect dst_rect;
    SDL_FRect *dst = NULL;

    static char *kwlist[] = {"texture", "src", "dst", NULL};

    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O!|OO", kwlist,
        &PySDL_Texture_Type, &texture, &src_py, &dst_py)) {
        return NULL;
    }

    if(src_py && src_py != Py_None) {
        if(!PyToRect(src_py, &src_rect)) {
            return NULL;
        }
        src = &src_rect;
    }
    if(dst_py && dst_py != Py_None) {
        if(!PyToFRect(dst_py, &dst_rect)) {
            return NULL;
        }
        dst = &dst_rect;
    }

    if(0 > SDL_RenderCopyF(self->renderer, texture->texture, src, dst)) {
        return _raise();
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_CopyExF(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PySDL_Texture *texture = NULL;
    PyObject *src_py = NULL;
    PyObject *dst_py = NULL;
    PyObject *center_py = NULL;
    SDL_Rect src_rect;
    SDL_Rect *src = NULL;
    SDL_FRect dst_rect;
    SDL_FRect *dst = NULL;
    SDL_FPoint center_point;
    SDL_FPoint *center = NULL;
    double angle = 0.0;
    unsigned int flip = SDL_FLIP_NONE;

    static char *kwlist[] = {"texture", "src", "dst", "angle", "center", "flip", NULL};

    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O!|OOdOI", kwlist,
        &PySDL_Texture_Type, &texture, &src_py, &dst_py, &angle, &center_py, &flip)) {
        return NULL;
    }

    if(src_py && src_py != Py_None) {
        if(!PyToRect(src_py, &src_rect)) {
            return NULL;
        }
        src = &src_rect;
    }
    if(dst_py && dst_py != Py_None) {
        if(!PyToFRect(dst_py, &dst_rect)) {
            return NULL;
        }
        dst = &dst_rect;
    }
    if(center_py && center_py != Py_None) {
        if(!PyToFPoint(center_py, &center_point)) {
            return NULL;
        }
        center = &center_point;
    }

    if(0 > SDL_RenderCopyExF(self->renderer, texture->texture, src, dst, angle, center, (SDL_RendererFlip)flip)) {
        return _raise();
    }

    Py_RETURN_NONE;
}

//=========================================================
// primitives (float coordinates; ints are accepted too)
//=========================================================

static PyObject * PySDL_Renderer_DrawPoint(PySDL_Renderer *self, PyObject *args) {
    float x, y;
    if(!PyArg_ParseTuple(args, "ff", &x, &y)) {
        return NULL;
    }
    if(0 > SDL_RenderDrawPointF(self->renderer, x, y)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_DrawPoints(PySDL_Renderer *self, PyObject *arg) {
    int count = 0;
    SDL_FPoint *pts = _fpoints(arg, &count);
    if(NULL == pts) {
        return NULL;
    }
    int rc = SDL_RenderDrawPointsF(self->renderer, pts, count);
    PyMem_Free(pts);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_DrawLine(PySDL_Renderer *self, PyObject *args) {
    float x1, y1, x2, y2;
    if(!PyArg_ParseTuple(args, "ffff", &x1, &y1, &x2, &y2)) {
        return NULL;
    }
    if(0 > SDL_RenderDrawLineF(self->renderer, x1, y1, x2, y2)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_DrawLines(PySDL_Renderer *self, PyObject *arg) {
    int count = 0;
    SDL_FPoint *pts = _fpoints(arg, &count);
    if(NULL == pts) {
        return NULL;
    }
    int rc = SDL_RenderDrawLinesF(self->renderer, pts, count);
    PyMem_Free(pts);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_DrawRect(PySDL_Renderer *self, PyObject *arg) {
    SDL_FRect rect;
    SDL_FRect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToFRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    if(0 > SDL_RenderDrawRectF(self->renderer, rp)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_DrawRects(PySDL_Renderer *self, PyObject *arg) {
    int count = 0;
    SDL_FRect *rects = _frects(arg, &count);
    if(NULL == rects) {
        return NULL;
    }
    int rc = SDL_RenderDrawRectsF(self->renderer, rects, count);
    PyMem_Free(rects);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_FillRect(PySDL_Renderer *self, PyObject *arg) {
    SDL_FRect rect;
    SDL_FRect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToFRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    if(0 > SDL_RenderFillRectF(self->renderer, rp)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_FillRects(PySDL_Renderer *self, PyObject *arg) {
    int count = 0;
    SDL_FRect *rects = _frects(arg, &count);
    if(NULL == rects) {
        return NULL;
    }
    int rc = SDL_RenderFillRectsF(self->renderer, rects, count);
    PyMem_Free(rects);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Renderer_RenderGeometry(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PyObject *texture_py = NULL;
    PyObject *vertices_py = NULL;
    PyObject *indices_py = NULL;

    static char *kwlist[] = {"texture", "vertices", "indices", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "OO|O", kwlist, &texture_py, &vertices_py, &indices_py)) {
        return NULL;
    }

    SDL_Texture *texture = NULL;
    if(texture_py != Py_None) {
        if(!PyObject_TypeCheck(texture_py, &PySDL_Texture_Type)) {
            PyErr_SetString(PyExc_TypeError, "texture must be an SDL2.Texture or None");
            return NULL;
        }
        if(!_texture_arg(texture_py, &texture)) {
            return NULL;
        }
    }

    PyObject *vfast = PySequence_Fast(vertices_py, "vertices must be a list");
    if(NULL == vfast) {
        return NULL;
    }
    Py_ssize_t nverts = PySequence_Fast_GET_SIZE(vfast);
    SDL_Vertex *verts = PyMem_New(SDL_Vertex, nverts > 0 ? nverts : 1);
    if(NULL == verts) {
        Py_DECREF(vfast);
        return PyErr_NoMemory();
    }

    for(Py_ssize_t idx = 0; idx < nverts; ++idx) {
        PyObject *fast = PySequence_Fast(PySequence_Fast_GET_ITEM(vfast, idx),
            "each vertex must be (position, color[, tex_coord])");
        if(NULL == fast) {
            goto vertex_error;
        }
        Py_ssize_t parts = PySequence_Fast_GET_SIZE(fast);
        SDL_FPoint uv = {0.0f, 0.0f};
        if((parts != 2 && parts != 3)
            || !PyToFPoint(PySequence_Fast_GET_ITEM(fast, 0), &verts[idx].position)
            || !PyToColor(PySequence_Fast_GET_ITEM(fast, 1), &verts[idx].color)
            || (parts == 3 && !PyToFPoint(PySequence_Fast_GET_ITEM(fast, 2), &uv))) {
            if(parts != 2 && parts != 3) {
                PyErr_SetString(PyExc_ValueError, "each vertex must be (position, color[, tex_coord])");
            }
            Py_DECREF(fast);
            goto vertex_error;
        }
        verts[idx].tex_coord = uv;
        Py_DECREF(fast);
    }
    Py_DECREF(vfast);
    vfast = NULL;

    int *indices = NULL;
    int nindices = 0;
    if(indices_py && indices_py != Py_None) {
        PyObject *ifast = PySequence_Fast(indices_py, "indices must be a list of ints");
        if(NULL == ifast) {
            PyMem_Free(verts);
            return NULL;
        }
        nindices = (int)PySequence_Fast_GET_SIZE(ifast);
        indices = PyMem_New(int, nindices > 0 ? nindices : 1);
        if(NULL == indices) {
            Py_DECREF(ifast);
            PyMem_Free(verts);
            return PyErr_NoMemory();
        }
        for(int i = 0; i < nindices; ++i) {
            indices[i] = (int)PyLong_AsLong(PySequence_Fast_GET_ITEM(ifast, i));
            if(-1 == indices[i] && PyErr_Occurred()) {
                Py_DECREF(ifast);
                PyMem_Free(indices);
                PyMem_Free(verts);
                return NULL;
            }
        }
        Py_DECREF(ifast);
    }

    int rc = SDL_RenderGeometry(self->renderer, texture, verts, (int)nverts, indices, nindices);
    PyMem_Free(verts);
    PyMem_Free(indices);
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;

vertex_error:
    PyMem_Free(verts);
    Py_XDECREF(vfast);
    return NULL;
}
#endif

//=========================================================
// draw state
//=========================================================

static PyObject * PySDL_Renderer_SetRenderDrawColor(PySDL_Renderer *self, PyObject *args) {
    unsigned char r = 0;
    unsigned char g = 0;
    unsigned char b = 0;
    unsigned char a = 255;

    if(!PyArg_ParseTuple(args, "bbb|b", &r, &g, &b, &a)) {
        return NULL;
    }
    if(0 > SDL_SetRenderDrawColor(self->renderer, r, g, b, a)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetRenderDrawColor(PySDL_Renderer *self, PyObject *ign) {
    Uint8 r = 0, g = 0, b = 0, a = 0;
    if(0 > SDL_GetRenderDrawColor(self->renderer, &r, &g, &b, &a)) {
        return _raise();
    }
    return Py_BuildValue("(iiii)", r, g, b, a);
}

static PyObject * PySDL_Renderer_SetRenderDrawBlendMode(PySDL_Renderer *self, PyObject *arg) {
    long mode = PyLong_AsLong(arg);
    if(-1 == mode && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetRenderDrawBlendMode(self->renderer, (SDL_BlendMode)mode)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetRenderDrawBlendMode(PySDL_Renderer *self, PyObject *ign) {
    SDL_BlendMode mode = SDL_BLENDMODE_NONE;
    if(0 > SDL_GetRenderDrawBlendMode(self->renderer, &mode)) {
        return _raise();
    }
    return PyLong_FromLong(mode);
}

static PyObject * PySDL_Renderer_SetViewport(PySDL_Renderer *self, PyObject *arg) {
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    if(0 > SDL_RenderSetViewport(self->renderer, rp)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetViewport(PySDL_Renderer *self, PyObject *ign) {
    SDL_Rect rect = {0, 0, 0, 0};  // SDL writes nothing for an invalid renderer
    SDL_RenderGetViewport(self->renderer, &rect);
    return RectToPy(&rect);
}

static PyObject * PySDL_Renderer_SetClipRect(PySDL_Renderer *self, PyObject *arg) {
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    if(0 > SDL_RenderSetClipRect(self->renderer, rp)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetClipRect(PySDL_Renderer *self, PyObject *ign) {
    SDL_Rect rect = {0, 0, 0, 0};  // SDL writes nothing for an invalid renderer
    SDL_RenderGetClipRect(self->renderer, &rect);
    return RectToPy(&rect);
}

static PyObject * PySDL_Renderer_IsClipEnabled(PySDL_Renderer *self, PyObject *ign) {
    return PyBool_FromLong(SDL_RenderIsClipEnabled(self->renderer));
}

static PyObject * PySDL_Renderer_SetScale(PySDL_Renderer *self, PyObject *args) {
    float sx, sy;
    if(!PyArg_ParseTuple(args, "ff", &sx, &sy)) {
        return NULL;
    }
    if(0 > SDL_RenderSetScale(self->renderer, sx, sy)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetScale(PySDL_Renderer *self, PyObject *ign) {
    float sx = 1.0f, sy = 1.0f;
    SDL_RenderGetScale(self->renderer, &sx, &sy);
    return Py_BuildValue("(ff)", sx, sy);
}

static PyObject * PySDL_Renderer_SetLogicalSize(PySDL_Renderer *self, PyObject *args) {
    int w, h;
    if(!PyArg_ParseTuple(args, "ii", &w, &h)) {
        return NULL;
    }
    if(0 > SDL_RenderSetLogicalSize(self->renderer, w, h)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetLogicalSize(PySDL_Renderer *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_RenderGetLogicalSize(self->renderer, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}

static PyObject * PySDL_Renderer_SetIntegerScale(PySDL_Renderer *self, PyObject *arg) {
    int enable = PyObject_IsTrue(arg);
    if(-1 == enable) {
        return NULL;
    }
    if(0 > SDL_RenderSetIntegerScale(self->renderer, enable ? SDL_TRUE : SDL_FALSE)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetIntegerScale(PySDL_Renderer *self, PyObject *ign) {
    return PyBool_FromLong(SDL_RenderGetIntegerScale(self->renderer));
}

//=========================================================
// render targets
//=========================================================

static PyObject * PySDL_Renderer_SetRenderTarget(PySDL_Renderer *self, PyObject *arg) {
    SDL_Texture *texture = NULL;
    if(arg != Py_None) {
        if(!PyObject_TypeCheck(arg, &PySDL_Texture_Type)) {
            PyErr_SetString(PyExc_TypeError, "expected an SDL2.Texture or None");
            return NULL;
        }
        if(!_texture_arg(arg, &texture)) {
            return NULL;
        }
    }

    if(0 > SDL_SetRenderTarget(self->renderer, texture)) {
        return _raise();
    }

    if(arg == Py_None) {
        Py_CLEAR(self->target);
    } else {
        Py_INCREF(arg);
        Py_XSETREF(self->target, arg);
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_GetRenderTarget(PySDL_Renderer *self, PyObject *ign) {
    SDL_Texture *texture = SDL_GetRenderTarget(self->renderer);
    if(NULL == texture) {
        Py_RETURN_NONE;
    }
    // Return the same wrapper if we are the one who set it.
    if(NULL != self->target && ((PySDL_Texture *)self->target)->texture == texture) {
        return Py_NewRef(self->target);
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Renderer_RenderTargetSupported(PySDL_Renderer *self, PyObject *ign) {
    return PyBool_FromLong(SDL_RenderTargetSupported(self->renderer));
}

static PyObject * PySDL_Renderer_ReadPixels(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PyObject *rect_py = NULL;
    unsigned int format = SDL_PIXELFORMAT_ARGB8888;

    static char *kwlist[] = {"rect", "format", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|OI", kwlist, &rect_py, &format)) {
        return NULL;
    }

    // The buffer is sized from SDL_BYTESPERPIXEL: for format 0 (SDL's "the
    // target's format"), a bitmap format or a YUV format SDL would write more.
    if(SDL_ISPIXELFORMAT_FOURCC(format) || 0 == SDL_BYTESPERPIXEL(format)) {
        PyErr_SetString(PyExc_ValueError, "format must be a non-YUV pixel format of whole bytes per pixel");
        return NULL;
    }

    // SDL always gets a rect: it reads only the rect's overlap with the
    // viewport and writes it at its place within the rect, so a viewport
    // larger than the output can't make it write past the buffer.
    SDL_Rect rect = {0, 0, 0, 0};
    if(rect_py && rect_py != Py_None) {
        if(!PyToRect(rect_py, &rect)) {
            return NULL;
        }
        if(rect.w < 0 || rect.h < 0) {
            PyErr_SetString(PyExc_ValueError, "rect must be (x, y, w, h) with w and h >= 0");
            return NULL;
        }
    } else if(0 > SDL_GetRendererOutputSize(self->renderer, &rect.w, &rect.h)) {
        return _raise();
    }

    Sint64 pitch = (Sint64)rect.w * SDL_BYTESPERPIXEL(format);
    Sint64 size = pitch * rect.h;
    if(pitch > INT_MAX || size > PY_SSIZE_T_MAX) {
        PyErr_SetString(PyExc_OverflowError, "rect is too large");
        return NULL;
    }
    PyObject *buffer = PyBytes_FromStringAndSize(NULL, (Py_ssize_t)size);
    if(NULL == buffer || 0 == size) {
        return buffer;
    }
    memset(PyBytes_AS_STRING(buffer), 0, (size_t)size);  // SDL skips what is outside the viewport

    if(0 > SDL_RenderReadPixels(self->renderer, &rect, format, PyBytes_AS_STRING(buffer), (int)pitch)) {
        Py_DECREF(buffer);
        return _raise();
    }

    return buffer;
}

//=========================================================
// info
//=========================================================

static PyObject * PySDL_Renderer_GetRendererInfo(PySDL_Renderer *self, PyObject *ign) {
    SDL_RendererInfo info;
    if(0 > SDL_GetRendererInfo(self->renderer, &info)) {
        return _raise();
    }

    PyObject *formats = PyList_New(info.num_texture_formats);
    if(NULL == formats) {
        return NULL;
    }
    for(Uint32 idx = 0; idx < info.num_texture_formats; ++idx) {
        PyObject *item = PyLong_FromUnsignedLong(info.texture_formats[idx]);
        if(NULL == item) {
            Py_DECREF(formats);
            return NULL;
        }
        PyList_SET_ITEM(formats, idx, item);
    }

    PyObject *result = Py_BuildValue("(sIOii)",
        info.name, info.flags, formats, info.max_texture_width, info.max_texture_height);
    Py_DECREF(formats);
    return result;
}

static PyObject * PySDL_Renderer_GetRendererOutputSize(PySDL_Renderer *self, PyObject *ign) {
    int w = 0, h = 0;
    if(0 > SDL_GetRendererOutputSize(self->renderer, &w, &h)) {
        return _raise();
    }
    return Py_BuildValue("(ii)", w, h);
}

//=========================================================
// window / platform accessors, vsync, coordinate mapping
//=========================================================

#if SDL_VERSION_ATLEAST(2,0,8)
// Metal renderer only: the CAMetalLayer / id<MTLRenderCommandEncoder> as a
// pointer int, or None on any other renderer.
static PyObject * PySDL_Renderer_RenderGetMetalLayer(PySDL_Renderer *self, PyObject *ign) {
    void *layer = SDL_RenderGetMetalLayer(self->renderer);
    if(NULL == layer) {
        Py_RETURN_NONE;
    }
    return PyLong_FromVoidPtr(layer);
}

static PyObject * PySDL_Renderer_RenderGetMetalCommandEncoder(PySDL_Renderer *self, PyObject *ign) {
    void *encoder = SDL_RenderGetMetalCommandEncoder(self->renderer);
    if(NULL == encoder) {
        Py_RETURN_NONE;
    }
    return PyLong_FromVoidPtr(encoder);
}
#endif

#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Renderer_RenderSetVSync(PySDL_Renderer *self, PyObject *arg) {
    int vsync = PyObject_IsTrue(arg);
    if(-1 == vsync) {
        return NULL;
    }
    if(0 != SDL_RenderSetVSync(self->renderer, vsync)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

// (window_x, window_y) -> (logical_x, logical_y) under the current logical
// size / scale / viewport, e.g. for mouse picking.
static PyObject * PySDL_Renderer_RenderWindowToLogical(PySDL_Renderer *self, PyObject *arg) {
    SDL_Point point;
    if(!PyToPoint(arg, &point)) {
        return NULL;
    }
    float x = 0, y = 0;
    SDL_RenderWindowToLogical(self->renderer, point.x, point.y, &x, &y);
    return Py_BuildValue("(ff)", x, y);
}

// (logical_x, logical_y) -> (window_x, window_y)
static PyObject * PySDL_Renderer_RenderLogicalToWindow(PySDL_Renderer *self, PyObject *arg) {
    SDL_FPoint point;
    if(!PyToFPoint(arg, &point)) {
        return NULL;
    }
    int x = 0, y = 0;
    SDL_RenderLogicalToWindow(self->renderer, point.x, point.y, &x, &y);
    return Py_BuildValue("(ii)", x, y);
}

// A buffer holding `count` elements of `elem` bytes spaced `stride` apart.
static int _raw_buffer(PyObject *obj, Py_buffer *view, const char *name,
                       Py_ssize_t count, int stride, int elem, int align) {
    if(0 > PyObject_GetBuffer(obj, view, PyBUF_SIMPLE)) {
        return 0;
    }
    if(stride < 0 || stride % align) {
        PyErr_Format(PyExc_ValueError, "%s stride must be a non-negative multiple of %d", name, align);
    } else if((uintptr_t)view->buf % align) {
        PyErr_Format(PyExc_ValueError, "%s buffer must be %d-byte aligned", name, align);
    } else if(count > 0 && view->len < (count - 1) * stride + elem) {
        PyErr_Format(PyExc_ValueError, "%s buffer holds %zd bytes, needs %zd",
            name, view->len, (count - 1) * stride + elem);
    } else {
        return 1;
    }
    PyBuffer_Release(view);
    return 0;
}

// RenderGeometryRaw(texture, xy, color, uv=None, indices=None, *, num_vertices=None,
//                   xy_stride=8, color_stride=4, uv_stride=8, index_size=4)
// Zero-copy geometry from buffers (bytes, array, numpy): xy / uv are float32
// pairs, color is RGBA bytes (stride 0 = one colour for every vertex), indices
// are 1/2/4-byte unsigned ints. num_vertices defaults to len(xy) // xy_stride.
static PyObject * PySDL_Renderer_RenderGeometryRaw(PySDL_Renderer *self, PyObject *args, PyObject *kwds) {
    PyObject *texture_py, *xy_py, *color_py, *uv_py = Py_None, *indices_py = Py_None;
    Py_ssize_t num_vertices = -1;
    int xy_stride = 8, color_stride = 4, uv_stride = 8, index_size = 4;

    static char *kwlist[] = {"texture", "xy", "color", "uv", "indices", "num_vertices",
                             "xy_stride", "color_stride", "uv_stride", "index_size", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "OOO|OO$niiii", kwlist,
        &texture_py, &xy_py, &color_py, &uv_py, &indices_py, &num_vertices,
        &xy_stride, &color_stride, &uv_stride, &index_size)) {
        return NULL;
    }

    SDL_Texture *texture = NULL;
    if(texture_py != Py_None) {
        if(!PyObject_TypeCheck(texture_py, &PySDL_Texture_Type)) {
            PyErr_SetString(PyExc_TypeError, "texture must be an SDL2.Texture or None");
            return NULL;
        }
        if(!_texture_arg(texture_py, &texture)) {
            return NULL;
        }
    }
    if(1 != index_size && 2 != index_size && 4 != index_size) {
        PyErr_SetString(PyExc_ValueError, "index_size must be 1, 2 or 4");
        return NULL;
    }

    Py_buffer xy, color, uv, indices;
    uv.obj = indices.obj = NULL;
    if(0 > PyObject_GetBuffer(xy_py, &xy, PyBUF_SIMPLE)) {
        return NULL;
    }
    if(num_vertices < 0) {
        num_vertices = (xy_stride > 0) ? xy.len / xy_stride : 0;
    }
    PyBuffer_Release(&xy);
    if(num_vertices > INT_MAX) {
        PyErr_SetString(PyExc_OverflowError, "too many vertices");
        return NULL;
    }

    PyObject *result = NULL;
    if(!_raw_buffer(xy_py, &xy, "xy", num_vertices, xy_stride, 8, 4)) {
        return NULL;
    }
    if(!_raw_buffer(color_py, &color, "color", num_vertices, color_stride, 4, 1)) {
        goto done_xy;
    }
    if(uv_py != Py_None && !_raw_buffer(uv_py, &uv, "uv", num_vertices, uv_stride, 8, 4)) {
        goto done_color;
    }
    if(indices_py != Py_None && !_raw_buffer(indices_py, &indices, "indices", 0, index_size, 0, index_size)) {
        goto done_uv;
    }

    int rc = SDL_RenderGeometryRaw(self->renderer, texture,
        (const float *)xy.buf, xy_stride,
        (const SDL_Color *)color.buf, color_stride,
        uv.obj ? (const float *)uv.buf : NULL, uv_stride,
        (int)num_vertices,
        indices.obj ? indices.buf : NULL,
        indices.obj ? (int)(indices.len / index_size) : 0,
        index_size);
    result = (0 > rc) ? _raise() : Py_NewRef(Py_None);

    if(indices.obj) PyBuffer_Release(&indices);
done_uv:
    if(uv.obj) PyBuffer_Release(&uv);
done_color:
    PyBuffer_Release(&color);
done_xy:
    PyBuffer_Release(&xy);
    return result;
}
#endif

#if SDL_VERSION_ATLEAST(2,0,22)
// The window this renderer draws to (borrowed), or None for a software renderer.
static PyObject * PySDL_Renderer_RenderGetWindow(PySDL_Renderer *self, PyObject *ign) {
    return PySDL_WrapWindow(SDL_RenderGetWindow(self->renderer));
}
#endif
