#include "pysdl.h"

PyObject *pysdl_Error;

static PyObject * PySDL_Init                  (PyObject*, PyObject*);
static PyObject * PySDL_InitSubSystem         (PyObject*, PyObject*);
static PyObject * PySDL_QuitSubSystem         (PyObject*, PyObject*);
static PyObject * PySDL_WasInit               (PyObject*, PyObject*);
static PyObject * PySDL_Quit                  (PyObject*, PyObject*);
static PyObject * PySDL_GetError              (PyObject*, PyObject*);
static PyObject * PySDL_Version               (PyObject*, PyObject*);
static PyObject * PySDL_GetPlatform           (PyObject*, PyObject*);
static PyObject * PySDL_GetCurrentVideoDriver (PyObject*, PyObject*);
static PyObject * PySDL_GetVideoDrivers       (PyObject*, PyObject*);
static PyObject * PySDL_GetTicks              (PyObject*, PyObject*);
static PyObject * PySDL_LoadBMP               (PyObject*, PyObject*);
static PyObject * PySDL_ShowCursor            (PyObject*, PyObject*);

static PyObject * PySDL_CreateRGBSurface             (PyObject*, PyObject*, PyObject *);
static PyObject * PySDL_CreateRGBSurfaceFrom         (PyObject*, PyObject*, PyObject *);
static PyObject * PySDL_CreateRGBSurfaceWithFormat     (PyObject*, PyObject*, PyObject *);
static PyObject * PySDL_CreateRGBSurfaceWithFormatFrom (PyObject*, PyObject*, PyObject *);

static PyObject * PySDL_GetPixelFormatName     (PyObject*, PyObject*);
static PyObject * PySDL_PixelFormatEnumToMasks (PyObject*, PyObject*);
static PyObject * PySDL_MasksToPixelFormatEnum (PyObject*, PyObject*);
static PyObject * PySDL_ConvertPixels          (PyObject*, PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_PremultiplyAlpha       (PyObject*, PyObject*, PyObject*);
#endif
static PyObject * PySDL_CalculateGammaRamp     (PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,8)
static PyObject * PySDL_SetYUVConversionMode   (PyObject*, PyObject*);
static PyObject * PySDL_GetYUVConversionMode   (PyObject*, PyObject*);
static PyObject * PySDL_GetYUVConversionModeForResolution (PyObject*, PyObject*);
#endif


static PyObject * PySDL_CreateSoftwareRenderer (PyObject*, PyObject*);
static PyObject * PySDL_ComposeCustomBlendMode (PyObject*, PyObject*);

static PyObject * PySDL_GetCPUCount           (PyObject*, PyObject*);
static PyObject * PySDL_GetCPUCacheLineSize   (PyObject*, PyObject*);
static PyObject * PySDL_Has3DNow              (PyObject*, PyObject*);
static PyObject * PySDL_HasAVX                (PyObject*, PyObject*);
static PyObject * PySDL_HasAVX2               (PyObject*, PyObject*);
static PyObject * PySDL_HasAltiVec            (PyObject*, PyObject*);
static PyObject * PySDL_HasMMX                (PyObject*, PyObject*);
static PyObject * PySDL_HasSSE                (PyObject*, PyObject*);
static PyObject * PySDL_HasSSE2               (PyObject*, PyObject*);
static PyObject * PySDL_HasSSE3               (PyObject*, PyObject*);
static PyObject * PySDL_HasSSE41              (PyObject*, PyObject*);
static PyObject * PySDL_HasSSE42              (PyObject*, PyObject*);
static PyObject * PySDL_HasAVX512F            (PyObject*, PyObject*);
static PyObject * PySDL_HasNEON               (PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_HasARMSIMD            (PyObject*, PyObject*);
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_HasLSX                (PyObject*, PyObject*);
static PyObject * PySDL_HasLASX               (PyObject*, PyObject*);
#endif
static PyObject * PySDL_HasRDTSC              (PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,14)
static PyObject * PySDL_GetErrorMsg           (PyObject*, PyObject*);
#endif
static PyObject * PySDL_GetSystemRAM          (PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,10)
static PyObject * PySDL_SIMDGetAlignment      (PyObject*, PyObject*);
#endif
static PyObject * PySDL_GetPowerInfo          (PyObject*, PyObject*);

static PyObject * PySDL_GetNumVideoDisplays   (PyObject*, PyObject*);
static PyObject * PySDL_GetDisplayMode        (PyObject*, PyObject*);
static PyObject * PySDL_GetDesktopDisplayMode (PyObject*, PyObject*);
static PyObject * PySDL_GetCurrentDisplayMode (PyObject*, PyObject*);
static PyObject * PySDL_GetDisplayBounds      (PyObject*, PyObject*);
static PyObject * PySDL_GetDisplayDPI         (PyObject*, PyObject*);

static PyObject * PySDL_GL_SetAttribute       (PyObject*, PyObject*);
static PyObject * PySDL_GL_GetAttribute       (PyObject*, PyObject*);
static PyObject * PySDL_GL_ResetAttributes    (PyObject*, PyObject*);
static PyObject * PySDL_GL_ExtensionSupported (PyObject*, PyObject*);
static PyObject * PySDL_GL_SetSwapInterval    (PyObject*, PyObject*);
static PyObject * PySDL_GL_GetSwapInterval    (PyObject*, PyObject*);

static PyObject * PySDL_GetNumRenderDrivers   (PyObject*, PyObject*);
static PyObject * PySDL_GetRenderDriverInfo   (PyObject*, PyObject*);

static PyObject * PySDL_GetNumAudioDevices    (PyObject*, PyObject*);
static PyObject * PySDL_GetAudioDeviceName    (PyObject*, PyObject*);

static PyObject * PySDL_Delay                    (PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_GetTicks64               (PyObject*, PyObject*);
#endif
static PyObject * PySDL_GetPerformanceCounter    (PyObject*, PyObject*);
static PyObject * PySDL_GetPerformanceFrequency  (PyObject*, PyObject*);
static PyObject * PySDL_GetVersion               (PyObject*, PyObject*);
static PyObject * PySDL_GetRevision              (PyObject*, PyObject*);
static PyObject * PySDL_SetError                 (PyObject*, PyObject*);
static PyObject * PySDL_ClearError               (PyObject*, PyObject*);
static PyObject * PySDL_GetBasePath              (PyObject*, PyObject*);
static PyObject * PySDL_GetPrefPath              (PyObject*, PyObject*);
static PyObject * PySDL_EnableScreenSaver        (PyObject*, PyObject*);
static PyObject * PySDL_DisableScreenSaver       (PyObject*, PyObject*);
static PyObject * PySDL_IsScreenSaverEnabled     (PyObject*, PyObject*);
static PyObject * PySDL_GetClipboardText         (PyObject*, PyObject*);
static PyObject * PySDL_SetClipboardText         (PyObject*, PyObject*);
static PyObject * PySDL_HasClipboardText         (PyObject*, PyObject*);
#if SDL_VERSION_ATLEAST(2,26,0)
static PyObject * PySDL_GetPrimarySelectionText  (PyObject*, PyObject*);
static PyObject * PySDL_SetPrimarySelectionText  (PyObject*, PyObject*);
static PyObject * PySDL_HasPrimarySelectionText  (PyObject*, PyObject*);
#endif

static PyMethodDef pysdl_PyMethodDefs[] = {
    { "Init",                  PySDL_Init,                  METH_VARARGS,
      "Init($module, flags=SDL2.INIT_EVERYTHING, /)\n--\n\n"
      "Initialise the SDL subsystems in flags and return 0.\n"
      "\n"
      "flags is SDL2.INIT_* values OR'd together." },
    { "InitSubSystem",         PySDL_InitSubSystem,         METH_O,
      "InitSubSystem($module, flags, /)\n--\n\n"
      "Initialise the subsystems in flags (SDL2.INIT_* values OR'd together).\n"
      "\n"
      "Subsystems are reference-counted: pair each call with QuitSubSystem()." },
    { "QuitSubSystem",         PySDL_QuitSubSystem,         METH_O,
      "QuitSubSystem($module, flags, /)\n--\n\n"
      "Release the subsystems in flags (SDL2.INIT_* values OR'd together).\n"
      "\n"
      "Subsystems are reference-counted. If this call really stops video,\n"
      "every Window and Cursor is invalidated as by Quit()." },
    { "WasInit",               PySDL_WasInit,               METH_VARARGS,
      "WasInit($module, flags=SDL2.INIT_EVERYTHING, /)\n--\n\n"
      "Return the subset of flags whose subsystems are initialised." },
    { "Quit",                  PySDL_Quit,                  METH_NOARGS,
      "Quit($module, /)\n--\n\n"
      "Shut down every SDL subsystem.\n"
      "\n"
      "SDL destroys every window and cursor, so every Window and Cursor\n"
      "object is invalidated (its methods raise from then on) and every\n"
      "window Surface is emptied." },
    { "GetError",              PySDL_GetError,              METH_NOARGS,
      "GetError($module, /)\n--\n\n"
      "Return SDL's last error message, or \"\" if there is none." },
    { "Version",               PySDL_Version,               METH_NOARGS,
      "Version($module, /)\n--\n\n"
      "Return the SDL version this module was compiled against.\n"
      "\n"
      "Returns (major, minor, patch). GetVersion() gives the version of the\n"
      "SDL library loaded at run time." },
    { "GetPlatform",           PySDL_GetPlatform,           METH_NOARGS,
      "GetPlatform($module, /)\n--\n\n"
      "Return the platform name, e.g. \"Linux\", \"Mac OS X\" or \"Windows\"." },
    { "GetCurrentVideoDriver", PySDL_GetCurrentVideoDriver, METH_NOARGS,
      "GetCurrentVideoDriver($module, /)\n--\n\n"
      "Return the name of the video driver in use, e.g. \"x11\", or None\n"
      "if video is not initialised." },
    { "GetVideoDrivers",       PySDL_GetVideoDrivers,       METH_NOARGS,
      "GetVideoDrivers($module, /)\n--\n\n"
      "Return a list of the video driver names compiled into SDL." },
    { "GetTicks",              PySDL_GetTicks,              METH_NOARGS,
      "GetTicks($module, /)\n--\n\n"
      "Return the milliseconds since SDL was initialised.\n"
      "\n"
      "The count wraps after about 49 days; GetTicks64() does not." },
    { "LoadBMP",               PySDL_LoadBMP,               METH_O,
      "LoadBMP($module, file, /)\n--\n\n"
      "Load a BMP image and return it as a new Surface.\n"
      "\n"
      "file is a path (str or os.PathLike) or the file's contents as a\n"
      "bytes-like object. The GIL is released while loading." },
    { "ShowCursor",            PySDL_ShowCursor,            METH_O,
      "ShowCursor($module, toggle, /)\n--\n\n"
      "Show (SDL2.ENABLE) or hide (SDL2.DISABLE) the mouse cursor.\n"
      "\n"
      "Always returns None, so SDL2.QUERY cannot read the cursor state." },

    { "CreateRGBSurface",     (PyCFunction)PySDL_CreateRGBSurface,     METH_VARARGS | METH_KEYWORDS,
      "CreateRGBSurface($module, size, depth=32, rmask=0xff000000, gmask=0x00ff0000, bmask=0x0000ff00, amask=0x000000ff)\n--\n\n"
      "Return a new Surface of size (w, h) with the given depth and masks.\n"
      "\n"
      "The default masks give RGBA8888. With depth=8 and every mask 0 the\n"
      "surface is paletted." },
    { "CreateRGBSurfaceFrom", (PyCFunction)PySDL_CreateRGBSurfaceFrom, METH_VARARGS | METH_KEYWORDS,
      "CreateRGBSurfaceFrom($module, pixels, size, depth=32, rmask=0xff000000, gmask=0x00ff0000, bmask=0x0000ff00, amask=0x000000ff, pitch=0)\n--\n\n"
      "Return a new Surface that uses pixels, a writable bytes-like object\n"
      "(bytearray, array, numpy array, ...), as its memory.\n"
      "\n"
      "SDL does not copy pixels: the Surface keeps the buffer alive and\n"
      "drawing on the Surface writes into it. size is (w, h); a pitch of 0\n"
      "or less means packed rows: w times the bytes per pixel (w * depth / 8\n"
      "rounded up, under 8 bits). Depth and masks are as for\n"
      "CreateRGBSurface(). Raises TypeError for a read-only buffer such as\n"
      "bytes, and ValueError for a negative size, a pitch shorter than a\n"
      "row, or pixels shorter than pitch * h bytes." },
    { "CreateRGBSurfaceWithFormat",     (PyCFunction)PySDL_CreateRGBSurfaceWithFormat,     METH_VARARGS | METH_KEYWORDS,
      "CreateRGBSurfaceWithFormat($module, size, format, depth=0)\n--\n\n"
      "Return a new Surface of size (w, h) in an SDL2.PIXELFORMAT_* format.\n"
      "\n"
      "A depth of 0 or less takes the depth from format." },
    { "CreateRGBSurfaceWithFormatFrom", (PyCFunction)PySDL_CreateRGBSurfaceWithFormatFrom, METH_VARARGS | METH_KEYWORDS,
      "CreateRGBSurfaceWithFormatFrom($module, pixels, size, format, depth=0, pitch=0)\n--\n\n"
      "Return a new Surface that uses pixels, a writable bytes-like object\n"
      "(bytearray, array, numpy array, ...), as its memory.\n"
      "\n"
      "SDL does not copy pixels: the Surface keeps the buffer alive and\n"
      "drawing on the Surface writes into it. size is (w, h) and format an\n"
      "SDL2.PIXELFORMAT_* value (not a YUV one). A depth of 0 or less takes\n"
      "the depth from format; a pitch of 0 or less means packed rows: w\n"
      "times the format's bytes per pixel (rounded up to whole bytes, under\n"
      "8 bits). Raises TypeError for a read-only buffer such as bytes, and\n"
      "ValueError for a negative size, a pitch shorter than a row, or\n"
      "pixels shorter than pitch * h bytes." },

    { "GetPixelFormatName",     PySDL_GetPixelFormatName,     METH_O,
      "GetPixelFormatName($module, format, /)\n--\n\n"
      "Return the name of a pixel format, e.g. \"SDL_PIXELFORMAT_RGBA8888\".\n"
      "\n"
      "An unknown value gives \"SDL_PIXELFORMAT_UNKNOWN\"." },
    { "PixelFormatEnumToMasks", PySDL_PixelFormatEnumToMasks, METH_O,
      "PixelFormatEnumToMasks($module, format, /)\n--\n\n"
      "Return (bpp, rmask, gmask, bmask, amask) for an SDL2.PIXELFORMAT_* value." },
    { "MasksToPixelFormatEnum", PySDL_MasksToPixelFormatEnum, METH_VARARGS,
      "MasksToPixelFormatEnum($module, bpp, rmask, gmask, bmask, amask, /)\n--\n\n"
      "Return the SDL2.PIXELFORMAT_* value with this depth and these masks.\n"
      "\n"
      "Returns SDL2.PIXELFORMAT_UNKNOWN (0) when no format matches." },
    { "ConvertPixels",          (PyCFunction)PySDL_ConvertPixels, METH_VARARGS | METH_KEYWORDS,
      "ConvertPixels($module, size, src_format, src, dst_format, src_pitch=0, dst_pitch=0)\n--\n\n"
      "Convert a block of pixels to dst_format and return them as bytes.\n"
      "\n"
      "size is (w, h); src is a bytes-like object holding the pixels in\n"
      "src_format. Formats are SDL2.PIXELFORMAT_* values, including the YUV\n"
      "formats YV12, IYUV, NV12, NV21, YUY2, UYVY and YVYU. A pitch of 0\n"
      "means tightly packed rows. ValueError for a non-positive size, a\n"
      "negative pitch, an unsupported format or a src that is too short." },
#if SDL_VERSION_ATLEAST(2,0,18)
    { "PremultiplyAlpha",       (PyCFunction)PySDL_PremultiplyAlpha, METH_VARARGS | METH_KEYWORDS,
      "PremultiplyAlpha($module, size, src_format, src, dst_format, src_pitch=0, dst_pitch=0)\n--\n\n"
      "Return a copy of the src pixels with colour multiplied by alpha.\n"
      "\n"
      "Arguments and errors are as for ConvertPixels(). SDL implements\n"
      "this only for SDL2.PIXELFORMAT_ARGB8888 (source and destination).\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif
    { "CalculateGammaRamp",     PySDL_CalculateGammaRamp,     METH_O,
      "CalculateGammaRamp($module, gamma, /)\n--\n\n"
      "Return a gamma ramp for gamma as a tuple of 256 ints.\n"
      "\n"
      "Pass it (once per channel) to Window.SetWindowGammaRamp(). 1.0 is\n"
      "the identity ramp; a negative gamma raises ValueError." },
#if SDL_VERSION_ATLEAST(2,0,8)
    { "SetYUVConversionMode",   PySDL_SetYUVConversionMode,   METH_O,
      "SetYUVConversionMode($module, mode, /)\n--\n\n"
      "Set the YUV conversion mode, an SDL2.YUV_CONVERSION_* value.\n"
      "\n"
      "Requires SDL >= 2.0.8." },
    { "GetYUVConversionMode",   PySDL_GetYUVConversionMode,   METH_NOARGS,
      "GetYUVConversionMode($module, /)\n--\n\n"
      "Return the YUV conversion mode, an SDL2.YUV_CONVERSION_* value.\n"
      "\n"
      "Requires SDL >= 2.0.8." },
    { "GetYUVConversionModeForResolution", PySDL_GetYUVConversionModeForResolution, METH_VARARGS,
      "GetYUVConversionModeForResolution($module, w, h, /)\n--\n\n"
      "Return the YUV conversion mode SDL uses for a w x h image.\n"
      "\n"
      "SDL2.YUV_CONVERSION_AUTOMATIC resolves to BT601 or BT709 by size.\n"
      "\n"
      "Requires SDL >= 2.0.8." },
#endif


    { "CreateSoftwareRenderer", PySDL_CreateSoftwareRenderer, METH_O,
      "CreateSoftwareRenderer($module, surface, /)\n--\n\n"
      "Return a new software Renderer that draws into surface.\n"
      "\n"
      "surface must be a Surface (TypeError otherwise); the Renderer keeps\n"
      "it alive. If SDL frees the surface itself (a window surface after a\n"
      "resize or with its window, a Texture.LockToSurface() surface on\n"
      "Unlock()), the Renderer is destroyed then, along with its textures:\n"
      "the objects stay but their methods raise." },
    { "ComposeCustomBlendMode", PySDL_ComposeCustomBlendMode, METH_VARARGS,
      "ComposeCustomBlendMode($module, src_color_factor, dst_color_factor, color_operation, src_alpha_factor, dst_alpha_factor, alpha_operation, /)\n--\n\n"
      "Return a custom blend mode built from factors and operations.\n"
      "\n"
      "Factors are SDL2.BLENDFACTOR_* values and operations\n"
      "SDL2.BLENDOPERATION_* values. Pass the result to SetBlendMode() or\n"
      "SetRenderDrawBlendMode(); a renderer that can't do it raises there." },

    { "GetCPUCount",           PySDL_GetCPUCount,           METH_NOARGS,
      "GetCPUCount($module, /)\n--\n\n"
      "Return the number of logical CPU cores." },
    { "GetCPUCacheLineSize",   PySDL_GetCPUCacheLineSize,   METH_NOARGS,
      "GetCPUCacheLineSize($module, /)\n--\n\n"
      "Return the CPU's L1 cache line size in bytes." },
    { "Has3DNow",              PySDL_Has3DNow,              METH_NOARGS,
      "Has3DNow($module, /)\n--\n\n"
      "Return True if the CPU has 3DNow! instructions." },
    { "HasAVX",                PySDL_HasAVX,                METH_NOARGS,
      "HasAVX($module, /)\n--\n\n"
      "Return True if the CPU has AVX instructions." },
    { "HasAVX2",               PySDL_HasAVX2,               METH_NOARGS,
      "HasAVX2($module, /)\n--\n\n"
      "Return True if the CPU has AVX2 instructions." },
    { "HasAltiVec",            PySDL_HasAltiVec,            METH_NOARGS,
      "HasAltiVec($module, /)\n--\n\n"
      "Return True if the CPU has AltiVec instructions." },
    { "HasMMX",                PySDL_HasMMX,                METH_NOARGS,
      "HasMMX($module, /)\n--\n\n"
      "Return True if the CPU has MMX instructions." },
    { "HasSSE",                PySDL_HasSSE,                METH_NOARGS,
      "HasSSE($module, /)\n--\n\n"
      "Return True if the CPU has SSE instructions." },
    { "HasSSE2",               PySDL_HasSSE2,               METH_NOARGS,
      "HasSSE2($module, /)\n--\n\n"
      "Return True if the CPU has SSE2 instructions." },
    { "HasSSE3",               PySDL_HasSSE3,               METH_NOARGS,
      "HasSSE3($module, /)\n--\n\n"
      "Return True if the CPU has SSE3 instructions." },
    { "HasSSE41",              PySDL_HasSSE41,              METH_NOARGS,
      "HasSSE41($module, /)\n--\n\n"
      "Return True if the CPU has SSE4.1 instructions." },
    { "HasSSE42",              PySDL_HasSSE42,              METH_NOARGS,
      "HasSSE42($module, /)\n--\n\n"
      "Return True if the CPU has SSE4.2 instructions." },
    { "HasAVX512F",            PySDL_HasAVX512F,            METH_NOARGS,
      "HasAVX512F($module, /)\n--\n\n"
      "Return True if the CPU has AVX-512F instructions." },
    { "HasNEON",               PySDL_HasNEON,               METH_NOARGS,
      "HasNEON($module, /)\n--\n\n"
      "Return True if the CPU has ARM NEON instructions." },
#if SDL_VERSION_ATLEAST(2,0,12)
    { "HasARMSIMD",            PySDL_HasARMSIMD,            METH_NOARGS,
      "HasARMSIMD($module, /)\n--\n\n"
      "Return True if the CPU has ARM SIMD (ARMv6) instructions.\n"
      "\n"
      "Requires SDL >= 2.0.12." },
#endif
#if SDL_VERSION_ATLEAST(2,24,0)
    { "HasLSX",                PySDL_HasLSX,                METH_NOARGS,
      "HasLSX($module, /)\n--\n\n"
      "Return True if the CPU has LoongArch LSX instructions.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
    { "HasLASX",               PySDL_HasLASX,               METH_NOARGS,
      "HasLASX($module, /)\n--\n\n"
      "Return True if the CPU has LoongArch LASX instructions.\n"
      "\n"
      "Requires SDL >= 2.24.0." },
#endif
    { "HasRDTSC",              PySDL_HasRDTSC,              METH_NOARGS,
      "HasRDTSC($module, /)\n--\n\n"
      "Return True if the CPU has the RDTSC instruction." },
#if SDL_VERSION_ATLEAST(2,0,14)
    { "GetErrorMsg",           PySDL_GetErrorMsg,           METH_NOARGS,
      "GetErrorMsg($module, /)\n--\n\n"
      "Return SDL's last error message, like GetError().\n"
      "\n"
      "The message is cut to 1023 bytes.\n"
      "\n"
      "Requires SDL >= 2.0.14." },
#endif
    { "GetSystemRAM",          PySDL_GetSystemRAM,          METH_NOARGS,
      "GetSystemRAM($module, /)\n--\n\n"
      "Return the amount of system RAM in MiB." },
#if SDL_VERSION_ATLEAST(2,0,10)
    { "SIMDGetAlignment",      PySDL_SIMDGetAlignment,      METH_NOARGS,
      "SIMDGetAlignment($module, /)\n--\n\n"
      "Return the memory alignment, in bytes, that SDL's SIMD code needs.\n"
      "\n"
      "Requires SDL >= 2.0.10." },
#endif
    { "GetPowerInfo",          PySDL_GetPowerInfo,          METH_NOARGS,
      "GetPowerInfo($module, /)\n--\n\n"
      "Return the battery state as (state, seconds, percent).\n"
      "\n"
      "state is an SDL2.POWERSTATE_* value. seconds (of battery life left)\n"
      "and percent are -1 when unknown." },

    { "GetNumVideoDisplays",   PySDL_GetNumVideoDisplays,   METH_NOARGS,
      "GetNumVideoDisplays($module, /)\n--\n\n"
      "Return the number of displays." },
    { "GetDisplayMode",        PySDL_GetDisplayMode,        METH_VARARGS,
      "GetDisplayMode($module, display_index, mode_index=0, /)\n--\n\n"
      "Return one of a display's modes as (format, w, h, refresh_rate).\n"
      "\n"
      "mode_index runs from 0 to GetNumDisplayModes(display_index) - 1,\n"
      "largest mode first. format is an SDL2.PIXELFORMAT_* value." },
    { "GetDesktopDisplayMode", PySDL_GetDesktopDisplayMode, METH_O,
      "GetDesktopDisplayMode($module, display_index, /)\n--\n\n"
      "Return a display's desktop mode as (format, w, h, refresh_rate).\n"
      "\n"
      "This is the mode before any fullscreen window changed it." },
    { "GetCurrentDisplayMode", PySDL_GetCurrentDisplayMode, METH_O,
      "GetCurrentDisplayMode($module, display_index, /)\n--\n\n"
      "Return a display's current mode as (format, w, h, refresh_rate)." },
    { "GetDisplayBounds",      PySDL_GetDisplayBounds,      METH_O,
      "GetDisplayBounds($module, display_index, /)\n--\n\n"
      "Return a display's area of the desktop as (x, y, w, h)." },
    { "GetDisplayDPI",         PySDL_GetDisplayDPI,         METH_O,
      "GetDisplayDPI($module, display_index, /)\n--\n\n"
      "Return a display's DPI as (ddpi, hdpi, vdpi) floats.\n"
      "\n"
      "ddpi is the diagonal, hdpi the horizontal and vdpi the vertical DPI." },

    { "GL_SetAttribute",       PySDL_GL_SetAttribute,       METH_VARARGS,
      "GL_SetAttribute($module, attr, value, /)\n--\n\n"
      "Set an OpenGL attribute (an SDL2.GL_* value) to value.\n"
      "\n"
      "Attributes apply to OpenGL windows and contexts created afterwards." },
    { "GL_GetAttribute",       PySDL_GL_GetAttribute,       METH_O,
      "GL_GetAttribute($module, attr, /)\n--\n\n"
      "Return the value of an OpenGL attribute (an SDL2.GL_* value)." },
    { "GL_ResetAttributes",    PySDL_GL_ResetAttributes,    METH_NOARGS,
      "GL_ResetAttributes($module, /)\n--\n\n"
      "Reset every OpenGL attribute to its default." },
    { "GL_ExtensionSupported", PySDL_GL_ExtensionSupported, METH_O,
      "GL_ExtensionSupported($module, extension, /)\n--\n\n"
      "Return True if the current OpenGL context supports extension.\n"
      "\n"
      "extension must be bytes, e.g. b\"GL_ARB_vertex_buffer_object\"; a str\n"
      "raises TypeError." },
    { "GL_SetSwapInterval",    PySDL_GL_SetSwapInterval,    METH_O,
      "GL_SetSwapInterval($module, interval, /)\n--\n\n"
      "Set the swap interval of the current OpenGL context.\n"
      "\n"
      "0 swaps immediately, 1 waits for the vertical retrace and -1 uses\n"
      "adaptive vsync." },
    { "GL_GetSwapInterval",    PySDL_GL_GetSwapInterval,    METH_NOARGS,
      "GL_GetSwapInterval($module, /)\n--\n\n"
      "Return the swap interval of the current OpenGL context.\n"
      "\n"
      "Returns 0 when there is no current context." },

    { "GetNumRenderDrivers",   PySDL_GetNumRenderDrivers,   METH_NOARGS,
      "GetNumRenderDrivers($module, /)\n--\n\n"
      "Return the number of 2D render drivers compiled into SDL." },
    { "GetRenderDriverInfo",   PySDL_GetRenderDriverInfo,   METH_O,
      "GetRenderDriverInfo($module, index, /)\n--\n\n"
      "Return information about render driver index.\n"
      "\n"
      "Returns (name, flags, texture_formats, max_texture_width,\n"
      "max_texture_height): flags are SDL2.RENDERER_* bits and\n"
      "texture_formats is a list of SDL2.PIXELFORMAT_* values." },

    { "GetNumAudioDevices",    PySDL_GetNumAudioDevices,    METH_VARARGS,
      "GetNumAudioDevices($module, iscapture=False, /)\n--\n\n"
      "Return the number of playback (or, with iscapture, capture) devices.\n"
      "\n"
      "-1 means SDL can't list the devices; the default device may still\n"
      "open." },
    { "GetAudioDeviceName",    PySDL_GetAudioDeviceName,    METH_VARARGS,
      "GetAudioDeviceName($module, index, iscapture=False, /)\n--\n\n"
      "Return the name of playback (or capture) device index.\n"
      "\n"
      "index runs from 0 to GetNumAudioDevices(iscapture) - 1; SDL2.error\n"
      "for any other index, or if audio is not initialised." },

    { "Delay",                    PySDL_Delay,                    METH_O,
      "Delay($module, ms, /)\n--\n\n"
      "Wait ms milliseconds, with the GIL released." },
#if SDL_VERSION_ATLEAST(2,0,18)
    { "GetTicks64",               PySDL_GetTicks64,               METH_NOARGS,
      "GetTicks64($module, /)\n--\n\n"
      "Return the milliseconds since SDL was initialised, as a 64-bit count.\n"
      "\n"
      "Requires SDL >= 2.0.18." },
#endif
    { "GetPerformanceCounter",    PySDL_GetPerformanceCounter,    METH_NOARGS,
      "GetPerformanceCounter($module, /)\n--\n\n"
      "Return the current value of the high-resolution counter.\n"
      "\n"
      "Divide a difference by GetPerformanceFrequency() to get seconds." },
    { "GetPerformanceFrequency",  PySDL_GetPerformanceFrequency,  METH_NOARGS,
      "GetPerformanceFrequency($module, /)\n--\n\n"
      "Return the high-resolution counter's ticks per second." },
    { "GetVersion",               PySDL_GetVersion,               METH_NOARGS,
      "GetVersion($module, /)\n--\n\n"
      "Return the version of the SDL library in use as (major, minor, patch).\n"
      "\n"
      "Version() gives the version this module was compiled against." },
    { "GetRevision",              PySDL_GetRevision,              METH_NOARGS,
      "GetRevision($module, /)\n--\n\n"
      "Return the source revision string of the SDL library in use." },
    { "SetError",                 PySDL_SetError,                 METH_O,
      "SetError($module, message, /)\n--\n\n"
      "Set SDL's error message (a str), as GetError() returns it." },
    { "ClearError",               PySDL_ClearError,               METH_NOARGS,
      "ClearError($module, /)\n--\n\n"
      "Clear SDL's error message." },
    { "GetBasePath",              PySDL_GetBasePath,              METH_NOARGS,
      "GetBasePath($module, /)\n--\n\n"
      "Return the application's directory, ending in a path separator." },
    { "GetPrefPath",              PySDL_GetPrefPath,              METH_VARARGS,
      "GetPrefPath($module, org, app, /)\n--\n\n"
      "Return a per-user writable directory for app, creating it if needed.\n"
      "\n"
      "The path depends on org and app and ends in a path separator." },
    { "EnableScreenSaver",        PySDL_EnableScreenSaver,        METH_NOARGS,
      "EnableScreenSaver($module, /)\n--\n\n"
      "Allow the screen saver to start." },
    { "DisableScreenSaver",       PySDL_DisableScreenSaver,       METH_NOARGS,
      "DisableScreenSaver($module, /)\n--\n\n"
      "Keep the screen saver from starting." },
    { "IsScreenSaverEnabled",     PySDL_IsScreenSaverEnabled,     METH_NOARGS,
      "IsScreenSaverEnabled($module, /)\n--\n\n"
      "Return True if the screen saver is allowed to start." },
    { "GetClipboardText",         PySDL_GetClipboardText,         METH_NOARGS,
      "GetClipboardText($module, /)\n--\n\n"
      "Return the clipboard text, or \"\" if there is none." },
    { "SetClipboardText",         PySDL_SetClipboardText,         METH_O,
      "SetClipboardText($module, text, /)\n--\n\n"
      "Put text (a str) on the clipboard." },
    { "HasClipboardText",         PySDL_HasClipboardText,         METH_NOARGS,
      "HasClipboardText($module, /)\n--\n\n"
      "Return True if the clipboard holds non-empty text." },
#if SDL_VERSION_ATLEAST(2,26,0)
    { "GetPrimarySelectionText",  PySDL_GetPrimarySelectionText,  METH_NOARGS,
      "GetPrimarySelectionText($module, /)\n--\n\n"
      "Return the primary selection text, or \"\" if there is none.\n"
      "\n"
      "The primary selection is the X11 / Wayland middle-click buffer.\n"
      "\n"
      "Requires SDL >= 2.26.0." },
    { "SetPrimarySelectionText",  PySDL_SetPrimarySelectionText,  METH_O,
      "SetPrimarySelectionText($module, text, /)\n--\n\n"
      "Set the primary selection text (a str).\n"
      "\n"
      "Requires SDL >= 2.26.0." },
    { "HasPrimarySelectionText",  PySDL_HasPrimarySelectionText,  METH_NOARGS,
      "HasPrimarySelectionText($module, /)\n--\n\n"
      "Return True if the primary selection holds non-empty text.\n"
      "\n"
      "Requires SDL >= 2.26.0." },
#endif

    { NULL }
};

static PyModuleDef pysdl_module = {
    PyModuleDef_HEAD_INIT,
    "SDL2",
    "Python bindings for SDL2.\n"
    "\n"
    "Wraps SDL2 and SDL2_image, plus SDL2_ttf (Font, TTF_*) and SDL2_mixer\n"
    "(Chunk, Music, Mix_*) when the module was built with them. Names drop\n"
    "the SDL_ prefix: SDL_GetPlatform is SDL2.GetPlatform(), and a function\n"
    "whose first argument is an SDL object is a method of its wrapper\n"
    "(SDL_RenderPresent is Renderer.Present()). Constants drop the prefix\n"
    "too (SDL2.INIT_VIDEO).\n"
    "\n"
    "A failing SDL call raises SDL2.error carrying SDL_GetError().\n"
    "\n"
    "Rects are (x, y, w, h) tuples, points (x, y) and colours (r, g, b[, a]),\n"
    "with alpha 255 when omitted; lists work too. Loaders take a path (str\n"
    "or os.PathLike) or the file's contents as bytes.\n"
    "\n"
    "Events come from PollEvent() as (type, data) tuples: type is an event\n"
    "constant such as SDL2.QUIT and data a tuple of the event's fields (a\n"
    "str for SDL2.TEXTINPUT, None for SDL2.QUIT). PollEvent() returns None\n"
    "when the queue is empty.",
    -1,
    pysdl_PyMethodDefs
};

PyMODINIT_FUNC PyInit_SDL2(void) {
    PyObject *module;

    module = PyModule_Create(&pysdl_module);
    if(NULL == module) {
        return NULL;
    }

    pysdl_Error = PyErr_NewExceptionWithDoc("SDL2.error",
        "Raised when an SDL call fails; the message is SDL_GetError().", NULL, NULL);
    Py_INCREF(pysdl_Error);
    PyModule_AddObject(module, "error", pysdl_Error);

    if(0 > PyType_Ready(&PySDL_Window_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Window_Type);
    PyModule_AddObject(module, "Window", (PyObject *)&PySDL_Window_Type);

    if(0 > PyType_Ready(&PySDL_Renderer_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Renderer_Type);
    PyModule_AddObject(module, "Renderer", (PyObject *)&PySDL_Renderer_Type);

    if(0 > PyType_Ready(&PySDL_Surface_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Surface_Type);

    if(0 > PyType_Ready(&PySDL_Texture_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Texture_Type);
    PyModule_AddObject(module, "Texture", (PyObject *)&PySDL_Texture_Type);

    if(0 > PyType_Ready(&PySDL_PixelFormat_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_PixelFormat_Type);
    PyModule_AddObject(module, "PixelFormat", (PyObject *)&PySDL_PixelFormat_Type);

    if(0 > PyType_Ready(&PySDL_Palette_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Palette_Type);
    PyModule_AddObject(module, "Palette", (PyObject *)&PySDL_Palette_Type);

    if(0 > PyType_Ready(&PySDL_Audio_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Audio_Type);
    PyModule_AddObject(module, "Audio", (PyObject *)&PySDL_Audio_Type);

    if(0 > PyType_Ready(&PySDL_AudioStream_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_AudioStream_Type);
    PyModule_AddObject(module, "AudioStream", (PyObject *)&PySDL_AudioStream_Type);

    if(0 > PyType_Ready(&PySDL_Cursor_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Cursor_Type);
    PyModule_AddObject(module, "Cursor", (PyObject *)&PySDL_Cursor_Type);

    if(0 > PyType_Ready(&PySDL_Joystick_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Joystick_Type);
    PyModule_AddObject(module, "Joystick", (PyObject *)&PySDL_Joystick_Type);

    if(0 > PyType_Ready(&PySDL_GameController_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_GameController_Type);
    PyModule_AddObject(module, "GameController", (PyObject *)&PySDL_GameController_Type);

    if(0 > PyType_Ready(&PySDL_Timer_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Timer_Type);
    PyModule_AddObject(module, "Timer", (PyObject *)&PySDL_Timer_Type);

    if(0 > PyType_Ready(&PySDL_Haptic_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Haptic_Type);
    PyModule_AddObject(module, "Haptic", (PyObject *)&PySDL_Haptic_Type);

    if(0 > PyType_Ready(&PySDL_Sensor_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Sensor_Type);
    PyModule_AddObject(module, "Sensor", (PyObject *)&PySDL_Sensor_Type);

#ifdef PYSDL_HAVE_TTF
    if(0 > PyType_Ready(&PySDL_Font_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Font_Type);
    PyModule_AddObject(module, "Font", (PyObject *)&PySDL_Font_Type);
    if(0 > PyModule_AddFunctions(module, pysdl_ttf_methods)) {
        return NULL;
    }
#endif

#ifdef PYSDL_HAVE_MIXER
    if(0 > PyType_Ready(&PySDL_Chunk_Type) || 0 > PyType_Ready(&PySDL_Music_Type)) {
        return NULL;
    }
    Py_INCREF(&PySDL_Chunk_Type);
    PyModule_AddObject(module, "Chunk", (PyObject *)&PySDL_Chunk_Type);
    Py_INCREF(&PySDL_Music_Type);
    PyModule_AddObject(module, "Music", (PyObject *)&PySDL_Music_Type);
    if(0 > PyModule_AddFunctions(module, pysdl_mixer_methods)) {
        return NULL;
    }
#endif

    if(0 > PyModule_AddFunctions(module, pysdl_events_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_input_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_cursor_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_joystick_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_gamecontroller_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_haptic_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_sensor_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_video_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_audio_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_rect_methods)
        || 0 > PyModule_AddFunctions(module, pysdl_image_methods)) {
        return NULL;
    }

    _constants(module);

    return module;
}

PyObject * PySDL_New(PyTypeObject *type) {
    PyObject *obj = PyObject_CallObject((PyObject *)type, NULL);
    if(NULL == obj) {
        PyErr_Format(PyExc_TypeError, "Could not create %s object", type->tp_name);
    }
    return obj;
}

static PyObject * PySDL_Init(PyObject *self, PyObject *args) {
    int flags = SDL_INIT_EVERYTHING;
    int ok = PyArg_ParseTuple(args, "|i", &flags);
    if(!ok) {
        return NULL;
    }
    ok = SDL_Init(flags);
    if(0 > ok) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyLong_FromLong(ok);
}

static PyObject * PySDL_WasInit(PyObject *self, PyObject *args) {
    int flags = SDL_INIT_EVERYTHING;
    if(!PyArg_ParseTuple(args, "|i", &flags)) {
        return NULL;
    }
    uint32_t subsystems = SDL_WasInit(flags);
    return PyLong_FromLong(subsystems);
}

static PyObject * PySDL_InitSubSystem(PyObject *self, PyObject *arg) {
    long flags = PyLong_AsLong(arg);
    if(-1 == flags && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_InitSubSystem((Uint32)flags)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_QuitSubSystem(PyObject *self, PyObject *arg) {
    long flags = PyLong_AsLong(arg);
    if(-1 == flags && PyErr_Occurred()) {
        return NULL;
    }
    // Quitting audio (or timers) joins threads that may be waiting for the GIL
    // to run a Python callback: release it.
    Py_BEGIN_ALLOW_THREADS
        SDL_QuitSubSystem((Uint32)flags);
    Py_END_ALLOW_THREADS
    PySDL_CheckSubsystemsGone();  // subsystems are refcounted: only what really stopped
    Py_RETURN_NONE;
}

static PyObject * PySDL_Quit(PyObject *self, PyObject *ign) {
    Py_BEGIN_ALLOW_THREADS  // as in QuitSubSystem
        SDL_Quit();
    Py_END_ALLOW_THREADS
    PySDL_CheckSubsystemsGone();  // SDL_Quit stopped every subsystem
    Py_RETURN_NONE;
}

void PySDL_CheckSubsystemsGone(void) {
    PySDL_CheckVideoGone();
    PySDL_CheckAudioGone();
    PySDL_CheckGameControllersGone();  // controllers before the joysticks under them
    PySDL_CheckJoysticksGone();
    PySDL_CheckHapticsGone();
    PySDL_CheckSensorsGone();
}

static PyObject * PySDL_GetError(PyObject *self, PyObject *ign) {
    return PyUnicode_FromString(SDL_GetError());
}

static PyObject * PySDL_Version(PyObject *self, PyObject *ign) {
    SDL_version compiled;
    SDL_VERSION(&compiled);
    return Py_BuildValue("(iii)", compiled.major, compiled.minor, compiled.patch);
}

static PyObject * PySDL_GetPlatform(PyObject *self, PyObject *ign) {
    return PyUnicode_FromString(SDL_GetPlatform());
}

static PyObject * PySDL_GetCurrentVideoDriver(PyObject *self, PyObject *ign) {
    const char *driver = SDL_GetCurrentVideoDriver();
    if(NULL == driver) {
        Py_RETURN_NONE;  // video not initialised
    }
    return PyUnicode_FromString(driver);
}

static PyObject * PySDL_GetVideoDrivers(PyObject *self, PyObject *ign) {
    int count = SDL_GetNumVideoDrivers();
    PyObject *list = PyList_New(count > 0 ? count : 0);
    if(NULL == list) {
        return NULL;
    }
    for(int idx = 0; idx < count; ++idx) {
        const char *name = SDL_GetVideoDriver(idx);
        PyObject *item = PyUnicode_FromString(name ? name : "");
        if(NULL == item) {
            Py_DECREF(list);
            return NULL;
        }
        PyList_SET_ITEM(list, idx, item);
    }
    return list;
}

static PyObject * PySDL_GetTicks(PyObject *self, PyObject *ign) {
    return PyLong_FromUnsignedLong(SDL_GetTicks());
}

// Takes a filesystem path (str) or the file's bytes.
static PyObject * PySDL_LoadBMP(PyObject *self, PyObject *arg) {
    Py_buffer view;
    SDL_RWops *rw = PySDL_RWFromObject(arg, &view);
    if(NULL == rw) {
        return NULL;
    }
    SDL_Surface *surface;
    Py_BEGIN_ALLOW_THREADS
        surface = SDL_LoadBMP_RW(rw, 1);
    Py_END_ALLOW_THREADS
    PyBuffer_Release(&view);

    if(NULL == surface) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    PySDL_Surface *wrapper = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == wrapper) {
        SDL_FreeSurface(surface);
        return NULL;
    }
    wrapper->surface = surface;
    return (PyObject *)wrapper;
}

static PyObject * PySDL_ShowCursor(PyObject *self, PyObject *args) {
    long toggle = PyLong_AsLong(args);
    if(-1 == toggle && PyErr_Occurred()) {
        return NULL;
    }
    SDL_ShowCursor((int)toggle);
    Py_RETURN_NONE;
}

static PyObject * PySDL_CreateRGBSurface(PyObject *self, PyObject *args, PyObject *kwds) {
    int w = 0;
    int h = 0;
    int d = 32;

    uint32_t rmask = 0xff000000;
    uint32_t gmask = 0x00ff0000;
    uint32_t bmask = 0x0000ff00;
    uint32_t amask = 0x000000ff;

    static char *kwlist[] = {"size", "depth", "rmask", "gmask", "bmask", "amask", NULL};

    int ok = PyArg_ParseTupleAndKeywords(args, kwds, "(ii)|iIIII", kwlist,
        &w, &h, &d, &rmask, &gmask, &bmask, &amask);
    if(!ok) {
        return NULL;
    }

    PySDL_Surface *pysdl_Surface = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == pysdl_Surface) {
        return NULL;
    }

    pysdl_Surface->surface = SDL_CreateRGBSurface(0, w, h, d, rmask, gmask, bmask, amask);
    if(NULL == pysdl_Surface->surface) {
        Py_DECREF(pysdl_Surface);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return (PyObject *)pysdl_Surface;
}

// SDL neither copies nor checks a ...From surface's pixels: check that the
// buffer holds h rows of *pitch bytes of format, filling in a pitch of 0 or
// less as packed rows (the least pitch newer SDL accepts). Returns 0 with an
// exception set on failure.
static int _check_surface_pixels(const Py_buffer *pixels, int w, int h, Uint32 format, int *pitch) {
    if(w < 0 || h < 0) {
        PyErr_SetString(PyExc_ValueError, "size must not be negative");
        return 0;
    }
    if(SDL_PIXELFORMAT_UNKNOWN == format) {
        PyErr_SetString(pysdl_Error, "Unknown pixel format");
        return 0;
    }
    if(SDL_ISPIXELFORMAT_FOURCC(format)) {
        // SDL2 rejects these; SDL3 (sdl2-compat) would read chroma planes past pitch * h.
        PyErr_SetString(pysdl_Error, "YUV (FOURCC) formats are not supported for surfaces");
        return 0;
    }
    Sint64 row = (SDL_BITSPERPIXEL(format) >= 8)
        ? (Sint64)w * SDL_BYTESPERPIXEL(format)
        : ((Sint64)w * SDL_BITSPERPIXEL(format) + 7) / 8;
    if(*pitch <= 0) {
        if(row > INT_MAX) {
            PyErr_SetString(PyExc_OverflowError, "size is too large");
            return 0;
        }
        *pitch = (int)row;
    } else if(*pitch < row) {
        PyErr_Format(PyExc_ValueError, "pitch %d is shorter than a row of %lld bytes", *pitch, (long long)row);
        return 0;
    }
    Sint64 need = (Sint64)*pitch * h;
    if(pixels->len < need) {
        PyErr_Format(PyExc_ValueError, "pixels holds %zd bytes, needs %lld", pixels->len, (long long)need);
        return 0;
    }
    return 1;
}

static PyObject * PySDL_CreateRGBSurfaceFrom(PyObject *self, PyObject *args, PyObject *kwds) {
    Py_buffer pixels;
    int w = 0;
    int h = 0;
    int d = 32;
    int pitch = 0;
    uint32_t rmask = 0xff000000;
    uint32_t gmask = 0x00ff0000;
    uint32_t bmask = 0x0000ff00;
    uint32_t amask = 0x000000ff;

    static char *kwlist[] = {"pixels", "size", "depth", "rmask", "gmask", "bmask", "amask", "pitch", NULL};

    // Writable: SDL draws into the buffer.
    int ok = PyArg_ParseTupleAndKeywords(args, kwds, "w*(ii)|iIIIIi", kwlist,
        &pixels, &w, &h, &d, &rmask, &gmask, &bmask, &amask, &pitch);
    if(!ok) {
        return NULL;
    }
    if(!_check_surface_pixels(&pixels, w, h, SDL_MasksToPixelFormatEnum(d, rmask, gmask, bmask, amask), &pitch)) {
        PyBuffer_Release(&pixels);
        return NULL;
    }

    PySDL_Surface *pysdl_Surface = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == pysdl_Surface) {
        PyBuffer_Release(&pixels);
        return NULL;
    }

    pysdl_Surface->surface = SDL_CreateRGBSurfaceFrom(pixels.buf, w, h, d, pitch, rmask, gmask, bmask, amask);
    if(NULL == pysdl_Surface->surface) {
        Py_DECREF(pysdl_Surface);
        PyBuffer_Release(&pixels);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    // Keep the buffer alive for the life of the surface (SDL does not copy it).
    pysdl_Surface->pixels = pixels;
    return (PyObject *)pysdl_Surface;
}

static PyObject * PySDL_CreateRGBSurfaceWithFormat(PyObject *self, PyObject *args, PyObject *kwds) {
    int w = 0;
    int h = 0;
    int depth = 0;
    unsigned int format;

    static char *kwlist[] = {"size", "format", "depth", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "(ii)I|i", kwlist, &w, &h, &format, &depth)) {
        return NULL;
    }
    if(depth <= 0) {
        depth = SDL_BITSPERPIXEL(format);
    }

    PySDL_Surface *pysdl_Surface = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == pysdl_Surface) {
        return NULL;
    }

    pysdl_Surface->surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, depth, format);
    if(NULL == pysdl_Surface->surface) {
        Py_DECREF(pysdl_Surface);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return (PyObject *)pysdl_Surface;
}

static PyObject * PySDL_CreateRGBSurfaceWithFormatFrom(PyObject *self, PyObject *args, PyObject *kwds) {
    Py_buffer pixels;
    int w = 0;
    int h = 0;
    int depth = 0;
    int pitch = 0;
    unsigned int format;

    static char *kwlist[] = {"pixels", "size", "format", "depth", "pitch", NULL};
    // Writable: SDL draws into the buffer.
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "w*(ii)I|ii", kwlist,
        &pixels, &w, &h, &format, &depth, &pitch)) {
        return NULL;
    }
    if(depth <= 0) {
        depth = SDL_BITSPERPIXEL(format);
    }
    if(!_check_surface_pixels(&pixels, w, h, format, &pitch)) {
        PyBuffer_Release(&pixels);
        return NULL;
    }

    PySDL_Surface *pysdl_Surface = (PySDL_Surface *)PySDL_New(&PySDL_Surface_Type);
    if(NULL == pysdl_Surface) {
        PyBuffer_Release(&pixels);
        return NULL;
    }

    pysdl_Surface->surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels.buf, w, h, depth, pitch, format);
    if(NULL == pysdl_Surface->surface) {
        Py_DECREF(pysdl_Surface);
        PyBuffer_Release(&pixels);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    pysdl_Surface->pixels = pixels;
    return (PyObject *)pysdl_Surface;
}

static PyObject * PySDL_GetPixelFormatName(PyObject *self, PyObject *arg) {
    unsigned long format = PyLong_AsUnsignedLong(arg);
    if((unsigned long)-1 == format && PyErr_Occurred()) {
        return NULL;
    }
    return PyUnicode_FromString(SDL_GetPixelFormatName((Uint32)format));
}

static PyObject * PySDL_PixelFormatEnumToMasks(PyObject *self, PyObject *arg) {
    unsigned long format = PyLong_AsUnsignedLong(arg);
    if((unsigned long)-1 == format && PyErr_Occurred()) {
        return NULL;
    }

    int bpp = 0;
    Uint32 rmask, gmask, bmask, amask;
    if(SDL_FALSE == SDL_PixelFormatEnumToMasks((Uint32)format, &bpp, &rmask, &gmask, &bmask, &amask)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return Py_BuildValue("(iIIII)", bpp, rmask, gmask, bmask, amask);
}

static PyObject * PySDL_MasksToPixelFormatEnum(PyObject *self, PyObject *args) {
    int bpp;
    uint32_t rmask, gmask, bmask, amask;
    if(!PyArg_ParseTuple(args, "iIIII", &bpp, &rmask, &gmask, &bmask, &amask)) {
        return NULL;
    }
    return PyLong_FromUnsignedLong(SDL_MasksToPixelFormatEnum(bpp, rmask, gmask, bmask, amask));
}

// Pixel-buffer geometry for ConvertPixels / PremultiplyAlpha. A pitch of 0
// picks the tight default; returns the buffer size in bytes, or -1 with an
// exception set for an unsupported format.
static Py_ssize_t _pixels_size(Uint32 format, int w, int h, int *pitch) {
    if(SDL_ISPIXELFORMAT_FOURCC(format)) {
        switch(format) {
        case SDL_PIXELFORMAT_YV12:
        case SDL_PIXELFORMAT_IYUV:
        case SDL_PIXELFORMAT_NV12:
        case SDL_PIXELFORMAT_NV21:
            if(0 == *pitch) *pitch = w;
            // Y plane, then 2x2-subsampled chroma (two planes or one interleaved).
            return (Py_ssize_t)*pitch * h + 2 * (Py_ssize_t)((*pitch + 1) / 2) * ((h + 1) / 2);
        case SDL_PIXELFORMAT_YUY2:
        case SDL_PIXELFORMAT_UYVY:
        case SDL_PIXELFORMAT_YVYU:
            if(0 == *pitch) *pitch = ((w + 1) / 2) * 4;
            return (Py_ssize_t)*pitch * h;
        default:
            PyErr_SetString(PyExc_ValueError, "unsupported FOURCC pixel format");
            return -1;
        }
    }
    if(0 == SDL_BYTESPERPIXEL(format)) {
        PyErr_SetString(PyExc_ValueError, "unsupported pixel format");
        return -1;
    }
    if(0 == *pitch) *pitch = w * SDL_BYTESPERPIXEL(format);
    return (Py_ssize_t)*pitch * h;
}

typedef int (SDLCALL *_pixel_op)(int, int, Uint32, const void *, int, Uint32, void *, int);

// (size, src_format, src, dst_format, src_pitch=0, dst_pitch=0) -> bytes
static PyObject * _convert(PyObject *args, PyObject *kwds, _pixel_op op) {
    int w, h, src_pitch = 0, dst_pitch = 0;
    unsigned int src_format, dst_format;
    Py_buffer src;
    static char *kwlist[] = {"size", "src_format", "src", "dst_format", "src_pitch", "dst_pitch", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "(ii)Iy*I|ii", kwlist,
        &w, &h, &src_format, &src, &dst_format, &src_pitch, &dst_pitch)) {
        return NULL;
    }
    if(w <= 0 || h <= 0 || src_pitch < 0 || dst_pitch < 0) {
        PyBuffer_Release(&src);
        PyErr_SetString(PyExc_ValueError, "size must be positive and pitches non-negative");
        return NULL;
    }

    Py_ssize_t need = _pixels_size(src_format, w, h, &src_pitch);
    Py_ssize_t size = (need < 0) ? -1 : _pixels_size(dst_format, w, h, &dst_pitch);
    if(need < 0 || size < 0) {
        PyBuffer_Release(&src);
        return NULL;
    }
    if(src.len < need) {
        PyErr_Format(PyExc_ValueError, "src holds %zd bytes, needs %zd", src.len, need);
        PyBuffer_Release(&src);
        return NULL;
    }

    PyObject *dst = PyBytes_FromStringAndSize(NULL, size);
    if(NULL == dst) {
        PyBuffer_Release(&src);
        return NULL;
    }
    int rc = op(w, h, src_format, src.buf, src_pitch, dst_format, PyBytes_AS_STRING(dst), dst_pitch);
    PyBuffer_Release(&src);
    if(0 > rc) {
        Py_DECREF(dst);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return dst;
}

static PyObject * PySDL_ConvertPixels(PyObject *self, PyObject *args, PyObject *kwds) {
    return _convert(args, kwds, SDL_ConvertPixels);
}

#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_PremultiplyAlpha(PyObject *self, PyObject *args, PyObject *kwds) {
    return _convert(args, kwds, SDL_PremultiplyAlpha);
}
#endif

// CalculateGammaRamp(gamma) -> tuple of 256 ints, for Window.SetWindowGammaRamp
static PyObject * PySDL_CalculateGammaRamp(PyObject *self, PyObject *arg) {
    double gamma = PyFloat_AsDouble(arg);
    if(-1.0 == gamma && PyErr_Occurred()) {
        return NULL;
    }
    if(gamma < 0.0) {
        PyErr_SetString(PyExc_ValueError, "gamma must be >= 0");
        return NULL;
    }
    Uint16 ramp[256];
    SDL_CalculateGammaRamp((float)gamma, ramp);
    PyObject *tuple = PyTuple_New(256);
    if(NULL == tuple) {
        return NULL;
    }
    for(int idx = 0; idx < 256; ++idx) {
        PyObject *value = PyLong_FromLong(ramp[idx]);
        if(NULL == value) {
            Py_DECREF(tuple);
            return NULL;
        }
        PyTuple_SET_ITEM(tuple, idx, value);
    }
    return tuple;
}

#if SDL_VERSION_ATLEAST(2,0,8)
static PyObject * PySDL_SetYUVConversionMode(PyObject *self, PyObject *arg) {
    long mode = PyLong_AsLong(arg);
    if(-1 == mode && PyErr_Occurred()) {
        return NULL;
    }
    SDL_SetYUVConversionMode((SDL_YUV_CONVERSION_MODE)mode);
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetYUVConversionMode(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetYUVConversionMode());
}

static PyObject * PySDL_GetYUVConversionModeForResolution(PyObject *self, PyObject *args) {
    int w, h;
    if(!PyArg_ParseTuple(args, "ii", &w, &h)) {
        return NULL;
    }
    return PyLong_FromLong(SDL_GetYUVConversionModeForResolution(w, h));
}
#endif

static PyObject * PySDL_CreateSoftwareRenderer(PyObject *self, PyObject *arg) {
    if(!PyObject_TypeCheck(arg, &PySDL_Surface_Type)) {
        PyErr_SetString(PyExc_TypeError, "expected an SDL2.Surface");
        return NULL;
    }

    SDL_Surface *surface = ((PySDL_Surface *)arg)->surface;
    if(NULL == surface) {
        PyErr_SetString(pysdl_Error, "Surface is not initialised");
        return NULL;
    }

    PySDL_Renderer *pysdl_Renderer = (PySDL_Renderer *)PySDL_New(&PySDL_Renderer_Type);
    if(NULL == pysdl_Renderer) {
        return NULL;
    }

    pysdl_Renderer->renderer = SDL_CreateSoftwareRenderer(surface);
    if(NULL == pysdl_Renderer->renderer) {
        Py_DECREF(pysdl_Renderer);
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    // SDL draws straight into the surface: it must outlive the renderer
    // (PySDL_RendererSurfaceGone covers SDL freeing it first).
    pysdl_Renderer->surface = Py_NewRef(arg);

    return (PyObject *)pysdl_Renderer;
}

static PyObject * PySDL_ComposeCustomBlendMode(PyObject *self, PyObject *args) {
    int srcColor, dstColor, colorOp, srcAlpha, dstAlpha, alphaOp;

    if(!PyArg_ParseTuple(args, "iiiiii",
        &srcColor, &dstColor, &colorOp, &srcAlpha, &dstAlpha, &alphaOp)) {
        return NULL;
    }

    SDL_BlendMode mode = SDL_ComposeCustomBlendMode(
        (SDL_BlendFactor)srcColor, (SDL_BlendFactor)dstColor, (SDL_BlendOperation)colorOp,
        (SDL_BlendFactor)srcAlpha, (SDL_BlendFactor)dstAlpha, (SDL_BlendOperation)alphaOp);

    return PyLong_FromLong(mode);
}

static PyObject * PySDL_GetCPUCount(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetCPUCount());
}

static PyObject * PySDL_GetCPUCacheLineSize(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetCPUCacheLineSize());
}

static PyObject * PySDL_Has3DNow(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_Has3DNow() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasAVX(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasAVX() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasAVX2(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasAVX2() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasAltiVec(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasAltiVec() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasMMX(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasMMX() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasSSE(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasSSE() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasSSE2(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasSSE2() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasSSE3(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasSSE3() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasSSE41(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasSSE41() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasSSE42(PyObject *self, PyObject *ign) {
    PyObject *hasFeature = SDL_HasSSE42() ? Py_True : Py_False;
    Py_INCREF(hasFeature);
    return hasFeature;
}

static PyObject * PySDL_HasAVX512F(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasAVX512F());
}

static PyObject * PySDL_HasNEON(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasNEON());
}

#if SDL_VERSION_ATLEAST(2,0,12)
static PyObject * PySDL_HasARMSIMD(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasARMSIMD());
}
#endif

#if SDL_VERSION_ATLEAST(2,24,0)
static PyObject * PySDL_HasLSX(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasLSX());
}

static PyObject * PySDL_HasLASX(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasLASX());
}
#endif

static PyObject * PySDL_HasRDTSC(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasRDTSC());
}

#if SDL_VERSION_ATLEAST(2,0,14)
// Same message as GetError, copied into a caller buffer (thread-safe in C;
// kept for completeness).
static PyObject * PySDL_GetErrorMsg(PyObject *self, PyObject *ign) {
    char buffer[1024];
    return PyUnicode_FromString(SDL_GetErrorMsg(buffer, sizeof(buffer)));
}
#endif

static PyObject * PySDL_GetSystemRAM(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GetSystemRAM());
}

#if SDL_VERSION_ATLEAST(2,0,10)
static PyObject * PySDL_SIMDGetAlignment(PyObject *self, PyObject *ign) {
    return PyLong_FromSize_t(SDL_SIMDGetAlignment());
}
#endif

static PyObject * PySDL_GetPowerInfo(PyObject *self, PyObject *ign) {
    int seconds = -1;
    int percent = -1;
    SDL_PowerState state = SDL_GetPowerInfo(&seconds, &percent);
    return Py_BuildValue("(iii)", state, seconds, percent);
}

static PyObject * PySDL_GetNumVideoDisplays(PyObject *self, PyObject *ign) {
    int displays = SDL_GetNumVideoDisplays();

    if(0 > displays) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return PyLong_FromLong(displays);
}

static PyObject * PySDL_GetDisplayMode(PyObject *self, PyObject *args) {
    int display;
    int mode = 0;
    SDL_DisplayMode dm;

    if(!PyArg_ParseTuple(args, "i|i", &display, &mode)) {
        return NULL;
    }
    if(0 > SDL_GetDisplayMode(display, mode, &dm)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return Py_BuildValue("(iiii)", dm.format, dm.w, dm.h, dm.refresh_rate);
}

static PyObject * PySDL_GetDesktopDisplayMode(PyObject *self, PyObject *args) {
    long display = PyLong_AsLong(args);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    SDL_DisplayMode dm;

    if(0 > SDL_GetDesktopDisplayMode((int)display, &dm)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return Py_BuildValue("(iiii)", dm.format, dm.w, dm.h, dm.refresh_rate);
}

static PyObject * PySDL_GetCurrentDisplayMode(PyObject *self, PyObject *args) {
    long display = PyLong_AsLong(args);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    SDL_DisplayMode dm;

    if(0 > SDL_GetCurrentDisplayMode((int)display, &dm)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return Py_BuildValue("(iiii)", dm.format, dm.w, dm.h, dm.refresh_rate);
}

static PyObject * PySDL_GetDisplayBounds(PyObject *self, PyObject *args) {
    long display = PyLong_AsLong(args);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    SDL_Rect rect;

    if(0 > SDL_GetDisplayBounds((int)display, &rect)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return Py_BuildValue("(iiii)", rect.x, rect.y, rect.w, rect.h);
}

static PyObject * PySDL_GetDisplayDPI(PyObject *self, PyObject *args) {
    long display = PyLong_AsLong(args);
    if(-1 == display && PyErr_Occurred()) {
        return NULL;
    }
    float ddpi = 0;
    float hdpi = 0;
    float vdpi = 0;

    if(0 > SDL_GetDisplayDPI((int)display, &ddpi, &hdpi, &vdpi)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return Py_BuildValue("(fff)", ddpi, hdpi, vdpi);
}

static PyObject * PySDL_GL_SetAttribute(PyObject *self, PyObject *args) {
    int attrib;
    int value;

    if(!PyArg_ParseTuple(args, "ii", &attrib, &value)) {
        return NULL;
    }

    if(0 > SDL_GL_SetAttribute(attrib, value)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_GL_GetAttribute(PyObject *self, PyObject *arg) {
    long attribute = PyLong_AsLong(arg);
    if(-1 == attribute && PyErr_Occurred()) {
        return NULL;
    }
    int value = 0;

    if(0 > SDL_GL_GetAttribute((SDL_GLattr)attribute, &value)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    return PyLong_FromLong(value);
}

static PyObject * PySDL_GL_ResetAttributes(PyObject *self, PyObject *ign) {
    SDL_GL_ResetAttributes();
    Py_RETURN_NONE;
}

static PyObject * PySDL_GL_ExtensionSupported(PyObject *self, PyObject *arg) {
    char *extension = PyBytes_AsString(arg);
    if(NULL == extension) {
        return NULL;
    }

    SDL_bool isSupported = SDL_GL_ExtensionSupported(extension);
    if(isSupported == SDL_TRUE) {
        Py_RETURN_TRUE;
    } else {
        Py_RETURN_FALSE;
    }
}

static PyObject * PySDL_GL_SetSwapInterval(PyObject *self, PyObject *arg) {
    long value = PyLong_AsLong(arg);
    if(-1 == value && PyErr_Occurred()) {  // -1 itself is valid (adaptive vsync)
        return NULL;
    }

    if(0 > SDL_GL_SetSwapInterval((int)value)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    Py_RETURN_NONE;
}

static PyObject * PySDL_GL_GetSwapInterval(PyObject *self, PyObject *ign) {
    return PyLong_FromLong(SDL_GL_GetSwapInterval());
}

static PyObject * PySDL_GetNumRenderDrivers(PyObject *self, PyObject *args) {
    return PyLong_FromLong(SDL_GetNumRenderDrivers());
}

static PyObject * PySDL_GetRenderDriverInfo(PyObject *self, PyObject *args) {
    SDL_RendererInfo ri;
    PyObject *list;
    PyObject *ret;

    long index = PyLong_AsLong(args);
    if(-1 == index && PyErr_Occurred()) {
        return NULL;
    }
    if(0 > SDL_GetRenderDriverInfo((int)index, &ri)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }

    list = PyList_New(ri.num_texture_formats);
    if(NULL == list) {
        return NULL;
    }
    for(uint32_t idx = 0; idx < ri.num_texture_formats; ++idx) {
        PyObject *format = PyLong_FromUnsignedLong(ri.texture_formats[idx]);
        if(NULL == format) {
            Py_DECREF(list);
            return NULL;
        }
        PyList_SET_ITEM(list, idx, format);
    }

    ret = Py_BuildValue("(sIOii)", ri.name, ri.flags, list, ri.max_texture_width, ri.max_texture_height);

    Py_DECREF(list);

    return ret;
}

static PyObject * PySDL_GetNumAudioDevices(PyObject *self, PyObject *args) {
    int isCapture = 0;
    if(!PyArg_ParseTuple(args, "|p", &isCapture)) {
        return NULL;
    }

    return PyLong_FromLong(SDL_GetNumAudioDevices(isCapture));
}

static PyObject * PySDL_GetAudioDeviceName(PyObject *self, PyObject *args) {
    int idx;
    int isCapture = 0;

    if(!PyArg_ParseTuple(args, "i|p", &idx, &isCapture)) {
        return NULL;
    }

    const char *name = SDL_GetAudioDeviceName(idx, isCapture);
    if(NULL == name) {  // bad index, or audio not initialised
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    return PyUnicode_FromString(name);
}

static PyObject * PySDL_Delay(PyObject *self, PyObject *arg) {
    long ms = PyLong_AsLong(arg);
    if(-1 == ms && PyErr_Occurred()) {
        return NULL;
    }
    Py_BEGIN_ALLOW_THREADS
        SDL_Delay((Uint32)ms);
    Py_END_ALLOW_THREADS
    Py_RETURN_NONE;
}

#if SDL_VERSION_ATLEAST(2,0,18)
static PyObject * PySDL_GetTicks64(PyObject *self, PyObject *ign) {
    return PyLong_FromUnsignedLongLong(SDL_GetTicks64());
}
#endif

static PyObject * PySDL_GetPerformanceCounter(PyObject *self, PyObject *ign) {
    return PyLong_FromUnsignedLongLong(SDL_GetPerformanceCounter());
}

static PyObject * PySDL_GetPerformanceFrequency(PyObject *self, PyObject *ign) {
    return PyLong_FromUnsignedLongLong(SDL_GetPerformanceFrequency());
}

static PyObject * PySDL_GetVersion(PyObject *self, PyObject *ign) {
    SDL_version linked;
    SDL_GetVersion(&linked);
    return Py_BuildValue("(iii)", linked.major, linked.minor, linked.patch);
}

static PyObject * PySDL_GetRevision(PyObject *self, PyObject *ign) {
    return PyUnicode_FromString(SDL_GetRevision());
}

static PyObject * PySDL_SetError(PyObject *self, PyObject *arg) {
    const char *msg = PyUnicode_AsUTF8(arg);
    if(NULL == msg) {
        return NULL;
    }
    SDL_SetError("%s", msg);
    Py_RETURN_NONE;
}

static PyObject * PySDL_ClearError(PyObject *self, PyObject *ign) {
    SDL_ClearError();
    Py_RETURN_NONE;
}

static PyObject * PySDL_GetBasePath(PyObject *self, PyObject *ign) {
    char *path = SDL_GetBasePath();
    if(NULL == path) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    PyObject *result = PyUnicode_FromString(path);
    SDL_free(path);
    return result;
}

static PyObject * PySDL_GetPrefPath(PyObject *self, PyObject *args) {
    const char *org;
    const char *app;
    if(!PyArg_ParseTuple(args, "ss", &org, &app)) {
        return NULL;
    }
    char *path = SDL_GetPrefPath(org, app);
    if(NULL == path) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    PyObject *result = PyUnicode_FromString(path);
    SDL_free(path);
    return result;
}

static PyObject * PySDL_EnableScreenSaver(PyObject *self, PyObject *ign) {
    SDL_EnableScreenSaver();
    Py_RETURN_NONE;
}

static PyObject * PySDL_DisableScreenSaver(PyObject *self, PyObject *ign) {
    SDL_DisableScreenSaver();
    Py_RETURN_NONE;
}

static PyObject * PySDL_IsScreenSaverEnabled(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_IsScreenSaverEnabled());
}

static PyObject * PySDL_GetClipboardText(PyObject *self, PyObject *ign) {
    char *text = SDL_GetClipboardText();
    PyObject *result = PyUnicode_FromString(text ? text : "");
    SDL_free(text);
    return result;
}

static PyObject * PySDL_SetClipboardText(PyObject *self, PyObject *arg) {
    const char *text = PyUnicode_AsUTF8(arg);
    if(NULL == text) {
        return NULL;
    }
    if(0 != SDL_SetClipboardText(text)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_HasClipboardText(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasClipboardText());
}

#if SDL_VERSION_ATLEAST(2,26,0)
// The X11 / Wayland primary selection (middle-click paste); "" where unsupported.
static PyObject * PySDL_GetPrimarySelectionText(PyObject *self, PyObject *ign) {
    char *text = SDL_GetPrimarySelectionText();
    PyObject *result = PyUnicode_FromString(text ? text : "");
    SDL_free(text);
    return result;
}

static PyObject * PySDL_SetPrimarySelectionText(PyObject *self, PyObject *arg) {
    const char *text = PyUnicode_AsUTF8(arg);
    if(NULL == text) {
        return NULL;
    }
    if(0 != SDL_SetPrimarySelectionText(text)) {
        PyErr_SetString(pysdl_Error, SDL_GetError());
        return NULL;
    }
    Py_RETURN_NONE;
}

static PyObject * PySDL_HasPrimarySelectionText(PyObject *self, PyObject *ign) {
    return PyBool_FromLong(SDL_HasPrimarySelectionText());
}
#endif
