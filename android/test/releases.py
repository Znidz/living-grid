# A stand-in for GitHub's releases, for android/try.sh: "latest" leads to version 9.9, which is the file build/next.apk.
import http.server
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(s):
        if s.path.endswith('/latest'): s.send_response(302); s.send_header('Location', 'http://127.0.0.1:8099/releases/tag/v9.9'); s.send_header('Content-Length', '0'); s.end_headers(); return
        b = open('build/next.apk', 'rb').read(); s.send_response(200); s.send_header('Content-Length', str(len(b))); s.end_headers(); s.wfile.write(b)
http.server.ThreadingHTTPServer(('127.0.0.1', 8099), H).serve_forever()
