#pragma once

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstdio>

#include "Socket.cpp"

class ServerSocket {
 private:
  Socket listening_socket;

 public:
  ServerSocket(int port) {
    // initialise socketaddr struct
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    // allow fast restarts
    int opt = 1;
    setsockopt(listening_socket.fd(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    // try to bind
    if (bind(listening_socket.fd(), (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
      perror("Couldnt Bind");
    }
    // try listening
    if (listen(listening_socket.fd(), 10) < 0) {
      perror("Listening Failed");
    }
  }
  Socket acceptConnection() {
    int client_fd = accept(listening_socket.fd(), nullptr, nullptr);
    if (client_fd < 0) {
      perror("Accept Failed");
    }
    return Socket(client_fd);
  }
};