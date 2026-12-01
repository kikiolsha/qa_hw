#include "http/http_client.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <format>
#include <memory>
#include <utility>

namespace pizza::testing {
namespace {
struct CurlRuntime {
  CURLcode status_{curl_global_init(CURL_GLOBAL_DEFAULT)};
  ~CurlRuntime() {
    if (status_ == CURLE_OK)
      curl_global_cleanup();
  }
};

std::size_t AppendBody(char *data, std::size_t size, std::size_t count, void *target) noexcept {
  try {
    static_cast<std::string *>(target)->append(data, size * count);
    return size * count;
  } catch (...) {
    return 0;
  }
}

std::size_t AppendHeader(char *data, std::size_t size, std::size_t count, void *target) noexcept {
  try {
    const std::string_view line{data, size * count};
    if (const auto colon = line.find(':'); colon != std::string_view::npos) {
      std::string name{line.substr(0, colon)};
      std::ranges::transform(name, name.begin(),
                             [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
      auto value = line.substr(colon + 1);
      const auto first = value.find_first_not_of(" \t");
      value = first == std::string_view::npos ? std::string_view{} : value.substr(first);
      const auto last = value.find_last_not_of(" \t\r\n");
      value = last == std::string_view::npos ? std::string_view{} : value.substr(0, last + 1);
      static_cast<HttpResponse *>(target)->headers_.insert_or_assign(std::move(name), value);
    }
    return size * count;
  } catch (...) {
    return 0;
  }
}
}  // namespace

std::string_view MethodName(HttpMethod method) {
  switch (method) {
  case HttpMethod::kGet:
    return "GET";
  case HttpMethod::kPost:
    return "POST";
  case HttpMethod::kPatch:
    return "PATCH";
  case HttpMethod::kDelete:
    return "DELETE";
  }
  std::unreachable();
}

std::string EncodeUrlComponent(std::string_view value) {
  constexpr std::string_view kDigits = "0123456789ABCDEF";
  std::string encoded;
  for (const unsigned char c : value) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
        c == '_' || c == '.' || c == '~') {
      encoded += static_cast<char>(c);
    } else {
      encoded += '%';
      encoded += kDigits[c >> 4];
      encoded += kDigits[c & 0x0F];
    }
  }
  return encoded;
}

Result<Json> HttpResponse::ParseJson() const {
  auto parsed = Json::parse(body_, nullptr, false);
  if (parsed.is_discarded()) {
    return std::unexpected(
        Error{ErrorKind::kInvalidJson,
              std::format("HTTP {} response is not valid JSON: {}", status_code_, body_)});
  }
  return parsed;
}

std::string_view HttpResponse::Header(std::string_view lower_case_name) const {
  const auto found = headers_.find(lower_case_name);
  return found == headers_.end() ? std::string_view{} : found->second;
}

HttpClient::HttpClient(TestConfig config, ExchangeObserver observer)
    : config_(std::move(config)), observer_(std::move(observer)) {}

HttpResult HttpClient::Send(const HttpRequest &request) const {
  auto response = Perform(request);
  if (observer_)
    observer_(request, response);
  return response;
}

HttpResult HttpClient::Perform(const HttpRequest &request) const {
  static const CurlRuntime kRuntime;
  if (kRuntime.status_ != CURLE_OK) {
    return std::unexpected(Error{ErrorKind::kTransport, "Cannot initialize libcurl"});
  }
  const std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle{curl_easy_init(),
                                                                   curl_easy_cleanup};
  if (!handle)
    return std::unexpected(Error{ErrorKind::kTransport, "Cannot allocate curl handle"});
  if (!request.path_.starts_with('/')) {
    return std::unexpected(Error{ErrorKind::kConfiguration, "Request path must start with /"});
  }

  HttpResponse response;
  std::array<char, CURL_ERROR_SIZE> error_buffer{};
  const auto url = config_.base_url_ + request.path_;
  const std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers{
      curl_slist_append(nullptr, "Content-Type: application/json"), curl_slist_free_all};
  if (!headers)
    return std::unexpected(Error{ErrorKind::kTransport, "Cannot allocate HTTP headers"});

  CURLcode option_status = CURLE_OK;
  const auto set_option = [&]<typename Value>(CURLoption option, Value value) {
    if (option_status == CURLE_OK)
      option_status = curl_easy_setopt(handle.get(), option, value);
  };
  set_option(CURLOPT_URL, url.c_str());
  set_option(CURLOPT_CUSTOMREQUEST, MethodName(request.method_).data());
  set_option(CURLOPT_HTTPHEADER, headers.get());
  set_option(CURLOPT_TIMEOUT_MS, static_cast<long>(config_.request_timeout_.count()));
  set_option(CURLOPT_CONNECTTIMEOUT_MS, static_cast<long>(config_.connect_timeout_.count()));
  set_option(CURLOPT_NOSIGNAL, 1L);
  set_option(CURLOPT_NOPROXY, "localhost,127.0.0.1,::1");
  set_option(CURLOPT_PROTOCOLS_STR, "http,https");
  set_option(CURLOPT_ERRORBUFFER, error_buffer.data());
  set_option(CURLOPT_WRITEFUNCTION, &AppendBody);
  set_option(CURLOPT_WRITEDATA, &response.body_);
  set_option(CURLOPT_HEADERFUNCTION, &AppendHeader);
  set_option(CURLOPT_HEADERDATA, &response);
  if (request.body_) {
    set_option(CURLOPT_POSTFIELDS, request.body_->data());
    set_option(CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(request.body_->size()));
  }
  if (option_status != CURLE_OK) {
    return std::unexpected(Error{ErrorKind::kTransport, curl_easy_strerror(option_status)});
  }
  const auto start = std::chrono::steady_clock::now();
  const auto status = curl_easy_perform(handle.get());
  response.elapsed_ = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - start);
  if (status != CURLE_OK) {
    return std::unexpected(Error{
        ErrorKind::kTransport,
        std::format("{} {}: {}", MethodName(request.method_), url,
                    error_buffer.front() ? error_buffer.data() : curl_easy_strerror(status))});
  }
  const auto info_status =
      curl_easy_getinfo(handle.get(), CURLINFO_RESPONSE_CODE, &response.status_code_);
  if (info_status != CURLE_OK) {
    return std::unexpected(Error{ErrorKind::kTransport, curl_easy_strerror(info_status)});
  }
  return response;
}

}  // namespace pizza::testing
