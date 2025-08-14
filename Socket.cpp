#pragma once

#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
class Socket {
 private:
  int socket_fd = -1;  //-> file descriptor
 public:
  Socket() {
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
      perror("Socket failed");
    }
  }
  ~Socket() {
    if (socket_fd >= 0) {
      close(socket_fd);
    }
  }
  Socket(const Socket &) = delete;  //-> deleting copy constructor
  Socket &operator=(const Socket &) =
      delete;  //-> deleting copy assignment operator
  Socket(Socket &&other) noexcept
      : socket_fd(other.socket_fd) {  //-> move constructor
    other.socket_fd = -1;
  }
  Socket &operator=(Socket &&other) noexcept {  // -> move assignment operator
    if (this != &other) {
      if (socket_fd >= 0) close(socket_fd);
      socket_fd = other.socket_fd;
      other.socket_fd = -1;
    }
    return *this;
  }
  // create a socket with given fd
  Socket(int fd) : socket_fd(fd) {}
  // get fd
  int fd() const { return socket_fd; }
};
