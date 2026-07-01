#pragma once

#include "NiusCam.h"

#include <esp_http_server.h>

namespace NiusCam {

class HttpStreamServer {
public:
  HttpStreamServer();
  ~HttpStreamServer();
  HttpStreamServer(const HttpStreamServer &) = delete;
  HttpStreamServer &operator=(const HttpStreamServer &) = delete;
  Result begin(Camera &camera, uint16_t port = 80);
  void end();
  bool running() const { return server_ != nullptr; }

private:
  static esp_err_t rootHandler(httpd_req_t *request);
  static esp_err_t snapshotHandler(httpd_req_t *request);
  static esp_err_t streamHandler(httpd_req_t *request);
  Camera *camera_;
  httpd_handle_t server_;
};

} // namespace NiusCam

#define NIUSCAM_HTTP_IMPLEMENTATION
#define NIUSCAM_OPTIONAL_INLINE inline
#include "NiusCamHttp.cpp"
#undef NIUSCAM_OPTIONAL_INLINE
#undef NIUSCAM_HTTP_IMPLEMENTATION
