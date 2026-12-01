import pathlib
import socket
import socketserver
import subprocess
import sys
import tempfile
import threading

class Tcp(socketserver.StreamRequestHandler):
    def handle(self):
        data = self.rfile.readline()
        self.wfile.write(b'echo:' + data)
        self.wfile.write(b'complete')

class Udp(socketserver.BaseRequestHandler):
    def handle(self):
        data, server = self.request
        server.sendto(b'echo:' + data, self.client_address)

class Ftp(socketserver.StreamRequestHandler):
    def handle(self):
        passive = None
        self.wfile.write(b'220-local fixture\r\n220 ready\r\n')
        try:
            while line := self.rfile.readline():
                cmd = line.decode('utf-8').strip()
                if cmd == 'USER test': reply = b'331 password required\r\n'
                elif cmd == 'PASS local': reply = b'230 logged in\r\n'
                elif cmd == 'TYPE A': reply = b'200 text mode\r\n'
                elif cmd == 'EPSV':
                    passive = socket.socket(); passive.bind(('127.0.0.1', 0)); passive.listen(1); passive.settimeout(5)
                    reply = f'229 Entering Extended Passive Mode (|||{passive.getsockname()[1]}|)\r\n'.encode()
                elif cmd == 'RETR demo.txt' and passive:
                    self.wfile.write(b'150 opening\r\n'); self.wfile.flush()
                    with passive.accept()[0] as data:
                        data.sendall(b'Native Lisp FTP fixture\n')
                    passive.close(); passive = None
                    reply = b'226 transfer complete\r\n'
                elif cmd == 'QUIT':
                    self.wfile.write(b'221 bye\r\n'); return
                else: reply = b'550 rejected\r\n'
                self.wfile.write(reply); self.wfile.flush()
        finally:
            if passive: passive.close()

servers = [socketserver.ThreadingTCPServer(('127.0.0.1',0), Tcp),
           socketserver.ThreadingUDPServer(('127.0.0.1',0), Udp),
           socketserver.ThreadingTCPServer(('127.0.0.1',0), Ftp)]
for server in servers:
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
ports = [server.server_address[1] for server in servers]
source = f'''(def s (tcp-connect "127.0.0.1" {ports[0]}))
(assert-equal 5 (tcp-send s "ping\\n"))
(assert-equal "echo:ping" (tcp-read-line s))
(assert-equal "complete" (tcp-read-all s))
(assert-equal true (socket-close s))
(assert-equal true (socket-close s))
(assert-equal "echo:ping" (udp-exchange "127.0.0.1" {ports[1]} "ping"))
(assert-equal "Native Lisp FTP fixture\\n" (ftp-get-text "127.0.0.1" {ports[2]} "test" "local" "demo.txt"))
(assert-equal 7 (unwind-protect 7 unit))
(def cleaned false)
(assert-equal 8 (unwind-protect 8 (set cleaned true)))
(assert-equal true cleaned)
(assert-equal 4 (text-length "abcd"))
(assert-equal "bc" (text-slice "abcd" 1 3))
(print "12 TCP, UDP, FTP and cleanup checks passed")
'''
try:
    with tempfile.TemporaryDirectory() as d:
        test = pathlib.Path(d) / 'network.lisp'; test.write_text(source)
        subprocess.run([sys.argv[1], 'run', 'lib/ftp.lisp', str(test)], check=True, timeout=30)
finally:
    for server in servers: server.shutdown(); server.server_close()
