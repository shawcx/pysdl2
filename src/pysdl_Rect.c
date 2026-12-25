#include "pysdl.h"

// Pure geometry helpers over the same tuple/list rects and points the rest of
// the binding accepts. Registered via PyModule_AddFunctions.

//=========================================================
// integer rects / points
//=========================================================

static PyObject * PySDL_HasIntersection(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_Rect a, b;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToRect(a_py, &a) || !PyToRect(b_py, &b)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_HasIntersection(&a, &b));
}

static PyObject * PySDL_IntersectRect(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_Rect a, b, result;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToRect(a_py, &a) || !PyToRect(b_py, &b)) {
        return NULL;
    }
    if(SDL_FALSE == SDL_IntersectRect(&a, &b, &result)) {
        Py_RETURN_NONE;
    }
    return RectToPy(&result);
}

static PyObject * PySDL_UnionRect(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_Rect a, b, result;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToRect(a_py, &a) || !PyToRect(b_py, &b)) {
        return NULL;
    }
    SDL_UnionRect(&a, &b, &result);
    return RectToPy(&result);
}

static PyObject * PySDL_EnclosePoints(PyObject *self, PyObject *args) {
    PyObject *points_py;
    PyObject *clip_py = Py_None;
    if(!PyArg_ParseTuple(args, "O|O", &points_py, &clip_py)) {
        return NULL;
    }

    SDL_Rect clip;
    SDL_Rect *clipp = NULL;
    if(clip_py != Py_None) {
        if(!PyToRect(clip_py, &clip)) {
            return NULL;
        }
        clipp = &clip;
    }

    PyObject *fast = PySequence_Fast(points_py, "expected a list of (x, y) points");
    if(NULL == fast) {
        return NULL;
    }
    Py_ssize_t n = PySequence_Fast_GET_SIZE(fast);
    SDL_Point *points = PyMem_New(SDL_Point, n > 0 ? n : 1);
    if(NULL == points) {
        Py_DECREF(fast);
        return PyErr_NoMemory();
    }
    for(Py_ssize_t idx = 0; idx < n; ++idx) {
        if(!PyToPoint(PySequence_Fast_GET_ITEM(fast, idx), &points[idx])) {
            PyMem_Free(points);
            Py_DECREF(fast);
            return NULL;
        }
    }
    Py_DECREF(fast);

    SDL_Rect result;
    SDL_bool ok = SDL_EnclosePoints(points, (int)n, clipp, &result);
    PyMem_Free(points);
    if(SDL_FALSE == ok) {
        Py_RETURN_NONE;
    }
    return RectToPy(&result);
}

static PyObject * PySDL_IntersectRectAndLine(PyObject *self, PyObject *args) {
    PyObject *rect_py, *line_py;
    SDL_Rect rect;
    int x1, y1, x2, y2;
    if(!PyArg_ParseTuple(args, "OO", &rect_py, &line_py) || !PyToRect(rect_py, &rect)) {
        return NULL;
    }
    // PyArg_ParseTuple needs a real tuple (a list would raise SystemError).
    PyObject *line = PySequence_Tuple(line_py);
    if(NULL == line) {
        return NULL;
    }
    int ok = PyArg_ParseTuple(line, "iiii", &x1, &y1, &x2, &y2);
    Py_DECREF(line);
    if(!ok) {
        return NULL;
    }
    if(SDL_FALSE == SDL_IntersectRectAndLine(&rect, &x1, &y1, &x2, &y2)) {
        Py_RETURN_NONE;
    }
    return Py_BuildValue("(iiii)", x1, y1, x2, y2);
}

static PyObject * PySDL_PointInRect(PyObject *self, PyObject *args) {
    PyObject *point_py, *rect_py;
    SDL_Point point;
    SDL_Rect rect;
    if(!PyArg_ParseTuple(args, "OO", &point_py, &rect_py)
        || !PyToPoint(point_py, &point) || !PyToRect(rect_py, &rect)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_PointInRect(&point, &rect));
}

static PyObject * PySDL_RectEmpty(PyObject *self, PyObject *arg) {
    SDL_Rect rect;
    if(!PyToRect(arg, &rect)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_RectEmpty(&rect));
}

static PyObject * PySDL_RectEquals(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_Rect a, b;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToRect(a_py, &a) || !PyToRect(b_py, &b)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_RectEquals(&a, &b));
}

//=========================================================
// float rects / points (SDL >= 2.0.22)
//=========================================================

#if SDL_VERSION_ATLEAST(2,0,22)
static PyObject * _frect_to_py(const SDL_FRect *rect) {
    return Py_BuildValue("(ffff)", rect->x, rect->y, rect->w, rect->h);
}

static PyObject * PySDL_HasIntersectionF(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_FRect a, b;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToFRect(a_py, &a) || !PyToFRect(b_py, &b)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_HasIntersectionF(&a, &b));
}

static PyObject * PySDL_IntersectFRect(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_FRect a, b, result;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToFRect(a_py, &a) || !PyToFRect(b_py, &b)) {
        return NULL;
    }
    if(SDL_FALSE == SDL_IntersectFRect(&a, &b, &result)) {
        Py_RETURN_NONE;
    }
    return _frect_to_py(&result);
}

static PyObject * PySDL_UnionFRect(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_FRect a, b, result;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToFRect(a_py, &a) || !PyToFRect(b_py, &b)) {
        return NULL;
    }
    SDL_UnionFRect(&a, &b, &result);
    return _frect_to_py(&result);
}

static PyObject * PySDL_PointInFRect(PyObject *self, PyObject *args) {
    PyObject *point_py, *rect_py;
    SDL_FPoint point;
    SDL_FRect rect;
    if(!PyArg_ParseTuple(args, "OO", &point_py, &rect_py)
        || !PyToFPoint(point_py, &point) || !PyToFRect(rect_py, &rect)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_PointInFRect(&point, &rect));
}

static PyObject * PySDL_FRectEmpty(PyObject *self, PyObject *arg) {
    SDL_FRect rect;
    if(!PyToFRect(arg, &rect)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_FRectEmpty(&rect));
}

static PyObject * PySDL_FRectEquals(PyObject *self, PyObject *args) {
    PyObject *a_py, *b_py;
    SDL_FRect a, b;
    if(!PyArg_ParseTuple(args, "OO", &a_py, &b_py)
        || !PyToFRect(a_py, &a) || !PyToFRect(b_py, &b)) {
        return NULL;
    }
    return PyBool_FromLong(SDL_FRectEquals(&a, &b));
}

// EncloseFPoints(points, clip=None) -> smallest float rect holding the points
// (only those inside clip, if given), or None if none qualify.
static PyObject * PySDL_EncloseFPoints(PyObject *self, PyObject *args) {
    PyObject *points_py;
    PyObject *clip_py = Py_None;
    if(!PyArg_ParseTuple(args, "O|O", &points_py, &clip_py)) {
        return NULL;
    }

    SDL_FRect clip;
    SDL_FRect *clipp = NULL;
    if(clip_py != Py_None) {
        if(!PyToFRect(clip_py, &clip)) {
            return NULL;
        }
        clipp = &clip;
    }

    PyObject *fast = PySequence_Fast(points_py, "expected a list of (x, y) points");
    if(NULL == fast) {
        return NULL;
    }
    Py_ssize_t n = PySequence_Fast_GET_SIZE(fast);
    SDL_FPoint *points = PyMem_New(SDL_FPoint, n > 0 ? n : 1);
    if(NULL == points) {
        Py_DECREF(fast);
        return PyErr_NoMemory();
    }
    for(Py_ssize_t idx = 0; idx < n; ++idx) {
        if(!PyToFPoint(PySequence_Fast_GET_ITEM(fast, idx), &points[idx])) {
            PyMem_Free(points);
            Py_DECREF(fast);
            return NULL;
        }
    }
    Py_DECREF(fast);

    SDL_FRect result;
    SDL_bool ok = SDL_EncloseFPoints(points, (int)n, clipp, &result);
    PyMem_Free(points);
    if(SDL_FALSE == ok) {
        Py_RETURN_NONE;
    }
    return _frect_to_py(&result);
}

// IntersectFRectAndLine(frect, (x1, y1, x2, y2)) -> clipped line or None
static PyObject * PySDL_IntersectFRectAndLine(PyObject *self, PyObject *args) {
    PyObject *rect_py, *line_py;
    SDL_FRect rect;
    float x1, y1, x2, y2;
    if(!PyArg_ParseTuple(args, "OO", &rect_py, &line_py) || !PyToFRect(rect_py, &rect)) {
        return NULL;
    }
    PyObject *line = PySequence_Tuple(line_py);
    if(NULL == line) {
        return NULL;
    }
    int ok = PyArg_ParseTuple(line, "ffff", &x1, &y1, &x2, &y2);
    Py_DECREF(line);
    if(!ok) {
        return NULL;
    }
    if(SDL_FALSE == SDL_IntersectFRectAndLine(&rect, &x1, &y1, &x2, &y2)) {
        Py_RETURN_NONE;
    }
    return Py_BuildValue("(ffff)", x1, y1, x2, y2);
}
#endif

PyMethodDef pysdl_rect_methods[] = {
    { "HasIntersection",      PySDL_HasIntersection,      METH_VARARGS,
      "HasIntersection($module, a, b, /)\n--\n\n"
      "Return True if rects a and b overlap.\n"
      "\n"
      "Rects are (x, y, w, h); a 2-item (x, y) rect is empty." },
    { "IntersectRect",        PySDL_IntersectRect,        METH_VARARGS,
      "IntersectRect($module, a, b, /)\n--\n\n"
      "Return the overlap of rects a and b as (x, y, w, h), or None." },
    { "UnionRect",            PySDL_UnionRect,            METH_VARARGS,
      "UnionRect($module, a, b, /)\n--\n\n"
      "Return the smallest rect (x, y, w, h) containing rects a and b." },
    { "EnclosePoints",        PySDL_EnclosePoints,        METH_VARARGS,
      "EnclosePoints($module, points, clip=None, /)\n--\n\n"
      "Return the smallest rect (x, y, w, h) holding the points, or None.\n"
      "\n"
      "points is a sequence of (x, y). With a clip rect only the points\n"
      "inside it count; None is returned when no point qualifies." },
    { "IntersectRectAndLine", PySDL_IntersectRectAndLine, METH_VARARGS,
      "IntersectRectAndLine($module, rect, line, /)\n--\n\n"
      "Clip a line to rect and return it as (x1, y1, x2, y2), or None.\n"
      "\n"
      "line is any sequence (x1, y1, x2, y2) of ints. None means the line\n"
      "misses rect." },
    { "PointInRect",          PySDL_PointInRect,          METH_VARARGS,
      "PointInRect($module, point, rect, /)\n--\n\n"
      "Return True if point (x, y) lies inside rect (x, y, w, h)." },
    { "RectEmpty",            PySDL_RectEmpty,            METH_O,
      "RectEmpty($module, rect, /)\n--\n\n"
      "Return True if rect has no area (w <= 0 or h <= 0).\n"
      "\n"
      "A 2-item (x, y) rect is empty." },
    { "RectEquals",           PySDL_RectEquals,           METH_VARARGS,
      "RectEquals($module, a, b, /)\n--\n\n"
      "Return True if rects a and b are identical." },
#if SDL_VERSION_ATLEAST(2,0,22)
    { "HasIntersectionF",     PySDL_HasIntersectionF,     METH_VARARGS,
      "HasIntersectionF($module, a, b, /)\n--\n\n"
      "Return True if float rects a and b overlap.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "IntersectFRect",       PySDL_IntersectFRect,       METH_VARARGS,
      "IntersectFRect($module, a, b, /)\n--\n\n"
      "Return the overlap of float rects a and b as (x, y, w, h), or None.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "UnionFRect",           PySDL_UnionFRect,           METH_VARARGS,
      "UnionFRect($module, a, b, /)\n--\n\n"
      "Return the smallest float rect containing float rects a and b.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "PointInFRect",         PySDL_PointInFRect,         METH_VARARGS,
      "PointInFRect($module, point, rect, /)\n--\n\n"
      "Return True if float point (x, y) lies inside float rect rect.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "FRectEmpty",           PySDL_FRectEmpty,           METH_O,
      "FRectEmpty($module, rect, /)\n--\n\n"
      "Return True if float rect rect has no area (w <= 0 or h <= 0).\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "FRectEquals",          PySDL_FRectEquals,          METH_VARARGS,
      "FRectEquals($module, a, b, /)\n--\n\n"
      "Return True if float rects a and b are equal within float epsilon.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "EncloseFPoints",       PySDL_EncloseFPoints,       METH_VARARGS,
      "EncloseFPoints($module, points, clip=None, /)\n--\n\n"
      "Return the smallest float rect holding the points, or None.\n"
      "\n"
      "points is a sequence of (x, y). With a clip rect only the points\n"
      "inside it count; None is returned when no point qualifies.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
    { "IntersectFRectAndLine", PySDL_IntersectFRectAndLine, METH_VARARGS,
      "IntersectFRectAndLine($module, rect, line, /)\n--\n\n"
      "Clip a line to float rect and return (x1, y1, x2, y2), or None.\n"
      "\n"
      "line is any sequence (x1, y1, x2, y2). None means the line misses\n"
      "rect.\n"
      "\n"
      "Requires SDL >= 2.0.22." },
#endif
    { NULL }
};
