#include "webdriver/http_transport.hpp"

#include <curl/curl.h>

#include <format>
#include <memory>

namespace qa::web {
namespace {
std::size_t WriteBody(char *data, std::size_t size, std::size_t count, void *context) {
  try {
    static_cast<std::string *>(context)->append(data, size * count);
    return size * count;
  } catch (...) {
    return 0;
  }
}

std::string_view MethodName(HttpMethod method) {
  switch (method) {
  case HttpMethod::kGet:
    return "GET";
  case HttpMethod::kPost:
    return "POST";
  case HttpMethod::kDelete:
    return "DELETE";
  }
  return "GET";
}
}  // namespace

HttpTransport::HttpTransport(std::string base_url) : base_url_(std::move(base_url)) {}

Result<HttpReply> HttpTransport::Send(HttpMethod method, std::string_view path,
                                      std::optional<Json> body) const {
  std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle{curl_easy_init(), &curl_easy_cleanup};
  if (!handle)
    return std::unexpected(Error{ErrorKind::kTransport, "Cannot initialize libcurl"});
  const auto url = base_url_ + std::string{path};
  const auto payload = body ? body->dump() : std::string{};
  std::string response;
  std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers{
      curl_slist_append(nullptr, "Content-Type: application/json"), &curl_slist_free_all};
  if (!headers)
    return std::unexpected(Error{ErrorKind::kTransport, "Cannot allocate HTTP headers"});

  CURLcode option_status = CURLE_OK;
  auto set_option = [&](CURLoption option, auto value) {
    if (option_status == CURLE_OK)
      option_status = curl_easy_setopt(handle.get(), option, value);
  };
  set_option(CURLOPT_URL, url.c_str());
  set_option(CURLOPT_CUSTOMREQUEST, MethodName(method).data());
  set_option(CURLOPT_HTTPHEADER, headers.get());
  set_option(CURLOPT_WRITEFUNCTION, &WriteBody);
  set_option(CURLOPT_WRITEDATA, &response);
  set_option(CURLOPT_NOSIGNAL, 1L);
  set_option(CURLOPT_NOPROXY, "*");
  set_option(CURLOPT_CONNECTTIMEOUT_MS, 5'000L);
  set_option(CURLOPT_TIMEOUT_MS, 30'000L);
  if (body) {
    set_option(CURLOPT_POSTFIELDS, payload.data());
    set_option(CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(payload.size()));
  }
  if (option_status != CURLE_OK) {
    return std::unexpected(Error{ErrorKind::kTransport,
                                 std::format("{}: {}", url, curl_easy_strerror(option_status))});
  }
  const auto perform_status = curl_easy_perform(handle.get());
  if (perform_status != CURLE_OK) {
    return std::unexpected(Error{ErrorKind::kTransport,
                                 std::format("{}: {}", url, curl_easy_strerror(perform_status))});
  }
  long status_code{};
  if (curl_easy_getinfo(handle.get(), CURLINFO_RESPONSE_CODE, &status_code) != CURLE_OK)
    return std::unexpected(Error{ErrorKind::kTransport, "Cannot read HTTP status"});
  Json parsed = response.empty() ? Json::object() : Json::parse(response, nullptr, false);
  if (parsed.is_discarded())
    return std::unexpected(Error{ErrorKind::kProtocol, std::format("Invalid JSON from {}", url)});
  return HttpReply{status_code, std::move(parsed)};
}

}  // namespace qa::web
