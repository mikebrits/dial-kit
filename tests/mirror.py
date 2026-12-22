"""Exercise the browser endpoint and USB bridge without touching a real port."""
import os
from pathlib import Path
import pty
import signal
import subprocess
import sys
import tty
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
Path('build').mkdir(exist_ok=True)
subprocess.check_call(['c++', '-std=c++17', '-Ikit', '-Iapps/rainbow/src',
                       'tests/device.cpp', '-o', 'build/virtual-dial'])
subprocess.check_call([sys.executable, 'dial.py', 'snapshot', 'rainbow'])
master, slave = pty.openpty()
tty.setraw(slave)
device = subprocess.Popen(['build/virtual-dial'], stdin=master, stdout=master)
server = subprocess.Popen([sys.executable, 'dial.py', 'mirror', 'rainbow',
                           '--port', os.ttyname(slave)], stdout=subprocess.PIPE,
                          text=True, start_new_session=True)
try:
    url = next(line for line in server.stdout if line.startswith('Open http')).split()[1]
    with urllib.request.urlopen(url, timeout=5) as response:
        assert b'USB mirror' in response.read()

    def frame(sample):
        req = urllib.request.Request(url + 'frame', data=sample.encode(),
                                     headers={'Origin': url.rstrip('/')})
        with urllib.request.urlopen(req, timeout=5) as response:
            result = response.read()
            assert len(result) == 360 * 360 * 2 and any(result)
            return result

    def expected(*samples):
        data = ('\n'.join(samples) + '\n').encode()
        frames = subprocess.check_output(['build/rainbow/native/preview'], input=data)
        return frames[-360 * 360 * 2:]

    start = '16 0 0 0 7'
    turn = '16 0 0 0 3'
    cat = '16 180 80 1 0'
    idle = '16 0 0 0 0'
    reset = '16 180 276 1 0'
    assert frame(idle) == expected(start)
    assert frame(turn) == expected(start, turn)
    second = frame(cat)
    assert second == expected(start, turn, cat)
    assert frame(cat) == second  # A held contact switches only once.
    frame(idle)
    frame(turn)
    assert frame(reset) == second
    frame(idle)
    assert frame(cat) == expected(start, turn)
    print('PASS USB mirror matches native pixels after physical input, turns, switch and reset')
finally:
    if server.poll() is None:
        os.killpg(server.pid, signal.SIGINT)
    server.wait(timeout=10)
    device.terminate()
    device.wait(timeout=5)
    os.close(slave)
    os.close(master)
