#!/usr/bin/env python3
"""Serves a Generals Online web build on this computer for testing and replays.

The game runs its threads and audio on shared memory, which a browser allows only on a page served with the
cross-origin isolation headers. This server sends them and listens on the loopback address only.
"""

import argparse
import functools
import http.server
import os
import sys


class IsolatedHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        '.js': 'text/javascript',
        '.wasm': 'application/wasm',
    }

    allowed_hosts = set()

    # A page on another site can point its own host name at 127.0.0.1, so only requests for this computer are served.
    def parse_request(self):
        if not super().parse_request():
            return False
        if self.headers.get('Host', '').lower() not in self.allowed_hosts:
            self.send_error(403, 'Only localhost may load this page')
            return False
        return True

    def end_headers(self):
        self.send_header('Cross-Origin-Opener-Policy', 'same-origin')
        self.send_header('Cross-Origin-Embedder-Policy', 'require-corp')
        # A rebuilt game must not run against a cached script of the previous build.
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('folder', nargs='?', default=here,
                        help='folder with index.html and genonline_zerohour.js, by default the folder of this script')
    parser.add_argument('--port', type=int, default=8000, help='port to listen on, 8000 by default')
    args = parser.parse_args()

    folder = os.path.abspath(args.folder)
    if not os.path.isfile(os.path.join(folder, 'genonline_zerohour.js')):
        sys.exit(f'{folder} has no genonline_zerohour.js. Pass the folder of a web build.')

    IsolatedHandler.allowed_hosts = {f'localhost:{args.port}', f'127.0.0.1:{args.port}'}
    handler = functools.partial(IsolatedHandler, directory=folder)
    with http.server.ThreadingHTTPServer(('127.0.0.1', args.port), handler) as server:
        print(f'Serving {folder} at http://localhost:{args.port}/ (Ctrl+C stops it)')
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == '__main__':
    main()
