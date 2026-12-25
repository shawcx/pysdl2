#include "pysdl.h"

// Module-level keyboard, mouse, and text-input functions. Registered in
// PyInit_SDL2 with PyModule_AddFunctions(module, pysdl_input_methods).

//=========================================================
// keyboard
//=========================================================

static PyObject * PySDL_GetKeyName(PyObject *self, PyObject *arg) {
    long key = PyLong_AsLong(arg);
    if(-1 == key && PyErr_Occurred()) {
        return NULL;
    }
    const char *name = SDL_GetKeyName((SDL_Keycode)key);
    return PyUnicode_FromString(name ? name : "");
}

static PyObject * PySDL_GetKeyFromName(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    if(NULL == name) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetKeyFromName(name));
}

static PyObject * PySDL_GetScancodeName(PyObject *self, PyObject *arg) {
    long scancode = PyLong_AsLong(arg);
    if(-1 == scancode && PyErr_Occurred()) {
        return NULL;
    }
    const char *name = SDL_GetScancodeName((SDL_Scancode)scancode);
    return PyUnicode_FromString(name ? name : "");
}

static PyObject * PySDL_GetScancodeFromName(PyObject *self, PyObject *arg) {
    const char *name = PyUnicode_AsUTF8(arg);
    if(NULL == name) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetScancodeFromName(name));
}

static PyObject * PySDL_GetKeyFromScancode(PyObject *self, PyObject *arg) {
    long scancode = PyLong_AsLong(arg);
    if(-1 == scancode && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetKeyFromScancode((SDL_Scancode)scancode));
}

static PyObject * PySDL_GetScancodeFromKey(PyObject *self, PyObject *arg) {
    long key = PyLong_AsLong(arg);
    if(-1 == key && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetScancodeFromKey((SDL_Keycode)key));
}

static PyObject * PySDL_SetModState(PyObject *self, PyObject *arg) {
    long mod = PyLong_AsLong(arg);
    if(-1 == mod && PyErr_Occurred()) {
        return NULL;
    }
    SDL_SetModState((SDL_Keymod)mod);
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetModState(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetModState());
}

static PyObject * PySDL_GetKeyState(PyObject *self, PyObject *ign) {
    int len = 0;
    const Uint8 *keys = SDL_GetKeyboardState(&len);
    PyObject *list = PyList_New(len);
    if(NULL == list) {
        return NULL;
    }
    for(int idx = 0; idx < len; ++idx) {
        PyList_SET_ITEM(list, idx, PyBool_FromLong(keys[idx]));
    }
    return list;
}

static PyObject * PySDL_GetKeyboardFocus(PyObject *self, PyObject *ign) {
    return PySDL_WrapWindow(SDL_GetKeyboardFocus());
}

static PyObject * PySDL_HasScreenKeyboardSupport(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasScreenKeyboardSupport());
}

static PyObject * PySDL_IsScreenKeyboardShown(PyObject *self, PyObject *arg) {
    if(!PyObject_TypeCheck(arg, &PySDL_Window_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Window");
        return NULL;
    }
    return PyBool_FromLong(SDL_IsScreenKeyboardShown(((PySDL_Window *)arg)->window));
}

//=========================================================
// text input
//=========================================================

static PyObject * PySDL_StartTextInput(PyObject *self, PyObject *ign) {
    SDL_StartTextInput();
    Py_RETURN_NONE;
}

static PyObject * PySDL_StopTextInput(PyObject *self, PyObject *ign) {
    SDL_StopTextInput();
    Py_RETURN_NONE;
}

static PyObject * PySDL_IsTextInputActive(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_IsTextInputActive());
}

#if SDL_VERSION_ATLEAST(2,0,22)
// Drop any in-progress IME composition.
static PyObject * PySDL_ClearComposition(PyObject *self, PyObject *ign) {
    SDL_ClearComposition();
    Py_RETURN_NONE;
}

// Whether an IME candidate / composition UI is on screen.
static PyObject * PySDL_IsTextInputShown(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_IsTextInputShown());
}
#endif

#if SDL_VERSION_ATLEAST(2,24,0)
// Release every pressed key (sending KEYUP events) and clear modifier state.
static PyObject * PySDL_ResetKeyboard(PyObject *self, PyObject *ign) {
    Py_BEGIN_ALLOW_THREADS  // pushes events: see the GIL rule in pysdl_Events.c
        SDL_ResetKeyboard();
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}
#endif

static PyObject * PySDL_SetTextInputRect(PyObject *self, PyObject *arg) {
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    SDL_SetTextInputRect(rp);
    Py_RETURN_NONE;
}

//=========================================================
// mouse
//=========================================================

static PyObject * PySDL_GetMouseState(PyObject *self, PyObject *ign) {
    int x = 0, y = 0;
    Uint32 buttons = SDL_GetMouseState(&x, &y);
    return Py_BuildValue("(Iii)", buttons, x, y);
}

static PyObject * PySDL_GetGlobalMouseState(PyObject *self, PyObject *ign) {
    int x = 0, y = 0;
    Uint32 buttons = SDL_GetGlobalMouseState(&x, &y);
    return Py_BuildValue("(Iii)", buttons, x, y);
}

static PyObject * PySDL_GetRelativeMouseState(PyObject *self, PyObject *ign) {
    int x = 0, y = 0;
    Uint32 buttons = SDL_GetRelativeMouseState(&x, &y);
    return Py_BuildValue("(Iii)", buttons, x, y);
}

static PyObject * PySDL_WarpMouseInWindow(PyObject *self, PyObject *args) {
    PyObject *window_py;
    int x, y;
    if(!PyArg_ParseTuple(args, "Oii", &window_py, &x, &y)) {
        return NULL;
    }

    SDL_Window *window = NULL;
    if(window_py != Py_None) {
        if(!PyObject_TypeCheck(window_py, &PySDL_Window_Type)) {
            PyErr_SetString(PyExc_TypeError, "expected an SDL2.Window or None");
            return NULL;
        }
        window = ((PySDL_Window *)window_py)->window;
    }
    SDL_WarpMouseInWindow(window, x, y);
    Py_RETURN_NONE;
}

static PyObject * PySDL_WarpMouseGlobal(PyObject *self, PyObject *args) {
    int x, y;
    if(!PyArg_ParseTuple(args, "ii", &x, &y)) {
        return NULL;
    }
    if(0 > SDL_WarpMouseGlobal(x, y)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_SetRelativeMouseMode(PyObject *self, PyObject *arg) {
    int enable = PyObject_IsTrue(arg);
    if(-1 == enable) {
        return NULL;
    }
    if(0 > SDL_SetRelativeMouseMode(enable ? SDL_TRUE : SDL_FALSE)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetRelativeMouseMode(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_GetRelativeMouseMode());
}

static PyObject * PySDL_CaptureMouse(PyObject *self, PyObject *arg) {
    int enable = PyObject_IsTrue(arg);
    if(-1 == enable) {
        return NULL;
    }
    if(0 > SDL_CaptureMouse(enable ? SDL_TRUE : SDL_FALSE)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetMouseFocus(PyObject *self, PyObject *ign) {
    return PySDL_WrapWindow(SDL_GetMouseFocus());
}

//=========================================================
// touch
//=========================================================

static PyObject * PySDL_GetNumTouchDevices(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetNumTouchDevices());
}

static PyObject * PySDL_GetTouchDevice(PyObject *self, PyObject *arg) {
    long index = PyLong_AsLong(arg);
    if(-1 == index && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLongLong(SDL_GetTouchDevice((int)index));
}

static PyObject * PySDL_GetTouchDeviceType(PyObject *self, PyObject *arg) {
    long long touchID = PyLong_AsLongLong(arg);
    if(-1 == touchID && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetTouchDeviceType((SDL_TouchID)touchID));
}

#if SDL_VERSION_ATLEAST(2,0,22)
static PyObject * PySDL_GetTouchName(PyObject *self, PyObject *arg) {
    long index = PyLong_AsLong(arg);
    if(-1 == index && PyErr_Occurred()) {
        return NULL;
    }
    const char *name = SDL_GetTouchName((int)index);
    return PyUnicode_FromString(name ? name : "");
}
#endif

static PyObject * PySDL_GetNumTouchFingers(PyObject *self, PyObject *arg) {
    long long touchID = PyLong_AsLongLong(arg);
    if(-1 == touchID && PyErr_Occurred()) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetNumTouchFingers((SDL_TouchID)touchID));
}

static PyObject * PySDL_GetTouchFinger(PyObject *self, PyObject *args) {
    long long touchID;
    int index;
    if(!PyArg_ParseTuple(args, "Li", &touchID, &index)) {
        return NULL;
    }
    SDL_Finger *finger = SDL_GetTouchFinger((SDL_TouchID)touchID, index);
    if(NULL == finger) {
        Py_RETURN_NONE;
    }
    return Py_BuildValue("(Lfff)", (long long)finger->id, finger->x, finger->y, finger->pressure);
}

static PyObject * PySDL_RecordGesture(PyObject *self, PyObject *arg) {
    long long touchID = PyLong_AsLongLong(arg);
    if(-1 == touchID && PyErr_Occurred()) {
        return NULL;
    }
    return PyBool_FromLong(SDL_RecordGesture((SDL_TouchID)touchID));
}

// LoadDollarTemplates(touch_id, file): file is a path or the file's bytes.
static PyObject * PySDL_LoadDollarTemplates(PyObject *self, PyObject *args) {
    long long touchID;
    PyObject *file;
    if(!PyArg_ParseTuple(args, "LO", &touchID, &file)) {
        return NULL;
    }
    Py_buffer view;
    SDL_RWops *rw = PySDL_RWFromObject(file, &view);
    if(NULL == rw) {
        return NULL;
    }
    int rc = SDL_LoadDollarTemplates((SDL_TouchID)touchID, rw);
    SDL_RWclose(rw);
    PyBuffer_Release(&view);
    if(0 > rc) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyLong_FromLong(rc);
}

// Open a path (str, bytes or os.PathLike) for writing, or raise.
static SDL_RWops * _open_for_writing(PyObject *path) {
    PyObject *encoded = NULL;
    if(!PyUnicode_FSConverter(path, &encoded)) {
        return NULL;
    }
    SDL_RWops *rw = SDL_RWFromFile(PyBytes_AS_STRING(encoded), "wb");
    Py_DECREF(encoded);
    if(NULL == rw) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
    }
    return rw;
}

// Close a file written by the Save functions. `failed` says whether saving
// already failed; a buffered write error may only show up at close. Raises
// (and returns 0) if either failed, with SDL's message or `fallback`.
static int _close_written(SDL_RWops *rw, int failed, const char *fallback) {
    if(0 > SDL_RWclose(rw)) {
        failed = 1;
    }
    if(failed) {
        const char *error = SDL_GetError();
        PyErr_SetString(pysdl_Error, *error ? error : fallback);
        return 0;
    }
    return 1;
}

static PyObject * PySDL_SaveDollarTemplate(PyObject *self, PyObject *args) {
    long long gestureID;
    PyObject *path;
    if(!PyArg_ParseTuple(args, "LO", &gestureID, &path)) {
        return NULL;
    }
    SDL_RWops *rw = _open_for_writing(path);
    if(NULL == rw) {
        return NULL;
    }
    // 1 when written; -1 for an unknown gesture id, 0 when the write failed.
    SDL_ClearError();
    int rc = SDL_SaveDollarTemplate((SDL_GestureID)gestureID, rw);
    if(!_close_written(rw, rc <= 0, "could not write the gesture template")) {
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_SaveAllDollarTemplates(PyObject *self, PyObject *arg) {
    SDL_RWops *rw = _open_for_writing(arg);
    if(NULL == rw) {
        return NULL;
    }
    // SDL returns how many templates it wrote, 0 when there are none; it sets
    // no error then, but a failed write does.
    SDL_ClearError();
    int rc = SDL_SaveAllDollarTemplates(rw);
    if(!_close_written(rw, '\0' != *SDL_GetError(), "could not write the gesture templates")) {
        return NULL;
    }
    return PyLong_FromLong(rc);
}

PyMethodDef pysdl_input_methods[] = {
    { "GetKeyName",               PySDL_GetKeyName,               METH_O,
      "GetKeyName($module, key, /)\n--\n\n"
      "Return the readable name of keycode key (an SDL2.K_* value), or \"\"\n"
      "if it has none." },
    { "GetKeyFromName",           PySDL_GetKeyFromName,           METH_O,
      "GetKeyFromName($module, name, /)\n--\n\n"
      "Return the keycode with this name, or SDL2.K_UNKNOWN." },
    { "GetScancodeName",          PySDL_GetScancodeName,          METH_O,
      "GetScancodeName($module, scancode, /)\n--\n\n"
      "Return the readable name of scancode (an SDL2.SCANCODE_* value), or\n"
      "\"\" if it has none." },
    { "GetScancodeFromName",      PySDL_GetScancodeFromName,      METH_O,
      "GetScancodeFromName($module, name, /)\n--\n\n"
      "Return the scancode with this name, or SDL2.SCANCODE_UNKNOWN." },
    { "GetKeyFromScancode",       PySDL_GetKeyFromScancode,       METH_O,
      "GetKeyFromScancode($module, scancode, /)\n--\n\n"
      "Return the keycode scancode produces in the current keyboard layout." },
    { "GetScancodeFromKey",       PySDL_GetScancodeFromKey,       METH_O,
      "GetScancodeFromKey($module, key, /)\n--\n\n"
      "Return the scancode that produces keycode key in the current keyboard\n"
      "layout." },
    { "SetModState",              PySDL_SetModState,              METH_O,
      "SetModState($module, modstate, /)\n--\n\n"
      "Set the current key modifier state (SDL2.KMOD_* flags ORed)." },
    { "GetModState",              PySDL_GetModState,              METH_NOARGS,
      "GetModState($module, /)\n--\n\n"
      "Return the current key modifier state (SDL2.KMOD_* flags ORed)." },
    { "GetKeyState",              PySDL_GetKeyState,              METH_NOARGS,
      "GetKeyState($module, /)\n--\n\n"
      "Return a list of bools, indexed by SDL2.SCANCODE_*, of which keys are\n"
      "pressed (SDL_GetKeyboardState).\n"
      "\n"
      "The list is a snapshot; call again after pumping events." },
    { "GetKeyboardFocus",         PySDL_GetKeyboardFocus,         METH_NOARGS,
      "GetKeyboardFocus($module, /)\n--\n\n"
      "Return the window with keyboard focus, or None.\n"
      "\n"
      "The result is a new borrowed Window wrapper: it does not destroy the\n"
      "window, and it is invalidated when the owning Window is." },
    { "HasScreenKeyboardSupport", PySDL_HasScreenKeyboardSupport, METH_NOARGS,
      "HasScreenKeyboardSupport($module, /)\n--\n\n"
      "Return True if the platform has an on-screen keyboard." },
    { "IsScreenKeyboardShown",    PySDL_IsScreenKeyboardShown,    METH_O,
      "IsScreenKeyboardShown($module, window, /)\n--\n\n"
      "Return True if the on-screen keyboard is shown for window." },

    { "StartTextInput",           PySDL_StartTextInput,          METH_NOARGS,
      "StartTextInput($module, /)\n--\n\n"
      "Start sending TEXTINPUT / TEXTEDITING events (and show the on-screen\n"
      "keyboard where there is one)." },
    { "StopTextInput",            PySDL_StopTextInput,           METH_NOARGS,
      "StopTextInput($module, /)\n--\n\n"
      "Stop sending TEXTINPUT / TEXTEDITING events." },
    { "IsTextInputActive",        PySDL_IsTextInputActive,       METH_NOARGS,
      "IsTextInputActive($module, /)\n--\n\n"
      "Return True if text input events are enabled." },
#if SDL_VERSION_ATLEAST(2,0,22)
    { "ClearComposition",         PySDL_ClearComposition,        METH_NOARGS,
      "ClearComposition($module, /)\n--\n\n"
      "Discard the IME composition in progress.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "IsTextInputShown",         PySDL_IsTextInputShown,        METH_NOARGS,
      "IsTextInputShown($module, /)\n--\n\n"
      "Return True if an IME composition or candidate window is shown.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    { "ResetKeyboard",            PySDL_ResetKeyboard,           METH_NOARGS,
      "ResetKeyboard($module, /)\n--\n\n"
      "Release every pressed key, sending KEYUP events, and clear modifiers.\n"
      "\n"
      "The GIL is released while the events are pushed.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
#endif
    { "SetTextInputRect",         PySDL_SetTextInputRect,        METH_O,
      "SetTextInputRect($module, rect, /)\n--\n\n"
      "Tell the IME where text is being entered, as (x, y, w, h) in window\n"
      "coordinates, so it can place its candidate list; None is ignored." },

    { "GetMouseState",            PySDL_GetMouseState,           METH_NOARGS,
      "GetMouseState($module, /)\n--\n\n"
      "Return (buttons, x, y): the button mask (SDL2.BUTTON_*MASK) and the\n"
      "position relative to the focus window." },
    { "GetGlobalMouseState",      PySDL_GetGlobalMouseState,     METH_NOARGS,
      "GetGlobalMouseState($module, /)\n--\n\n"
      "Return (buttons, x, y): the button mask (SDL2.BUTTON_*MASK) and the\n"
      "position in desktop coordinates, queried from the OS." },
    { "GetRelativeMouseState",    PySDL_GetRelativeMouseState,   METH_NOARGS,
      "GetRelativeMouseState($module, /)\n--\n\n"
      "Return (buttons, dx, dy): the button mask (SDL2.BUTTON_*MASK) and the\n"
      "motion since the previous call." },
    { "WarpMouseInWindow",        PySDL_WarpMouseInWindow,       METH_VARARGS,
      "WarpMouseInWindow($module, window, x, y, /)\n--\n\n"
      "Move the mouse pointer to (x, y) in window; None means the window\n"
      "with mouse focus." },
    { "WarpMouseGlobal",          PySDL_WarpMouseGlobal,         METH_VARARGS,
      "WarpMouseGlobal($module, x, y, /)\n--\n\n"
      "Move the mouse pointer to (x, y) in desktop coordinates." },
    { "SetRelativeMouseMode",     PySDL_SetRelativeMouseMode,    METH_O,
      "SetRelativeMouseMode($module, enabled, /)\n--\n\n"
      "Turn relative mouse mode on or off: the pointer is hidden and\n"
      "MOUSEMOTION reports relative motion only." },
    { "GetRelativeMouseMode",     PySDL_GetRelativeMouseMode,    METH_NOARGS,
      "GetRelativeMouseMode($module, /)\n--\n\n"
      "Return True if relative mouse mode is on." },
    { "CaptureMouse",             PySDL_CaptureMouse,            METH_O,
      "CaptureMouse($module, enabled, /)\n--\n\n"
      "Turn mouse capture on or off: while on, the focus window gets mouse\n"
      "events even when the pointer is outside it." },
    { "GetMouseFocus",            PySDL_GetMouseFocus,           METH_NOARGS,
      "GetMouseFocus($module, /)\n--\n\n"
      "Return the window with mouse focus, or None.\n"
      "\n"
      "The result is a new borrowed Window wrapper: it does not destroy the\n"
      "window, and it is invalidated when the owning Window is." },

    { "GetNumTouchDevices",       PySDL_GetNumTouchDevices,      METH_NOARGS,
      "GetNumTouchDevices($module, /)\n--\n\n"
      "Return the number of touch devices." },
    { "GetTouchDevice",           PySDL_GetTouchDevice,          METH_O,
      "GetTouchDevice($module, index, /)\n--\n\n"
      "Return the touch id of touch device index, or 0 if index is out of\n"
      "range." },
    { "GetTouchDeviceType",       PySDL_GetTouchDeviceType,      METH_O,
      "GetTouchDeviceType($module, touch_id, /)\n--\n\n"
      "Return the type of a touch device, an SDL2.TOUCH_DEVICE_* constant." },
#if SDL_VERSION_ATLEAST(2,0,22)
    { "GetTouchName",             PySDL_GetTouchName,            METH_O,
      "GetTouchName($module, index, /)\n--\n\n"
      "Return the name of touch device index, or \"\" if it has none.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
#endif
    { "GetNumTouchFingers",       PySDL_GetNumTouchFingers,      METH_O,
      "GetNumTouchFingers($module, touch_id, /)\n--\n\n"
      "Return the number of fingers down on a touch device." },
    { "GetTouchFinger",           PySDL_GetTouchFinger,          METH_VARARGS,
      "GetTouchFinger($module, touch_id, index, /)\n--\n\n"
      "Return finger index of a touch device as (finger_id, x, y, pressure),\n"
      "or None if there is no such finger.\n"
      "\n"
      "x, y and pressure are normalised to 0.0 - 1.0." },
    { "RecordGesture",            PySDL_RecordGesture,           METH_O,
      "RecordGesture($module, touch_id, /)\n--\n\n"
      "Start recording a $1 gesture template on a touch device; return\n"
      "False if the device is not found.\n"
      "\n"
      "The result arrives as a DOLLARRECORD event." },
    { "LoadDollarTemplates",      PySDL_LoadDollarTemplates,     METH_VARARGS,
      "LoadDollarTemplates($module, touch_id, file, /)\n--\n\n"
      "Load $1 gesture templates for a touch device (-1 for every one);\n"
      "return how many were loaded.\n"
      "\n"
      "file is a path (str or os.PathLike) or the file's contents as a\n"
      "bytes-like object. Raises SDL2.error if it holds no template." },
    { "SaveDollarTemplate",       PySDL_SaveDollarTemplate,      METH_VARARGS,
      "SaveDollarTemplate($module, gesture_id, path, /)\n--\n\n"
      "Write one $1 gesture template to the file at path (str, bytes or\n"
      "os.PathLike).\n"
      "\n"
      "Raises SDL2.error for an unknown gesture_id or a failed write." },
    { "SaveAllDollarTemplates",   PySDL_SaveAllDollarTemplates,  METH_O,
      "SaveAllDollarTemplates($module, path, /)\n--\n\n"
      "Write every $1 gesture template to the file at path (str, bytes or\n"
      "os.PathLike); return how many were written, 0 if there are none.\n"
      "\n"
      "Raises SDL2.error if a write fails." },

    { NULL }
};
