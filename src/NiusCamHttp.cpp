#ifdef NIUSCAM_HTTP_IMPLEMENTATION

#include "NiusCamHttp.h"

#include <lwip/sockets.h>
#include <lwip/tcp.h>

namespace NiusCam {

static const char kIndex[] =
    "<!doctype html><meta name=viewport content='width=device-width'>"
    "<title>NiusCam</"
    "title><style>body{margin:0;background:#111;color:#eee;font:16px "
    "sans-serif;text-align:center}"
    "img{max-width:100%;height:auto}</style><h1>NiusCam</h1><img "
    "src='/stream'>";
static const char kPartHeader[] =
    "\r\n--niuscam\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

NIUSCAM_OPTIONAL_INLINE HttpStreamServer::HttpStreamServer()
    : camera_(nullptr), server_(nullptr) {}
NIUSCAM_OPTIONAL_INLINE HttpStreamServer::~HttpStreamServer() { end(); }

NIUSCAM_OPTIONAL_INLINE Result HttpStreamServer::begin(Camera &camera,
                                                       uint16_t port) {
  if (server_ || !camera.isReady() || port == 0)
    return Result(Error::InvalidArgument);
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = port;
  config.ctrl_port = port == 65535 ? 32768 : port + 1;
  config.max_uri_handlers = 4;
  config.stack_size = 6144;
  if (httpd_start(&server_, &config) != ESP_OK)
    return Result(Error::NetworkFailed);
  camera_ = &camera;
  httpd_uri_t root = {};
  root.uri = "/";
  root.method = HTTP_GET;
  root.handler = rootHandler;
  root.user_ctx = this;
  httpd_uri_t snapshot = {};
  snapshot.uri = "/snapshot.jpg";
  snapshot.method = HTTP_GET;
  snapshot.handler = snapshotHandler;
  snapshot.user_ctx = this;
  httpd_uri_t stream = {};
  stream.uri = "/stream";
  stream.method = HTTP_GET;
  stream.handler = streamHandler;
  stream.user_ctx = this;
  if (httpd_register_uri_handler(server_, &root) != ESP_OK ||
      httpd_register_uri_handler(server_, &snapshot) != ESP_OK ||
      httpd_register_uri_handler(server_, &stream) != ESP_OK) {
    end();
    return Result(Error::NetworkFailed);
  }
  return Result();
}

NIUSCAM_OPTIONAL_INLINE void HttpStreamServer::end() {
  if (server_)
    httpd_stop(server_);
  server_ = nullptr;
  camera_ = nullptr;
}

NIUSCAM_OPTIONAL_INLINE esp_err_t
HttpStreamServer::rootHandler(httpd_req_t *request) {
  httpd_resp_set_type(request, "text/html");
  return httpd_resp_send(request, kIndex, HTTPD_RESP_USE_STRLEN);
}

NIUSCAM_OPTIONAL_INLINE esp_err_t
HttpStreamServer::snapshotHandler(httpd_req_t *request) {
  HttpStreamServer *self = static_cast<HttpStreamServer *>(request->user_ctx);
  Frame frame = self->camera_->capture();
  if (!frame || frame.nativeFormat() != PIXFORMAT_JPEG)
    return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR,
                               "capture failed");
  httpd_resp_set_type(request, "image/jpeg");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  return httpd_resp_send(request, reinterpret_cast<const char *>(frame.data()),
                         frame.size());
}

NIUSCAM_OPTIONAL_INLINE esp_err_t
HttpStreamServer::streamHandler(httpd_req_t *request) {
  HttpStreamServer *self = static_cast<HttpStreamServer *>(request->user_ctx);
  httpd_resp_set_type(request, "multipart/x-mixed-replace;boundary=niuscam");
  httpd_resp_set_hdr(request, "Access-Control-Allow-Origin", "*");
  const int socket = httpd_req_to_sockfd(request);
  const int noDelay = 1;
  setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &noDelay, sizeof(noDelay));
  char header[96];
  while (self->camera_ && self->camera_->isReady()) {
    Frame frame = self->camera_->capture();
    if (!frame || frame.nativeFormat() != PIXFORMAT_JPEG)
      return ESP_FAIL;
    const int length = snprintf(header, sizeof(header), kPartHeader,
                                static_cast<unsigned>(frame.size()));
    if (length <= 0 || static_cast<size_t>(length) >= sizeof(header))
      return ESP_FAIL;
    if (httpd_resp_send_chunk(request, header, length) != ESP_OK ||
        httpd_resp_send_chunk(request,
                              reinterpret_cast<const char *>(frame.data()),
                              frame.size()) != ESP_OK)
      break;
    delay(0);
  }
  httpd_resp_send_chunk(request, nullptr, 0);
  return ESP_OK;
}

} // namespace NiusCam

#endif // NIUSCAM_HTTP_IMPLEMENTATION
