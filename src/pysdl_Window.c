#include "pysdl.h"

static int        PySDL_Window_Type_init    (PySDL_Window*, PyObject*, PyObject*);
static void       PySDL_Window_Type_dealloc (PySDL_Window* );

static PyObject * PySDL_Window_GetWindowID         (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowTitle      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowPosition   (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowSize       (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowSurface    (PySDL_Window*, PyObject*);

static PyObject * PySDL_Window_SetWindowFullscreen (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowIcon       (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowTitle      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowPosition   (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowSize       (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowResizable  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowBrightness (PySDL_Window*, PyObject*);

static PyObject * PySDL_Window_ShowWindow          (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_HideWindow          (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_RaiseWindow         (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_MaximizeWindow      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_MinimizeWindow      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_RestoreWindow       (PySDL_Window*, PyObject*);

static PyObject * PySDL_Window_UpdateWindowSurface (PySDL_Window*, PyObject*);

static PyObject * PySDL_Window_GetWindowFlags        (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowDisplayIndex (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowPixelFormat  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowMinimumSize  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowMinimumSize  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowMaximumSize  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowMaximumSize  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowBordered     (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowInputFocus   (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowModalFor     (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowGrab         (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowGrab         (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowOpacity      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowOpacity      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowBordersSize  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_UpdateWindowSurfaceRects (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowGammaRamp    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowGammaRamp    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowDisplayMode  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowDisplayMode  (PySDL_Window*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_Window_SetWindowAlwaysOnTop  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowKeyboardGrab (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowKeyboardGrab (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowMouseGrab    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowMouseGrab    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_FlashWindow           (PySDL_Window*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Window_SetWindowMouseRect    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowMouseRect    (PySDL_Window*, PyObject*);
#endif

static PyObject * PySDL_Window_CreateRenderer      (PySDL_Window*, PyObject*, PyObject*);
static PyObject * PySDL_Window_GL_CreateContext    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GL_DeleteContext    (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GL_MakeCurrent      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GL_SwapWindow       (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GL_GetDrawableSize  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_Vulkan_GetDrawableSize (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_Vulkan_CreateSurface   (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetWindowBrightness  (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_GetRenderer         (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_IsShapedWindow      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_SetWindowShape      (PySDL_Window*, PyObject*, PyObject*);
static PyObject * PySDL_Window_GetShapedWindowMode (PySDL_Window*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Window_GetWindowICCProfile (PySDL_Window*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,26,0)
static PyObject * PySDL_Window_GetWindowSizeInPixels (PySDL_Window*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,28,0)
static PyObject * PySDL_Window_HasWindowSurface     (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_DestroyWindowSurface (PySDL_Window*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_Window_Metal_CreateView      (PySDL_Window*, PyObject*);
static PyObject * PySDL_Window_Metal_GetDrawableSize (PySDL_Window*, PyObject*);
#endif

static PyMethodDef PySDL_Window_methods[] = {
    { "GetWindowID",         (PyCFunction)PySDL_Window_GetWindowID,         METH_NOARGS,
      "GetWindowID($self, /)\n--\n\n"
      "Return the window's numeric id, as used in window events." },
    { "GetWindowTitle",      (PyCFunction)PySDL_Window_GetWindowTitle,      METH_NOARGS,
      "GetWindowTitle($self, /)\n--\n\n"
      "Return the window title as a str.\n"
      "\n"
      "Raises SDL2.error for an invalidated window." },
    { "GetWindowPosition",   (PyCFunction)PySDL_Window_GetWindowPosition,   METH_NOARGS,
      "GetWindowPosition($self, /)\n--\n\n"
      "Return the window position as (x, y)." },
    { "GetWindowSize",       (PyCFunction)PySDL_Window_GetWindowSize,       METH_NOARGS,
      "GetWindowSize($self, /)\n--\n\n"
      "Return the window size in screen coordinates as (w, h)." },
    { "GetWindowSurface",    (PyCFunction)PySDL_Window_GetWindowSurface,    METH_NOARGS,
      "GetWindowSurface($self, /)\n--\n\n"
      "Return the window's Surface for software drawing.\n"
      "\n"
      "The Surface is borrowed: SDL owns it. Every wrapper of this window gets\n"
      "the same Surface object while SDL keeps the surface. When SDL replaces\n"
      "it (on the next call after a resize) or frees it (DestroyWindowSurface,\n"
      "the window destroyed, video shut down), the old Surface is emptied to\n"
      "0x0. Call UpdateWindowSurface() to show what was drawn." },

    { "SetWindowFullscreen", (PyCFunction)PySDL_Window_SetWindowFullscreen, METH_VARARGS,
      "SetWindowFullscreen($self, flags=0, /)\n--\n\n"
      "Switch fullscreen mode: SDL2.WINDOW_FULLSCREEN,\n"
      "SDL2.WINDOW_FULLSCREEN_DESKTOP, or 0 for windowed." },
    { "SetWindowIcon",       (PyCFunction)PySDL_Window_SetWindowIcon,       METH_O,
      "SetWindowIcon($self, icon, /)\n--\n\n"
      "Set the window icon from a Surface (TypeError for anything else)." },
    { "SetWindowTitle",      (PyCFunction)PySDL_Window_SetWindowTitle,      METH_O,
      "SetWindowTitle($self, title, /)\n--\n\n"
      "Set the window title (a str)." },
    { "SetWindowPosition",   (PyCFunction)PySDL_Window_SetWindowPosition,   METH_VARARGS,
      "SetWindowPosition($self, position, /)\n--\n\n"
      "Move the window to position (x, y).\n"
      "\n"
      "Either coordinate may be SDL2.WINDOWPOS_CENTERED or\n"
      "SDL2.WINDOWPOS_UNDEFINED." },
    { "SetWindowSize",       (PyCFunction)PySDL_Window_SetWindowSize,       METH_VARARGS,
      "SetWindowSize($self, size, /)\n--\n\n"
      "Resize the window to size (w, h) in screen coordinates." },
    { "SetWindowResizable",  (PyCFunction)PySDL_Window_SetWindowResizable,  METH_O,
      "SetWindowResizable($self, resizable, /)\n--\n\n"
      "Let the user resize the window (true) or not (false)." },
    { "SetWindowBrightness", (PyCFunction)PySDL_Window_SetWindowBrightness, METH_O,
      "SetWindowBrightness($self, brightness, /)\n--\n\n"
      "Set the brightness (gamma) of the window's display; 1.0 is normal.\n"
      "\n"
      "A failure (no gamma support) is not reported." },

    { "ShowWindow",          (PyCFunction)PySDL_Window_ShowWindow,          METH_NOARGS,
      "ShowWindow($self, /)\n--\n\n"
      "Show the window." },
    { "HideWindow",          (PyCFunction)PySDL_Window_HideWindow,          METH_NOARGS,
      "HideWindow($self, /)\n--\n\n"
      "Hide the window." },
    { "RaiseWindow",         (PyCFunction)PySDL_Window_RaiseWindow,         METH_NOARGS,
      "RaiseWindow($self, /)\n--\n\n"
      "Raise the window above other windows and give it input focus." },
    { "MaximizeWindow",      (PyCFunction)PySDL_Window_MaximizeWindow,      METH_NOARGS,
      "MaximizeWindow($self, /)\n--\n\n"
      "Make the window as large as possible." },
    { "MinimizeWindow",      (PyCFunction)PySDL_Window_MinimizeWindow,      METH_NOARGS,
      "MinimizeWindow($self, /)\n--\n\n"
      "Minimize the window to an iconic representation." },
    { "RestoreWindow",       (PyCFunction)PySDL_Window_RestoreWindow,       METH_NOARGS,
      "RestoreWindow($self, /)\n--\n\n"
      "Restore a minimized or maximized window to its normal size and\n"
      "position." },

    { "UpdateWindowSurface", (PyCFunction)PySDL_Window_UpdateWindowSurface, METH_NOARGS,
      "UpdateWindowSurface($self, /)\n--\n\n"
      "Copy the whole window Surface to the screen.\n"
      "\n"
      "A failure is not reported; UpdateWindowSurfaceRects() raises." },

    { "CreateRenderer",      (PyCFunction)PySDL_Window_CreateRenderer,      METH_VARARGS | METH_KEYWORDS,
      "CreateRenderer($self, flags=0, index=-1)\n--\n\n"
      "Create and return a Renderer for this window.\n"
      "\n"
      "flags are SDL2.RENDERER_* bits; index picks a render driver, -1 for\n"
      "the first one that supports flags. The Renderer is owned: dropping it\n"
      "destroys it and every Texture made from it." },
    { "GL_CreateContext",    (PyCFunction)PySDL_Window_GL_CreateContext,    METH_NOARGS,
      "GL_CreateContext($self, /)\n--\n\n"
      "Create an OpenGL context for the window and make it current.\n"
      "\n"
      "The window must have been created with SDL2.WINDOW_OPENGL. The\n"
      "context is kept on this Window, not returned; GL_DeleteContext() or\n"
      "dropping the Window deletes it. Calling this again replaces (and\n"
      "deletes) the previous context; if it fails, the previous one stays." },
    { "GL_DeleteContext",    (PyCFunction)PySDL_Window_GL_DeleteContext,    METH_NOARGS,
      "GL_DeleteContext($self, /)\n--\n\n"
      "Delete the window's OpenGL context, if it has one." },
    { "GL_MakeCurrent",      (PyCFunction)PySDL_Window_GL_MakeCurrent,      METH_NOARGS,
      "GL_MakeCurrent($self, /)\n--\n\n"
      "Make the window's OpenGL context current on the calling thread.\n"
      "\n"
      "Does nothing if the window has no context; a failure is not reported." },
    { "GL_SwapWindow",       (PyCFunction)PySDL_Window_GL_SwapWindow,       METH_NOARGS,
      "GL_SwapWindow($self, /)\n--\n\n"
      "Swap the window's OpenGL buffers to show the frame just drawn.\n"
      "\n"
      "Releases the GIL while it waits (for example for vsync)." },
    { "GL_GetDrawableSize",  (PyCFunction)PySDL_Window_GL_GetDrawableSize,  METH_NOARGS,
      "GL_GetDrawableSize($self, /)\n--\n\n"
      "Return the size of the OpenGL drawable in pixels as (w, h).\n"
      "\n"
      "On a high-DPI display this can be larger than GetWindowSize()." },

    { "GetWindowFlags",        (PyCFunction)PySDL_Window_GetWindowFlags,        METH_NOARGS,
      "GetWindowFlags($self, /)\n--\n\n"
      "Return the window's SDL2.WINDOW_* flags as an int." },
    { "GetWindowDisplayIndex", (PyCFunction)PySDL_Window_GetWindowDisplayIndex, METH_NOARGS,
      "GetWindowDisplayIndex($self, /)\n--\n\n"
      "Return the index of the display that holds the window's centre." },
    { "GetWindowPixelFormat",  (PyCFunction)PySDL_Window_GetWindowPixelFormat,  METH_NOARGS,
      "GetWindowPixelFormat($self, /)\n--\n\n"
      "Return the window's SDL2.PIXELFORMAT_* value.\n"
      "\n"
      "Returns SDL2.PIXELFORMAT_UNKNOWN (0) on failure instead of raising." },
    { "SetWindowMinimumSize",  (PyCFunction)PySDL_Window_SetWindowMinimumSize,  METH_VARARGS,
      "SetWindowMinimumSize($self, size, /)\n--\n\n"
      "Set the smallest size, (w, h), the window can be resized to." },
    { "GetWindowMinimumSize",  (PyCFunction)PySDL_Window_GetWindowMinimumSize,  METH_NOARGS,
      "GetWindowMinimumSize($self, /)\n--\n\n"
      "Return the window's minimum size as (w, h)." },
    { "SetWindowMaximumSize",  (PyCFunction)PySDL_Window_SetWindowMaximumSize,  METH_VARARGS,
      "SetWindowMaximumSize($self, size, /)\n--\n\n"
      "Set the largest size, (w, h), the window can be resized to." },
    { "GetWindowMaximumSize",  (PyCFunction)PySDL_Window_GetWindowMaximumSize,  METH_NOARGS,
      "GetWindowMaximumSize($self, /)\n--\n\n"
      "Return the window's maximum size as (w, h)." },
    { "SetWindowBordered",     (PyCFunction)PySDL_Window_SetWindowBordered,     METH_O,
      "SetWindowBordered($self, bordered, /)\n--\n\n"
      "Add (true) or remove (false) the window's border and title bar." },
    { "SetWindowInputFocus",   (PyCFunction)PySDL_Window_SetWindowInputFocus,   METH_NOARGS,
      "SetWindowInputFocus($self, /)\n--\n\n"
      "Give the window input focus without raising it.\n"
      "\n"
      "Few video drivers support this (X11 does); RaiseWindow() is the\n"
      "portable call." },
    { "SetWindowModalFor",     (PyCFunction)PySDL_Window_SetWindowModalFor,     METH_O,
      "SetWindowModalFor($self, parent, /)\n--\n\n"
      "Make this window modal for parent, another Window.\n"
      "\n"
      "TypeError if parent is not a Window. Few video drivers support this." },
    { "SetWindowGrab",         (PyCFunction)PySDL_Window_SetWindowGrab,         METH_O,
      "SetWindowGrab($self, grabbed, /)\n--\n\n"
      "Grab (true) or release (false) input: a grab confines the mouse to\n"
      "the window." },
    { "GetWindowGrab",         (PyCFunction)PySDL_Window_GetWindowGrab,         METH_NOARGS,
      "GetWindowGrab($self, /)\n--\n\n"
      "Return True if the window has grabbed input." },
    { "SetWindowOpacity",      (PyCFunction)PySDL_Window_SetWindowOpacity,      METH_O,
      "SetWindowOpacity($self, opacity, /)\n--\n\n"
      "Set the window opacity, from 0.0 (transparent) to 1.0 (opaque)." },
    { "GetWindowOpacity",      (PyCFunction)PySDL_Window_GetWindowOpacity,      METH_NOARGS,
      "GetWindowOpacity($self, /)\n--\n\n"
      "Return the window opacity, from 0.0 (transparent) to 1.0 (opaque)." },
    { "GetWindowBordersSize",  (PyCFunction)PySDL_Window_GetWindowBordersSize,  METH_NOARGS,
      "GetWindowBordersSize($self, /)\n--\n\n"
      "Return the size of the window decorations as (top, left, bottom,\n"
      "right)." },
    { "UpdateWindowSurfaceRects", (PyCFunction)PySDL_Window_UpdateWindowSurfaceRects, METH_O,
      "UpdateWindowSurfaceRects($self, rects, /)\n--\n\n"
      "Copy areas of the window Surface to the screen.\n"
      "\n"
      "rects is a sequence of (x, y, w, h) rects." },
    { "SetWindowGammaRamp",    (PyCFunction)PySDL_Window_SetWindowGammaRamp,    METH_VARARGS,
      "SetWindowGammaRamp($self, red, green, blue, /)\n--\n\n"
      "Set the gamma ramp of the window's display.\n"
      "\n"
      "Each channel is a sequence of exactly 256 ints, 0 to 65535 (ValueError\n"
      "for any other length); SDL2.CalculateGammaRamp(gamma) makes one." },
    { "GetWindowGammaRamp",    (PyCFunction)PySDL_Window_GetWindowGammaRamp,    METH_NOARGS,
      "GetWindowGammaRamp($self, /)\n--\n\n"
      "Return the gamma ramp of the window's display as (red, green, blue),\n"
      "three lists of 256 ints." },
    { "SetWindowDisplayMode",  (PyCFunction)PySDL_Window_SetWindowDisplayMode,  METH_O,
      "SetWindowDisplayMode($self, mode, /)\n--\n\n"
      "Set the display mode the window uses when it is fullscreen.\n"
      "\n"
      "mode is a (format, w, h, refresh_rate) tuple, as SDL2.GetDisplayMode()\n"
      "returns, or None for the window's size with the desktop's format and\n"
      "refresh rate." },
    { "GetWindowDisplayMode",  (PyCFunction)PySDL_Window_GetWindowDisplayMode,  METH_NOARGS,
      "GetWindowDisplayMode($self, /)\n--\n\n"
      "Return the fullscreen display mode as (format, w, h, refresh_rate)." },
#if SDL_VERSION_ATLEAST(2,0,16)
    { "SetWindowAlwaysOnTop",  (PyCFunction)PySDL_Window_SetWindowAlwaysOnTop,  METH_O,
      "SetWindowAlwaysOnTop($self, on_top, /)\n--\n\n"
      "Keep the window above all others (true) or not (false).\n"
      "\n"
      "Requires SDL >= 2.0.16." },
    { "SetWindowKeyboardGrab", (PyCFunction)PySDL_Window_SetWindowKeyboardGrab, METH_O,
      "SetWindowKeyboardGrab($self, grabbed, /)\n--\n\n"
      "Grab (true) or release (false) the keyboard, so that system shortcuts\n"
      "such as Alt+Tab go to the window.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
    { "GetWindowKeyboardGrab", (PyCFunction)PySDL_Window_GetWindowKeyboardGrab, METH_NOARGS,
      "GetWindowKeyboardGrab($self, /)\n--\n\n"
      "Return True if the window has grabbed the keyboard.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
    { "SetWindowMouseGrab",    (PyCFunction)PySDL_Window_SetWindowMouseGrab,    METH_O,
      "SetWindowMouseGrab($self, grabbed, /)\n--\n\n"
      "Confine the mouse to the window (true) or release it (false).\n"
      "\n"
      "Requires SDL >= 2.0.16." },
    { "GetWindowMouseGrab",    (PyCFunction)PySDL_Window_GetWindowMouseGrab,    METH_NOARGS,
      "GetWindowMouseGrab($self, /)\n--\n\n"
      "Return True if the window has grabbed the mouse.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
    { "FlashWindow",           (PyCFunction)PySDL_Window_FlashWindow,           METH_O,
      "FlashWindow($self, operation, /)\n--\n\n"
      "Flash the window to get the user's attention.\n"
      "\n"
      "operation is SDL2.FLASH_CANCEL, SDL2.FLASH_BRIEFLY or\n"
      "SDL2.FLASH_UNTIL_FOCUSED.\n"
      "\n"
      "Requires SDL >= 2.0.16." },
#endif
#if SDL_VERSION_ATLEAST(2,0,18)
    { "SetWindowMouseRect",    (PyCFunction)PySDL_Window_SetWindowMouseRect,    METH_O,
      "SetWindowMouseRect($self, rect, /)\n--\n\n"
      "Confine the mouse to rect, (x, y, w, h) in window coordinates, or\n"
      "remove the confinement with None.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
    { "GetWindowMouseRect",    (PyCFunction)PySDL_Window_GetWindowMouseRect,    METH_NOARGS,
      "GetWindowMouseRect($self, /)\n--\n\n"
      "Return the mouse confinement rect as (x, y, w, h), or None if there\n"
      "is none.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif

    { "GetWindowBrightness",   (PyCFunction)PySDL_Window_GetWindowBrightness,   METH_NOARGS,
      "GetWindowBrightness($self, /)\n--\n\n"
      "Return the brightness (gamma) of the window's display; 1.0 is normal." },
    { "GetRenderer",           (PyCFunction)PySDL_Window_GetRenderer,           METH_NOARGS,
      "GetRenderer($self, /)\n--\n\n"
      "Return the window's Renderer, or None if it has none.\n"
      "\n"
      "The result is a new borrowed wrapper: dropping it does not destroy the\n"
      "renderer, and it is invalidated when the owning Renderer is dropped." },
    { "IsShapedWindow",        (PyCFunction)PySDL_Window_IsShapedWindow,        METH_NOARGS,
      "IsShapedWindow($self, /)\n--\n\n"
      "Return True if the window was made by SDL2.CreateShapedWindow()." },
    { "SetWindowShape",        (PyCFunction)PySDL_Window_SetWindowShape,        METH_VARARGS | METH_KEYWORDS,
      "SetWindowShape($self, shape, mode=SDL2.SHAPEMODE_DEFAULT, param=None)\n--\n\n"
      "Set the shape of a shaped window from shape, a Surface the window's\n"
      "size.\n"
      "\n"
      "mode is an SDL2.SHAPEMODE_* value. For SDL2.SHAPEMODE_COLOR_KEY, param\n"
      "is the (r, g, b[, a]) colour of the transparent pixels and is\n"
      "required. For the BINARIZE_ALPHA modes it is the alpha cutoff, an int\n"
      "(None means 1); SDL2.SHAPEMODE_DEFAULT ignores it. The window must come\n"
      "from SDL2.CreateShapedWindow()." },
    { "GetShapedWindowMode",   (PyCFunction)PySDL_Window_GetShapedWindowMode,   METH_NOARGS,
      "GetShapedWindowMode($self, /)\n--\n\n"
      "Return the window's shape mode as (mode, param), as SetWindowShape()\n"
      "takes them.\n"
      "\n"
      "param is the alpha cutoff int, or an (r, g, b, a) tuple for\n"
      "SDL2.SHAPEMODE_COLOR_KEY. Raises if no shape has been set yet." },
#if SDL_VERSION_ATLEAST(2,0,18)
    { "GetWindowICCProfile",   (PyCFunction)PySDL_Window_GetWindowICCProfile,   METH_NOARGS,
      "GetWindowICCProfile($self, /)\n--\n\n"
      "Return the ICC profile of the window's display as bytes, or None if\n"
      "there is none.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif
#if SDL_VERSION_ATLEAST(2,26,0)
    { "GetWindowSizeInPixels", (PyCFunction)PySDL_Window_GetWindowSizeInPixels, METH_NOARGS,
      "GetWindowSizeInPixels($self, /)\n--\n\n"
      "Return the window size in pixels as (w, h).\n"
      "\n"
      "On a high-DPI display this can be larger than GetWindowSize().\n"
      "\n"
      "Requires SDL >= 2.26.0." },
#endif
#if SDL_VERSION_ATLEAST(2,28,0)
    { "HasWindowSurface",      (PyCFunction)PySDL_Window_HasWindowSurface,      METH_NOARGS,
      "HasWindowSurface($self, /)\n--\n\n"
      "Return True if the window currently has a surface (see\n"
      "GetWindowSurface()).\n"
      "\n"
      "Requires SDL >= 2.28.0." },
    { "DestroyWindowSurface",  (PyCFunction)PySDL_Window_DestroyWindowSurface,  METH_NOARGS,
      "DestroyWindowSurface($self, /)\n--\n\n"
      "Free the window's surface.\n"
      "\n"
      "A Surface from GetWindowSurface() becomes empty (0x0).\n"
      "\n"
      "Requires SDL >= 2.28.0." },
#endif

    { "Vulkan_GetDrawableSize", (PyCFunction)PySDL_Window_Vulkan_GetDrawableSize, METH_NOARGS,
      "Vulkan_GetDrawableSize($self, /)\n--\n\n"
      "Return the size of the window's Vulkan drawable in pixels as (w, h)." },
    { "Vulkan_CreateSurface",   (PyCFunction)PySDL_Window_Vulkan_CreateSurface,   METH_O,
      "Vulkan_CreateSurface($self, instance, /)\n--\n\n"
      "Create a Vulkan surface for the window; return its VkSurfaceKHR\n"
      "handle as an int.\n"
      "\n"
      "instance is a VkInstance handle as an int (from a Python Vulkan\n"
      "binding). The window must have been created with SDL2.WINDOW_VULKAN.\n"
      "The caller destroys the surface (vkDestroySurfaceKHR)." },
#if SDL_VERSION_ATLEAST(2,0,14)
    { "Metal_CreateView",       (PyCFunction)PySDL_Window_Metal_CreateView,       METH_NOARGS,
      "Metal_CreateView($self, /)\n--\n\n"
      "Create a Metal view for the window; return its handle as an int.\n"
      "\n"
      "The window must have been created with SDL2.WINDOW_METAL. Pass the\n"
      "handle to SDL2.Metal_GetLayer() and free it with\n"
      "SDL2.Metal_DestroyView().\n"
      "\n"
      "Requires SDL >= 2.0.14." },
    { "Metal_GetDrawableSize",  (PyCFunction)PySDL_Window_Metal_GetDrawableSize,  METH_NOARGS,
      "Metal_GetDrawableSize($self, /)\n--\n\n"
      "Return the size of the window's Metal drawable in pixels as (w, h).\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
    { NULL }
};

PyTypeObject PySDL_Window_Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name      = "SDL2.Window",
    .tp_basicsize = sizeof(PySDL_Window),
    .tp_dealloc   = (destructor)PySDL_Window_Type_dealloc,
    .tp_flags     = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_doc       = "Window(title, size=(0, 0), position=(SDL2.WINDOWPOS_CENTERED, "
                    "SDL2.WINDOWPOS_CENTERED), flags=0)\n--\n\n"
                    "Create a window and own it.\n"
                    "\n"
                    "size is (w, h) and position (x, y), where either coordinate may be\n"
                    "SDL2.WINDOWPOS_CENTERED or SDL2.WINDOWPOS_UNDEFINED; flags are\n"
                    "SDL2.WINDOW_* bits.\n"
                    "\n"
                    "Dropping the owning Window destroys the window with its OpenGL\n"
                    "context and window Surface, and invalidates every borrowed wrapper\n"
                    "of it (from GetWindowFromID, GetKeyboardFocus, GetMouseFocus, ...).\n"
                    "Dropping a borrowed wrapper destroys nothing. Shutting video down\n"
                    "(Quit, VideoQuit, VideoInit, QuitSubSystem) invalidates every\n"
                    "Window; most methods of an invalidated Window raise SDL2.error.",
    .tp_methods   = PySDL_Window_methods,
    .tp_init      = (initproc)PySDL_Window_Type_init,
    .tp_new       = PyType_GenericNew,
};

//=========================================================
// window / window-surface tracking
//=========================================================

// Every live Window wrapper (owned or borrowed) and every Surface handed out by
// GetWindowSurface. Surfaces are matched by window id rather than pointer, so
// all wrappers of one window share its Surface and nothing here ever touches
// an SDL_Window that may already be gone.
static PySDL_Registry _windows;
static PySDL_Registry _window_surfaces;

static PySDL_Surface * _find_surface(Uint32 id) {
    for(Py_ssize_t idx = 0; idx < _window_surfaces.len; ++idx) {
        PySDL_Surface *surface = (PySDL_Surface *)_window_surfaces.items[idx];
        if(surface->window_id == id) {
            return surface;
        }
    }
    return NULL;
}

// SDL has freed, or is about to free, window `id`'s surface: empty ours.
static void _drop_surface(Uint32 id) {
    PySDL_Surface *surface = id ? _find_surface(id) : NULL;
    if(NULL != surface) {
        PySDL_RegistryRemove(&_window_surfaces, (PyObject *)surface);
        PySDL_SurfaceDetach(surface);
    }
}

// Null every other wrapper of `window` (borrowed ones from GetWindowFromID,
// GetKeyboardFocus, ...) before the owner destroys it.
static void _forget_window(SDL_Window *window, PySDL_Window *owner) {
    for(Py_ssize_t idx = 0; idx < _windows.len; ++idx) {
        PySDL_Window *other = (PySDL_Window *)_windows.items[idx];
        if(other != owner && other->window == window) {
            other->window = NULL;
        }
    }
}

void PySDL_WindowSurfaceForget(PySDL_Surface *surface) {
    PySDL_RegistryRemove(&_window_surfaces, (PyObject *)surface);
    surface->window_id = 0;
}

// Video shut down (SDL_Quit, SDL_VideoQuit, ...): SDL destroyed every window
// and window surface. Null the Windows (their methods then raise "Invalid
// window" and dealloc does nothing) and empty the Surfaces.
void PySDL_InvalidateWindows(void) {
    PySDL_InvalidateCursors();  // the mouse (and every cursor) goes with video
    for(Py_ssize_t idx = 0; idx < _windows.len; ++idx) {
        PySDL_Window *window = (PySDL_Window *)_windows.items[idx];
        window->window = NULL;
        window->glContext = NULL;  // died with the video subsystem
    }
    while(_window_surfaces.len > 0) {
        PySDL_Surface *surface = (PySDL_Surface *)_window_surfaces.items[_window_surfaces.len - 1];
        _window_surfaces.len--;
        PySDL_SurfaceDetach(surface);
    }
}

void PySDL_CheckVideoGone(void) {
    if(NULL == SDL_GetCurrentVideoDriver()) {
        PySDL_InvalidateWindows();
    }
}

static int PySDL_Window_Type_init(PySDL_Window *self, PyObject *args, PyObject *kwds) {
    char *title = NULL;
    int w = 0;
    int h = 0;
    int x = SDL_WINDOWPOS_CENTERED;
    int y = SDL_WINDOWPOS_CENTERED;
    int f = 0;

    static char *kwlist[] = {"title", "size", "position", "flags", NULL};

    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|s(ii)(ii)I", kwlist,
        &title, &w, &h, &x, &y, &f)) {
        return -1;
    }

    self->window = NULL;
    self->glContext = NULL;
    self->shouldFree = 1;
    if(0 > PySDL_RegistryAdd(&_windows, (PyObject *)self)) {
        return -1;
    }

    // No title: internal allocation (borrowed-window wrappers fill ->window in).
    if(NULL != title) {
        self->window = SDL_CreateWindow(title, x, y, w, h, f);
        if(NULL == self->window) {
            PyErr_SetString(pysdl_Error, SDL_GetError());
            return -1;
        }
    }

    return 0;
}

static void PySDL_Window_Type_dealloc(PySDL_Window *self) {
    PySDL_RegistryRemove(&_windows, (PyObject *)self);
    if(NULL != self->glContext) {
        SDL_GL_DeleteContext(self->glContext);
        self->glContext = NULL;
    }
    if(NULL != self->window) {
        if(self->shouldFree) {
            _drop_surface(SDL_GetWindowID(self->window));  // SDL frees it with the window
            _forget_window(self->window, self);            // borrowed wrappers of it
            SDL_DestroyWindow(self->window);
        }
        self->window = NULL;
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyObject * PySDL_Window_GetWindowID(PySDL_Window *self, PyObject *ign) {
    Uint32 id = SDL_GetWindowID(self->window);
    if(0 == id) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyLong_FromUnsignedLong(id);
}

static PyObject * PySDL_Window_GetWindowTitle(PySDL_Window *self, PyObject *ign) {
    // Checked here: SDL2 returns NULL for an invalid window, SDL3 (under
    // sdl2-compat) returns "".
    const char *title = self->window ? SDL_GetWindowTitle(self->window) : NULL;
    if(NULL == title) {
        PyErr_SetString(pysdl_Error, "Invalid window");
        return NULL;
    }
    return PyUnicode_FromString(title);
}

// SDL leaves the out-parameters untouched for an invalid window: start at 0.
static PyObject * PySDL_Window_GetWindowPosition(PySDL_Window *self, PyObject *ign) {
    int x = 0, y = 0;
    SDL_GetWindowPosition(self->window, &x, &y);
    return Py_BuildValue("(ii)", x, y);
}

static PyObject * PySDL_Window_GetWindowSize(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_GetWindowSize(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}

// The window's surface. While SDL keeps the same surface this returns the same
// Surface object; when SDL replaces it (after a resize) the previous Surface
// is emptied (0x0) instead of left pointing at freed memory. If the allocator
// hands the new surface the old one's address, the pointer is simply valid
// again and the existing object now describes the new surface.
static PyObject * PySDL_Window_GetWindowSurface(PySDL_Window *self, PyObject *ign) {
    Uint32 id = self->window ? SDL_GetWindowID(self->window) : 0;
    SDL_Surface *surface = SDL_GetWindowSurface(self->window);

    PySDL_Surface *cached = id ? _find_surface(id) : NULL;
    if(NULL != cached && NULL != surface && cached->surface == surface) {
        return Py_NewRef((PyObject *)cached);
    }
    _drop_surface(id);  // replaced, or freed before SDL failed to make a new one
    if(NULL == surface) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    PySDL_Surface *wrapper = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == wrapper) {
        return NULL;
    }
    wrapper->surface = surface;
    wrapper->shouldFree = 0;
    wrapper->window_id = id;
    if(0 > PySDL_RegistryAdd(&_window_surfaces, (PyObject *)wrapper)) {
        wrapper->window_id = 0;  // untracked: don't let dealloc look for it
        Py_DECREF(wrapper);
        return NULL;
    }
    return (PyObject *)wrapper;
}

static PyObject * PySDL_Window_SetWindowFullscreen(PySDL_Window *self, PyObject *args) {
    int flags = 0;
    int ok;

    if(!PyArg_ParseTuple(args, "|i", &flags)) {
        return NULL;
    }

    ok = SDL_SetWindowFullscreen(self->window, flags);
    if(0 > ok) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowIcon(PySDL_Window *self, PyObject *args) {
    if(!PyObject_TypeCheck(args, &PySDL_Surface_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Surface");
        return NULL;
    }
    SDL_SetWindowIcon(self->window, ((PySDL_Surface *)args)->surface);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowTitle(PySDL_Window *self, PyObject *args) {
    const char *title = PyUnicode_AsUTF8(args);
    if(NULL == title) {
        return NULL;
    }
    SDL_SetWindowTitle(self->window, title);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowPosition(PySDL_Window *self, PyObject *args) {
    int x, y;
    if(!PyArg_ParseTuple(args, "(ii)", &x, &y)) {
        return NULL;
    }

    SDL_SetWindowPosition(self->window, x, y);

    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowSize(PySDL_Window *self, PyObject *args) {
    int w, h;
    if(!PyArg_ParseTuple(args, "(ii)", &w, &h)) {
        return NULL;
    }

    SDL_SetWindowSize(self->window, w, h);

    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowResizable(PySDL_Window *self, PyObject *args) {
    int on = PyObject_IsTrue(args);
    if(-1 == on) {
        return NULL;
    }
    SDL_SetWindowResizable(self->window, on ? SDL_TRUE : SDL_FALSE);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowBrightness(PySDL_Window *self, PyObject *args) {
    double brightness = PyFloat_AsDouble(args);
    if(-1.0 == brightness && PyErr_Occurred()) {
        return NULL;
    }
    SDL_SetWindowBrightness(self->window, (float)brightness);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_ShowWindow(PySDL_Window *self, PyObject *ign) {
    SDL_ShowWindow(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_HideWindow(PySDL_Window *self, PyObject *ign) {
    SDL_HideWindow(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_RaiseWindow(PySDL_Window *self, PyObject *ign) {
    SDL_RaiseWindow(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_MaximizeWindow(PySDL_Window *self, PyObject *ign) {
    SDL_MaximizeWindow(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_MinimizeWindow(PySDL_Window *self, PyObject *ign) {
    SDL_MinimizeWindow(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_RestoreWindow(PySDL_Window *self, PyObject *ign) {
    SDL_RestoreWindow(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_UpdateWindowSurface(PySDL_Window *self, PyObject *ign) {
    SDL_UpdateWindowSurface(self->window);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_CreateRenderer(PySDL_Window *self, PyObject *args, PyObject *kwds) {
    unsigned int flags = 0;
    int index = -1;

    static char *kwlist[] = {"flags", "index", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "|Ii", kwlist, &flags, &index)) {
        return NULL;
    }

    PySDL_Renderer *pysdl_Renderer = (PySDL_Renderer *)PySDL_New(&PySDL_Renderer_Type);
    if(NULL == pysdl_Renderer) {
        return NULL;
    }

    pysdl_Renderer->renderer = SDL_CreateRenderer(self->window, index, flags);
    if(NULL == pysdl_Renderer->renderer) {
        Py_DECREF(pysdl_Renderer);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return (PyObject *)pysdl_Renderer;
}

static PyObject * PySDL_Window_GL_CreateContext(PySDL_Window *self, PyObject *ign) {
    SDL_GLContext context = SDL_GL_CreateContext(self->window);
    if(NULL == context) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    // Replace any context this wrapper already held. The new one is current
    // now, so deleting the old one leaves the current context alone.
    if(NULL != self->glContext) {
        SDL_GL_DeleteContext(self->glContext);
    }
    self->glContext = context;
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GL_DeleteContext(PySDL_Window *self, PyObject *ign) {
    if(NULL != self->glContext) {
        SDL_GL_DeleteContext(self->glContext);
        self->glContext = NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GL_MakeCurrent(PySDL_Window *self, PyObject *ign) {
    if(NULL != self->glContext) {
        SDL_GL_MakeCurrent(self->window, self->glContext);
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GL_SwapWindow(PySDL_Window *self, PyObject *ign) {
    Py_BEGIN_ALLOW_THREADS
        SDL_GL_SwapWindow(self->window);
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GL_GetDrawableSize(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}

//=========================================================
// phase 7: window state
//=========================================================

static PyObject * _wraise(void) {
    PyErr_SetString(pysdl_Error, SDL_GetError());
    return NULL;
}

static PyObject * PySDL_Window_GetWindowFlags(PySDL_Window *self, PyObject *ign) {
    return PyLong_FromUnsignedLong(SDL_GetWindowFlags(self->window));
}

static PyObject * PySDL_Window_GetWindowDisplayIndex(PySDL_Window *self, PyObject *ign) {
    int index = SDL_GetWindowDisplayIndex(self->window);
    if(0 > index) {
        return _wraise();
    }
    return PyLong_FromLong(index);
}

static PyObject * PySDL_Window_GetWindowPixelFormat(PySDL_Window *self, PyObject *ign) {
    return PyLong_FromUnsignedLong(SDL_GetWindowPixelFormat(self->window));
}

static PyObject * PySDL_Window_SetWindowMinimumSize(PySDL_Window *self, PyObject *args) {
    int w, h;
    if(!PyArg_ParseTuple(args, "(ii)", &w, &h)) {
        return NULL;
    }
    SDL_SetWindowMinimumSize(self->window, w, h);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowMinimumSize(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_GetWindowMinimumSize(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}

static PyObject * PySDL_Window_SetWindowMaximumSize(PySDL_Window *self, PyObject *args) {
    int w, h;
    if(!PyArg_ParseTuple(args, "(ii)", &w, &h)) {
        return NULL;
    }
    SDL_SetWindowMaximumSize(self->window, w, h);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowMaximumSize(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_GetWindowMaximumSize(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}

static PyObject * PySDL_Window_SetWindowBordered(PySDL_Window *self, PyObject *arg) {
    int on = PyObject_IsTrue(arg);
    if(-1 == on) {
        return NULL;
    }
    SDL_SetWindowBordered(self->window, on ? SDL_TRUE : SDL_FALSE);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowInputFocus(PySDL_Window *self, PyObject *ign) {
    if(0 > SDL_SetWindowInputFocus(self->window)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowModalFor(PySDL_Window *self, PyObject *arg) {
    if(!PyObject_TypeCheck(arg, &PySDL_Window_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Window (the parent)");
        return NULL;
    }
    if(0 > SDL_SetWindowModalFor(self->window, ((PySDL_Window *)arg)->window)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowGrab(PySDL_Window *self, PyObject *arg) {
    int on = PyObject_IsTrue(arg);
    if(-1 == on) {
        return NULL;
    }
    SDL_SetWindowGrab(self->window, on ? SDL_TRUE : SDL_FALSE);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowGrab(PySDL_Window *self, PyObject *ign) {
    return PyBool_FromLong(SDL_GetWindowGrab(self->window));
}

static PyObject * PySDL_Window_SetWindowOpacity(PySDL_Window *self, PyObject *arg) {
    double opacity = PyFloat_AsDouble(arg);
    if(-1.0 == opacity && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_SetWindowOpacity(self->window, (float)opacity)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowOpacity(PySDL_Window *self, PyObject *ign) {
    float opacity = 1.0f;
    if(0 > SDL_GetWindowOpacity(self->window, &opacity)) {
        return _wraise();
    }
    return PyFloat_FromDouble(opacity);
}

static PyObject * PySDL_Window_GetWindowBordersSize(PySDL_Window *self, PyObject *ign) {
    int top = 0, left = 0, bottom = 0, right = 0;
    if(0 > SDL_GetWindowBordersSize(self->window, &top, &left, &bottom, &right)) {
        return _wraise();
    }
    return Py_BuildValue("(iiii)", top, left, bottom, right);
}

static PyObject * PySDL_Window_UpdateWindowSurfaceRects(PySDL_Window *self, PyObject *arg) {
    PyObject *fast = PySequence_Fast(arg, "expected a list of (x, y, w, h) rects");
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
    int rc = SDL_UpdateWindowSurfaceRects(self->window, rects, (int)n);
    PyMem_Free(rects);
    if(0 > rc) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

// gamma ramp: each channel is 256 Uint16 values
static int _ramp_from_py(PyObject *seq, Uint16 *out) {
    PyObject *fast = PySequence_Fast(seq, "each gamma ramp must be 256 values");
    if(NULL == fast) {
        return 0;
    }
    if(256 != PySequence_Fast_GET_SIZE(fast)) {
        PyErr_SetString(PyExc_ValueError, "each gamma ramp must have exactly 256 values");
        Py_DECREF(fast);
        return 0;
    }
    for(int idx = 0; idx < 256; ++idx) {
        long v = PyLong_AsLong(PySequence_Fast_GET_ITEM(fast, idx));
        if(-1 == v && PyErr_Occurred()) {
            Py_DECREF(fast);
            return 0;
        }
        out[idx] = (Uint16)v;
    }
    Py_DECREF(fast);
    return 1;
}

static PyObject * PySDL_Window_SetWindowGammaRamp(PySDL_Window *self, PyObject *args) {
    PyObject *r_py, *g_py, *b_py;
    if(!PyArg_ParseTuple(args, "OOO", &r_py, &g_py, &b_py)) {
        return NULL;
    }
    Uint16 r[256], g[256], b[256];
    if(!_ramp_from_py(r_py, r) || !_ramp_from_py(g_py, g) || !_ramp_from_py(b_py, b)) {
        return NULL;
    }
    if(0 > SDL_SetWindowGammaRamp(self->window, r, g, b)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowGammaRamp(PySDL_Window *self, PyObject *ign) {
    Uint16 r[256], g[256], b[256];
    if(0 > SDL_GetWindowGammaRamp(self->window, r, g, b)) {
        return _wraise();
    }
    PyObject *result = PyTuple_New(3);
    if(NULL == result) {
        return NULL;
    }
    Uint16 *channels[3] = {r, g, b};
    for(int c = 0; c < 3; ++c) {
        PyObject *list = PyList_New(256);
        if(NULL == list) {
            Py_DECREF(result);
            return NULL;
        }
        PyTuple_SET_ITEM(result, c, list);
        for(int idx = 0; idx < 256; ++idx) {
            PyObject *value = PyLong_FromLong(channels[c][idx]);
            if(NULL == value) {
                Py_DECREF(result);
                return NULL;
            }
            PyList_SET_ITEM(list, idx, value);
        }
    }
    return result;
}

static PyObject * PySDL_Window_SetWindowDisplayMode(PySDL_Window *self, PyObject *arg) {
    SDL_DisplayMode mode;
    SDL_DisplayMode *mp = NULL;
    if(arg != Py_None) {
        SDL_memset(&mode, 0, sizeof(mode));
        if(!PyArg_ParseTuple(arg, "iiii", &mode.format, &mode.w, &mode.h, &mode.refresh_rate)) {
            return NULL;
        }
        mp = &mode;
    }
    if(0 > SDL_SetWindowDisplayMode(self->window, mp)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowDisplayMode(PySDL_Window *self, PyObject *ign) {
    SDL_DisplayMode mode;
    if(0 > SDL_GetWindowDisplayMode(self->window, &mode)) {
        return _wraise();
    }
    return Py_BuildValue("(iiii)", mode.format, mode.w, mode.h, mode.refresh_rate);
}

#if SDL_VERSION_ATLEAST(2,0,16)
static PyObject * PySDL_Window_SetWindowAlwaysOnTop(PySDL_Window *self, PyObject *arg) {
    int on = PyObject_IsTrue(arg);
    if(-1 == on) {
        return NULL;
    }
    SDL_SetWindowAlwaysOnTop(self->window, on ? SDL_TRUE : SDL_FALSE);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_SetWindowKeyboardGrab(PySDL_Window *self, PyObject *arg) {
    int on = PyObject_IsTrue(arg);
    if(-1 == on) {
        return NULL;
    }
    SDL_SetWindowKeyboardGrab(self->window, on ? SDL_TRUE : SDL_FALSE);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowKeyboardGrab(PySDL_Window *self, PyObject *ign) {
    return PyBool_FromLong(SDL_GetWindowKeyboardGrab(self->window));
}

static PyObject * PySDL_Window_SetWindowMouseGrab(PySDL_Window *self, PyObject *arg) {
    int on = PyObject_IsTrue(arg);
    if(-1 == on) {
        return NULL;
    }
    SDL_SetWindowMouseGrab(self->window, on ? SDL_TRUE : SDL_FALSE);
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowMouseGrab(PySDL_Window *self, PyObject *ign) {
    return PyBool_FromLong(SDL_GetWindowMouseGrab(self->window));
}

static PyObject * PySDL_Window_FlashWindow(PySDL_Window *self, PyObject *arg) {
    long op = PyLong_AsLong(arg);
    if(-1 == op && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_FlashWindow(self->window, (SDL_FlashOperation)op)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}
#endif

#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_Window_SetWindowMouseRect(PySDL_Window *self, PyObject *arg) {
    SDL_Rect rect;
    SDL_Rect *rp = NULL;
    if(arg != Py_None) {
        if(!PyToRect(arg, &rect)) {
            return NULL;
        }
        rp = &rect;
    }
    if(0 > SDL_SetWindowMouseRect(self->window, rp)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_Window_GetWindowMouseRect(PySDL_Window *self, PyObject *ign) {
    const SDL_Rect *rect = SDL_GetWindowMouseRect(self->window);
    if(NULL == rect) {
        Py_RETURN_NONE;
    }
    return Py_BuildValue("(iiii)", rect->x, rect->y, rect->w, rect->h);
}
#endif

//=========================================================
// vulkan
//=========================================================

static PyObject * PySDL_Window_Vulkan_GetDrawableSize(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_Vulkan_GetDrawableSize(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}

static PyObject * PySDL_Window_Vulkan_CreateSurface(PySDL_Window *self, PyObject *arg) {
    // `arg` is a VkInstance handle as an int (e.g. from the `vulkan` package).
    unsigned long long instance_handle = PyLong_AsUnsignedLongLong(arg);
    if((unsigned long long)-1 == instance_handle && PyErr_Occurred()) {
        return NULL;
    }
    VkSurfaceKHR surface = 0;
    if(SDL_FALSE == SDL_Vulkan_CreateSurface(self->window,
        (VkInstance)(uintptr_t)instance_handle, &surface)) {
        return _wraise();
    }
    return PyLong_FromUnsignedLongLong((unsigned long long)(uintptr_t)surface);
}

#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_Window_Metal_CreateView(PySDL_Window *self, PyObject *ign) {
    // The window must have been created with SDL_WINDOW_METAL. Returns the
    // SDL_MetalView handle as an int; pass it to SDL2.Metal_GetLayer /
    // SDL2.Metal_DestroyView.
    SDL_MetalView view = SDL_Metal_CreateView(self->window);
    if(NULL == view) {
        return _wraise();
    }
    return PyLong_FromVoidPtr(view);
}

static PyObject * PySDL_Window_Metal_GetDrawableSize(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_Metal_GetDrawableSize(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}
#endif

//=========================================================
// brightness, renderer, pixel size, ICC, window surface
//=========================================================

static PyObject * PySDL_Window_GetWindowBrightness(PySDL_Window *self, PyObject *ign) {
    return PyFloat_FromDouble(SDL_GetWindowBrightness(self->window));
}

// The renderer created for this window (borrowed: the window owns it), or None.
static PyObject * PySDL_Window_GetRenderer(PySDL_Window *self, PyObject *ign) {
    SDL_Renderer *renderer = SDL_GetRenderer(self->window);
    if(NULL == renderer) {
        SDL_ClearError();
        Py_RETURN_NONE;
    }
    PySDL_Renderer *wrapper = (PySDL_Renderer *)PySDL_New(&PySDL_Renderer_Type);
    if(NULL == wrapper) {
        return NULL;
    }
    wrapper->renderer = renderer;
    wrapper->shouldFree = 0;
    return (PyObject *)wrapper;
}

#if SDL_VERSION_ATLEAST(2,0,18)
// The display's ICC profile as bytes, or None if the platform has none.
static PyObject * PySDL_Window_GetWindowICCProfile(PySDL_Window *self, PyObject *ign) {
    size_t size = 0;
    void *data = SDL_GetWindowICCProfile(self->window, &size);
    if(NULL == data) {
        SDL_ClearError();
        Py_RETURN_NONE;
    }
    PyObject *result = PyBytes_FromStringAndSize(data, (Py_ssize_t)size);
    SDL_free(data);
    return result;
}
#endif

#if SDL_VERSION_ATLEAST(2,26,0)
// Size in pixels (differs from GetWindowSize on high-DPI displays).
static PyObject * PySDL_Window_GetWindowSizeInPixels(PySDL_Window *self, PyObject *ign) {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(self->window, &w, &h);
    return Py_BuildValue("(ii)", w, h);
}
#endif

#if SDL_VERSION_ATLEAST(2,28,0)
static PyObject * PySDL_Window_HasWindowSurface(PySDL_Window *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasWindowSurface(self->window));
}

// Frees the window surface; a Surface from GetWindowSurface() becomes empty.
static PyObject * PySDL_Window_DestroyWindowSurface(PySDL_Window *self, PyObject *ign) {
    if(NULL != self->window) {
        _drop_surface(SDL_GetWindowID(self->window));
    }
    if(0 > SDL_DestroyWindowSurface(self->window)) {
        return _wraise();
    }
    Py_RETURN_NONE;
}
#endif

//=========================================================
// shaped windows (SDL2.CreateShapedWindow)
//=========================================================

static PyObject * PySDL_Window_IsShapedWindow(PySDL_Window *self, PyObject *ign) {
    return PyBool_FromLong(self->window && SDL_IsShapedWindow(self->window));
}

static PyObject * _shape_raise(int rc) {
    switch(rc) {
    case SDL_NONSHAPEABLE_WINDOW:
        PyErr_SetString(pysdl_Error, "not a shaped window (use SDL2.CreateShapedWindow)");
        break;
    case SDL_INVALID_SHAPE_ARGUMENT:
        PyErr_SetString(pysdl_Error, "invalid shape argument");
        break;
    case SDL_WINDOW_LACKS_SHAPE:
        PyErr_SetString(pysdl_Error, "window has no shape set yet");
        break;
    default:
        PyErr_SetString(pysdl_Error, SDL_GetError());
    }
    return NULL;
}

// SetWindowShape(shape, mode=SHAPEMODE_DEFAULT, param=None): `shape` is a
// Surface the size of the window; `param` is the alpha cutoff (int) for the
// BINARIZE modes or the (r, g, b[, a]) key for SHAPEMODE_COLOR_KEY.
static PyObject * PySDL_Window_SetWindowShape(PySDL_Window *self, PyObject *args, PyObject *kwds) {
    PySDL_Surface *shape;
    int mode = ShapeModeDefault;
    PyObject *param = Py_None;
    static char *kwlist[] = {"shape", "mode", "param", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "O!|iO", kwlist,
        &PySDL_Surface_Type, &shape, &mode, &param)) {
        return NULL;
    }

    SDL_WindowShapeMode shape_mode;
    SDL_zero(shape_mode);
    shape_mode.mode = (WindowShapeMode)mode;
    if(ShapeModeColorKey == mode) {
        if(!PyToColor(param, &shape_mode.parameters.colorKey)) {
            return NULL;
        }
    } else if(param != Py_None) {
        long cutoff = PyLong_AsLong(param);
        if(-1 == cutoff && PyErr_Occurred()) {
            return NULL;
        }
        shape_mode.parameters.binarizationCutoff = (Uint8)cutoff;
    } else {
        shape_mode.parameters.binarizationCutoff = 1;
    }

    int rc = SDL_SetWindowShape(self->window, shape->surface, &shape_mode);
    if(0 != rc) {
        return _shape_raise(rc);
    }
    Py_RETURN_NONE;
}

// -> (mode, param) as accepted by SetWindowShape
static PyObject * PySDL_Window_GetShapedWindowMode(PySDL_Window *self, PyObject *ign) {
    SDL_WindowShapeMode shape_mode;
    SDL_zero(shape_mode);
    int rc = SDL_GetShapedWindowMode(self->window, &shape_mode);
    if(0 != rc) {
        return _shape_raise(rc);
    }
    if(ShapeModeColorKey == shape_mode.mode) {
        SDL_Color c = shape_mode.parameters.colorKey;
        return Py_BuildValue("(i(iiii))", shape_mode.mode, c.r, c.g, c.b, c.a);
    }
    return Py_BuildValue("(ii)", shape_mode.mode, shape_mode.parameters.binarizationCutoff);
}
