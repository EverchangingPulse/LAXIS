import argparse
import hmac
import io
import os
from pathlib import Path
import secrets
import subprocess
import threading
import time
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

INPUTS = ('source.lxs', 'before.tsv', 'after.tsv', 'tap.txt', 'handler.lxs', 'image.ppm')
SOURCES = {
    '01-primitives': ('draw-primitives.lxs', None),
    '02-images': ('image-clipping.lxs', None),
    '03-button': ('button-click-setup.lxs', 'assert-button-click.lxs'),
    '04-miss': ('button-miss-setup.lxs', 'assert-button-miss.lxs'),
    '05-timed-object': ('timed-sprite-setup.lxs', 'reverse-sprite-motion.lxs'),
}
OUTPUTS = {'report.txt', 'status.txt', 'before.png', 'after.png'}
LIMIT = 32 * 1024 * 1024
COMPONENT = 'org.nativelisp.studio/.LocalGraphicsTestActivity'


def bundle(path):
    out = io.BytesIO()
    total = 0
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        source, handler = SOURCES.get(path.name, ('source.lxs', 'handler.lxs'))
        for name in INPUTS:
            local_name = source if name == 'source.lxs' else handler if name == 'handler.lxs' else name
            if local_name is None:
                continue
            file = path / local_name
            if file.is_file():
                total += file.stat().st_size
                if total > LIMIT:
                    raise ValueError('Case too large')
                z.writestr(name, file.read_bytes())
    return out.getvalue()


def result_files(data):
    files = {}
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        total = 0
        for item in z.infolist():
            name = item.filename
            total += item.file_size
            if name not in OUTPUTS or name in files or total > LIMIT:
                raise ValueError('Invalid result archive')
            files[name] = z.read(item)
    if files.get('status.txt') not in (b'PASS\n', b'FAIL\n') or 'report.txt' not in files:
        raise ValueError('Missing terminal status/report')
    return files


class Session:
    def __init__(self, cases):
        self.token = secrets.token_hex(32)
        self.cases = cases
        self.results = {}
        self.condition = threading.Condition()

    def handler(self):
        session = self

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *_):
                pass

            def index(self, action):
                parts = self.path.split('/')
                if len(parts) != 4 or not hmac.compare_digest(parts[1], session.token) or parts[2] != action:
                    return None
                if not parts[3].isdigit() or len(parts[3]) > 3:
                    return None
                index = int(parts[3])
                return index if index < len(session.cases) else None

            def reply(self, body=b'OK'):
                self.send_response(200)
                self.send_header('Content-Length', str(len(body)))
                self.end_headers()
                self.wfile.write(body)

            def do_GET(self):
                index = self.index('case')
                if index is None:
                    self.send_error(404)
                    return
                self.reply(session.cases[index])

            def do_POST(self):
                index = self.index('result')
                if index is None:
                    self.send_error(404)
                    return
                try:
                    size = int(self.headers.get('Content-Length', '-1'))
                    if not 0 < size <= LIMIT + 65536:
                        raise ValueError('Invalid length')
                    self.connection.settimeout(15)
                    body = self.rfile.read(size)
                    if len(body) != size:
                        raise ValueError('Truncated result')
                    files = result_files(body)
                    with session.condition:
                        if index in session.results:
                            self.send_error(409)
                            return
                        self.reply()
                        session.results[index] = files
                        session.condition.notify_all()
                except (ValueError, OSError, zipfile.BadZipFile, RuntimeError):
                    self.send_error(400)

        return Handler


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('cases', nargs='*')
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    os.chdir(root)
    paths = [Path(p) for p in args.cases] or sorted(Path('tests/android-graphics').glob('*'))
    if not 1 <= len(paths) <= 100 or any(not (p / SOURCES.get(p.name, ('source.lxs', 'handler.lxs'))[0]).is_file() or not (p / 'before.tsv').is_file() for p in paths):
        parser.error('Invalid test directories')
    session = Session([bundle(p) for p in paths])
    out = root / 'graphics-apk-results' / (time.strftime('%Y%m%d-%H%M%S') + '-local-' + str(os.getpid()))
    out.mkdir(parents=True)
    server = ThreadingHTTPServer(('127.0.0.1', 0), session.handler())
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        cmd = ['am', 'start', '-f', '0x10008000', '-n', COMPONENT, '--es', 'token', session.token, '--es', 'port', str(server.server_port), '--es', 'count', str(len(paths))]
        print('Launching graphical host. Confirm Run tests on the phone and keep it visible.', flush=True)
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=20)
        launch = proc.stdout + proc.stderr
        print(launch.strip(), flush=True)
        if proc.returncode or any(x in launch.lower() for x in ('error:', 'permission denial', 'exception')):
            print('Launch failed. Install v0.10 and run from foreground Termux.')
            return 2
        timeout = float(os.environ.get('GRAPHICS_TIMEOUT', '90'))
        passed = 0
        with (out / 'summary.txt').open('w') as summary:
            def log(message):
                print(message, flush=True)
                summary.write(message + '\n')
                summary.flush()
            log('Local graphics: PixelCopy + synthetic View touch (not system input injection)')
            for i, path in enumerate(paths):
                with session.condition:
                    ready = session.condition.wait_for(lambda: i in session.results, timeout=timeout)
                    files = session.results.get(i)
                if not ready:
                    log(f'FAIL: {path.name}: timeout; check APK screen, confirmation and Termux background access')
                    break
                dest = out / f'{i+1}-{path.name}'
                dest.mkdir()
                for name, data in files.items():
                    (dest / name).write_bytes(data)
                log(f'=== {path.name} ===\n' + files['report.txt'].decode('utf-8', errors='replace').strip())
                if files['status.txt'] == b'PASS\n':
                    passed += 1
            log(f'Graphics APK: {passed} passed, {len(paths)-passed} failed or incomplete\nReports: {out}')
        return 0 if passed == len(paths) else 1
    finally:
        server.shutdown()
        server.server_close()


if __name__ == '__main__':
    raise SystemExit(main())
