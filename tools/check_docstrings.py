#!/usr/bin/env python3
'''Check the docstrings in src/*.c against the C code they document.

Every PyMethodDef entry, every type's tp_doc and every PyGetSetDef entry must
carry a docstring. Method and function docstrings, and the tp_doc of a type
with a tp_init, start with a signature in CPython's __text_signature__ form,
which inspect.signature() and help() read:

    "Name($self, a, b=0, /)\\n--\\n\\nSummary line.\\n..."     (method)
    "Name($module, path, /)\\n--\\n\\nSummary line.\\n..."     (module function)
    "Window(title=None, ...)\\n--\\n\\nSummary line.\\n..."    (type: __init__ args)

A docstring may instead start with a prose call form ("Name(a[, b])") and
no "--" line when an optional argument has no default a caller could pass;
such entries are listed as unverified. A type that is not constructed from
Python documents itself in prose.

The signature is checked against how the C function takes its arguments:
METH_NOARGS takes none, METH_O exactly one positional-only argument, and a
METH_VARARGS function's PyArg_ParseTuple / PyArg_ParseTupleAndKeywords format
string (and kwlist) fix the count, which are optional ('|'), keyword-only
('$'), positional-only (no keyword name) and the keyword names. A function that
unpacks `args` by hand cannot be checked and is listed as unverified.

An entry inside `#if <LIB>_VERSION_ATLEAST(x, y, z)` in its method table must
end its docstring with a line `Requires <lib> >= x.y.z.` (lib: SDL, SDL_image,
SDL_ttf, SDL_mixer), and no other entry may have one.

    tools/check_docstrings.py [-v] [src/file.c ...]

-v also prints the argument layout read from the C code for every entry: a
starting point when writing a signature.
'''

import argparse
import ast
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

LIBS = {
    'SDL_VERSION_ATLEAST':       'SDL',
    'SDL_IMAGE_VERSION_ATLEAST': 'SDL_image',
    'SDL_TTF_VERSION_ATLEAST':   'SDL_ttf',
    'SDL_MIXER_VERSION_ATLEAST': 'SDL_mixer',
}
REQUIRES_RE = re.compile(r'^Requires (SDL(?:_image|_ttf|_mixer)?) >= (\d+\.\d+\.\d+)\.$', re.M)


# --- lexing helpers ----------------------------------------------------------

def strip_comments(text):
    '''Blank out comments, keeping string / char literals and line numbers.'''
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c in '"\'':
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i))
            i = j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return ''.join(out)


def skip_literal(text, i):
    '''text[i] opens a string or char literal: return the index past it.'''
    q = text[i]
    j = i + 1
    while text[j] != q:
        j += 2 if text[j] == '\\' else 1
    return j + 1


def match_close(text, i):
    '''text[i] is an opening bracket: return the index of its partner.'''
    pairs = {'(': ')', '{': '}', '[': ']'}
    stack = [pairs[text[i]]]
    j = i + 1
    while stack:
        c = text[j]
        if c in '"\'':
            j = skip_literal(text, j)
            continue
        if c in pairs:
            stack.append(pairs[c])
        elif c == stack[-1]:
            stack.pop()
        j += 1
    return j - 1


def split_top(text, sep=','):
    '''Split on `sep` outside brackets and literals.'''
    parts, depth, start, i = [], 0, 0, 0
    while i < len(text):
        c = text[i]
        if c in '"\'':
            i = skip_literal(text, i)
            continue
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        elif c == sep and depth == 0:
            parts.append(text[start:i])
            start = i + 1
        i += 1
    parts.append(text[start:])
    return [p.strip() for p in parts]


def c_string(expr):
    '''The value of a C string-literal expression (adjacent literals joined),
    or None if `expr` is not one.'''
    expr = expr.strip()
    if not expr.startswith('"'):
        return None
    pieces, i = [], 0
    while i < len(expr):
        if expr[i].isspace():
            i += 1
            continue
        if expr[i] != '"':
            return None
        j = skip_literal(expr, i)
        pieces.append(expr[i + 1:j - 1])
        i = j
    raw = ''.join(pieces)
    esc = {'n': '\n', 't': '\t', '"': '"', '\\': '\\', "'": "'", '0': '\0'}
    out, i = [], 0
    while i < len(raw):
        if raw[i] == '\\' and i + 1 < len(raw):
            out.append(esc.get(raw[i + 1], '\\' + raw[i + 1]))
            i += 2
        else:
            out.append(raw[i])
            i += 1
    return ''.join(out)


# --- macros ------------------------------------------------------------------

def macro_defs(text):
    '''Function-like #defines: name -> (params, body).'''
    defs = {}
    for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)\(([^)]*)\)((?:[^\n]*\\\n)*[^\n]*)',
                         text, re.M):
        params = [p.strip() for p in m.group(2).split(',') if p.strip()]
        defs[m.group(1)] = (params, m.group(3).replace('\\\n', ' '))
    return defs


def expand(defs, name, args):
    params, body = defs[name]
    sub = dict(zip(params, args))
    body = re.sub(r'(?<!#)#(?!#)\s*(\w+)', lambda m: '"%s"' % sub[m.group(1)]
                  if m.group(1) in sub else m.group(0), body)
    # Like cpp, leave string literals alone (stringized args are literals now).
    body = re.sub(r'"(?:[^"\\]|\\.)*"|\b\w+\b',
                  lambda m: m.group(0) if m.group(0)[0] == '"' else sub.get(m.group(0), m.group(0)),
                  body)
    return re.sub(r'\s*##\s*', '', body)


def macro_expansions(text, defs):
    '''Expand every top-level invocation of a function-like macro (enough to
    see the functions that macros like FONT_GET_INT stamp out).'''
    out = []
    for name in defs:
        for m in re.finditer(r'^[ \t]*%s[ \t]*\(' % re.escape(name), text, re.M):
            open_ = m.end() - 1
            close = match_close(text, open_)
            out.append(expand(defs, name, split_top(text[open_ + 1:close])))
    return '\n'.join(out)


# --- the C side --------------------------------------------------------------

def find_function(code, func):
    '''(params, body) of the definition of `func` in `code`, or None.'''
    for m in re.finditer(r'\b%s\s*\(' % re.escape(func), code):
        open_ = m.end() - 1
        close = match_close(code, open_)
        rest = code[close + 1:].lstrip()
        if rest.startswith('{'):
            start = close + 1 + (len(code[close + 1:]) - len(rest))
            end = match_close(code, start)
            params = split_top(code[open_ + 1:close])
            return params, code[start + 1:end]
    return None


def param_name(decl):
    m = re.search(r'(\w+)\s*$', decl)
    return m.group(1) if m else None


def parse_format(fmt):
    '''[(optional, kwonly)] per Python-level argument of a PyArg format.'''
    units, optional, kwonly, i = [], False, False, 0
    while i < len(fmt):
        c = fmt[i]
        if c in ':;':
            break
        if c == '|':
            optional = True
        elif c == '$':
            kwonly = True
        elif c == '(':
            depth = 1
            while depth:
                i += 1
                depth += {'(': 1, ')': -1}.get(fmt[i], 0)
            units.append((optional, kwonly))
        elif not c.isspace():
            if c == 'e':
                i += 1                       # es / et
            while i + 1 < len(fmt) and fmt[i + 1] in '#*!&':
                i += 1
            units.append((optional, kwonly))
        i += 1
    return units


def kwlist_names(code, body, var):
    for scope in (body, code):
        m = re.search(r'\*\s*%s\s*\[\s*\]\s*=\s*\{' % re.escape(var), scope)
        if m:
            open_ = m.end() - 1
            items = split_top(scope[open_ + 1:match_close(scope, open_)])
            return [c_string(x) for x in items if x and x != 'NULL']
    return None


def c_layout(code, func, flags, args_index=1, depth=0):
    '''What the C code accepts: a list of (name, optional, kwonly, posonly)
    per argument, or a string explaining why it can't be read. A function that
    hands `args` to a helper (`_blit_args(args, kwds, ...)`) is followed into
    the helper.'''
    if 'METH_NOARGS' in flags:
        return []
    if 'METH_O' in flags:
        return [(None, False, False, True)]
    found = find_function(code, func)
    if found is None:
        return 'function definition not found'
    params, body = found
    if len(params) <= args_index:
        return 'unexpected parameter list'
    args = param_name(params[args_index])
    calls = []
    for m in re.finditer(r'\bPyArg_(ParseTupleAndKeywords|ParseTuple|UnpackTuple)\s*\(', body):
        open_ = m.end() - 1
        call_args = split_top(body[open_ + 1:match_close(body, open_)])
        if call_args and call_args[0] == args:
            calls.append((m.group(1), call_args))
    if not calls and depth < 3:
        helpers = []
        for m in re.finditer(r'\b(\w+)\s*\(', body):
            if m.group(1).startswith('PyArg_') or m.group(1) in ('if', 'while', 'return', 'sizeof'):
                continue
            call_args = split_top(body[m.end():match_close(body, m.end() - 1)])
            if args in call_args:
                helpers.append((m.group(1), call_args.index(args)))
        if len(helpers) == 1:
            return c_layout(code, helpers[0][0], flags, helpers[0][1], depth + 1)
    if len(calls) != 1:
        return ('parses `%s` by hand' % args) if not calls else 'parses `%s` more than once' % args
    kind, call_args = calls[0]
    if kind == 'UnpackTuple':
        lo, hi = int(call_args[2]), int(call_args[3])
        return [(None, i >= lo, False, True) for i in range(hi)]
    if kind == 'ParseTuple':
        fmt = c_string(call_args[1])
        if fmt is None:
            return 'format is not a string literal'
        return [(None, opt, kw, True) for opt, kw in parse_format(fmt)]
    fmt = c_string(call_args[2])
    names = kwlist_names(code, body, call_args[3].lstrip('(char **)').strip())
    if fmt is None or names is None:
        return 'format or kwlist not found'
    units = parse_format(fmt)
    if len(units) != len(names):
        return 'format has %d arguments, kwlist %d' % (len(units), len(names))
    return [(nm or None, opt, kw, not nm) for nm, (opt, kw) in zip(names, units)]


def describe(layout):
    parts, opt_seen, kw_seen = [], False, False
    for i, (name, opt, kw, pos) in enumerate(layout):
        if kw and not kw_seen:
            parts.append('*')
            kw_seen = True
        label = name or 'arg%d' % (i + 1)
        if opt and not opt_seen:
            label = '[' + label
            opt_seen = True
        parts.append(label)
    s = ', '.join(parts) + (']' if opt_seen else '')
    if layout and layout[-1][3]:
        s += ' (positional-only)' if all(p for *_, p in layout) else ''
    return '(' + s + ')'


# --- the docstring side ------------------------------------------------------

def parse_signature(doc, name, first):
    '''Return (params, summary) where params is a list of (name, has_default,
    kind) with kind 'pos' / 'any' / 'kw'; or raise ValueError.'''
    if not doc.startswith(name + '('):
        raise ValueError('docstring does not start with "%s("' % name)
    end = doc.find(')\n--\n\n')
    if end < 0:
        raise ValueError('signature not terminated by ")\\n--\\n\\n"')
    inner = doc[len(name) + 1:end]
    summary = doc[end + len(')\n--\n\n'):].split('\n', 1)[0].strip()
    if first:
        if not (inner == first or inner.startswith(first + ',')):
            raise ValueError('signature must start with %s' % first)
        inner = inner[len(first):].lstrip(', ')
        if inner.strip() == '/':
            inner = ''           # Name($self, /): no arguments
    try:
        fn = ast.parse('def f(%s): pass' % inner).body[0]
    except SyntaxError as e:
        raise ValueError('signature does not parse: %s' % e.msg)
    a = fn.args
    if a.vararg or a.kwarg:
        raise ValueError('*args / **kwargs are not allowed')
    for d in a.defaults + [d for d in a.kw_defaults if d]:
        check_default(d)
    positional = a.posonlyargs + a.args
    ndef = len(a.defaults)
    params = []
    for i, arg in enumerate(positional):
        kind = 'pos' if i < len(a.posonlyargs) else 'any'
        params.append((arg.arg, i >= len(positional) - ndef, kind))
    for arg, d in zip(a.kwonlyargs, a.kw_defaults):
        params.append((arg.arg, d is not None, 'kw'))
    return params, summary


def check_default(node):
    '''Defaults must be literals, or constants spelt SDL2.NAME (resolvable by
    inspect for both bound and unbound methods).'''
    if isinstance(node, ast.Constant):
        return
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub) \
            and isinstance(node.operand, ast.Constant):
        return
    if isinstance(node, ast.Tuple):
        for elt in node.elts:
            check_default(elt)
        return
    if isinstance(node, ast.Attribute) and isinstance(node.value, ast.Name) \
            and node.value.id == 'SDL2':
        return
    raise ValueError('default %r is not a literal or SDL2.NAME' % ast.unparse(node))


def compare(params, layout, init=False):
    '''Differences between a signature and the C argument layout. For a
    tp_init, an argument C makes optional may be documented as required: the
    argument-less form is the internal path PySDL_New uses.'''
    errors = []
    if len(params) != len(layout):
        return ['signature has %d parameters, C takes %d %s'
                % (len(params), len(layout), describe(layout))]
    for i, ((pname, has_def, kind), (cname, opt, kw, pos)) in enumerate(zip(params, layout), 1):
        where = 'parameter %d (%s)' % (i, pname)
        if has_def != opt and not (init and opt):
            errors.append('%s: %s in C' % (where, 'optional' if opt else 'required'))
        if kw and kind != 'kw':
            errors.append('%s: keyword-only in C' % where)
        if not kw and kind == 'kw':
            errors.append('%s: not keyword-only in C' % where)
        if pos and kind != 'pos':
            errors.append('%s: positional-only in C (put it before "/")' % where)
        if not pos and kind == 'pos':
            errors.append('%s: C accepts it by keyword "%s"' % (where, cname))
        if cname and not pos and pname != cname:
            errors.append('%s: C keyword name is "%s"' % (where, cname))
    return errors


# --- tables ------------------------------------------------------------------

def directive(line, stack):
    m = re.match(r'\s*#\s*(\w+)\s*(.*)', line)
    word, rest = m.group(1), m.group(2)
    if word in ('if', 'ifdef', 'ifndef'):
        v = re.fullmatch(r'(\w+_VERSION_ATLEAST)\s*\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)\s*', rest)
        stack.append((LIBS[v.group(1)], tuple(int(x) for x in v.group(2, 3, 4)))
                     if word == 'if' and v and v.group(1) in LIBS else None)
    elif word in ('elif', 'else'):
        stack[-1] = None
    elif word == 'endif':
        stack.pop()


def table_entries(code, defs, open_):
    '''Yield (entry_text, guards, position) for each entry of the table whose `{` is at
    `open_`; entries written as macro calls are expanded.'''
    close = match_close(code, open_)
    stack, i = [], open_ + 1
    while i < close:
        c = code[i]
        if c == '#' and code[code.rfind('\n', 0, i) + 1:i].strip() == '':
            j = code.find('\n', i)
            directive(code[i:j], stack)
            i = j
            continue
        if c == '{':
            j = match_close(code, i)
            yield code[i + 1:j], list(stack), i
            i = j + 1
            continue
        m = re.match(r'(\w+)\s*\(', code[i:])
        if m and m.group(1) in defs:
            j = match_close(code, i + m.end() - 1)
            text = expand(defs, m.group(1), split_top(code[i + m.end():j]))
            inner = text.strip()
            if inner.startswith('{'):
                yield inner[1:match_close(inner, 0)], list(stack), i
            i = j + 1
            continue
        i += 1


def required_notes(guards):
    best = {}
    for g in guards:
        if g:
            lib, ver = g
            best[lib] = max(best.get(lib, ver), ver)
    return {(lib, '%d.%d.%d' % ver) for lib, ver in best.items()}


def check_file(path, verbose):
    text = path.read_text()
    code = strip_comments(text)
    defs = macro_defs(code)
    full = code + '\n' + macro_expansions(code, defs)
    errors, unverified, entries = [], [], 0

    def lineno(pos):
        return code.count('\n', 0, pos) + 1

    method_tables = set(re.findall(r'\.tp_methods\s*=\s*(\w+)', code))

    for m in re.finditer(r'PyMethodDef\s+(\w+)\s*\[\s*\]\s*=\s*\{', code):
        table = m.group(1)
        first = '$self' if table in method_tables else '$module'
        for entry, guards, pos in table_entries(code, defs, m.end() - 1):
            fields = split_top(entry)
            if not fields or fields[0] in ('NULL', ''):
                continue
            entries += 1
            name = c_string(fields[0])
            func = re.sub(r'\([^()]*\)', '', fields[1]).strip() if len(fields) > 1 else ''
            flags = fields[2] if len(fields) > 2 else ''
            doc = c_string(fields[3]) if len(fields) > 3 else None
            where = '%s:%d: %s' % (path.relative_to(ROOT), lineno(pos), name)
            layout = c_layout(full, func, flags)
            if verbose:
                print('%s %s' % (where, describe(layout) if isinstance(layout, list) else '?? ' + layout))
            if not doc:
                errors.append('%s: no docstring' % where)
                continue
            if doc.startswith(name + '(') and ')\n--\n\n' not in doc:
                unverified.append('%s: no machine-readable signature (prose only)' % where)
                continue
            try:
                params, summary = parse_signature(doc, name, first)
            except ValueError as e:
                errors.append('%s: %s' % (where, e))
                continue
            if not summary:
                errors.append('%s: no summary line after the signature' % where)
            if isinstance(layout, str):
                unverified.append('%s: %s' % (where, layout))
            else:
                errors += ['%s: %s' % (where, e) for e in compare(params, layout)]
            want = required_notes(guards)
            have = set(REQUIRES_RE.findall(doc))
            for lib, ver in sorted(want - have):
                errors.append('%s: guarded by %s %s: end with "Requires %s >= %s."'
                              % (where, lib, ver, lib, ver))
            for lib, ver in sorted(have - want):
                errors.append('%s: says "Requires %s >= %s." but its table entry has no such guard'
                              % (where, lib, ver))

    for m in re.finditer(r'PyTypeObject\s+(\w+)\s*=\s*\{', code):
        body = code[m.end():match_close(code, m.end() - 1)]
        fields = dict((k, v.strip()) for k, v in
                      re.findall(r'\.(\w+)\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+|[^,]+)', body))
        tp_name = c_string(fields.get('tp_name', '')) or m.group(1)
        short = tp_name.rsplit('.', 1)[-1]
        where = '%s:%d: %s' % (path.relative_to(ROOT), lineno(m.start()), tp_name)
        doc = c_string(fields.get('tp_doc', '')) if 'tp_doc' in fields else None
        entries += 1
        if not doc:
            errors.append('%s: no tp_doc' % where)
            continue
        init = fields.get('tp_init')
        if not init or ')\n--\n\n' not in doc:
            continue
        try:
            params, summary = parse_signature(doc, short, None)
        except ValueError as e:
            errors.append('%s: tp_doc: %s' % (where, e))
            continue
        layout = c_layout(full, re.sub(r'\([^()]*\)', '', init).strip(), 'METH_VARARGS')
        if isinstance(layout, str):
            unverified.append('%s: tp_init %s' % (where, layout))
        else:
            errors += ['%s: tp_doc: %s' % (where, e) for e in compare(params, layout, init=True)]

    for m in re.finditer(r'PyGetSetDef\s+(\w+)\s*\[\s*\]\s*=\s*\{', code):
        for entry, _, pos in table_entries(code, defs, m.end() - 1):
            fields = split_top(entry)
            if not fields or fields[0] in ('NULL', ''):
                continue
            entries += 1
            where = '%s:%d: %s' % (path.relative_to(ROOT), lineno(pos), c_string(fields[0]))
            if len(fields) < 4 or not c_string(fields[3]):
                errors.append('%s: getset entry has no docstring' % where)

    return entries, errors, unverified


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('files', nargs='*', type=pathlib.Path)
    ap.add_argument('-v', '--verbose', action='store_true',
                    help='print the argument layout read from C for every entry')
    opts = ap.parse_args()
    files = [f.resolve() for f in opts.files] or sorted((ROOT / 'src').glob('*.c'))
    total, errors, unverified = 0, [], []
    for f in files:
        n, e, u = check_file(f, opts.verbose)
        total, errors, unverified = total + n, errors + e, unverified + u
    for u in unverified:
        print('unverified: ' + u)
    for e in errors:
        print('error: ' + e)
    print('%d entries, %d errors, %d unverified' % (total, len(errors), len(unverified)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
