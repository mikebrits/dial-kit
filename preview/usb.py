"""One serial request per frame. Never replay a click after a lost reply."""
from contextlib import contextmanager
import os
import re
import select
import time


class Link:
    def __init__(self, fd, protocol):
        if not re.fullmatch(rb'[a-z0-9_-]{1,20}', protocol):
            raise ValueError('Invalid protocol.txt')
        self.fd = fd
        self.prefix = b'DK1 ' + protocol + b' '
        self.down = False

    def exchange(self, sample):
        dt, x, y, down, clicks = map(int, sample.split())
        if self.down or not down or not (0 <= x < 360 and 0 <= y < 360):
            x = y = -1
        self.down = bool(down)
        clicks = max(-999, min(999, clicks))
        command = self.prefix + f'{clicks} {x} {y}\n'.encode()
        if os.write(self.fd, command) != len(command):
            raise OSError('Incomplete USB write')
        end = time.monotonic() + 1.5
        data = bytearray()
        while time.monotonic() < end:
            if not select.select([self.fd], [], [], 0.05)[0]:
                continue
            chunk = os.read(self.fd, 256)
            if not chunk:
                raise OSError('USB disconnected')
            data.extend(chunk)
            while b'\n' in data:
                line, _, data = data.partition(b'\n')
                line = line.rstrip(b'\r')
                if line.startswith(self.prefix) and len(line) <= 95 and re.fullmatch(rb'[ -~]+', line):
                    return str(dt).encode() + b' ' + line
            if len(data) > 512:
                raise OSError('Oversized USB reply')
        raise TimeoutError('No matching reply. Check the port and flash the matching app first.')


@contextmanager
def connect(port, app):
    import termios
    import tty
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        old = termios.tcgetattr(fd)
        try:
            tty.setraw(fd)
            attrs = termios.tcgetattr(fd)
            attrs[4] = attrs[5] = termios.B115200
            termios.tcsetattr(fd, termios.TCSANOW, attrs)
            link = Link(fd, (app / 'protocol.txt').read_bytes().strip())
            link.exchange(b'0 0 0 0 0')
            yield link
        finally:
            try:
                termios.tcsetattr(fd, termios.TCSANOW, old)
            except termios.error:
                pass  # unplugged
    finally:
        os.close(fd)
