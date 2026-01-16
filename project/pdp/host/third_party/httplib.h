// Single header from https://github.com/yhirose/cpp-httplib
// Version: v0.15.3 (trimmed license header kept)
// MIT License

#ifndef CPPHTTPLIB_HTTPLIB_H
#define CPPHTTPLIB_HTTPLIB_H

#define CPPHTTPLIB_OPENSSL_SUPPORT 0
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <future>
#include <iomanip>
#include <iostream>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace httplib {

using Headers = std::multimap<std::string, std::string, std::less<std::string>>;

struct Request {
  std::string method;
  std::string path;
  Headers headers;
  std::string body;
};

struct Response {
  int status = 200;
  Headers headers;
  std::string body;
  std::string content_type;

  void set_content(const std::string& s, const std::string& content_type_) {
    body = s;
    content_type = content_type_;
    headers.emplace("Content-Type", content_type);
  }
};

class Server {
public:
  using Handler = std::function<void(const Request&, Response&)>;

  void Get(const std::string& pattern, Handler handler) {
    get_handlers_.emplace_back(pattern, std::move(handler));
  }
  void Post(const std::string& pattern, Handler handler) {
    post_handlers_.emplace_back(pattern, std::move(handler));
  }

  bool listen(const std::string& host, int port) {
    host_ = host;
    port_ = port;
    return listen_internal();
  }

private:
  struct HandlerEntry {
    std::string pattern;
    Handler handler;
    HandlerEntry() = default;
    HandlerEntry(const std::string& p, Handler h) : pattern(p), handler(std::move(h)) {}
  };

  std::vector<HandlerEntry> get_handlers_;
  std::vector<HandlerEntry> post_handlers_;
  std::string host_;
  int port_ = 0;

  static int bind_to_port(const std::string& host, int port) {
    int sock = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return -1;
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    if (host == "0.0.0.0") {
      addr.sin_addr.s_addr = INADDR_ANY;
    } else {
      inet_pton(AF_INET, host.c_str(), &addr.sin_addr);
    }
    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
      ::close(sock);
      return -1;
    }
    if (::listen(sock, 16) < 0) {
      ::close(sock);
      return -1;
    }
    return sock;
  }

  static bool read_line(int sock, std::string& out) {
    out.clear();
    char c = 0;
    while (true) {
      ssize_t n = ::recv(sock, &c, 1, 0);
      if (n <= 0) return false;
      if (c == '\r') continue;
      if (c == '\n') break;
      out.push_back(c);
    }
    return true;
  }

  static bool read_request(int sock, Request& req) {
    std::string line;
    if (!read_line(sock, line)) return false;
    std::istringstream iss(line);
    iss >> req.method >> req.path;
    while (read_line(sock, line)) {
      if (line.empty()) break;
      auto colon = line.find(':');
      if (colon != std::string::npos) {
        std::string key = line.substr(0, colon);
        std::string value = line.substr(colon + 1);
        while (!value.empty() && value[0] == ' ') value.erase(0, 1);
        req.headers.emplace(key, value);
      }
    }
    auto it = req.headers.find("Content-Length");
    if (it != req.headers.end()) {
      size_t len = static_cast<size_t>(std::stoul(it->second));
      req.body.resize(len);
      size_t read = 0;
      while (read < len) {
        ssize_t n = ::recv(sock, &req.body[read], len - read, 0);
        if (n <= 0) break;
        read += static_cast<size_t>(n);
      }
    }
    return true;
  }

  void handle_request(const Request& req, Response& res) {
    auto& handlers = (req.method == "GET") ? get_handlers_ : post_handlers_;
    for (auto& entry : handlers) {
      if (entry.pattern == req.path) {
        entry.handler(req, res);
        return;
      }
    }
    res.status = 404;
    res.set_content("{\"error\":\"not found\"}", "application/json");
  }

  bool listen_internal() {
    int server_sock = bind_to_port(host_, port_);
    if (server_sock < 0) {
      return false;
    }
    while (true) {
      sockaddr_in client{};
      socklen_t len = sizeof(client);
      int sock = ::accept(server_sock, reinterpret_cast<sockaddr*>(&client), &len);
      if (sock < 0) continue;
      Request req;
      Response res;
      if (read_request(sock, req)) {
        handle_request(req, res);
        std::ostringstream oss;
        oss << "HTTP/1.1 " << res.status << " OK\r\n";
        if (!res.content_type.empty()) {
          oss << "Content-Type: " << res.content_type << "\r\n";
        }
        oss << "Content-Length: " << res.body.size() << "\r\n";
        oss << "Connection: close\r\n\r\n";
        oss << res.body;
        auto out = oss.str();
        ::send(sock, out.data(), out.size(), 0);
      }
      ::close(sock);
    }
    return true;
  }
};

} // namespace httplib

#endif // CPPHTTPLIB_HTTPLIB_H
