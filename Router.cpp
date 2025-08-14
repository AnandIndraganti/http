#pragma once

#include <bits/stdc++.h>
using namespace std;

#include "HttpRequest.cpp"
#include "HttpResponse.cpp"

using HttpHandler = std::function<HttpResponse(const HttpRequest&)>;

class Router {
 private:
  unordered_map<string, unordered_map<string, HttpHandler>> methodToPathToHandler;
  HttpHandler fallbackHandler;

 public:
  void add_route(const string& method, const string& path, HttpHandler handler) {
    methodToPathToHandler[method][path] = std::move(handler);
  }

  void set_fallback(HttpHandler handler) { fallbackHandler = std::move(handler); }

  HttpResponse route_request(const HttpRequest& req) const {
    auto mit = methodToPathToHandler.find(req.method);
    if (mit != methodToPathToHandler.end()) {
      const auto& pathMap = mit->second;
      auto pit = pathMap.find(req.path);
      if (pit != pathMap.end()) {
        return pit->second(req);
      }
    }

    if (fallbackHandler) {
      return fallbackHandler(req);
    }

    HttpResponse res;
    res.status_code = 404;
    res.status_message = "Not Found";
    res.headers["Content-Type"] = "text/html";
    res.body = "<h1>404 Not Found</h1>";
    return res;
  }
};


