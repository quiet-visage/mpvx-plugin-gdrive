#pragma once

// The SDK's HTTP client, in mpvx::cloud.

#include "cloud/types.hpp"
#include "sdk/http.hpp"

namespace mpvx::cloud {

using sdk::backoff_delay;
using sdk::debug_log;
using sdk::form_encode;
using sdk::http_perform;
using sdk::HttpRequest;
using sdk::HttpResponse;
using sdk::sleep_cancellable;
using sdk::url_escape;

// Google API error body → Error (reason from error.errors[0].reason). Defined in json.cpp.
[[nodiscard]] Error api_error_from(const HttpResponse& r);

} // namespace mpvx::cloud
