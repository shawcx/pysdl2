'''Phase 3: keyboard, text input, mouse module functions.'''

import pytest


# --- keyboard ---------------------------------------------------------------

def test_key_name_and_code_roundtrip(sdl):
    assert sdl.GetKeyFromName('Return') == sdl.K_RETURN
    assert sdl.GetKeyName(sdl.K_RETURN) == 'Return'
    assert sdl.GetScancodeFromName('A') == sdl.SCANCODE_A
    assert sdl.GetScancodeName(sdl.SCANCODE_SPACE) == 'Space'


def test_key_scancode_conversion(sdl):
    assert sdl.GetKeyFromScancode(sdl.SCANCODE_A) == sdl.K_a
    assert sdl.GetScancodeFromKey(sdl.K_a) == sdl.SCANCODE_A


def test_unknown_names(sdl):
    assert sdl.GetKeyFromName('definitely not a key') == sdl.K_UNKNOWN
    assert sdl.GetScancodeFromName('definitely not a key') == sdl.SCANCODE_UNKNOWN


def test_mod_state_roundtrip(sdl):
    sdl.SetModState(sdl.KMOD_LSHIFT | sdl.KMOD_LCTRL)
    state = sdl.GetModState()
    assert state & sdl.KMOD_LSHIFT
    assert state & sdl.KMOD_LCTRL
    sdl.SetModState(sdl.KMOD_NONE)
    assert sdl.GetModState() == sdl.KMOD_NONE


def test_keyboard_focus_and_keystate(sdl):
    focus = sdl.GetKeyboardFocus()
    assert focus is None or type(focus).__name__ == 'Window'
    assert isinstance(sdl.HasScreenKeyboardSupport(), bool)

    keys = sdl.GetKeyState()
    assert isinstance(keys, list) and len(keys) > 100
    assert all(isinstance(k, bool) for k in keys[:10])


# --- text input -----------------------------------------------------------

def test_text_input_lifecycle(sdl):
    sdl.StartTextInput()
    assert sdl.IsTextInputActive() is True
    sdl.SetTextInputRect((0, 0, 100, 20))
    sdl.SetTextInputRect(None)
    sdl.StopTextInput()
    assert sdl.IsTextInputActive() is False


# --- mouse --------------------------------------------------------------------

def test_mouse_state_shapes(sdl):
    for getter in (sdl.GetMouseState, sdl.GetGlobalMouseState, sdl.GetRelativeMouseState):
        buttons, x, y = getter()
        assert isinstance(buttons, int)
        assert isinstance(x, int) and isinstance(y, int)


def test_warp_and_relative_mode(sdl, window):
    sdl.WarpMouseInWindow(window, 10, 10)
    sdl.WarpMouseInWindow(None, 5, 5)

    try:
        sdl.SetRelativeMouseMode(True)
    except sdl.error:
        pytest.skip('relative mouse mode unsupported under this driver')
    assert sdl.GetRelativeMouseMode() is True
    sdl.SetRelativeMouseMode(False)
    assert sdl.GetRelativeMouseMode() is False


def test_warp_rejects_non_window(sdl):
    with pytest.raises(TypeError):
        sdl.WarpMouseInWindow(object(), 0, 0)


def test_mouse_focus_is_borrowed(sdl, window):
    # A borrowed Window wrapper must not destroy the window it points at.
    focus = sdl.GetMouseFocus()
    if focus is not None:
        assert type(focus).__name__ == 'Window'
        del focus  # dealloc of a borrowed window: no crash, window still usable
    assert window.GetWindowSize() == (64, 48)


# --- phase 13: IME / keyboard reset ----------------------------------------

def test_composition_and_keyboard_reset(sdl):
    if not hasattr(sdl, 'ClearComposition'):
        pytest.skip('needs SDL >= 2.0.22')
    sdl.ClearComposition()
    assert sdl.IsTextInputShown() in (True, False)
    if hasattr(sdl, 'ResetKeyboard'):
        sdl.ResetKeyboard()
        assert all(not pressed for pressed in sdl.GetKeyState())


def test_show_cursor_checks_argument(sdl):
    with pytest.raises(TypeError):
        sdl.ShowCursor('x')  # was SDL_ShowCursor(-1) with the TypeError pending
    sdl.ShowCursor(sdl.ENABLE)


# --- $1 gesture templates -------------------------------------------------

def test_dollar_templates_files(sdl, tmp_path):
    # No touch device records gestures under the dummy driver, so there are
    # no templates: saving them all writes nothing and is not an error.
    out = tmp_path / 'all.bin'
    written = sdl.SaveAllDollarTemplates(out)  # os.PathLike, not just str
    if sdl.GetNumTouchDevices() == 0:
        assert written == 0
    assert out.exists()
    assert sdl.SaveAllDollarTemplates(str(out)) == written
    with pytest.raises(sdl.error):
        sdl.SaveDollarTemplate(12345, tmp_path / 'one.bin')  # unknown gesture: was silent

    # A template is 64 (x, y) float pairs; touch id -1 loads it for every
    # touch device and counts it even when there are none.
    template = bytes(64 * 2 * 4)
    path = tmp_path / 'template.bin'
    path.write_bytes(template)
    assert sdl.LoadDollarTemplates(-1, path) == 1
    assert sdl.LoadDollarTemplates(-1, str(path)) == 1
    assert sdl.LoadDollarTemplates(-1, template) == 1  # the file's contents
    with pytest.raises(sdl.error):
        sdl.LoadDollarTemplates(-1, b'')  # no template in it
    with pytest.raises(sdl.error):
        sdl.LoadDollarTemplates(-1, tmp_path / 'missing.bin')
    with pytest.raises(sdl.error):
        sdl.SaveAllDollarTemplates(tmp_path / 'no-such-dir' / 'all.bin')
