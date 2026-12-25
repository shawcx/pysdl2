'''Phase 1: Texture construction, pixel upload, modulation, locking.'''

import pytest


@pytest.fixture
def static_texture(sdl, renderer):
    return sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA8888, sdl.TEXTUREACCESS_STATIC, (4, 4))


def test_constructor_and_query(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA8888, sdl.TEXTUREACCESS_STATIC, (8, 6))
    fmt, access, w, h = tex.Query()
    assert (w, h) == (8, 6)
    assert access == sdl.TEXTUREACCESS_STATIC


def test_constructor_rejects_non_renderer(sdl):
    with pytest.raises(TypeError):
        sdl.Texture(object())


def test_update_full_and_partial(static_texture):
    static_texture.Update(b'\xff' * (4 * 4 * 4))
    static_texture.Update(b'\x80' * (2 * 2 * 4), (1, 1, 2, 2))
    static_texture.Update(b'\x80' * (2 * 2 * 4), rect=(1, 1, 2, 2), pitch=8)


def test_color_alpha_blend_mod_roundtrip(sdl, static_texture):
    static_texture.SetColorMod(10, 20, 30)
    assert static_texture.GetColorMod() == (10, 20, 30)

    static_texture.SetAlphaMod(128)
    assert static_texture.GetAlphaMod() == 128

    static_texture.SetBlendMode(sdl.BLENDMODE_ADD)
    assert static_texture.GetBlendMode() == sdl.BLENDMODE_ADD


def test_scale_mode_roundtrip(sdl, static_texture):
    if not hasattr(static_texture, 'SetScaleMode'):
        pytest.skip('SDL_*TextureScaleMode needs SDL >= 2.0.12')
    static_texture.SetScaleMode(sdl.SCALEMODE_LINEAR)
    assert static_texture.GetScaleMode() == sdl.SCALEMODE_LINEAR


def test_lock_returns_writable_view(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA8888, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    view, pitch = tex.Lock()
    try:
        assert pitch >= 4 * 4
        assert len(view) == pitch * 4
        assert view.readonly is False
        view[0] = 123
    finally:
        tex.Unlock()


def test_lock_region(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA8888, sdl.TEXTUREACCESS_STREAMING, (8, 8))
    view, pitch = tex.Lock((0, 0, 2, 2))
    try:
        assert len(view) == pitch * 2
    finally:
        tex.Unlock()


def test_lock_view_ends_inside_the_texture(sdl, renderer):
    # The last pixels of the texture: SDL's memory ends (8 - 2) * 4 bytes
    # before the view does, so only each row's own pixels may go back.
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA8888, sdl.TEXTUREACCESS_STREAMING, (8, 8))
    view, pitch = tex.Lock((6, 6, 2, 2))
    try:
        assert len(view) == pitch * 2
        view[:] = b'\xff' * len(view)
    finally:
        tex.Unlock()


def test_lock_rejects_bad_rects(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA8888, sdl.TEXTUREACCESS_STREAMING, (8, 8))
    for rect in [(1, 1), (0, 0, 0, 4), (0, 0, 4, -1), (-1, 0, 4, 4), (6, 0, 4, 4), (0, 6, 4, 4)]:
        with pytest.raises(ValueError):
            tex.Lock(rect)
    if hasattr(tex, 'LockToSurface'):
        with pytest.raises(ValueError):
            tex.LockToSurface((1, 1))  # SDL would clip it to a silent 0x0 lock
    view, pitch = tex.Lock((0, 0, 8, 8))  # nothing was left locked
    tex.Unlock()


def _software_target(sdl, size=(4, 4)):
    surface = sdl.CreateRGBSurfaceWithFormat(size, sdl.PIXELFORMAT_RGBA32)
    return surface, sdl.CreateSoftwareRenderer(surface)


def test_lock_view_is_copied_back_on_unlock(sdl):
    surface, renderer = _software_target(sdl)
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    view, pitch = tex.Lock()
    for row in range(4):
        view[row * pitch:row * pitch + 16] = bytes([10, 20, 30, 255]) * 4
    tex.Unlock()
    view[0:4] = bytes([99, 99, 99, 99])  # after Unlock: lands nowhere
    renderer.Copy(tex)
    renderer.RenderFlush()
    assert surface.pixels == bytes([10, 20, 30, 255]) * 16

    view, pitch = tex.Lock((1, 1, 2, 2))  # only the rect's pixels go back
    view[0:8] = bytes([1, 2, 3, 255]) * 2
    view[pitch:pitch + 8] = bytes([1, 2, 3, 255]) * 2
    tex.Unlock()
    renderer.Copy(tex)
    renderer.RenderFlush()
    pixels = surface.pixels
    assert pixels[1 * 16 + 4:1 * 16 + 12] == bytes([1, 2, 3, 255]) * 2
    assert pixels[2 * 16 + 4:2 * 16 + 12] == bytes([1, 2, 3, 255]) * 2
    assert pixels[0:16] == bytes([10, 20, 30, 255]) * 4
    assert pixels[1 * 16:1 * 16 + 4] == bytes([10, 20, 30, 255])


def test_lock_twice_raises(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    tex.Lock()
    with pytest.raises(sdl.error):
        tex.Lock()
    if hasattr(tex, 'LockToSurface'):
        with pytest.raises(sdl.error):
            tex.LockToSurface()
        tex.Unlock()
        tex.LockToSurface()
        with pytest.raises(sdl.error):
            tex.Lock()
    tex.Unlock()


def test_lock_view_outlives_texture(sdl):
    import gc
    _, renderer = _software_target(sdl)
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    view, pitch = tex.Lock()
    del tex  # destroyed while locked: nothing is copied into it
    gc.collect()
    view[:] = b'\xff' * len(view)  # Python-owned memory: harmless

    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    view, pitch = tex.Lock()
    del renderer  # frees the texture under the lock
    gc.collect()
    view[:] = b'\xff' * len(view)
    tex.Unlock()  # no copy into the freed texture
    with pytest.raises(sdl.error):
        tex.Lock()


def test_update_checks_buffer_size(sdl, static_texture):
    # 4x4 RGBA8888: rect (0, 0, 2, 2) at pitch 16 reads 16 + 8 bytes.
    static_texture.Update(b'\x80' * 24, (0, 0, 2, 2), 16)
    with pytest.raises(ValueError):
        static_texture.Update(b'\x80' * 23, (0, 0, 2, 2), 16)
    with pytest.raises(ValueError):
        static_texture.Update(b'\x80' * 63)  # whole texture, packed rows
    with pytest.raises(ValueError):
        static_texture.Update(b'\x80' * 64, pitch=8)  # shorter than a row
    static_texture.Update(bytearray(64))


def test_update_yuv_texture_checks_chroma(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_IYUV, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    tex.Update(b'\x80' * 24)  # 16 bytes of Y, then 4 of U and 4 of V
    with pytest.raises(ValueError):
        tex.Update(b'\x80' * 16)  # SDL would read the chroma planes past the end


# --- phase 12: LockToSurface, UpdateNV ------------------------------------

def test_lock_to_surface(sdl, renderer):
    if not hasattr(sdl.Texture, 'LockToSurface'):
        pytest.skip('needs SDL >= 2.0.12')
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STREAMING, (8, 4))
    surface = tex.LockToSurface()
    assert (surface.w, surface.h) == (8, 4)
    surface.FillRect(None, (10, 20, 30, 255))
    with pytest.raises(sdl.error):
        tex.LockToSurface()  # one locked surface at a time
    tex.Unlock()

    # SDL freed the locked surface; ours is now an empty stand-in, not dangling.
    assert (surface.w, surface.h) == (0, 0)
    surface.FillRect(None, (0, 0, 0, 255))

    part = tex.LockToSurface((2, 1, 4, 2))
    assert (part.w, part.h) == (4, 2)
    del tex  # dealloc while locked also detaches the surface
    assert (part.w, part.h) == (0, 0)


def test_lock_to_surface_needs_streaming(sdl, renderer):
    if not hasattr(sdl.Texture, 'LockToSurface'):
        pytest.skip('needs SDL >= 2.0.12')
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STATIC, (4, 4))
    with pytest.raises(sdl.error):
        tex.LockToSurface()


def test_update_nv(sdl, renderer):
    if not hasattr(sdl.Texture, 'UpdateNV'):
        pytest.skip('needs SDL >= 2.0.16')
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_NV12, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    tex.UpdateNV(b'\x80' * 16, 4, b'\x80' * 8, 4)
    tex.UpdateNV(b'\x80' * 8, 4, b'\x80' * 4, 4, rect=(0, 0, 4, 2))
    with pytest.raises(ValueError):
        tex.UpdateNV(b'\x80' * 15, 4, b'\x80' * 8, 4)
    with pytest.raises(ValueError):
        tex.UpdateNV(b'\x80' * 16, 4, b'\x80' * 7, 4)


def test_update_yuv_checks_plane_sizes(sdl, renderer):
    tex = sdl.Texture(renderer, sdl.PIXELFORMAT_IYUV, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    y, u, v = b'\x80' * 16, b'\x80' * 4, b'\x80' * 4  # 4x4 luma, 2x2 chroma
    tex.UpdateYUV(y, 4, u, 2, v, 2)
    tex.UpdateYUV(y[:8], 4, u[:2], 2, v[:2], 2, rect=(0, 0, 4, 2))
    with pytest.raises(ValueError):
        tex.UpdateYUV(y[:15], 4, u, 2, v, 2)
    with pytest.raises(ValueError):
        tex.UpdateYUV(y, 4, u, 2, v[:3], 2)
    with pytest.raises(ValueError):
        tex.UpdateYUV(y, 0, u, 2, v, 2)


# --- renderer teardown invalidates its textures ----------------------------

def _software_renderer(sdl):
    return sdl.CreateSoftwareRenderer(sdl.CreateRGBSurface((8, 8)))


def test_textures_invalidated_with_renderer(sdl):
    import gc
    renderer = _software_renderer(sdl)
    made = [
        sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STATIC, (4, 4)),
        renderer.CreateTextureFromSurface(sdl.CreateRGBSurface((4, 4))),
        renderer.LoadTexture(sdl.CreateRGBSurface((4, 4)).SavePNG()),
    ]
    del renderer
    gc.collect()
    for texture in made:
        with pytest.raises(sdl.error):
            texture.Query()
    del made
    gc.collect()  # freeing invalidated textures must not touch the freed ones


def test_invalidated_texture_rejected_by_other_renderer(sdl):
    import gc
    renderer = _software_renderer(sdl)
    texture = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_TARGET, (4, 4))
    other = _software_renderer(sdl)
    survivor = sdl.Texture(other, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STATIC, (2, 2))
    del renderer
    gc.collect()
    # A NULL texture means "none" to these SDL calls: they must raise instead.
    with pytest.raises(sdl.error, match='Renderer was destroyed'):
        other.SetRenderTarget(texture)
    with pytest.raises(sdl.error, match='Renderer was destroyed'):
        other.RenderGeometry(texture, [((0, 0), (255, 255, 255, 255), (0, 0))])
    with pytest.raises(sdl.error):
        other.Copy(texture)
    assert survivor.Query()[2:] == (2, 2)  # other renderers' textures untouched


def test_locked_surface_emptied_with_renderer(sdl):
    import gc
    if not hasattr(sdl.Texture, 'LockToSurface'):
        pytest.skip('needs SDL >= 2.0.12')
    renderer = _software_renderer(sdl)
    texture = sdl.Texture(renderer, sdl.PIXELFORMAT_RGBA32, sdl.TEXTUREACCESS_STREAMING, (4, 4))
    surface = texture.LockToSurface()
    del renderer
    gc.collect()
    assert (surface.w, surface.h) == (0, 0)


def test_borrowed_renderer_invalidated_with_owner(sdl):
    import gc
    window = sdl.Window('renderer-owner', (16, 16))
    renderer = window.CreateRenderer()
    borrowed = window.GetRenderer()
    del renderer
    gc.collect()
    with pytest.raises(sdl.error):
        borrowed.Clear()


def test_module_teardown_order_is_safe(sdl):
    # At interpreter exit module globals are cleared in no particular order;
    # a renderer freed before its textures must not leave them dangling.
    import os
    import subprocess
    import sys
    code = (
        'import SDL2\n'
        'SDL2.Init(SDL2.INIT_VIDEO)\n'
        'renderer = SDL2.CreateSoftwareRenderer(SDL2.CreateRGBSurface((8, 8)))\n'
        'textures = [SDL2.Texture(renderer, SDL2.PIXELFORMAT_RGBA32, SDL2.TEXTUREACCESS_STATIC, (2, 2))\n'
        '            for _ in range(100)]\n'
        'del renderer\n'
        'print("ok")\n'
    )
    env = dict(os.environ, PYTHONPATH=os.path.dirname(sdl.__file__))
    out = subprocess.run([sys.executable, '-c', code], env=env, capture_output=True, text=True)
    assert out.returncode == 0 and out.stdout.strip() == 'ok', out.stderr
