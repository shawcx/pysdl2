#include "pysdl.h"

// Module-level video functions: extra display queries, message boxes, hints,
// misc (OpenURL / locales), the GL and Vulkan loader entry points, and the
// borrowed-window lookups. Registered via PyModule_AddFunctions.

static PyObject * _raise(void) {
    PyErr_SetString(pysdl_Error, SDL_GetError());
    return NULL;
}

//=========================================================
// displays
//=========================================================

static PyObject * PySDL_GetDisplayName(PyObject *self, PyObject *arg) {
    long display = PyLong_AsLong(arg);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    const char *name = SDL_GetDisplayName((int)display);
    if(NULL == name) {
        return _raise();
    }
    return PyUnicode_FromString(name);
}

static PyObject * PySDL_GetDisplayUsableBounds(PyObject *self, PyObject *arg) {
    long display = PyLong_AsLong(arg);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    SDL_Rect rect;
    if(0 > SDL_GetDisplayUsableBounds((int)display, &rect)) {
        return _raise();
    }
    return Py_BuildValue("(iiii)", rect.x, rect.y, rect.w, rect.h);
}

static PyObject * PySDL_GetDisplayOrientation(PyObject *self, PyObject *arg) {
    long display = PyLong_AsLong(arg);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetDisplayOrientation((int)display));
}

static PyObject * PySDL_GetNumDisplayModes(PyObject *self, PyObject *arg) {
    long display = PyLong_AsLong(arg);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    int count = SDL_GetNumDisplayModes((int)display);
    if(0 > count) {
        return _raise();
    }
    return PyLong_FromLong(count);
}

static PyObject * PySDL_GetClosestDisplayMode(PyObject *self, PyObject *args) {
    int display;
    SDL_DisplayMode want;
    SDL_memset(&want, 0, sizeof(want));
    if(!PyArg_ParseTuple(args, "i(iiii)", &display, &want.format, &want.w, &want.h, &want.refresh_rate)) {
        return NULL;
    }
    SDL_DisplayMode closest;
    if(NULL == SDL_GetClosestDisplayMode(display, &want, &closest)) {
        Py_RETURN_NONE;
    }
    return Py_BuildValue("(iiii)", closest.format, closest.w, closest.h, closest.refresh_rate);
}

#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_GetPointDisplayIndex(PyObject *self, PyObject *arg) {
    SDL_Point point;
    if(!PyToPoint(arg, &point)) {
        return NULL;
    }
    int index = SDL_GetPointDisplayIndex(&point);
    if(0 > index) {
        return _raise();
    }
    return PyLong_FromLong(index);
}

static PyObject * PySDL_GetRectDisplayIndex(PyObject *self, PyObject *arg) {
    SDL_Rect rect;
    if(!PyToRect(arg, &rect)) {
        return NULL;
    }
    int index = SDL_GetRectDisplayIndex(&rect);
    if(0 > index) {
        return _raise();
    }
    return PyLong_FromLong(index);
}
#endif

//=========================================================
// borrowed-window lookups
//=========================================================

static PyObject * PySDL_GetWindowFromID(PyObject *self, PyObject *arg) {
    unsigned long id = PyLong_AsUnsignedLong(arg);
    if((unsigned long)-1 == id && PyErr_Occurred()) {
        return NULL;
    }
    return PySDL_WrapWindow(SDL_GetWindowFromID((Uint32)id));
}

#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_GetGrabbedWindow(PyObject *self, PyObject *ign) {
    return PySDL_WrapWindow(SDL_GetGrabbedWindow());
}
#endif

//=========================================================
// message boxes
//=========================================================

static PyObject * PySDL_ShowSimpleMessageBox(PyObject *self, PyObject *args, PyObject *kwds) {
    unsigned int flags = SDL_MESSAGEBOX_INFORMATION;
    const char *title;
    const char *message;
    PyObject *window_py = Py_None;

    static char *kwlist[] = {"title", "message", "flags", "window", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "ss|IO", kwlist,
        &title, &message, &flags, &window_py)) {
        return NULL;
    }

    SDL_Window *window = NULL;
    if(window_py != Py_None) {
        if(!PyObject_TypeCheck(window_py, &PySDL_Window_Type)) {
            PyErr_SetString(PyExc_TypeError, "window must be an SDL2.Window or None");
            return NULL;
        }
        window = ((PySDL_Window *)window_py)->window;
    }

    // The box can stay open indefinitely: release the GIL. title / message
    // point into str objects held by this call's own args / kwargs, and the
    // window wrapper is held there too.
    int rc;
    Py_BEGIN_ALLOW_THREADS
        rc = SDL_ShowSimpleMessageBox(flags, title, message, window);
    Py_END_ALLOW_THREADS
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_ShowMessageBox(PyObject *self, PyObject *arg) {
    if(!PyDict_Check(arg)) {
        PyErr_SetString(PyExc_TypeError, "expected a dict {title, message, buttons, flags, window}");
        return NULL;
    }

    SDL_MessageBoxData data;
    SDL_memset(&data, 0, sizeof(data));
    data.flags = SDL_MESSAGEBOX_INFORMATION;
    data.title = "";
    data.message = "";

    PyObject *flags_py = PyDict_GetItemString(arg, "flags");
    if(flags_py) {
        unsigned long flags = PyLong_AsUnsignedLong(flags_py);
        if((unsigned long)-1 == flags && PyErr_Occurred()) {
            return NULL;
        }
        data.flags = (Uint32)flags;
    }

    PyObject *buttons_py = PyDict_GetItemString(arg, "buttons");
    if(NULL == buttons_py) {
        PyErr_SetString(PyExc_KeyError, "message box needs a 'buttons' list of (id, text[, flags])");
        return NULL;
    }
    // The GIL is released while the box is open, and another thread may change
    // the dict or the buttons list meanwhile, so hold our own references to
    // everything SDL reads: a tuple snapshot of the buttons (each an immutable
    // tuple that keeps its text alive), the title / message strs and the
    // window wrapper. Iterating `buttons` can run Python code that changes the
    // dict, so the other items are looked up only after it.
    PyObject *fast = PySequence_Fast(buttons_py, "'buttons' must be a list");
    if(NULL == fast) {
        return NULL;
    }
    PyObject *buttons = PySequence_Tuple(fast);
    Py_DECREF(fast);
    if(NULL == buttons) {
        return NULL;
    }
    PyObject *window_py = Py_XNewRef(PyDict_GetItemString(arg, "window"));
    PyObject *title_py = Py_XNewRef(PyDict_GetItemString(arg, "title"));
    PyObject *message_py = Py_XNewRef(PyDict_GetItemString(arg, "message"));
    PyObject *result = NULL;
    SDL_MessageBoxButtonData *button_data = NULL;

    if(window_py && window_py != Py_None && !PyObject_TypeCheck(window_py, &PySDL_Window_Type)) {
        PyErr_SetString(PyExc_TypeError, "window must be an SDL2.Window or None");
        goto done;
    }
    if(title_py && NULL == (data.title = PyUnicode_AsUTF8(title_py))) {
        goto done;
    }
    if(message_py && NULL == (data.message = PyUnicode_AsUTF8(message_py))) {
        goto done;
    }

    Py_ssize_t nbuttons = PyTuple_GET_SIZE(buttons);
    button_data = PyMem_New(SDL_MessageBoxButtonData, nbuttons > 0 ? nbuttons : 1);
    if(NULL == button_data) {
        PyErr_NoMemory();
        goto done;
    }
    for(Py_ssize_t idx = 0; idx < nbuttons; ++idx) {
        PyObject *b = PyTuple_GET_ITEM(buttons, idx);
        int bid = 0;
        const char *text = "";
        unsigned int bflags = 0;
        if(!PyTuple_Check(b)) {
            PyErr_SetString(PyExc_TypeError, "each button must be an (id, text[, flags]) tuple");
            goto done;
        }
        if(!PyArg_ParseTuple(b, "is|I", &bid, &text, &bflags)) {
            goto done;
        }
        button_data[idx].buttonid = bid;
        button_data[idx].text = text;
        button_data[idx].flags = bflags;
    }
    data.numbuttons = (int)nbuttons;
    data.buttons = button_data;
    // Read last: parsing the buttons can run Python code (__index__).
    if(window_py && window_py != Py_None) {
        data.window = ((PySDL_Window *)window_py)->window;
    }

    int choice = -1;
    int rc;
    Py_BEGIN_ALLOW_THREADS
        rc = SDL_ShowMessageBox(&data, &choice);
    Py_END_ALLOW_THREADS
    result = (0 > rc) ? _raise() : PyLong_FromLong(choice);

done:
    PyMem_Free(button_data);
    Py_XDECREF(buttons);
    Py_XDECREF(title_py);
    Py_XDECREF(message_py);
    Py_XDECREF(window_py);
    return result;
}

//=========================================================
// hints
//=========================================================

static PyObject * PySDL_SetHint(PyObject *self, PyObject *args) {
    const char *name;
    const char *value;
    if(!PyArg_ParseTuple(args, "ss", &name, &value)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_SetHint(name, value));
}

static PyObject * PySDL_SetHintWithPriority(PyObject *self, PyObject *args) {
    const char *name;
    const char *value;
    int priority;
    if(!PyArg_ParseTuple(args, "ssi", &name, &value, &priority)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_SetHintWithPriority(name, value, (SDL_HintPriority)priority));
}

static PyObject * PySDL_GetHint(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    if(NULL == name) {
        return NULL;
    }
    const char *value = SDL_GetHint(name);
    if(NULL == value) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(value);
}

static PyObject * PySDL_GetHintBoolean(PyObject *self, PyObject *args) {
    const char *name;
    int default_value = 0;
    if(!PyArg_ParseTuple(args, "s|p", &name, &default_value)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_GetHintBoolean(name, default_value ? SDL_TRUE : SDL_FALSE));
}

#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_ResetHint(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    if(NULL == name) {
        return NULL;
    }
    return PyBool_FromLong(SDL_ResetHint(name));
}
#endif

//---------------------------------------------------------
// hint callbacks
//---------------------------------------------------------

// Each registration is a (name, callable) tuple, used as the SDL userdata and
// kept alive in this list until DelHintCallback / ClearHints.
static PyObject *_hint_callbacks = NULL;

static void SDLCALL _c_hint_callback(void *userdata, const char *name, const char *old, const char *new_) {
    PyGILState_STATE gil;
    if(!PySDL_ThreadEnter(&gil)) {
        return;
    }
    // Hold the registration: the callback may DelHintCallback itself.
    PyObject *entry = Py_NewRef((PyObject *)userdata);
    PyObject *result = PyObject_CallFunction(PyTuple_GET_ITEM(entry, 1), "szz", name, old, new_);
    if(NULL == result) {
        PyErr_Print();
    }
    Py_XDECREF(result);
    Py_DECREF(entry);
    PySDL_ThreadLeave(gil);
}

// Index of the (name, callable) registration, matched by name and identity.
static Py_ssize_t _hint_index(const char *name, PyObject *callable) {
    Py_ssize_t count = _hint_callbacks ? PyList_GET_SIZE(_hint_callbacks) : 0;
    for(Py_ssize_t idx = 0; idx < count; ++idx) {
        PyObject *entry = PyList_GET_ITEM(_hint_callbacks, idx);
        const char *entry_name = PyUnicode_AsUTF8(PyTuple_GET_ITEM(entry, 0));
        if(PyTuple_GET_ITEM(entry, 1) == callable && entry_name && 0 == SDL_strcmp(entry_name, name)) {
            return idx;
        }
    }
    return -1;
}

static void _hint_remove(const char *name, Py_ssize_t idx) {
    PyObject *entry = PyList_GET_ITEM(_hint_callbacks, idx);
    SDL_DelHintCallback(name, _c_hint_callback, entry);
    PySequence_DelItem(_hint_callbacks, idx);
}

// AddHintCallback(name, callback): callback(name, old, new) runs now with the
// current value, then on every change of that hint (None when unset).
// Re-adding the same callback for the same hint replaces it, as in SDL.
static PyObject * PySDL_AddHintCallback(PyObject *self, PyObject *args) {
    const char *name;
    PyObject *callable;
    if(!PyArg_ParseTuple(args, "sO", &name, &callable)) {
        return NULL;
    }
    if(!PyCallable_Check(callable)) {
        PyErr_SetString(PyExc_TypeError, "callback must be callable");
        return NULL;
    }
    if(NULL == _hint_callbacks && NULL == (_hint_callbacks = PyList_New(0))) {
        return NULL;
    }
    Py_ssize_t idx = _hint_index(name, callable);
    if(idx >= 0) {
        _hint_remove(name, idx);
    }

    PyObject *entry = Py_BuildValue("(sO)", name, callable);
    if(NULL == entry) {
        return NULL;
    }
    int rc = PyList_Append(_hint_callbacks, entry);
    Py_DECREF(entry);  // the list holds it
    if(0 > rc) {
        return NULL;
    }
    SDL_AddHintCallback(name, _c_hint_callback, entry);  // calls it once right away
    Py_RETURN_NONE;
}

static PyObject * PySDL_DelHintCallback(PyObject *self, PyObject *args) {
    const char *name;
    PyObject *callable;
    if(!PyArg_ParseTuple(args, "sO", &name, &callable)) {
        return NULL;
    }
    Py_ssize_t idx = _hint_index(name, callable);
    if(0 > idx) {
        PyErr_Format(PyExc_ValueError, "callback is not registered for hint %s", name);
        return NULL;
    }
    _hint_remove(name, idx);
    Py_RETURN_NONE;
}

// SDL_ClearHints also frees every hint callback: drop our registrations too.
static PyObject * PySDL_ClearHints(PyObject *self, PyObject *ign) {
    SDL_ClearHints();
    if(NULL != _hint_callbacks && 0 > PyList_SetSlice(_hint_callbacks, 0, PY_SSIZE_T_MAX, NULL)) {
        return NULL;
    }
    Py_RETURN_NONE;
}

#if SDL_VERSION_ATLEAST(2,26,0)
// Reset every hint to its default (environment) value; callbacks stay and fire.
static PyObject * PySDL_ResetHints(PyObject *self, PyObject *ign) {
    SDL_ResetHints();
    Py_RETURN_NONE;
}
#endif

//=========================================================
// misc
//=========================================================

#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_OpenURL(PyObject *self, PyObject *arg) {
    const char *url = PyUnicode_AsUTF8(arg);
    if(NULL == url) {
        return NULL;
    }
    if(0 > SDL_OpenURL(url)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetPreferredLocales(PyObject *self, PyObject *ign) {
    SDL_Locale *locales = SDL_GetPreferredLocales();
    if(NULL == locales) {
        return PyList_New(0);
    }
    PyObject *list = PyList_New(0);
    if(NULL == list) {
        SDL_free(locales);
        return NULL;
    }
    for(SDL_Locale *l = locales; l->language != NULL; ++l) {
        PyObject *country = l->country ? PyUnicode_FromString(l->country) : Py_NewRef(Py_None);
        PyObject *entry = country ? Py_BuildValue("(sN)", l->language, country) : NULL;
        if(NULL == entry || 0 > PyList_Append(list, entry)) {
            Py_XDECREF(entry);
            Py_DECREF(list);
            SDL_free(locales);
            return NULL;
        }
        Py_DECREF(entry);
    }
    SDL_free(locales);
    return list;
}
#endif

//=========================================================
// GL / Vulkan loaders
//=========================================================

static PyObject * PySDL_GL_LoadLibrary(PyObject *self, PyObject *args) {
    const char *path = NULL;
    if(!PyArg_ParseTuple(args, "|z", &path)) {
        return NULL;
    }
    if(0 > SDL_GL_LoadLibrary(path)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_GL_UnloadLibrary(PyObject *self, PyObject *ign) {
    SDL_GL_UnloadLibrary();
    Py_RETURN_NONE;
}

static PyObject * PySDL_GL_GetProcAddress(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    if(NULL == name) {
        return NULL;
    }
    return PyLong_FromVoidPtr(SDL_GL_GetProcAddress(name));
}

static PyObject * PySDL_GL_GetCurrentWindow(PyObject *self, PyObject *ign) {
    return PySDL_WrapWindow(SDL_GL_GetCurrentWindow());
}

static PyObject * PySDL_GL_GetCurrentContext(PyObject *self, PyObject *ign) {
    return PyLong_FromVoidPtr(SDL_GL_GetCurrentContext());
}

static PyObject * PySDL_Vulkan_LoadLibrary(PyObject *self, PyObject *args) {
    const char *path = NULL;
    if(!PyArg_ParseTuple(args, "|z", &path)) {
        return NULL;
    }
    if(0 > SDL_Vulkan_LoadLibrary(path)) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Vulkan_UnloadLibrary(PyObject *self, PyObject *ign) {
    SDL_Vulkan_UnloadLibrary();
    Py_RETURN_NONE;
}

static PyObject * PySDL_Vulkan_GetVkGetInstanceProcAddr(PyObject *self, PyObject *ign) {
    void *fn = SDL_Vulkan_GetVkGetInstanceProcAddr();
    if(NULL == fn) {
        return _raise();
    }
    return PyLong_FromVoidPtr(fn);
}

#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_Metal_GetLayer(PyObject *self, PyObject *arg) {
    void *view = PyLong_AsVoidPtr(arg);
    if(NULL == view && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromVoidPtr(SDL_Metal_GetLayer((SDL_MetalView)view));
}

static PyObject * PySDL_Metal_DestroyView(PyObject *self, PyObject *arg) {
    void *view = PyLong_AsVoidPtr(arg);
    if(NULL == view && PyErr_Occurred()) {
        return NULL;
    }
    SDL_Metal_DestroyView((SDL_MetalView)view);
    Py_RETURN_NONE;
}
#endif

static PyObject * PySDL_Vulkan_GetInstanceExtensions(PyObject *self, PyObject *args) {
    PyObject *window_py = Py_None;
    if(!PyArg_ParseTuple(args, "|O", &window_py)) {
        return NULL;
    }

    SDL_Window *window = NULL;
    if(window_py != Py_None) {
        if(!PyObject_TypeCheck(window_py, &PySDL_Window_Type)) {
            PyErr_SetString(PyExc_TypeError, "window must be an SDL2.Window or None");
            return NULL;
        }
        window = ((PySDL_Window *)window_py)->window;
    }

    unsigned int count = 0;
    if(SDL_FALSE == SDL_Vulkan_GetInstanceExtensions(window, &count, NULL)) {
        return _raise();
    }

    const char **names = PyMem_New(const char *, count > 0 ? count : 1);
    if(NULL == names) {
        return PyErr_NoMemory();
    }
    if(SDL_FALSE == SDL_Vulkan_GetInstanceExtensions(window, &count, names)) {
        PyMem_Free(names);
        return _raise();
    }

    PyObject *list = PyList_New(count);
    if(NULL == list) {
        PyMem_Free(names);
        return NULL;
    }
    for(unsigned int idx = 0; idx < count; ++idx) {
        PyObject *s = PyUnicode_FromString(names[idx]);
        if(NULL == s) {
            Py_DECREF(list);
            PyMem_Free(names);
            return NULL;
        }
        PyList_SET_ITEM(list, idx, s);
    }
    PyMem_Free(names);
    return list;
}

//=========================================================
// video subsystem
//=========================================================

// VideoInit(driver=None): start just the video subsystem, optionally with a
// named driver (see GetVideoDrivers); VideoQuit() shuts it down.
static PyObject * PySDL_VideoInit(PyObject *self, PyObject *args) {
    const char *driver = NULL;
    if(!PyArg_ParseTuple(args, "|z", &driver)) {
        return NULL;
    }
    int rc = SDL_VideoInit(driver);
    PySDL_InvalidateWindows();  // SDL_VideoInit first shuts down any running video
    if(0 > rc) {
        return _raise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_VideoQuit(PyObject *self, PyObject *ign) {
    SDL_VideoQuit();
    PySDL_InvalidateWindows();
    Py_RETURN_NONE;
}

//=========================================================
// window constructors beyond SDL2.Window(...)
//=========================================================

// An owned SDL2.Window around an SDL_Window*, or raise for NULL.
static PyObject * _own_window(SDL_Window *window) {
    if(NULL == window) {
        return _raise();
    }
    PySDL_Window *wrapper = (PySDL_Window *)PySDL_New(&PySDL_Window_Type);
    if(NULL == wrapper) {
        SDL_DestroyWindow(window);
        return NULL;
    }
    wrapper->window = window;
    return (PyObject *)wrapper;
}

// CreateWindowFrom(native_handle) -> Window around an existing native window
// (an HWND / NSWindow* / X11 Window id, as an int).
static PyObject * PySDL_CreateWindowFrom(PyObject *self, PyObject *arg) {
    void *handle = PyLong_AsVoidPtr(arg);
    if(NULL == handle) {
        if(!PyErr_Occurred()) {
            PyErr_SetString(PyExc_ValueError, "native handle must be non-zero");
        }
        return NULL;
    }
    return _own_window(SDL_CreateWindowFrom(handle));
}

// CreateShapedWindow(title, size, position=(CENTERED, CENTERED), flags=0)
static PyObject * PySDL_CreateShapedWindow(PyObject *self, PyObject *args, PyObject *kwds) {
    const char *title;
    int w, h;
    int x = SDL_WINDOWPOS_CENTERED, y = SDL_WINDOWPOS_CENTERED;
    unsigned int flags = 0;
    static char *kwlist[] = {"title", "size", "position", "flags", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "s(ii)|(ii)I", kwlist, &title, &w, &h, &x, &y, &flags)) {
        return NULL;
    }
    SDL_ClearError();
    SDL_Window *window = SDL_CreateShapedWindow(title, (unsigned)x, (unsigned)y, (unsigned)w, (unsigned)h, flags);
    if(NULL == window && '\0' == *SDL_GetError()) {
        // SDL sets no error when the video driver has no shaped-window support.
        PyErr_SetString(pysdl_Error, "shaped windows are not supported by this video driver");
        return NULL;
    }
    return _own_window(window);
}

// CreateWindowAndRenderer(size, flags=0) -> (Window, Renderer)
static PyObject * PySDL_CreateWindowAndRenderer(PyObject *self, PyObject *args, PyObject *kwds) {
    int w, h;
    unsigned int flags = 0;
    static char *kwlist[] = {"size", "flags", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "(ii)|I", kwlist, &w, &h, &flags)) {
        return NULL;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    if(0 > SDL_CreateWindowAndRenderer(w, h, flags, &window, &renderer)) {
        return _raise();
    }

    PySDL_Renderer *rwrap = (PySDL_Renderer *)PySDL_New(&PySDL_Renderer_Type);
    if(NULL == rwrap) {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        return NULL;
    }
    rwrap->renderer = renderer;
    PyObject *wwrap = _own_window(window);
    if(NULL == wwrap) {
        Py_DECREF(rwrap);  // destroys the renderer; _own_window destroyed the window
        return NULL;
    }
    return Py_BuildValue("(NN)", wwrap, (PyObject *)rwrap);
}

PyMethodDef pysdl_video_methods[] = {
    { "GetDisplayName",           PySDL_GetDisplayName,           METH_O,
      "GetDisplayName($module, display_index, /)\n--\n\n"
      "Return the name of a display." },
    { "GetDisplayUsableBounds",   PySDL_GetDisplayUsableBounds,   METH_O,
      "GetDisplayUsableBounds($module, display_index, /)\n--\n\n"
      "Return a display's usable area as (x, y, w, h).\n"
      "\n"
      "This is the display bounds minus what the system reserves, such as\n"
      "taskbars and menu bars." },
    { "GetDisplayOrientation",    PySDL_GetDisplayOrientation,    METH_O,
      "GetDisplayOrientation($module, display_index, /)\n--\n\n"
      "Return a display's orientation, an SDL2.ORIENTATION_* value.\n"
      "\n"
      "Returns SDL2.ORIENTATION_UNKNOWN, without raising, if it can't be\n"
      "found (a bad index included)." },
    { "GetNumDisplayModes",       PySDL_GetNumDisplayModes,       METH_O,
      "GetNumDisplayModes($module, display_index, /)\n--\n\n"
      "Return the number of display modes a display offers." },
    { "GetClosestDisplayMode",    PySDL_GetClosestDisplayMode,    METH_VARARGS,
      "GetClosestDisplayMode($module, display_index, mode, /)\n--\n\n"
      "Return the display's mode closest to mode, or None if none fits.\n"
      "\n"
      "mode and the result are (format, w, h, refresh_rate); a format or\n"
      "refresh_rate of 0 means the desktop's." },

    { "GetWindowFromID",          PySDL_GetWindowFromID,          METH_O,
      "GetWindowFromID($module, id, /)\n--\n\n"
      "Return a borrowed Window for a window id, or None if no window has it.\n"
      "\n"
      "Dropping the wrapper does not destroy the window; it is invalidated\n"
      "when the owning Window is dropped or video shuts down." },
    { "VideoInit",                PySDL_VideoInit,                METH_VARARGS,
      "VideoInit($module, driver=None, /)\n--\n\n"
      "Initialize just the video subsystem, with the default driver or the\n"
      "one named (see SDL2.GetVideoDrivers()).\n"
      "\n"
      "SDL first shuts down any running video, so every existing Window is\n"
      "invalidated and every window Surface emptied, even if this fails." },
    { "VideoQuit",                PySDL_VideoQuit,                METH_NOARGS,
      "VideoQuit($module, /)\n--\n\n"
      "Shut down the video subsystem.\n"
      "\n"
      "Every Window is invalidated and every window Surface emptied." },
    { "CreateWindowFrom",         PySDL_CreateWindowFrom,         METH_O,
      "CreateWindowFrom($module, handle, /)\n--\n\n"
      "Return an owned Window around an existing native window.\n"
      "\n"
      "handle is the native window (HWND, NSWindow *, X11 Window id) as an\n"
      "int; 0 raises ValueError." },
    { "CreateShapedWindow",       (PyCFunction)PySDL_CreateShapedWindow, METH_VARARGS | METH_KEYWORDS,
      "CreateShapedWindow($module, title, size, position=(SDL2.WINDOWPOS_CENTERED, "
      "SDL2.WINDOWPOS_CENTERED), flags=0)\n--\n\n"
      "Create and return an owned, non-rectangular Window.\n"
      "\n"
      "Arguments are as for SDL2.Window(); give it a shape with\n"
      "Window.SetWindowShape(). Raises SDL2.error if the video driver has\n"
      "no shaped-window support." },
    { "CreateWindowAndRenderer",  (PyCFunction)PySDL_CreateWindowAndRenderer, METH_VARARGS | METH_KEYWORDS,
      "CreateWindowAndRenderer($module, size, flags=0)\n--\n\n"
      "Create a window and a default renderer for it; return (Window,\n"
      "Renderer).\n"
      "\n"
      "size is (w, h); flags are SDL2.WINDOW_* bits. Both objects are owned." },

    { "ShowSimpleMessageBox",     (PyCFunction)PySDL_ShowSimpleMessageBox, METH_VARARGS | METH_KEYWORDS,
      "ShowSimpleMessageBox($module, title, message, "
      "flags=SDL2.MESSAGEBOX_INFORMATION, window=None)\n--\n\n"
      "Show a modal message box with an OK button and wait until it closes.\n"
      "\n"
      "flags is SDL2.MESSAGEBOX_ERROR, SDL2.MESSAGEBOX_WARNING or\n"
      "SDL2.MESSAGEBOX_INFORMATION; window is the parent Window or None.\n"
      "The GIL is released while the box is open." },
    { "ShowMessageBox",           PySDL_ShowMessageBox,           METH_O,
      "ShowMessageBox($module, data, /)\n--\n\n"
      "Show a modal message box with custom buttons; return the id of the\n"
      "button chosen.\n"
      "\n"
      "data is a dict. 'buttons' (required, else KeyError) is a list of\n"
      "(id, text[, flags]) tuples (TypeError for anything else), flags\n"
      "SDL2.MESSAGEBOX_BUTTON_*. Optional: 'title' and 'message' (str),\n"
      "'flags' (default SDL2.MESSAGEBOX_INFORMATION), 'window' (parent\n"
      "Window or None). Returns -1 if the box was closed without a button.\n"
      "Blocks, with the GIL released, until it closes." },

    { "SetHint",                  PySDL_SetHint,                  METH_VARARGS,
      "SetHint($module, name, value, /)\n--\n\n"
      "Set a hint (a str SDL configuration variable such as\n"
      "'SDL_RENDER_SCALE_QUALITY') at normal priority.\n"
      "\n"
      "Returns True if it was set, False if a higher-priority value is in\n"
      "place." },
    { "SetHintWithPriority",      PySDL_SetHintWithPriority,      METH_VARARGS,
      "SetHintWithPriority($module, name, value, priority, /)\n--\n\n"
      "Set a hint with a priority: SDL2.HINT_DEFAULT, SDL2.HINT_NORMAL or\n"
      "SDL2.HINT_OVERRIDE.\n"
      "\n"
      "Returns True if it was set, False if a higher-priority value is in\n"
      "place." },
    { "GetHint",                  PySDL_GetHint,                  METH_O,
      "GetHint($module, name, /)\n--\n\n"
      "Return a hint's value as a str, or None if it is not set." },
    { "GetHintBoolean",           PySDL_GetHintBoolean,           METH_VARARGS,
      "GetHintBoolean($module, name, default=False, /)\n--\n\n"
      "Return a hint's value as a bool, or default if it is not set." },
    { "ClearHints",               PySDL_ClearHints,               METH_NOARGS,
      "ClearHints($module, /)\n--\n\n"
      "Clear every hint and remove every hint callback without calling it." },
    { "AddHintCallback",          PySDL_AddHintCallback,          METH_VARARGS,
      "AddHintCallback($module, name, callback, /)\n--\n\n"
      "Call callback(name, old, new) whenever the hint name changes.\n"
      "\n"
      "It is first called right away, with the current value as both old\n"
      "and new; old and new are str or None. It runs on the thread that\n"
      "changes the hint; exceptions are printed. Adding the same callback\n"
      "for the same hint again replaces it. DelHintCallback() removes it,\n"
      "ClearHints() removes them all." },
    { "DelHintCallback",          PySDL_DelHintCallback,          METH_VARARGS,
      "DelHintCallback($module, name, callback, /)\n--\n\n"
      "Remove a callback added with AddHintCallback().\n"
      "\n"
      "The callback is matched by identity; ValueError if it is not\n"
      "registered for name." },
#if SDL_VERSION_ATLEAST(2,26,0)
    { "ResetHints",               PySDL_ResetHints,               METH_NOARGS,
      "ResetHints($module, /)\n--\n\n"
      "Reset every hint to its default (environment) value.\n"
      "\n"
      "Callbacks stay registered and are called for hints that change.\n"
      "\n"
      "Requires SDL >= 2.26.0." },
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
    { "Metal_GetLayer",           PySDL_Metal_GetLayer,           METH_O,
      "Metal_GetLayer($module, view, /)\n--\n\n"
      "Return the CAMetalLayer pointer of a Metal view as an int.\n"
      "\n"
      "view is a handle from Window.Metal_CreateView(). Returns 0, without\n"
      "raising, if Metal is not supported.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "Metal_DestroyView",        PySDL_Metal_DestroyView,        METH_O,
      "Metal_DestroyView($module, view, /)\n--\n\n"
      "Destroy a Metal view made by Window.Metal_CreateView().\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
    { "OpenURL",                  PySDL_OpenURL,                  METH_O,
      "OpenURL($module, url, /)\n--\n\n"
      "Open a URL (or a file:// path) with the system's default handler.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "GetPreferredLocales",      PySDL_GetPreferredLocales,      METH_NOARGS,
      "GetPreferredLocales($module, /)\n--\n\n"
      "Return the user's preferred locales, most preferred first, as a list\n"
      "of (language, country) tuples.\n"
      "\n"
      "country is None when the locale has none: [('en', 'US'), ('fr',\n"
      "None)]. Returns an empty list, without raising, if SDL can't tell.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
#if SDL_VERSION_ATLEAST(2,0,16)
    { "GetGrabbedWindow",         PySDL_GetGrabbedWindow,         METH_NOARGS,
      "GetGrabbedWindow($module, /)\n--\n\n"
      "Return a borrowed Window for the window that has grabbed input, or\n"
      "None.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    { "GetPointDisplayIndex",     PySDL_GetPointDisplayIndex,     METH_O,
      "GetPointDisplayIndex($module, point, /)\n--\n\n"
      "Return the index of the display that contains point (x, y).\n"
      "\n"
      "Requires SDL >= 2.24.0." },
    { "GetRectDisplayIndex",      PySDL_GetRectDisplayIndex,      METH_O,
      "GetRectDisplayIndex($module, rect, /)\n--\n\n"
      "Return the index of the display that contains rect (x, y, w, h), or\n"
      "else the one closest to its centre.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
    { "ResetHint",                PySDL_ResetHint,                METH_O,
      "ResetHint($module, name, /)\n--\n\n"
      "Reset a hint to its default (environment) value.\n"
      "\n"
      "Returns True if the hint had been set, False if there was nothing to\n"
      "reset.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
#endif
    { "GL_LoadLibrary",           PySDL_GL_LoadLibrary,           METH_VARARGS,
      "GL_LoadLibrary($module, path=None, /)\n--\n\n"
      "Load an OpenGL library from path, or the default one for None.\n"
      "\n"
      "Call it before creating an OpenGL window; otherwise SDL loads the\n"
      "default library itself." },
    { "GL_UnloadLibrary",         PySDL_GL_UnloadLibrary,         METH_NOARGS,
      "GL_UnloadLibrary($module, /)\n--\n\n"
      "Unload the library loaded by GL_LoadLibrary()." },
    { "GL_GetProcAddress",        PySDL_GL_GetProcAddress,        METH_O,
      "GL_GetProcAddress($module, name, /)\n--\n\n"
      "Return the address of an OpenGL function as an int, or 0 if it is\n"
      "not found." },
    { "GL_GetCurrentWindow",      PySDL_GL_GetCurrentWindow,      METH_NOARGS,
      "GL_GetCurrentWindow($module, /)\n--\n\n"
      "Return a borrowed Window for the current OpenGL window, or None." },
    { "GL_GetCurrentContext",     PySDL_GL_GetCurrentContext,     METH_NOARGS,
      "GL_GetCurrentContext($module, /)\n--\n\n"
      "Return the current OpenGL context as an int handle, or 0 if there is\n"
      "none." },

    { "Vulkan_LoadLibrary",       PySDL_Vulkan_LoadLibrary,       METH_VARARGS,
      "Vulkan_LoadLibrary($module, path=None, /)\n--\n\n"
      "Load the Vulkan loader library from path, or the default one for\n"
      "None.\n"
      "\n"
      "Call it before creating a Vulkan window; otherwise SDL loads the\n"
      "default library itself." },
    { "Vulkan_UnloadLibrary",     PySDL_Vulkan_UnloadLibrary,     METH_NOARGS,
      "Vulkan_UnloadLibrary($module, /)\n--\n\n"
      "Unload the library loaded by Vulkan_LoadLibrary()." },
    { "Vulkan_GetVkGetInstanceProcAddr", PySDL_Vulkan_GetVkGetInstanceProcAddr, METH_NOARGS,
      "Vulkan_GetVkGetInstanceProcAddr($module, /)\n--\n\n"
      "Return the address of vkGetInstanceProcAddr as an int.\n"
      "\n"
      "The Vulkan library must be loaded (Vulkan_LoadLibrary() or a window\n"
      "made with SDL2.WINDOW_VULKAN)." },
    { "Vulkan_GetInstanceExtensions",    PySDL_Vulkan_GetInstanceExtensions,    METH_VARARGS,
      "Vulkan_GetInstanceExtensions($module, window=None, /)\n--\n\n"
      "Return the names of the Vulkan instance extensions SDL needs, as a\n"
      "list of str.\n"
      "\n"
      "window is a Window or None; TypeError for anything else." },

    { NULL }
};
