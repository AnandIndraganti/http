#pragma once

#include <bits/stdc++.h>
using namespace std;
class HttpRequest {
 public:
  string method;
  string path;
  map<string, string> headers;
  string body;
  static HttpRequest parse(const string &raw_request);
};

// Minimal HTTP parser suitable for this demo server
HttpRequest HttpRequest::parse(const string &raw_request) {
  HttpRequest request;

  const string header_body_sep = "\r\n\r\n";
  size_t sep_pos = raw_request.find(header_body_sep);
  string header_part = raw_request.substr(
      0, sep_pos == string::npos ? raw_request.size() : sep_pos);
  request.body = (sep_pos == string::npos)
                     ? string()
                     : raw_request.substr(sep_pos + header_body_sep.size());

  vector<string> lines;
  {
    string line;
    stringstream ss(header_part);
    while (getline(ss, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      lines.push_back(line);
    }
  }

  if (!lines.empty()) {
    stringstream rl(lines[0]);
    rl >> request.method;
    rl >> request.path;
    // ignore HTTP version
  }

  for (size_t i = 1; i < lines.size(); ++i) {
    const string &line = lines[i];
    if (line.empty()) continue;
    size_t colon = line.find(':');
    if (colon == string::npos) continue;
    string key = line.substr(0, colon);
    string value = line.substr(colon + 1);
    auto ltrim = [](string &s) {
      s.erase(s.begin(), find_if(s.begin(), s.end(),
                                 [](unsigned char c) { return !isspace(c); }));
    };
    auto rtrim = [](string &s) {
      s.erase(find_if(s.rbegin(), s.rend(),
                      [](unsigned char c) { return !isspace(c); })
                  .base(),
              s.end());
    };
    auto toLowerInPlace = [](string &s) {
      transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
    };
    ltrim(key);
    rtrim(key);
    ltrim(value);
    rtrim(value);
    toLowerInPlace(key);  // normalize header key for predictable lookups
    request.headers[key] = value;
  }

  return request;
}