"""Build a native LVGL app and stream its frames to one local browser."""
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import argparse
from contextlib import nullcontext
import os
import platform
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
BUILD = ROOT / 'build'
CONF = ROOT / 'config/lv_conf.h'


def compile_app(app, mirror=False):
    lv = os.getenv('LVGL_DIR')
    if not lv:
        user = subprocess.check_output(['arduino-cli', 'config', 'get', 'directories.user'],
                                       text=True).strip()
        lv = Path(user) / 'libraries/lvgl'
    # Keep the compiler and CMake on the same architecture, including under Rosetta.
    arch = platform.machine()
    mac = sys.platform == 'darwin'
    lib = BUILD / ('lvgl-' + arch)
    target = [f'-DCMAKE_OSX_ARCHITECTURES={arch}'] if mac else []
    subprocess.check_call(['cmake', '-S', lv, '-B', lib, *target, f'-DLV_BUILD_CONF_PATH={CONF}',
                           '-DCONFIG_LV_BUILD_DEMOS=OFF', '-DCONFIG_LV_BUILD_EXAMPLES=OFF',
                           '-DCONFIG_LV_USE_THORVG=OFF', '-DLV_FETCH_DEPENDENCIES=OFF',
                           '-DCMAKE_BUILD_TYPE=Release'])
    subprocess.check_call(['cmake', '--build', lib, '-j8', '--target', 'lvgl'])
    out = BUILD / app.name / 'native'
    out.mkdir(parents=True, exist_ok=True)
    flags = ['-I', lv, '-I', ROOT / 'kit', '-I', app, f'-DLV_CONF_PATH="{CONF}"', '-O2']
    if mirror:
        flags.append('-DDIAL_MIRROR')
    if mac:
        flags += ['-arch', arch]
    sources = [HERE / 'host.cpp', app / 'app.cpp', *sorted((app / 'src').rglob('*.cpp'))]
    for index, asset in enumerate(sorted((app / 'src').rglob('*.c'))):
        obj = out / f'{index}.o'
        subprocess.check_call(['cc', *flags, '-c', asset, '-o', obj])
        sources.append(obj)
    binary = out / ('mirror' if mirror else 'preview')
    subprocess.check_call(['c++', '-std=c++17', *flags, *sources, lib / 'liblvgl.a',
                           '-o', binary])
    return binary


class Display(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def reply(self, kind, data):
        self.send_response(200)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path != '/':
            return self.send_error(404)
        page = (HERE / 'index.html').read_text(encoding='utf-8')
        if self.server.link:
            page = page.replace('Preview', 'USB mirror').replace('Simulated', 'Connected')
            page = page.replace('Click, drag or hold on the screen.', 'Tap the screen to control the dial.')
        self.reply('text/html; charset=utf-8', page.encode())

    def do_POST(self):
        if self.path != '/frame' or self.headers.get('Origin') != self.server.origin:
            return self.send_error(403)
        length = self.headers.get('Content-Length', '')
        if not length.isdigit() or len(length) > 2:
            return self.send_error(400)
        line = self.rfile.read(int(length))
        if not re.fullmatch(rb'[0-9]{1,6} -?[0-9]{1,4} -?[0-9]{1,4} [01] -?[0-9]{1,6}', line):
            return self.send_error(400)
        if self.server.link:
            if self.server.failed:
                return self.send_error(503)
            try:
                line = self.server.link.exchange(line)
            except OSError as error:
                self.server.failed = True
                print(error, file=sys.stderr)
                return self.send_error(503)
        proc = self.server.proc
        proc.stdin.write(line + b'\n')
        proc.stdin.flush()
        data = proc.stdout.read(360 * 360 * 2)
        if len(data) != 360 * 360 * 2:
            return self.send_error(500)
        self.reply('application/octet-stream', data)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('app', type=Path)
    parser.add_argument('--port')
    parser.add_argument('--snapshot', action='store_true')
    args = parser.parse_args()
    binary = compile_app(args.app, bool(args.port))
    if args.snapshot:
        from snapshot import write_png
        path = BUILD / args.app.name / 'screen.png'
        write_png(path, subprocess.check_output([binary], input=b'5 0 0 0 0\n'))
        print(path)
        return
    from usb import connect
    transport = connect(args.port, args.app) if args.port else nullcontext()
    with transport as link, HTTPServer(('127.0.0.1', 0), Display) as server:
        server.link = link
        server.failed = False
        server.origin = f'http://127.0.0.1:{server.server_port}'
        with subprocess.Popen([binary], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
            server.proc = proc
            print(f'Open {server.origin}/  •  Ctrl+C to quit', flush=True)
            try:
                server.serve_forever()
            finally:
                proc.terminate()


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        pass
    except OSError as error:
        sys.exit(str(error))
