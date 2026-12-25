'''Sensor and Haptic. SDL has no dummy sensor or haptic devices, so these
cover the guards and the GIL handling, not real readings.'''

import os
import subprocess
import sys

import pytest


def _run(sdl, code, timeout=60):
    '''Run `code` in a fresh interpreter: a deadlock shows up as a timeout
    instead of hanging the suite.'''
    env = dict(os.environ, PYTHONPATH=os.path.dirname(sdl.__file__))
    out = subprocess.run([sys.executable, '-c', code], env=env, capture_output=True,
                         text=True, timeout=timeout)
    assert out.returncode == 0 and out.stdout.strip().endswith('ok'), out.stderr or out.stdout


def test_sensor_calls_wait_for_the_sensor_lock_without_the_gil(sdl):
    # SDL pushes sensor events, which can reach Python, while holding its
    # sensor lock; calls that take the lock must wait for it without the GIL,
    # or the holder (here LockSensors on the main thread) never gets it back.
    if not hasattr(sdl, 'LockSensors'):
        pytest.skip('LockSensors needs SDL >= 2.0.14')
    _run(sdl, '''
import threading, time, SDL2
SDL2.Init(SDL2.INIT_SENSOR)
def calls():
    SDL2.NumSensors(); SDL2.SensorUpdate(); SDL2.SensorGetDeviceName(0)
SDL2.LockSensors()
worker = threading.Thread(target=calls)
worker.start()
time.sleep(0.2)  # the worker is now waiting for the lock
SDL2.UnlockSensors()
worker.join()
SDL2.Quit()
print("ok")
''')


def test_uninitialised_haptic_raises_before_parsing_argument(sdl):
    # The guard's SDL2.error used to be clobbered by PyLong_AsLong's TypeError.
    haptic = sdl.Haptic()
    for name in ('SetGain', 'SetAutocenter', 'StopEffect', 'DestroyEffect', 'GetEffectStatus'):
        with pytest.raises(sdl.error):
            getattr(haptic, name)('not an int')


def test_haptic_from_virtual_joystick(sdl):
    if not hasattr(sdl, 'JoystickAttachVirtual'):
        pytest.skip('virtual joysticks need SDL >= 2.0.14')
    sdl.InitSubSystem(sdl.INIT_JOYSTICK | sdl.INIT_HAPTIC)
    index = sdl.JoystickAttachVirtual(sdl.JOYSTICK_TYPE_GAMECONTROLLER, 1, 1, 0)
    js = sdl.Joystick(index)
    try:
        assert sdl.JoystickIsHaptic(js) is False
        with pytest.raises(sdl.error):
            sdl.HapticOpenFromJoystick(js)
        js.Close()
        assert sdl.JoystickIsHaptic(js) is False  # a closed joystick
        with pytest.raises(sdl.error):
            sdl.HapticOpenFromJoystick(js)
    finally:
        js.Close()
        sdl.JoystickDetachVirtual(index)
