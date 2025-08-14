# C++ Minimal HTTP Server

Small multithreaded HTTP/1.1 server (C++17) with a basic router and static file serving from `public`.

Build (WSL):
- VS Code task: C/C++: g++-13 build active file
- Or: /usr/bin/g++-13 -std=c++17 -O2 -pthread main.cpp -o server

Run:
- ./server, then open http://localhost:8080/

Planned features:
- Keep-Alive + pipelining
- Chunked transfer encoding
- Caching headers (ETag/Last-Modified)
- TLS (reverse proxy or OpenSSL)
- WebSockets
