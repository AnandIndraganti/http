#pragma once

#include <bits/stdc++.h>
using namespace std;

class HttpResponse {
 public:
  int status_code = 200;
  string status_message = "OK";
  map<string, string> headers;
  string body;
  string toString() const;
};

string HttpResponse::toString() const {
  // Build status line
  string response;
  response +=
      "HTTP/1.1 " + to_string(status_code) + " " + status_message + "\r\n";

  // Copy headers so we can ensure Content-Length/Type are present
  map<string, string> all_headers = headers;
  if (all_headers.find("Content-Type") == all_headers.end()) {
    all_headers["Content-Type"] = "text/plain";
  }
  if (all_headers.find("Content-Length") == all_headers.end()) {
    all_headers["Content-Length"] = to_string(body.size());
  }

  for (const auto &kv : all_headers) {
    response += kv.first + ": " + kv.second + "\r\n";
  }

  response += "\r\n";
  response += body;
  return response;
}