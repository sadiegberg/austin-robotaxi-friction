"""Preview the site at http://localhost:8765. The stock http.server queues only 5 connections and drops files."""
import functools, http.server, pathlib


class Server(http.server.ThreadingHTTPServer):
    request_queue_size = 128


site = pathlib.Path(__file__).resolve().parent / "site"
Server(("127.0.0.1", 8765), functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(site))).serve_forever()
