'''Audio: the callback trampoline (phase 0), plus drivers, queueing, LoadWAV,
mixing, and AudioStream resampling (phase 8).'''

import os
import struct
import subprocess
import sys
import time

import pytest


@pytest.fixture
def device_name(sdl):
    if sdl.GetNumAudioDevices() < 1:
        pytest.skip('no audio playback device')
    return sdl.GetAudioDeviceName(0)


def _make_wav(pcm, rate=8000):
    hdr = b'RIFF' + struct.pack('<I', 36 + len(pcm)) + b'WAVE'
    hdr += b'fmt ' + struct.pack('<IHHIIHH', 16, 1, 1, rate, rate * 2, 2, 16)
    hdr += b'data' + struct.pack('<I', len(pcm))
    return hdr + pcm


def _run(audio, seconds=0.15):
    audio.Pause(0)
    time.sleep(seconds)
    audio.Pause(1)


def test_playback_callback_is_invoked(sdl, device_name):
    calls = []

    def callback(size, userdata):
        calls.append((size, userdata))
        return b'\x00' * size

    audio = sdl.Audio()
    freq, fmt, channels, samples = audio.Open(
        device_name, freq=48000, channels=1, samples=1024, callback=callback, userdata='tag')
    assert freq == 48000
    _run(audio)
    audio.Close()

    assert calls, 'callback never fired'
    assert calls[0][1] == 'tag'


def test_reopen_after_close(sdl, device_name):
    audio = sdl.Audio()
    audio.Open(device_name, freq=48000, channels=1, samples=512, callback=lambda s, u: b'\x00' * s)
    audio.Close()
    # Would raise "Audio device already open" if Close failed to reset state.
    audio.Open(device_name, freq=48000, channels=1, samples=512, callback=lambda s, u: b'\x00' * s)
    audio.Close()


def test_bad_callback_return_does_not_crash(sdl, device_name, capfd):
    audio = sdl.Audio()
    audio.Open(device_name, freq=48000, channels=1, samples=512, callback=lambda s, u: 'not bytes')
    _run(audio, 0.1)
    audio.Close()
    # the trampoline reports the error on stderr instead of propagating it
    assert 'must return bytes' in capfd.readouterr().err


# --- phase 8 --------------------------------------------------------------

def test_open_default_device(sdl):
    # no deviceName -> the system default device
    audio = sdl.Audio()
    spec = audio.Open(freq=44100, channels=2, samples=1024)
    assert spec[0] == 44100
    audio.Close()


def test_driver_module_functions(sdl):
    n = sdl.GetNumAudioDrivers()
    assert n >= 1
    assert all(sdl.GetAudioDriver(i) for i in range(n))
    assert sdl.GetCurrentAudioDriver() == 'dummy'


def test_queue_status_and_clear(sdl, device_name):
    audio = sdl.Audio()
    audio.Open(device_name, freq=44100, format=sdl.AUDIO_S16SYS, channels=2, samples=2048)
    assert audio.GetStatus() == sdl.AUDIO_PAUSED
    audio.Pause(0)
    assert audio.GetStatus() == sdl.AUDIO_PLAYING

    audio.Queue(b'\x01\x02' * 500)
    assert audio.GetQueueSize() == 1000
    audio.ClearQueued()
    assert audio.GetQueueSize() == 0
    audio.Close()


def test_load_wav_from_bytes_and_path(sdl, tmp_path):
    pcm = struct.pack('<200h', *[(i * 137) % 20000 - 10000 for i in range(200)])
    wav = _make_wav(pcm)

    spec, data = sdl.LoadWAV(wav)
    assert len(spec) == 4 and spec[0] == 8000
    assert data == pcm

    path = tmp_path / 'tone.wav'
    path.write_bytes(wav)
    spec2, data2 = sdl.LoadWAV(str(path))
    assert data2 == pcm


def test_mix_audio_format(sdl):
    a = struct.pack('<4h', 1000, 2000, 3000, 4000)
    b = struct.pack('<4h', 500, 500, 500, 500)

    full = struct.unpack('<4h', sdl.MixAudioFormat(a, b, sdl.AUDIO_S16SYS, sdl.MIX_MAXVOLUME))
    assert full == (1500, 2500, 3500, 4500)

    half = struct.unpack('<4h', sdl.MixAudioFormat(a, b, sdl.AUDIO_S16SYS, sdl.MIX_MAXVOLUME // 2))
    assert half == (1250, 2250, 3250, 4250)


def test_audio_stream_resamples(sdl):
    stream = sdl.AudioStream(sdl.AUDIO_S16SYS, 1, 22050, sdl.AUDIO_F32SYS, 2, 44100)
    src = struct.pack('<100h', *([12000, -12000] * 50))
    stream.Put(src)
    stream.Flush()

    available = stream.Available()
    # up-sample 2x, mono->stereo 2x, s16 (2 bytes) -> f32 (4 bytes) 2x  => ~8x
    assert available == len(src) * 8

    out = stream.Get(available)
    assert len(out) == available
    assert stream.Available() == 0

    stream.Clear()
    stream.Put(src)
    stream.Flush()  # SDL >= 2.30 holds short input back until flushed
    assert stream.Available() > 0
    stream.Clear()
    assert stream.Available() == 0


def test_audio_stream_get_returns_what_is_available(sdl):
    stream = sdl.AudioStream(sdl.AUDIO_S16SYS, 1, 8000, sdl.AUDIO_S16SYS, 1, 8000)
    stream.Put(b'\x00\x01' * 10)
    stream.Flush()
    out = stream.Get(1_000_000)  # ask for far more than exists
    assert 0 < len(out) <= 40


def test_uninitialised_audio_stream_is_guarded(sdl):
    with pytest.raises(sdl.error):
        sdl.AudioStream().Put(b'\x00')
    with pytest.raises(sdl.error):
        sdl.AudioStream().Available()


# --- C bug fixes -----------------------------------------------------------

def _run_script(sdl, code, timeout=30, env=None):
    '''Run `code` in a fresh interpreter (audio shutdown is process-wide); it
    must print "ok". The timeout turns a deadlock into a failure.'''
    env = dict(os.environ, PYTHONPATH=os.path.dirname(sdl.__file__), **(env or {}))
    out = subprocess.run([sys.executable, '-c', code], env=env, capture_output=True,
                         text=True, timeout=timeout)
    assert out.returncode == 0 and out.stdout.strip().endswith('ok'), out.stderr or out.stdout


def test_audio_quit_with_python_callback_does_not_deadlock(sdl):
    # SDL_AudioQuit joins the audio thread, which waits for the GIL to run the
    # Python callback; AudioQuit, AudioInit (which restarts audio), Quit and
    # QuitSubSystem must release the GIL. A long switch interval keeps the
    # audio thread queued on the GIL while the main thread spins, so the old
    # code hangs reliably.
    _run_script(sdl, '''
import sys, time, weakref, SDL2
sys.setswitchinterval(0.05)
stops = (SDL2.AudioQuit, lambda: SDL2.AudioInit("dummy"),
         lambda: SDL2.QuitSubSystem(SDL2.INIT_AUDIO), SDL2.Quit)
for restart in stops * 2:
    SDL2.Quit()                    # reset SDL's subsystem refcounts
    SDL2.Init(SDL2.INIT_AUDIO)
    calls = []
    def callback(n, userdata):
        calls.append(n)
        return bytes(n)
    ref = weakref.ref(callback)
    audio = SDL2.Audio()
    audio.Open(freq=48000, channels=1, samples=256, callback=callback)
    audio.Pause(0)
    deadline = time.monotonic() + 0.2
    while time.monotonic() < deadline or not calls:
        pass
    restart()
    del callback
    assert ref() is None, "callback not released once audio stopped"
    try:
        audio.GetStatus()
        raise SystemExit("device id still in use after audio stopped")
    except SDL2.error:
        pass
print("ok")
''')


def test_stale_device_ids_are_dropped_when_audio_stops(sdl):
    # SDL hands out the same device id again once audio restarts: an Audio
    # object from before must not act on (or close) the new device.
    _run_script(sdl, '''
import gc, SDL2

def stop_and_restart(how):
    if how == "AudioQuit":
        SDL2.AudioQuit(); SDL2.AudioInit("dummy")
    elif how == "AudioInit":
        SDL2.AudioInit("dummy")
    elif how == "QuitSubSystem":
        SDL2.QuitSubSystem(SDL2.INIT_AUDIO); SDL2.InitSubSystem(SDL2.INIT_AUDIO)
    else:
        SDL2.Quit(); SDL2.Init(SDL2.INIT_AUDIO)

SDL2.Init(SDL2.INIT_AUDIO)
for how in ("AudioQuit", "AudioInit", "QuitSubSystem", "Quit"):
    old = SDL2.Audio()
    old.Open(freq=44100, channels=1, samples=512)
    stop_and_restart(how)
    for method, args in (("Pause", (0,)), ("Lock", ()), ("Unlock", ()), ("Queue", (b"\\0\\0",)),
                         ("Dequeue", (2,)), ("GetQueueSize", ()), ("ClearQueued", ()),
                         ("GetStatus", ())):
        try:
            getattr(old, method)(*args)
            raise SystemExit(f"{how}: {method} still reaches SDL")
        except SDL2.error:
            pass
    new = SDL2.Audio()
    new.Open(freq=44100, channels=1, samples=512)   # SDL2 reuses the old id here
    del old
    gc.collect()                                     # must not close `new`
    new.Queue(b"\\0\\0" * 100)
    assert new.GetQueueSize() == 200, how
    assert new.GetStatus() == SDL2.AUDIO_PAUSED, how
    new.Close()
    new.Close()                                      # closing twice is still fine
print("ok")
''')


def test_unopened_audio_methods_raise(sdl):
    audio = sdl.Audio()
    for method, args in (('Pause', (0,)), ('Lock', ()), ('Unlock', ()), ('Queue', (b'\0\0',)),
                         ('Dequeue', (2,)), ('GetQueueSize', ()), ('ClearQueued', ()),
                         ('GetStatus', ())):
        with pytest.raises(sdl.error, match='not open'):
            getattr(audio, method)(*args)
    audio.Close()  # a no-op, as before


def test_audio_rejects_constructor_arguments(sdl):
    with pytest.raises(TypeError):
        sdl.Audio(1, 2)
    with pytest.raises(TypeError):
        sdl.Audio(freq=44100)
    audio = sdl.Audio()
    audio.Open(freq=44100, channels=1, samples=512)
    audio.__init__()  # re-running __init__ must not forget the open device
    assert audio.GetStatus() == sdl.AUDIO_PAUSED
    audio.Close()


def test_open_spec_fields_are_range_checked(sdl):
    audio = sdl.Audio()
    # flags=0: SDL converts to exactly what was asked for, so every field must
    # arrive intact in its SDL_AudioSpec slot.
    spec = audio.Open(freq=22050, format=sdl.AUDIO_U16MSB, channels=2, samples=1024, flags=0)
    assert spec == (22050, sdl.AUDIO_U16MSB, 2, 1024)
    audio.Close()
    for bad in ({'freq': -1}, {'format': 0x10000}, {'format': -1}, {'channels': 256},
                {'channels': -1}, {'samples': 65536}, {'samples': -1}):
        with pytest.raises(ValueError):
            audio.Open(**bad)
    # nothing was opened by the failed calls
    with pytest.raises(sdl.error, match='not open'):
        audio.GetStatus()


def test_load_wav_accepts_pathlike_and_buffers(sdl, tmp_path):
    pcm = struct.pack('<50h', *range(-25, 25))
    wav = _make_wav(pcm)
    path = tmp_path / 'tone.wav'
    path.write_bytes(wav)
    for src in (path, str(path), wav, bytearray(wav), memoryview(wav)):
        spec, data = sdl.LoadWAV(src)
        assert data == pcm
    with pytest.raises(sdl.error):
        sdl.LoadWAV(tmp_path / 'missing.wav')
    with pytest.raises(TypeError):
        sdl.LoadWAV(42)


def test_audio_stream_survives_audio_quit_without_libsamplerate(sdl):
    # SDL < 2.24 frees its built-in resampler's table when audio stops; the
    # binding rebuilds it, so resampling streams keep working (they crashed).
    # One stream is made before audio first starts. SDL3 (sdl2-compat) instead
    # destroys every stream with audio: there they raise, and dropping them
    # must still be safe.
    _run_script(sdl, '''
import gc, SDL2
compat = tuple(SDL2.GetVersion()) >= (2, 32, 50)
early = SDL2.AudioStream(SDL2.AUDIO_S16SYS, 1, 22050, SDL2.AUDIO_S16SYS, 1, 48000)
stops = (lambda: SDL2.QuitSubSystem(SDL2.INIT_AUDIO), SDL2.AudioQuit, SDL2.Quit)
for stop in stops:
    SDL2.Init(SDL2.INIT_AUDIO)
    resampling = SDL2.AudioStream(SDL2.AUDIO_S16SYS, 1, 22050, SDL2.AUDIO_S16SYS, 1, 44100)
    same_rate = SDL2.AudioStream(SDL2.AUDIO_S16SYS, 1, 22050, SDL2.AUDIO_F32SYS, 2, 22050)
    stop()
    for stream in (early, resampling, same_rate):
        try:
            stream.Put(bytes(4000))
        except SDL2.error:
            assert compat, "an SDL2 stream died with audio"
            continue
        stream.Flush()
        assert stream.Available() > 0
        stream.Clear()
    del resampling, same_rate
    gc.collect()
del early
gc.collect()
print("ok")
''', env={'SDL_AUDIO_RESAMPLING_MODE': 'default'})


def test_libsamplerate_audio_stream_is_dropped_when_audio_stops(sdl):
    # With SDL_AUDIO_RESAMPLING_MODE set, SDL2 resamples streams with
    # libsamplerate, loaded at audio init and unloaded at audio shutdown; a
    # stream from before can then be neither used nor freed.
    _run_script(sdl, '''
import gc, SDL2
SDL2.Init(SDL2.INIT_AUDIO)
stream = SDL2.AudioStream(SDL2.AUDIO_S16SYS, 1, 22050, SDL2.AUDIO_S16SYS, 1, 44100)
other = SDL2.AudioStream(SDL2.AUDIO_S16SYS, 1, 22050, SDL2.AUDIO_S16SYS, 1, 44100)
stream.Put(bytes(4000))
SDL2.QuitSubSystem(SDL2.INIT_AUDIO)
try:
    stream.Put(bytes(4000))
    raise SystemExit("stream still usable after audio stopped")
except SDL2.error:
    pass
del stream, other
gc.collect()                       # must not free through unloaded libsamplerate
SDL2.Init(SDL2.INIT_AUDIO)
stream = SDL2.AudioStream(SDL2.AUDIO_S16SYS, 1, 22050, SDL2.AUDIO_S16SYS, 1, 44100)
stream.Put(bytes(4000))
stream.Flush()
assert stream.Available() > 0
SDL2.Quit()
print("ok")
''', env={'SDL_AUDIO_RESAMPLING_MODE': 'fast'})
