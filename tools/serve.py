# Small web server for testing. Nothing gets cached, so a refresh always shows the newest version.
#   py tools/serve.py 8130      then open http://127.0.0.1:8130/
import functools
import http.server
import pathlib
import sys


class FreshHandler(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *args):
        pass


port = int(sys.argv[1]) if len(sys.argv) > 1 else 8130
site = pathlib.Path(__file__).resolve().parent.parent
handler = functools.partial(FreshHandler, directory=str(site))
print(f"Open http://127.0.0.1:{port}/", flush=True)
http.server.ThreadingHTTPServer(("127.0.0.1", port), handler).serve_forever()
