#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>
#include <vector>
#include <memory>

#include "HttpRequest.cpp"
#include "HttpResponse.cpp"
#include "Router.cpp"
#include "ServerSocket.cpp"
#include "ThreadPool.cpp"
using namespace std;

string getMimeType(const string& path) {
  size_t dot = path.find_last_of('.');
  string kind = (dot == string::npos) ? "" : path.substr(dot + 1);
  if (kind == "html" || kind == "htm") return "text/html";
  if (kind == "css") return "text/css";
  if (kind == "js") return "application/javascript";
  if (kind == "json") return "application/json";
  if (kind == "png") return "image/png";
  if (kind == "jpg" || kind == "jpeg") return "image/jpeg";
  if (kind == "gif") return "image/gif";
  if (kind == "svg") return "image/svg+xml";
  if (kind == "txt") return "text/plain";
  return "application/octet-stream";
}
string pathToRoute(const string& path) {
  string cur = path;
  if (path.empty() || path[0] != '/') cur = "/" + cur;
  if (path.find("..") != string::npos || path == "/") cur = "/index.html";
  return cur;
}

extern Router router;  // defined below in this file
void handleClient(Socket client_socket, const Router& router) {
  // --- Part 1: Read all headers ---
  const size_t MAX_HEADER_BYTES = 16 * 1024;
  const size_t MAX_BODY_BYTES = 4 * 1024 * 1024;
  std::string request_str;
  char buffer[4096];
  while (request_str.find("\r\n\r\n") == std::string::npos) {
    int bytes_read = recv(client_socket.fd(), buffer, sizeof(buffer), 0);
    if (bytes_read <= 0) {
      return;  // disconnect/error
    }
    request_str.append(buffer, bytes_read);
    if (request_str.size() > MAX_HEADER_BYTES) {
      HttpResponse res;
      res.status_code = 431;
      res.status_message = "Request Header Fields Too Large";
      res.headers["Content-Type"] = "text/plain";
      res.body = "Headers too large";
      auto s = res.toString();
      send(client_socket.fd(), s.c_str(), s.size(), 0);
      return;
    }
  }

  // --- Part 2: Parse headers and check for a body ---
  HttpRequest request = HttpRequest::parse(request_str);
  
  // Check for Content-Length to read the rest of the body
  auto it = request.headers.find("content-length");
  if (it != request.headers.end()) {
      try {
          int content_length = std::stoi(it->second);
      if (content_length < 0 || (size_t)content_length > MAX_BODY_BYTES) {
        HttpResponse res;
        res.status_code = 413;
        res.status_message = "Payload Too Large";
        res.headers["Content-Type"] = "text/plain";
        res.body = "Body too large";
        auto s = res.toString();
        send(client_socket.fd(), s.c_str(), s.size(), 0);
        return;
      }
          size_t header_size = request_str.find("\r\n\r\n") + 4;
          
          // The body we already read is whatever came after the headers
          std::string existing_body = request_str.substr(header_size);

          // Read the remaining bytes of the body
           while (existing_body.length() < (size_t)content_length) {
              int bytes_read = recv(client_socket.fd(), buffer, sizeof(buffer), 0);
              if (bytes_read <= 0) break; // Client disconnected
              existing_body.append(buffer, bytes_read);
          }
          request.body = existing_body;

      } catch (const std::exception& e) {
          // Failed to parse Content-Length, handle error
          std::cerr << "Invalid Content-Length: " << e.what() << std::endl;
           HttpResponse res;
           res.status_code = 400;
           res.status_message = "Bad Request";
           res.headers["Content-Type"] = "text/plain";
           res.body = "Invalid Content-Length";
           auto s = res.toString();
           send(client_socket.fd(), s.c_str(), s.size(), 0);
           return;
      }
  }
  // If method is POST/PUT/PATCH and no content-length but body expected -> 411
  if ((request.method == "POST" || request.method == "PUT" || request.method == "PATCH") &&
      request.headers.find("content-length") == request.headers.end()) {
    HttpResponse res;
    res.status_code = 411;
    res.status_message = "Length Required";
    res.headers["Content-Type"] = "text/plain";
    res.body = "Content-Length required";
    auto s = res.toString();
    send(client_socket.fd(), s.c_str(), s.size(), 0);
    return;
  }
  
  // --- Part 3: Route the complete request ---
  HttpResponse response = router.route_request(request);

  std::string response_str = response.toString();
  if (request.method == "HEAD") {
    // Send only headers with proper Content-Length
    // Body is already incorporated in Content-Length by toString(); to omit body, send only up to CRLFCRLF
    auto header_end = response_str.find("\r\n\r\n");
    if (header_end != std::string::npos) {
      std::string only_headers = response_str.substr(0, header_end + 4);
      send(client_socket.fd(), only_headers.c_str(), only_headers.size(), 0);
    } else {
      send(client_socket.fd(), response_str.c_str(), response_str.length(), 0);
    }
  } else {
    send(client_socket.fd(), response_str.c_str(), response_str.length(), 0);
  }
}
// void handleClient(Socket client_socket) {
//   char buffer[4096] = {0};
//   read(client_socket.fd(), buffer, 4096);  // Read request from socket

//   // 1. Parse the buffer into an HttpRequest object
//   HttpRequest request = HttpRequest::parse(buffer);

//   // 2. Decide what to do (routing)
//   HttpResponse response = router.route_request(request);
//   std::string response_str = response.toString();
//   send(client_socket.fd(), response_str.c_str(), response_str.length(), 0);
//   // string route = pathToRoute(request.path);
//   // route = "./public" + route;

//   // ifstream file(route, ios::binary);
//   // if (file) {
//   //   response.status_code = 200;
//   //   response.status_message = "OK";
//   //   stringstream buffer;
//   //   buffer << file.rdbuf();
//   //   response.body = buffer.str();
//   //   response.headers["Content-Type"] = getMimeType(route);
//   // } else {
//   //   response.status_code = 404;
//   //   response.status_message = "Not Found";
//   //   response.body = "<h1>404 Not Found</h1>";
//   //   response.headers["Content-Type"] = "text/html";
//   // }

//   // // 3. Convert the HttpResponse to a string
//   // std::string response_str = response.toString();

//   // // 4. Send the response back
//   // send(client_socket.fd(), response_str.c_str(), response_str.length(), 0);
// }

Router router;  // global instance used by handleClient

int main() {
  const int PORT = 8080;
  const int THREAD_COUNT = std::thread::hardware_concurrency() > 0
                               ? std::thread::hardware_concurrency()
                               : 8;
  ThreadPool pool(THREAD_COUNT);
  ServerSocket server(PORT);
  // 1. Configure routes on the global router

  // 2. Define and add a handler for an API route
  router.add_route("GET", "/api/status", [](const HttpRequest& req) {
    HttpResponse res;
    res.status_code = 200;
    res.body = "{\"status\": \"ok\", \"service\": \"C++ HTTP Server\"}";
    res.headers["Content-Type"] = "application/json";
    return res;
  });
  router.add_route("POST", "/api/echo", [](const HttpRequest& req) {
    HttpResponse res;
    res.status_code = 200;
    res.body = req.body; // Echo the body back
    res.headers["Content-Type"] = req.headers.count("Content-Type") ? req.headers.at("Content-Type") : "text/plain";
    return res;
});
  // 3. Define the static file serving logic as the fallback handler
  router.set_fallback([](const HttpRequest& req) {
    HttpResponse res;
    std::string path = req.path;
    if (path == "/") path = "/index.html";  // Default page

    // Security check
    if (path.find("..") != std::string::npos) {
      res.status_code = 400;
      res.body = "<h1>400 Bad Request</h1>";
      return res;
    }

    std::ifstream file("./public" + path, std::ios::binary);
    if (file) {
      res.status_code = 200;
      std::stringstream buffer;
      buffer << file.rdbuf();
      res.body = buffer.str();
      res.headers["Content-Type"] = getMimeType(path);
    } else {
      res.status_code = 404;
      res.body = "<h1>404 Not Found</h1>";
    }
    return res;
  });

  cout << "Server listening on port " << PORT << " with " << THREAD_COUNT
       << " worker threads..." << endl;

  while (true) {
    // acceptConnection returns a new Socket object for the client
    Socket client = server.acceptConnection();

    // Create a new thread to handle this client.
    // std::move transfers ownership of the socket to the thread.
  pool.enqueue([clientPtr = std::make_shared<Socket>(std::move(client))]() mutable {
    handleClient(std::move(*clientPtr),router);
  });
  }

  return 0;
}