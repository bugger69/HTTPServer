# HTTP Server

This time I'm building a HTTP server from scratch using TCP primitives. I'll make a server that handles basic GET/POST requests, and along with that serves files and handles multiple concurrent connections.

Build command:
```bash
gcc server.c -o server.exe -lws2_32
```