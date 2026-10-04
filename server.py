import http.server
import socketserver
import os
import sys

PORT = 5000
DIRECTORY = os.path.dirname(os.path.abspath(__file__))

class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=DIRECTORY, **kwargs)

    def log_message(self, format, *args):
        # Clean logging
        sys.stderr.write(f"[{self.log_date_time_string()}] {format % args}\n")

if __name__ == '__main__':
    # Allow address reuse to prevent bind errors on fast restarts
    socketserver.TCPServer.allow_reuse_address = True
    try:
        with socketserver.TCPServer(("", PORT), Handler) as httpd:
            print(f"==================================================")
            print(f"  PROCESS STATE TRANSITION SIMULATOR WEB SERVER")
            print(f"  Live local URL: http://localhost:{PORT}")
            print(f"==================================================")
            httpd.serve_forever()
    except Exception as e:
        print(f"Error starting server on port {PORT}: {e}")
        # Try fallback port 5050
        ALT_PORT = 5050
        with socketserver.TCPServer(("", ALT_PORT), Handler) as httpd:
            print(f"Live local URL: http://localhost:{ALT_PORT}")
            httpd.serve_forever()
