#!/usr/bin/env python3
"""Build and load one Dial Kit app at a time."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / 'build'
APPS = ROOT / 'apps'
BOARD = ('esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,'
         'PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc')
INDEX = 'https://espressif.github.io/arduino-esp32/package_esp32_index.json'


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def setup():
    run('arduino-cli', 'core', 'update-index', '--additional-urls', INDEX)
    run('arduino-cli', 'core', 'install', 'esp32:esp32@4.0.0', '--additional-urls', INDEX)
    run('arduino-cli', 'lib', 'update-index')
    run('arduino-cli', 'lib', 'install', 'lvgl@9.6.0', 'GFX Library for Arduino@1.7.0',
        'U8g2@2.36.19')


def build(app):
    out = BUILD / app.name / 'firmware'
    home = Path.home().as_posix()
    flags = (f'-DLV_CONF_INCLUDE_SIMPLE "-I{ROOT.as_posix()}/config" '
             f'"-ffile-prefix-map={home}=." "-ffile-prefix-map=/{home}=."')
    env = dict(os.environ, ARDUINO_BUILD_CACHE_PATH=str(BUILD / 'cache'))
    # Temporary sketch keeps the editable app and hardware files separate.
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        sketch = Path(tmp) / 'Dial'
        shutil.copytree(ROOT / 'kit', sketch)
        shutil.copyfile(app / 'app.cpp', sketch / 'app.cpp')
        if (app / 'src').exists():
            shutil.copytree(app / 'src', sketch / 'src')
        run('arduino-cli', 'compile', '--fqbn', BOARD,
            '--build-property', 'compiler.optimization_flags=-O2',
            '--build-property', 'compiler.c.extra_flags=' + flags,
            '--build-property', 'compiler.cpp.extra_flags=' + flags,
            '--build-path', out, sketch, env=env)
    return out


def flash(out, port, restore):
    data = subprocess.check_output(['arduino-cli', 'config', 'get', 'directories.data'],
                                   text=True).strip()
    tool = Path(data) / 'packages/esp32/tools/esptool_py/5.3.1' / (
        'esptool.exe' if os.name == 'nt' else 'esptool')
    images = []
    if restore:
        images.extend(['0x0', 'Dial.ino.bootloader.bin', '0x8000', 'Dial.ino.partitions.bin'])
    images.extend(['0xe000', 'boot_app0.bin', '0x10000', 'Dial.ino.bin'])
    run(tool, '--chip', 'esp32s3', '--port', port, '--baud', '460800',
        '--after', 'watchdog-reset', 'write-flash', '--flash-size', 'keep', *images, cwd=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    help_text = {
        'setup': 'install pinned Arduino core and libraries',
        'ports': 'list serial ports and detected boards',
        'test': 'run native logic tests without a dial',
        'new': 'copy a starter app into apps/ (choose --from)',
        'snapshot': 'render the initial screen to build/APP/screen.png',
        'preview': 'serve an interactive desktop preview on localhost',
        'mirror': 'serve a two-way USB mirror for a compatible app',
        'build': 'compile firmware without touching USB',
        'flash': 'build and install an app on the selected USB dial',
        'restore': 'reinstall the original game with bootloader and partition table',
    }
    for cmd in ('ports', 'setup', 'test'):
        commands.add_parser(cmd, help=help_text[cmd])
    for cmd in ('new', 'build', 'flash', 'preview', 'snapshot', 'mirror', 'restore'):
        sub = commands.add_parser(cmd, help=help_text[cmd])
        if cmd != 'restore':
            sub.add_argument('app')
        if cmd == 'new':
            sub.add_argument('--from', dest='template', choices=['hello', 'rainbow', 'bookie'],
                             default='hello')
        if cmd == 'flash':
            sub.add_argument('--provision', action='store_true',
                             help='also write the bootloader and partition table')
        if cmd in ('flash', 'restore', 'mirror'):
            sub.add_argument('--port', required=True)
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    if args.command == 'setup':
        return setup()
    if args.command == 'ports':
        return run('arduino-cli', 'board', 'list')
    if args.command == 'test':
        run('c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-pedantic',
            '-I', APPS / 'bookie/src/bookie', ROOT / 'tests/game.cpp', '-o', BUILD / 'game')
        run(BUILD / 'game')
        run('c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-pedantic',
            '-I', ROOT / 'kit', '-I', APPS / 'rainbow/src', ROOT / 'tests/link.cpp',
            '-o', BUILD / 'link-test')
        return run(BUILD / 'link-test')
    name = getattr(args, 'app', 'bookie')
    if not re.fullmatch('[a-z][a-z0-9_-]*', name):
        parser.error('Choose a lowercase app name starting with a letter.')
    app = APPS / name
    if args.command == 'new':
        if app.exists():
            parser.error('This app already exists.')
        shutil.copytree(APPS / args.template, app)
        print('Edit', app / 'app.cpp')
        return
    if not (app / 'app.cpp').is_file():
        parser.error(f'No app.cpp in {app}')
    if args.command in ('preview', 'mirror', 'snapshot'):
        extra = []
        if args.command == 'mirror':
            if not (app / 'protocol.txt').is_file():
                parser.error('Mirror needs a USB protocol. Start with new APP --from rainbow.')
            extra = ['--port', args.port]
        elif args.command == 'snapshot':
            extra = ['--snapshot']
        return run(sys.executable, ROOT / 'preview/preview.py', app, *extra)
    out = build(app)
    if args.command in ('flash', 'restore'):
        flash(out, args.port, args.command == 'restore' or args.provision)


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(130)
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
