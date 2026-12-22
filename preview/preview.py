"""Build a native LVGL app and stream its frames to one local browser."""
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import os
import platform
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
BUILD = ROOT / 'build'
CONF = ROOT / 'config/lv_conf.h'


def compile_app(app):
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
    if mac:
        flags += ['-arch', arch]
    sources = [HERE / 'host.cpp', app / 'app.cpp', *sorted((app / 'src').rglob('*.cpp'))]
    for index, asset in enumerate(sorted((app / 'src').rglob('*.c'))):
        obj = out / f'{index}.o'
        subprocess.check_call(['cc', *flags, '-c', asset, '-o', obj])
        sources.append(obj)
    subprocess.check_call(['c++', '-std=c++17', *flags, *sources, lib / 'liblvgl.a',
                           '-o', out / 'preview'])
    return out / 'preview'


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
        self.reply('text/html; charset=utf-8', (HERE / 'index.html').read_bytes())

    def do_POST(self):
        if self.path != '/frame' or self.headers.get('Origin') != self.server.origin:
            return self.send_error(403)
        length = self.headers.get('Content-Length', '')
        if not length.isdigit() or len(length) > 2:
            return self.send_error(400)
        line = self.rfile.read(int(length))
        if not re.fullmatch(rb'[0-9]{1,6} -?[0-9]{1,4} -?[0-9]{1,4} [01] -?[0-9]{1,6}', line):
            return self.send_error(400)
        proc = self.server.proc
        proc.stdin.write(line + b'\n')
        proc.stdin.flush()
        data = proc.stdout.read(360 * 360 * 2)
        if not data:
            return self.send_error(500)
        self.reply('application/octet-stream', data)


if __name__ == '__main__':
    binary = compile_app(Path(sys.argv[1]))
    with HTTPServer(('127.0.0.1', 0), Display) as server:
        server.origin = f'http://127.0.0.1:{server.server_port}'
        print(f'Open {server.origin}/  •  Ctrl+C to quit', flush=True)
        with subprocess.Popen([binary], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
            server.proc = proc
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
            finally:
                proc.terminate()
