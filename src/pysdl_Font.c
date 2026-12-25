#include "pysdl.h"

#ifdef PYSDL_HAVE_TTF

// SDL_ttf: the SDL2.Font type plus the TTF_* module functions (registered in
// PyInit_SDL2 via PyModule_AddFunctions(module, pysdl_ttf_methods)). Built only
// when setup.py finds SDL2_ttf.
//
// Text is always a Python str and goes through the UTF-8 entry points, so the
// Latin-1 (TTF_*Text*) and UCS-2 (TTF_*UNICODE*) variants are not exposed;
// glyphs use the 32-bit codepoint functions. Each Render* method takes an
// optional wrap_length in place of the separate *_Wrapped functions.
//
// Lifetime: fonts must be closed before SDL_ttf shuts down (TTF_CloseFont after
// the final TTF_Quit touches freed FreeType state). Every Font records the init
// "session" it was opened in; once TTF_Quit really shuts SDL_ttf down the
// session advances, and older fonts raise on use and are dropped, not closed.
//
// The GIL is held throughout: a TTF_Font (and FreeType itself) is not safe to
// use from two threads at once.

static unsigned _session = 1;  // advances each time SDL_ttf fully shuts down

static int _alive(PySDL_Font *self) {
    return NULL != self->font && TTF_WasInit() > 0 && self->session == _session;
}

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, TTF_GetError());
    return NULL;
}

static void _close(PySDL_Font *self) {
    if(_alive(self)) {
        TTF_CloseFont(self->font);  // also closes the RWops (freesrc = 1)
    }
    self->font = NULL;
    if(NULL != self->data.obj) {
        PyBuffer_Release(&self->data);
        self->data.obj = NULL;
    }
}

static TTF_Font * _font(PySDL_Font *self) {
    if(NULL == self->font) {
        PyErr_SetString(pysdl_Error, "Font is not open");
        return NULL;
    }
    if(!_alive(self)) {
        PyErr_SetString(pysdl_Error, "Font is no longer valid: SDL2.TTF_Quit() was called");
        return NULL;
    }
    return self->font;
}

// str -> UTF-8 without embedded NULs (SDL_ttf stops at the first one).
static const char * _utf8(PyObject *text) {
    Py_ssize_t len;
    const char *utf8 = PyUnicode_AsUTF8AndSize(text, &len);
    if(NULL != utf8 && (Py_ssize_t)strlen(utf8) != len) {
        PyErr_SetString(PyExc_ValueError, "text must not contain NUL characters");
        return NULL;
    }
    return utf8;
}

// A one-character str or an int codepoint.
static int _codepoint(PyObject *obj, Uint32 *out) {
    if(PyUnicode_Check(obj)) {
        if(1 != PyUnicode_GET_LENGTH(obj)) {
            PyErr_SetString(PyExc_ValueError, "expected a single character");
            return 0;
        }
        *out = PyUnicode_READ_CHAR(obj, 0);
        return 1;
    }
    unsigned long value = PyLong_AsUnsignedLong(obj);
    if((unsigned long)-1 == value && PyErr_Occurred()) {
        return 0;
    }
    *out = (Uint32)value;
#if !SDL_TTF_VERSION_ATLEAST(2,0,18)
    if(value > 0xFFFF) {
        PyErr_SetString(PyExc_ValueError, "codepoints above U+FFFF need SDL_ttf >= 2.0.18");
        return 0;
    }
#endif
    return 1;
}

static PyObject * _wrap_surface(SDL_Surface *surface) {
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
// type
//=========================================================

static int PySDL_Font_Type_init(PySDL_Font *self, PyObject *args, PyObject *kwds) {
    PyObject *src = Py_None;
    int ptsize = 12;
    long index = 0;
    unsigned int hdpi = 0, vdpi = 0;

    static char *kwlist[] = {"src", "ptsize", "index", "hdpi", "vdpi", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|Oil$II", kwlist, &src, &ptsize, &index, &hdpi, &vdpi)) {
        return -1;
    }

    _close(self);  // re-running __init__ on an open font
    self->session = _session;

    // No source: internal allocation, nothing to open.
    if(src == Py_None) {
        return 0;
    }
    if(0 == TTF_WasInit()) {
        PyErr_SetString(pysdl_Error, "call SDL2.TTF_Init() before opening a font");
        return -1;
    }

    SDL_RWops *rw = PySDL_RWFromObject(src, &self->data);
    if(NULL == rw) {
        return -1;
    }
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    self->font = TTF_OpenFontIndexDPIRW(rw, 1, ptsize, index, hdpi, vdpi);
#else
    if(hdpi || vdpi) {
        SDL_RWclose(rw);
        PyBuffer_Release(&self->data);
        self->data.obj = NULL;
        PyErr_SetString(PyExc_ValueError, "hdpi / vdpi need SDL_ttf >= 2.0.18");
        return -1;
    }
    self->font = TTF_OpenFontIndexRW(rw, 1, ptsize, index);
#endif
    if(NULL == self->font) {  // SDL_ttf has already closed rw
        PyBuffer_Release(&self->data);
        self->data.obj = NULL;
        _raise();
        return -1;
    }
    return 0;
}

static void PySDL_Font_Type_dealloc(PySDL_Font *self) {
    _close(self);
    Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject * PySDL_Font_Close(PySDL_Font *self, PyObject *ign) {
    _close(self);
    Py_RETURN_NONE;
}

//=========================================================
// attributes
//=========================================================

#define FONT_GET_INT(NAME, CALL) \
    static PyObject * PySDL_Font_##NAME(PySDL_Font *self, PyObject *ign) { \
        TTF_Font *font = _font(self); \
        return font ? PyLong_FromLong(CALL(font)) : NULL; \
    }

FONT_GET_INT(GetStyle,   TTF_GetFontStyle)
FONT_GET_INT(GetOutline, TTF_GetFontOutline)
FONT_GET_INT(GetHinting, TTF_GetFontHinting)
FONT_GET_INT(Height,     TTF_FontHeight)
FONT_GET_INT(Ascent,     TTF_FontAscent)
FONT_GET_INT(Descent,    TTF_FontDescent)
FONT_GET_INT(LineSkip,   TTF_FontLineSkip)
FONT_GET_INT(Faces,      TTF_FontFaces)
#if SDL_TTF_VERSION_ATLEAST(2,20,0)
FONT_GET_INT(GetWrappedAlign, TTF_GetFontWrappedAlign)
#endif

#define FONT_SET_INT(NAME, CALL) \
    static PyObject * PySDL_Font_##NAME(PySDL_Font *self, PyObject *arg) { \
        TTF_Font *font = _font(self); \
        long value = PyLong_AsLong(arg); \
        if(NULL == font || (-1 == value && PyErr_Occurred())) { \
            return NULL; \
        } \
        CALL(font, (int)value); \
        Py_RETURN_NONE; \
    }

FONT_SET_INT(SetStyle,   TTF_SetFontStyle)
FONT_SET_INT(SetOutline, TTF_SetFontOutline)
FONT_SET_INT(SetHinting, TTF_SetFontHinting)
#if SDL_TTF_VERSION_ATLEAST(2,20,0)
FONT_SET_INT(SetWrappedAlign, TTF_SetFontWrappedAlign)
#endif

static PyObject * PySDL_Font_GetKerning(PySDL_Font *self, PyObject *ign) {
    TTF_Font *font = _font(self);
    return font ? PyBool_FromLong(TTF_GetFontKerning(font)) : NULL;
}

static PyObject * PySDL_Font_SetKerning(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    int allowed = PyObject_IsTrue(arg);
    if(NULL == font || -1 == allowed) {
        return NULL;
    }
    TTF_SetFontKerning(font, allowed);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Font_FaceIsFixedWidth(PySDL_Font *self, PyObject *ign) {
    TTF_Font *font = _font(self);
    return font ? PyBool_FromLong(TTF_FontFaceIsFixedWidth(font) > 0) : NULL;
}

static PyObject * _str_or_none(const char *text) {
    if(NULL == text) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(text);
}

static PyObject * PySDL_Font_FaceFamilyName(PySDL_Font *self, PyObject *ign) {
    TTF_Font *font = _font(self);
    return font ? _str_or_none(TTF_FontFaceFamilyName(font)) : NULL;
}

static PyObject * PySDL_Font_FaceStyleName(PySDL_Font *self, PyObject *ign) {
    TTF_Font *font = _font(self);
    return font ? _str_or_none(TTF_FontFaceStyleName(font)) : NULL;
}

#if SDL_TTF_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Font_SetSize(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    long ptsize = PyLong_AsLong(arg);
    if(NULL == font || (-1 == ptsize && PyErr_Occurred())) {
        return NULL;
    }
    if(0 > TTF_SetFontSize(font, (int)ptsize)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Font_SetSizeDPI(PySDL_Font *self, PyObject *args) {
    int ptsize;
    unsigned int hdpi, vdpi;
    TTF_Font *font = _font(self);
    if(NULL == font || !PyArg_ParseTuple(args, "iII", &ptsize, &hdpi, &vdpi)) {
        return NULL;
    }
    if(0 > TTF_SetFontSizeDPI(font, ptsize, hdpi, vdpi)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Font_GetSDF(PySDL_Font *self, PyObject *ign) {
    TTF_Font *font = _font(self);
    return font ? PyBool_FromLong(TTF_GetFontSDF(font)) : NULL;
}

static PyObject * PySDL_Font_SetSDF(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    int on = PyObject_IsTrue(arg);
    if(NULL == font || -1 == on) {
        return NULL;
    }
    if(0 > TTF_SetFontSDF(font, on ? SDL_TRUE : SDL_FALSE)) {
        return _raise();
    }
    Py_RETURN_NONE;
}
#endif

#if SDL_TTF_VERSION_ATLEAST(2,20,0)
static PyObject * PySDL_Font_SetDirection(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    long direction = PyLong_AsLong(arg);
    if(NULL == font || (-1 == direction && PyErr_Occurred())) {
        return NULL;
    }
    if(0 > TTF_SetFontDirection(font, (TTF_Direction)direction)) {
        return _raise();  // e.g. SDL_ttf built without HarfBuzz
    }
    Py_RETURN_NONE;
}

// SetScriptName("Latn"): the ISO 15924 script code used for shaping.
static PyObject * PySDL_Font_SetScriptName(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    const char *script = font ? PyUnicode_AsUTF8(arg) : NULL;
    if(NULL == script) {
        return NULL;
    }
    if(0 > TTF_SetFontScriptName(font, script)) {
        return _raise();
    }
    Py_RETURN_NONE;
}
#endif

//=========================================================
// glyphs and measuring
//=========================================================

static PyObject * PySDL_Font_GlyphIsProvided(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    Uint32 ch;
    if(NULL == font || !_codepoint(arg, &ch)) {
        return NULL;
    }
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    return PyBool_FromLong(0 != TTF_GlyphIsProvided32(font, ch));
#else
    return PyBool_FromLong(0 != TTF_GlyphIsProvided(font, (Uint16)ch));
#endif
}

// GlyphMetrics(ch) -> (minx, maxx, miny, maxy, advance)
static PyObject * PySDL_Font_GlyphMetrics(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    Uint32 ch;
    if(NULL == font || !_codepoint(arg, &ch)) {
        return NULL;
    }
    int minx, maxx, miny, maxy, advance;
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    int rc = TTF_GlyphMetrics32(font, ch, &minx, &maxx, &miny, &maxy, &advance);
#else
    int rc = TTF_GlyphMetrics(font, (Uint16)ch, &minx, &maxx, &miny, &maxy, &advance);
#endif
    if(0 > rc) {
        return _raise();
    }
    return Py_BuildValue("(iiiii)", minx, maxx, miny, maxy, advance);
}

#if SDL_TTF_VERSION_ATLEAST(2,0,14)
// GetKerningSize(previous_ch, ch) -> pixels to adjust between the two glyphs
static PyObject * PySDL_Font_GetKerningSize(PySDL_Font *self, PyObject *args) {
    PyObject *a_py, *b_py;
    Uint32 a, b;
    TTF_Font *font = _font(self);
    if(NULL == font || !PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !_codepoint(a_py, &a) || !_codepoint(b_py, &b)) {
        return NULL;
    }
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    int kerning = TTF_GetFontKerningSizeGlyphs32(font, a, b);
#else
    int kerning = TTF_GetFontKerningSizeGlyphs(font, (Uint16)a, (Uint16)b);
#endif
    return PyLong_FromLong(kerning);
}
#endif

// Size(text) -> (w, h) the rendered text would take, without rendering it.
static PyObject * PySDL_Font_Size(PySDL_Font *self, PyObject *arg) {
    TTF_Font *font = _font(self);
    const char *text = font ? _utf8(arg) : NULL;
    if(NULL == text) {
        return NULL;
    }
    int w = 0, h = 0;
    if(0 > TTF_SizeUTF8(font, text, &w, &h)) {
        return _raise();
    }
    return Py_BuildValue("(ii)", w, h);
}

#if SDL_TTF_VERSION_ATLEAST(2,0,18)
// Measure(text, width) -> (extent, count): how many characters fit in `width`
// pixels, and how wide they are.
static PyObject * PySDL_Font_Measure(PySDL_Font *self, PyObject *args) {
    PyObject *text_py;
    int width;
    TTF_Font *font = _font(self);
    if(NULL == font || !PyArg_ParseTuple(args, "Oi", &text_py, &width)) {
        return NULL;
    }
    const char *text = _utf8(text_py);
    if(NULL == text) {
        return NULL;
    }
    int extent = 0, count = 0;
    if(0 > TTF_MeasureUTF8(font, text, width, &extent, &count)) {
        return _raise();
    }
    return Py_BuildValue("(ii)", extent, count);
}
#endif

//=========================================================
// rendering -> Surface
//=========================================================

enum { R_SOLID, R_SHADED, R_BLENDED, R_LCD };

// Render{Solid,Shaded,Blended,LCD}(text, fg[, bg], wrap_length=None). With a
// wrap_length the *_Wrapped variant runs (0 = break only at newlines).
static PyObject * _render_text(PySDL_Font *self, PyObject *args, PyObject *kwds, int kind) {
    PyObject *text_py, *fg_py, *bg_py = NULL, *wrap_py = Py_None;
    int with_bg = (R_SHADED == kind || R_LCD == kind);
    static char *kw_fg[] = {"text", "fg", "wrap_length", NULL};
    static char *kw_bg[] = {"text", "fg", "bg", "wrap_length", NULL};

    TTF_Font *font = _font(self);
    if(NULL == font) {
        return NULL;
    }
    int ok = with_bg
        ? PyArg_ParseTupleAndKeywords(args, kwds, "OOO|O", kw_bg, &text_py, &fg_py, &bg_py, &wrap_py)
        : PyArg_ParseTupleAndKeywords(args, kwds, "OO|O", kw_fg, &text_py, &fg_py, &wrap_py);
    if(!ok) {
        return NULL;
    }

    SDL_Color fg, bg = {0, 0, 0, 0};
    const char *text = _utf8(text_py);
    if(NULL == text || !PyToColor(fg_py, &fg) || (with_bg && !PyToColor(bg_py, &bg))) {
        return NULL;
    }

    SDL_Surface *surface = NULL;
    if(wrap_py == Py_None) {
        switch(kind) {
        case R_SOLID:   surface = TTF_RenderUTF8_Solid(font, text, fg);       break;
        case R_SHADED:  surface = TTF_RenderUTF8_Shaded(font, text, fg, bg);  break;
        case R_BLENDED: surface = TTF_RenderUTF8_Blended(font, text, fg);     break;
#if SDL_TTF_VERSION_ATLEAST(2,20,0)
        case R_LCD:     surface = TTF_RenderUTF8_LCD(font, text, fg, bg);     break;
#endif
        }
        return _wrap_surface(surface);
    }

#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    long wrap = PyLong_AsLong(wrap_py);
    if(-1 == wrap && PyErr_Occurred()) {
        return NULL;
    }
    if(wrap < 0) {
        PyErr_SetString(PyExc_ValueError, "wrap_length must be >= 0");
        return NULL;
    }
    Uint32 w = (Uint32)wrap;
    switch(kind) {
    case R_SOLID:   surface = TTF_RenderUTF8_Solid_Wrapped(font, text, fg, w);       break;
    case R_SHADED:  surface = TTF_RenderUTF8_Shaded_Wrapped(font, text, fg, bg, w);  break;
    case R_BLENDED: surface = TTF_RenderUTF8_Blended_Wrapped(font, text, fg, w);     break;
#if SDL_TTF_VERSION_ATLEAST(2,20,0)
    case R_LCD:     surface = TTF_RenderUTF8_LCD_Wrapped(font, text, fg, bg, w);     break;
#endif
    }
    return _wrap_surface(surface);
#else
    PyErr_SetString(PyExc_ValueError, "wrap_length needs SDL_ttf >= 2.0.18");
    return NULL;
#endif
}

static PyObject * PySDL_Font_RenderSolid(PySDL_Font *self, PyObject *args, PyObject *kwds) {
    return _render_text(self, args, kwds, R_SOLID);
}

static PyObject * PySDL_Font_RenderShaded(PySDL_Font *self, PyObject *args, PyObject *kwds) {
    return _render_text(self, args, kwds, R_SHADED);
}

static PyObject * PySDL_Font_RenderBlended(PySDL_Font *self, PyObject *args, PyObject *kwds) {
    return _render_text(self, args, kwds, R_BLENDED);
}

#if SDL_TTF_VERSION_ATLEAST(2,20,0)
static PyObject * PySDL_Font_RenderLCD(PySDL_Font *self, PyObject *args, PyObject *kwds) {
    return _render_text(self, args, kwds, R_LCD);
}
#endif

// RenderGlyph{Solid,Shaded,Blended,LCD}(ch, fg[, bg])
static PyObject * _render_glyph(PySDL_Font *self, PyObject *args, int kind) {
    PyObject *ch_py, *fg_py, *bg_py = NULL;
    int with_bg = (R_SHADED == kind || R_LCD == kind);
    TTF_Font *font = _font(self);
    if(NULL == font) {
        return NULL;
    }
    int ok = with_bg ? PyArg_ParseTuple(args, "OOO", &ch_py, &fg_py, &bg_py)
                     : PyArg_ParseTuple(args, "OO", &ch_py, &fg_py);
    if(!ok) {
        return NULL;
    }
    Uint32 ch;
    SDL_Color fg, bg = {0, 0, 0, 0};
    if(!_codepoint(ch_py, &ch) || !PyToColor(fg_py, &fg) || (with_bg && !PyToColor(bg_py, &bg))) {
        return NULL;
    }

    SDL_Surface *surface = NULL;
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    switch(kind) {
    case R_SOLID:   surface = TTF_RenderGlyph32_Solid(font, ch, fg);       break;
    case R_SHADED:  surface = TTF_RenderGlyph32_Shaded(font, ch, fg, bg);  break;
    case R_BLENDED: surface = TTF_RenderGlyph32_Blended(font, ch, fg);     break;
#if SDL_TTF_VERSION_ATLEAST(2,20,0)
    case R_LCD:     surface = TTF_RenderGlyph32_LCD(font, ch, fg, bg);     break;
#endif
    }
#else
    switch(kind) {
    case R_SOLID:   surface = TTF_RenderGlyph_Solid(font, (Uint16)ch, fg);      break;
    case R_SHADED:  surface = TTF_RenderGlyph_Shaded(font, (Uint16)ch, fg, bg); break;
    case R_BLENDED: surface = TTF_RenderGlyph_Blended(font, (Uint16)ch, fg);    break;
    }
#endif
    return _wrap_surface(surface);
}

static PyObject * PySDL_Font_RenderGlyphSolid(PySDL_Font *self, PyObject *args) {
    return _render_glyph(self, args, R_SOLID);
}

static PyObject * PySDL_Font_RenderGlyphShaded(PySDL_Font *self, PyObject *args) {
    return _render_glyph(self, args, R_SHADED);
}

static PyObject * PySDL_Font_RenderGlyphBlended(PySDL_Font *self, PyObject *args) {
    return _render_glyph(self, args, R_BLENDED);
}

#if SDL_TTF_VERSION_ATLEAST(2,20,0)
static PyObject * PySDL_Font_RenderGlyphLCD(PySDL_Font *self, PyObject *args) {
    return _render_glyph(self, args, R_LCD);
}
#endif

static PyMethodDef PySDL_Font_methods[] = {
    { "Close",            (PyCFunction)PySDL_Font_Close,            METH_NOARGS,
      "Close($self, /)\n--\n\n"
      "Close the font and release its pinned file bytes.\n"
      "\n"
      "Safe to call more than once; other methods then raise SDL2.error.\n"
      "Dropping the object also closes it. A font left over from before\n"
      "the final TTF_Quit() is released without being closed." },
    { "GetStyle",         (PyCFunction)PySDL_Font_GetStyle,         METH_NOARGS,
      "GetStyle($self, /)\n--\n\n"
      "Return the style as a bitmask of SDL2.TTF_STYLE_* flags." },
    { "SetStyle",         (PyCFunction)PySDL_Font_SetStyle,         METH_O,
      "SetStyle($self, style, /)\n--\n\n"
      "Set the style, SDL2.TTF_STYLE_* flags OR-ed together." },
    { "GetOutline",       (PyCFunction)PySDL_Font_GetOutline,       METH_NOARGS,
      "GetOutline($self, /)\n--\n\n"
      "Return the outline thickness in pixels; 0 means no outline." },
    { "SetOutline",       (PyCFunction)PySDL_Font_SetOutline,       METH_O,
      "SetOutline($self, outline, /)\n--\n\n"
      "Set the outline thickness in pixels; 0 turns the outline off." },
    { "GetHinting",       (PyCFunction)PySDL_Font_GetHinting,       METH_NOARGS,
      "GetHinting($self, /)\n--\n\n"
      "Return the hinting mode, an SDL2.TTF_HINTING_* constant." },
    { "SetHinting",       (PyCFunction)PySDL_Font_SetHinting,       METH_O,
      "SetHinting($self, hinting, /)\n--\n\n"
      "Set the hinting mode, an SDL2.TTF_HINTING_* constant." },
    { "GetKerning",       (PyCFunction)PySDL_Font_GetKerning,       METH_NOARGS,
      "GetKerning($self, /)\n--\n\n"
      "Return True if kerning is enabled." },
    { "SetKerning",       (PyCFunction)PySDL_Font_SetKerning,       METH_O,
      "SetKerning($self, enabled, /)\n--\n\n"
      "Turn kerning on or off; any truthy value turns it on." },
    { "Height",           (PyCFunction)PySDL_Font_Height,           METH_NOARGS,
      "Height($self, /)\n--\n\n"
      "Return the maximum glyph height in pixels." },
    { "Ascent",           (PyCFunction)PySDL_Font_Ascent,           METH_NOARGS,
      "Ascent($self, /)\n--\n\n"
      "Return the maximum height above the baseline, in pixels." },
    { "Descent",          (PyCFunction)PySDL_Font_Descent,          METH_NOARGS,
      "Descent($self, /)\n--\n\n"
      "Return the maximum depth below the baseline (pixels, usually < 0)." },
    { "LineSkip",         (PyCFunction)PySDL_Font_LineSkip,         METH_NOARGS,
      "LineSkip($self, /)\n--\n\n"
      "Return the recommended distance between lines, in pixels." },
    { "Faces",            (PyCFunction)PySDL_Font_Faces,            METH_NOARGS,
      "Faces($self, /)\n--\n\n"
      "Return the number of faces in the font file." },
    { "FaceIsFixedWidth", (PyCFunction)PySDL_Font_FaceIsFixedWidth, METH_NOARGS,
      "FaceIsFixedWidth($self, /)\n--\n\n"
      "Return True if the font's face is monospaced." },
    { "FaceFamilyName",   (PyCFunction)PySDL_Font_FaceFamilyName,   METH_NOARGS,
      "FaceFamilyName($self, /)\n--\n\n"
      "Return the face's family name, or None if the font has none." },
    { "FaceStyleName",    (PyCFunction)PySDL_Font_FaceStyleName,    METH_NOARGS,
      "FaceStyleName($self, /)\n--\n\n"
      "Return the face's style name (e.g. 'Bold'), or None if it has none." },
    { "GlyphIsProvided",  (PyCFunction)PySDL_Font_GlyphIsProvided,  METH_O,
      "GlyphIsProvided($self, ch, /)\n--\n\n"
      "Return True if the font has a glyph for `ch`.\n"
      "\n"
      "ch is a one-character str or an int codepoint. Codepoints above\n"
      "U+FFFF need SDL_ttf >= 2.0.18 (ValueError before)." },
    { "GlyphMetrics",     (PyCFunction)PySDL_Font_GlyphMetrics,     METH_O,
      "GlyphMetrics($self, ch, /)\n--\n\n"
      "Return (minx, maxx, miny, maxy, advance) for a glyph, in pixels.\n"
      "\n"
      "ch is a one-character str or an int codepoint, as in\n"
      "GlyphIsProvided()." },
    { "Size",             (PyCFunction)PySDL_Font_Size,             METH_O,
      "Size($self, text, /)\n--\n\n"
      "Return (w, h), the size `text` would render at, without rendering.\n"
      "\n"
      "text is a str without NUL characters (ValueError otherwise)." },
    { "RenderSolid",      (PyCFunction)PySDL_Font_RenderSolid,      METH_VARARGS | METH_KEYWORDS,
      "RenderSolid($self, text, fg, wrap_length=None)\n--\n\n"
      "Render `text` without antialiasing and return a new, owned Surface.\n"
      "\n"
      "The fastest mode. The surface is 8-bit palettised: index 0 is\n"
      "transparent and 1 is `fg`, a colour (r, g, b[, a]). text is a str\n"
      "without NUL characters (ValueError otherwise). wrap_length None\n"
      "renders one line; an int >= 0 wraps lines at that many pixels\n"
      "(0: only at newlines), which needs SDL_ttf >= 2.0.18 (ValueError\n"
      "before)." },
    { "RenderShaded",     (PyCFunction)PySDL_Font_RenderShaded,     METH_VARARGS | METH_KEYWORDS,
      "RenderShaded($self, text, fg, bg, wrap_length=None)\n--\n\n"
      "Render antialiased `text` on a solid background; return a new Surface.\n"
      "\n"
      "The surface is 8-bit palettised and owned by the caller. fg and bg\n"
      "are colours (r, g, b[, a]). text and wrap_length as in RenderSolid()." },
    { "RenderBlended",    (PyCFunction)PySDL_Font_RenderBlended,    METH_VARARGS | METH_KEYWORDS,
      "RenderBlended($self, text, fg, wrap_length=None)\n--\n\n"
      "Render antialiased `text` with alpha and return a new, owned Surface.\n"
      "\n"
      "The surface is 32-bit ARGB with per-pixel alpha, for blending onto\n"
      "other images. fg is a colour (r, g, b[, a]). text and wrap_length\n"
      "as in RenderSolid()." },
    { "RenderGlyphSolid",   (PyCFunction)PySDL_Font_RenderGlyphSolid,   METH_VARARGS,
      "RenderGlyphSolid($self, ch, fg, /)\n--\n\n"
      "Render one glyph without antialiasing; return a new, owned Surface.\n"
      "\n"
      "ch is a one-character str or an int codepoint (see\n"
      "GlyphIsProvided()); fg is a colour (r, g, b[, a]). The surface is\n"
      "8-bit palettised, as in RenderSolid()." },
    { "RenderGlyphShaded",  (PyCFunction)PySDL_Font_RenderGlyphShaded,  METH_VARARGS,
      "RenderGlyphShaded($self, ch, fg, bg, /)\n--\n\n"
      "Render one antialiased glyph on a background; return a new Surface.\n"
      "\n"
      "ch as in RenderGlyphSolid(); fg and bg are colours (r, g, b[, a]).\n"
      "The surface is 8-bit palettised and owned by the caller." },
    { "RenderGlyphBlended", (PyCFunction)PySDL_Font_RenderGlyphBlended, METH_VARARGS,
      "RenderGlyphBlended($self, ch, fg, /)\n--\n\n"
      "Render one antialiased glyph with alpha; return a new, owned Surface.\n"
      "\n"
      "ch as in RenderGlyphSolid(); fg is a colour (r, g, b[, a]). The\n"
      "surface is 32-bit ARGB with per-pixel alpha." },
#if SDL_TTF_VERSION_ATLEAST(2,0,14)
    { "GetKerningSize",   (PyCFunction)PySDL_Font_GetKerningSize,   METH_VARARGS,
      "GetKerningSize($self, previous_ch, ch, /)\n--\n\n"
      "Return the kerning adjustment in pixels between two glyphs.\n"
      "\n"
      "Each is a one-character str or an int codepoint.\n"
      "\n"
      "Requires SDL_ttf >= 2.0.14." },
#endif
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    { "SetSize",          (PyCFunction)PySDL_Font_SetSize,          METH_O,
      "SetSize($self, ptsize, /)\n--\n\n"
      "Change the font's size to `ptsize` points.\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
    { "SetSizeDPI",       (PyCFunction)PySDL_Font_SetSizeDPI,       METH_VARARGS,
      "SetSizeDPI($self, ptsize, hdpi, vdpi, /)\n--\n\n"
      "Change the font's size and its horizontal / vertical resolution.\n"
      "\n"
      "A resolution of 0 means FreeType's default, 72 dpi.\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
    { "GetSDF",           (PyCFunction)PySDL_Font_GetSDF,           METH_NOARGS,
      "GetSDF($self, /)\n--\n\n"
      "Return True if signed-distance-field rendering is on.\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
    { "SetSDF",           (PyCFunction)PySDL_Font_SetSDF,           METH_O,
      "SetSDF($self, enabled, /)\n--\n\n"
      "Turn signed-distance-field rendering on or off (any truthy value).\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
    { "Measure",          (PyCFunction)PySDL_Font_Measure,          METH_VARARGS,
      "Measure($self, text, width, /)\n--\n\n"
      "Return (extent, count) for the part of `text` that fits in `width`.\n"
      "\n"
      "count is how many characters fit in `width` pixels and extent is\n"
      "their width in pixels. Whether a character ending exactly at\n"
      "`width` counts varies between SDL_ttf releases. text is a str\n"
      "without NUL characters (ValueError otherwise).\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
#endif
#if SDL_TTF_VERSION_ATLEAST(2,20,0)
    { "GetWrappedAlign",  (PyCFunction)PySDL_Font_GetWrappedAlign,  METH_NOARGS,
      "GetWrappedAlign($self, /)\n--\n\n"
      "Return the wrapped-line alignment, an SDL2.TTF_WRAPPED_ALIGN_* value.\n"
      "\n"
      "Requires SDL_ttf >= 2.20.0." },
    { "SetWrappedAlign",  (PyCFunction)PySDL_Font_SetWrappedAlign,  METH_O,
      "SetWrappedAlign($self, align, /)\n--\n\n"
      "Set the wrapped-line alignment, an SDL2.TTF_WRAPPED_ALIGN_* value.\n"
      "\n"
      "It applies to the wrap_length forms of the Render* methods.\n"
      "\n"
      "Requires SDL_ttf >= 2.20.0." },
    { "SetDirection",     (PyCFunction)PySDL_Font_SetDirection,     METH_O,
      "SetDirection($self, direction, /)\n--\n\n"
      "Set the shaping direction, an SDL2.TTF_DIRECTION_* constant.\n"
      "\n"
      "Raises SDL2.error if SDL_ttf was built without HarfBuzz.\n"
      "\n"
      "Requires SDL_ttf >= 2.20.0." },
    { "SetScriptName",    (PyCFunction)PySDL_Font_SetScriptName,    METH_O,
      "SetScriptName($self, script, /)\n--\n\n"
      "Set the script used for shaping, a four-letter ISO 15924 code str.\n"
      "\n"
      "For example 'Latn' or 'Arab'. Raises SDL2.error if SDL_ttf was built\n"
      "without HarfBuzz.\n"
      "\n"
      "Requires SDL_ttf >= 2.20.0." },
    { "RenderLCD",        (PyCFunction)PySDL_Font_RenderLCD,        METH_VARARGS | METH_KEYWORDS,
      "RenderLCD($self, text, fg, bg, wrap_length=None)\n--\n\n"
      "Render `text` with LCD subpixel antialiasing; return a new Surface.\n"
      "\n"
      "The text is drawn on a solid `bg` background; the surface is 32-bit\n"
      "ARGB and owned by the caller. fg and bg are colours (r, g, b[, a]).\n"
      "text and wrap_length as in RenderSolid().\n"
      "\n"
      "Requires SDL_ttf >= 2.20.0." },
    { "RenderGlyphLCD",   (PyCFunction)PySDL_Font_RenderGlyphLCD,   METH_VARARGS,
      "RenderGlyphLCD($self, ch, fg, bg, /)\n--\n\n"
      "Render one glyph with LCD subpixel antialiasing; return a new Surface.\n"
      "\n"
      "ch as in RenderGlyphSolid(); fg and bg are colours (r, g, b[, a]).\n"
      "The surface is 32-bit ARGB and owned by the caller.\n"
      "\n"
      "Requires SDL_ttf >= 2.20.0." },
#endif
    { NULL }
};

PyTypeObject PySDL_Font_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Font",
    .tp_basicsize = sizeof(PySDL_Font),
    .tp_dealloc   = (destructor)PySDL_Font_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Font(src, ptsize=12, index=0, *, hdpi=0, vdpi=0)\n--\n\n"
                    "Open a TrueType / OpenType font at `ptsize` points (SDL_ttf).\n"
                    "\n"
                    "src is a path (str or os.PathLike) or the font file's bytes (any\n"
                    "bytes-like object); SDL_ttf reads the bytes lazily, so they stay\n"
                    "pinned until the font is closed. index picks a face in a font\n"
                    "collection. hdpi / vdpi set the resolution (0: FreeType's default,\n"
                    "72 dpi); nonzero values need SDL_ttf >= 2.0.18 (ValueError before).\n"
                    "Call TTF_Init() first; without it this raises SDL2.error.\n"
                    "\n"
                    "The font is closed by Close() or when the object is dropped. After\n"
                    "the final TTF_Quit() it raises SDL2.error on use and is released\n"
                    "without being closed.",
    .tp_methods   = PySDL_Font_methods,
    .tp_init      = (initproc)PySDL_Font_Type_init,
    .tp_new       = PyType_GenericNew
};

//=========================================================
// module functions
//=========================================================

static PyObject * PySDL_TTF_Init(PyObject *self, PyObject *ign) {
    if(0 > TTF_Init()) {
        return _raise();
    }
    Py_RETURN_NONE;
}

// TTF_Init / TTF_Quit are counted; the last TTF_Quit invalidates open fonts.
static PyObject * PySDL_TTF_Quit(PyObject *self, PyObject *ign) {
    if(TTF_WasInit() > 0) {
        TTF_Quit();
        if(0 == TTF_WasInit()) {
            ++_session;
        }
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_TTF_WasInit(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(TTF_WasInit());
}

static PyObject * _version(const SDL_version *v) {
    return Py_BuildValue("(iii)", v->major, v->minor, v->patch);
}

static PyObject * PySDL_TTF_Linked_Version(PyObject *self, PyObject *ign) {
    return _version(TTF_Linked_Version());
}

#if SDL_TTF_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_TTF_GetFreeTypeVersion(PyObject *self, PyObject *ign) {
    int major, minor, patch;
    TTF_GetFreeTypeVersion(&major, &minor, &patch);
    return Py_BuildValue("(iii)", major, minor, patch);
}

// (0, 0, 0) when SDL_ttf was built without HarfBuzz.
static PyObject * PySDL_TTF_GetHarfBuzzVersion(PyObject *self, PyObject *ign) {
    int major, minor, patch;
    TTF_GetHarfBuzzVersion(&major, &minor, &patch);
    return Py_BuildValue("(iii)", major, minor, patch);
}
#endif

PyMethodDef pysdl_ttf_methods[] = {
    { "TTF_Init",               PySDL_TTF_Init,               METH_NOARGS,
      "TTF_Init($module, /)\n--\n\n"
      "Initialise SDL_ttf; needed before opening a Font.\n"
      "\n"
      "Calls are counted: each needs a matching TTF_Quit()." },
    { "TTF_Quit",               PySDL_TTF_Quit,               METH_NOARGS,
      "TTF_Quit($module, /)\n--\n\n"
      "Undo one TTF_Init(); the last one shuts SDL_ttf down.\n"
      "\n"
      "After that every open Font raises SDL2.error on use and is released\n"
      "without being closed. Does nothing if SDL_ttf is not initialised." },
    { "TTF_WasInit",            PySDL_TTF_WasInit,            METH_NOARGS,
      "TTF_WasInit($module, /)\n--\n\n"
      "Return how many TTF_Init() calls are not yet matched by TTF_Quit()." },
    { "TTF_Linked_Version",     PySDL_TTF_Linked_Version,     METH_NOARGS,
      "TTF_Linked_Version($module, /)\n--\n\n"
      "Return the SDL_ttf version in use at run time as (major, minor, patch)." },
#if SDL_TTF_VERSION_ATLEAST(2,0,18)
    { "TTF_GetFreeTypeVersion", PySDL_TTF_GetFreeTypeVersion, METH_NOARGS,
      "TTF_GetFreeTypeVersion($module, /)\n--\n\n"
      "Return the FreeType version SDL_ttf uses as (major, minor, patch).\n"
      "\n"
      "Call TTF_Init() first.\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
    { "TTF_GetHarfBuzzVersion", PySDL_TTF_GetHarfBuzzVersion, METH_NOARGS,
      "TTF_GetHarfBuzzVersion($module, /)\n--\n\n"
      "Return the HarfBuzz version SDL_ttf uses as (major, minor, patch).\n"
      "\n"
      "(0, 0, 0) when SDL_ttf was built without HarfBuzz.\n"
      "\n"
      "Requires SDL_ttf >= 2.0.18." },
#endif
    { NULL }
};

#endif // PYSDL_HAVE_TTF
