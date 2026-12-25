#!/usr/bin/env python3

import glob
import shlex
import subprocess

import setuptools

defines = [('_REENTRANT', None), ('_GNU_SOURCE', '1')]
libs = ['SDL2', 'SDL2_image']
source_files = glob.glob('./src/*.c')
header_files = glob.glob('./src/*.h')


def _probe_sdl():
    '''Ask sdl2-config / pkg-config where SDL2 lives; fall back to the common
    Homebrew and /usr/local prefixes so a bare `pip install .` still works.'''
    include_dirs = []
    library_dirs = []
    for cmd in (['sdl2-config', '--cflags', '--libs'],
                ['pkg-config', '--cflags', '--libs', 'sdl2']):
        try:
            out = subprocess.check_output(cmd, text=True)
        except (OSError, subprocess.CalledProcessError):
            continue
        for token in shlex.split(out):
            if token.startswith('-I'):
                include_dirs.append(token[2:])
            elif token.startswith('-L'):
                library_dirs.append(token[2:])
        break
    include_dirs += ['/usr/local/include', '/opt/homebrew/include']
    library_dirs += ['/usr/local/lib', '/opt/homebrew/lib']
    return include_dirs, library_dirs


include_dirs, library_dirs = _probe_sdl()


def _have(pkg, header, env):
    '''Optional satellite libraries are built in only when found (pkg-config,
    else the header). Set the env var (e.g. PYSDL_TTF=0) to leave one out.'''
    import os
    if os.environ.get(env) == '0':
        return False
    try:
        subprocess.check_call(['pkg-config', '--exists', pkg])
        return True
    except (OSError, subprocess.CalledProcessError):
        pass
    candidates = include_dirs + ['/usr/include', '/usr/local/include', '/opt/homebrew/include']
    return any(os.path.exists(os.path.join(d, 'SDL2', header)) or
               os.path.exists(os.path.join(d, header)) for d in candidates)


OPTIONAL = [
    # pkg-config name, header, library, define, opt-out env var
    ('SDL2_ttf',   'SDL_ttf.h',   'SDL2_ttf',   'PYSDL_HAVE_TTF',   'PYSDL_TTF'),
    ('SDL2_mixer', 'SDL_mixer.h', 'SDL2_mixer', 'PYSDL_HAVE_MIXER', 'PYSDL_MIXER'),
]
for pkg, header, lib, define, env in OPTIONAL:
    if _have(pkg, header, env):
        libs.append(lib)
        defines.append((define, '1'))


# Metadata is in pyproject.toml; this file only builds the extension, whose
# flags have to be probed. It also supplies the licence: PEP 639's
# License-Expression needs setuptools >= 77, while older ones, such as Ubuntu
# 24.04's that builds the Debian package, only take the free-text field and
# reject the SPDX form in pyproject.toml.
if int(setuptools.__version__.split('.')[0]) >= 77:
    license_metadata = {'license_expression': 'MIT'}
else:
    license_metadata = {'license': 'MIT'}

setuptools.setup(
    **license_metadata,
    ext_modules = [
        setuptools.Extension(
            'SDL2',
            source_files,
            depends       = header_files,
            define_macros = defines,
            include_dirs  = include_dirs,
            library_dirs  = library_dirs,
            libraries     = libs
            )
        ],
    )
