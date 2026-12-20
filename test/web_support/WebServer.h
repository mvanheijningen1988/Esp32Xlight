#pragma once

#include <Arduino.h>
#include <functional>
#include <map>
#include <string>

enum HTTPMethod { HTTP_GET, HTTP_POST };
struct FakeWebServer {
  std::map<std::string, std::function<void()>> handlers;
  std::map<std::string, String> args;
  std::string path;
  HTTPMethod method = HTTP_GET;
  int status = 0;
  std::map<std::string, std::string> headers;
  std::string contentType;
  std::string body;
};
extern FakeWebServer fakeWeb;

class WebServer {
 public:
  explicit WebServer(int) {}
  void on(const char* path, HTTPMethod method, std::function<void()> handler) {
    fakeWeb.handlers[std::to_string(method) + path] = handler;
  }
  void onNotFound(std::function<void()> handler) { notFound_ = handler; }
  void begin() {}
  void handleClient() {
    if (fakeWeb.path.empty()) return;
    const auto found = fakeWeb.handlers.find(std::to_string(fakeWeb.method) + fakeWeb.path);
    fakeWeb.path.clear();
    if (found != fakeWeb.handlers.end()) found->second();
    else notFound_();
  }
  bool hasArg(const String& name) { return fakeWeb.args.count(name.c_str()) != 0; }
  String arg(const String& name) { return fakeWeb.args[name.c_str()]; }
  void sendHeader(const char* name, const char* value) { fakeWeb.headers[name] = value; }
  void send(int status, const char* contentType, const String& body) {
    fakeWeb.status = status;
    fakeWeb.contentType = contentType;
    fakeWeb.body = body.c_str();
  }

 private:
  std::function<void()> notFound_;
};
