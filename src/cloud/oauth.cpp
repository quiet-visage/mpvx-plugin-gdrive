#include "cloud/oauth.hpp"

#include "cloud/http.hpp"
#include "cloud/json.hpp"
#include "cloud/wire/oauth.hpp"

#include <sys/random.h>

#include <array>
#include <bit>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <format>

namespace mpvx::cloud::oauth {

std::string base64url(std::string_view bytes) {
    static constexpr char kAlpha[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    out.reserve((bytes.size() * 4 + 2) / 3);
    std::size_t i = 0;
    auto at = [&](std::size_t k) { return static_cast<uint32_t>(static_cast<unsigned char>(bytes[k])); };
    for (; i + 3 <= bytes.size(); i += 3) {
        const uint32_t v = (at(i) << 16) | (at(i + 1) << 8) | at(i + 2);
        out += kAlpha[(v >> 18) & 63];
        out += kAlpha[(v >> 12) & 63];
        out += kAlpha[(v >> 6) & 63];
        out += kAlpha[v & 63];
    }
    if (bytes.size() - i == 1) {
        const uint32_t v = at(i) << 16;
        out += kAlpha[(v >> 18) & 63];
        out += kAlpha[(v >> 12) & 63];
    } else if (bytes.size() - i == 2) {
        const uint32_t v = (at(i) << 16) | (at(i + 1) << 8);
        out += kAlpha[(v >> 18) & 63];
        out += kAlpha[(v >> 12) & 63];
        out += kAlpha[(v >> 6) & 63];
    }
    return out;  // no padding (RFC 7636 §4.2)
}

std::string random_token(std::size_t n) {
    std::string bytes(n, '\0');
    std::size_t got = 0;
    while (got < n) {
        const ssize_t r = ::getrandom(bytes.data() + got, n - got, 0);
        if (r < 0) {
            if (errno == EINTR) continue;
            std::abort();  // no secure randomness: never fall back to a weak source
        }
        got += static_cast<std::size_t>(r);
    }
    return base64url(bytes);
}

std::string make_verifier() { return random_token(64); }

std::string sha256(std::string_view data) {
    static constexpr std::array<uint32_t, 64> kRound{
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::array<uint32_t, 8> hash{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    // A 1 bit, zeros up to a whole block, and the length in bits.
    std::string text(data);
    text += '\x80';
    text.append((120 - text.size() % 64) % 64, '\0');
    const uint64_t bits = uint64_t{data.size()} * 8;
    for (int shift = 56; shift >= 0; shift -= 8) text += static_cast<char>((bits >> shift) & 0xff);

    for (std::size_t block = 0; block < text.size(); block += 64) {
        std::array<uint32_t, 64> w{};
        for (std::size_t i = 0; i < 64; ++i) w[i / 4 % 16] = (w[i / 4 % 16] << 8) | static_cast<unsigned char>(text[block + i]);
        for (std::size_t i = 16; i < 64; ++i) {
            const uint32_t a = w[i - 15];
            const uint32_t b = w[i - 2];
            w[i] = w[i - 16] + w[i - 7] + (std::rotr(a, 7) ^ std::rotr(a, 18) ^ (a >> 3)) +
                   (std::rotr(b, 17) ^ std::rotr(b, 19) ^ (b >> 10));
        }
        auto [a, b, c, d, e, f, g, h] = hash;
        for (std::size_t i = 0; i < 64; ++i) {
            const uint32_t t1 = h + (std::rotr(e, 6) ^ std::rotr(e, 11) ^ std::rotr(e, 25)) + ((e & f) ^ (~e & g)) + kRound[i] + w[i];
            const uint32_t t2 = (std::rotr(a, 2) ^ std::rotr(a, 13) ^ std::rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            h = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        const std::array<uint32_t, 8> add{a, b, c, d, e, f, g, h};
        for (std::size_t i = 0; i < 8; ++i) hash[i] += add[i];
    }
    std::string out;
    for (const uint32_t v : hash) {
        for (int shift = 24; shift >= 0; shift -= 8) out += static_cast<char>((v >> shift) & 0xff);
    }
    return out;
}

std::string challenge_s256(std::string_view verifier) { return base64url(sha256(verifier)); }

std::string authorization_url(const Endpoints& ep, const AuthUrlParams& p) {
    const std::string scope = p.scopes == ScopeSet::Full
                                  ? std::string(kScopeFull)
                                  : std::format("{} {}", kScopeReadonly, kScopeFile);
    std::string url = ep.auth + "?" +
                      form_encode({{"client_id", p.client_id},
                                   {"redirect_uri", p.redirect_uri},
                                   {"response_type", "code"},
                                   {"scope", scope},
                                   {"code_challenge", p.challenge},
                                   {"code_challenge_method", "S256"},
                                   {"state", p.state},
                                   {"access_type", "offline"},
                                   // Both: select_account stops silent reuse of the browser's
                                   // signed-in account; consent guarantees a refresh token.
                                   {"prompt", "select_account consent"}});
    if (!p.login_hint.empty()) url += "&login_hint=" + url_escape(p.login_hint);
    return url;
}

// --- Token endpoint --------------------------------------------------------------------------

GrantedScopes parse_scopes(std::string_view scope) {
    GrantedScopes g;
    while (!scope.empty()) {
        const auto sp = scope.find(' ');
        const std::string_view s = scope.substr(0, sp);
        scope = sp == std::string_view::npos ? std::string_view{} : scope.substr(sp + 1);
        if (s == kScopeFull) g.full = g.read = g.write = true;
        else if (s == kScopeReadonly) g.read = true;
        else if (s == kScopeFile) g.write = true;
    }
    return g;
}

namespace {

Result<Tokens> token_call(const Endpoints& ep, std::string body) {
    HttpRequest req;
    req.method = "POST";
    req.url = ep.token;
    req.headers = {"Content-Type: application/x-www-form-urlencoded"};
    req.body = std::move(body);
    req.timeout_ms = 30'000;
    auto r = http_perform(req);
    if (!r) return std::unexpected(r.error());
    if (r->status != 200) {
        Error e = api_error_from(*r);
        if (e.reason == "invalid_grant") {
            e.code = ErrorCode::NeedsSignIn;
        } else if (e.reason == "invalid_client" || e.reason == "unauthorized_client") {
            e.code = ErrorCode::InvalidClient;
            e.message = "Your OAuth client was deleted or its secret changed.";
        } else if (r->status >= 500) {
            e.code = ErrorCode::Network;
        }
        return std::unexpected(e);
    }
    auto t = json::read<wire::TokenResponse>(r->body);
    if (!t) return std::unexpected(t.error());
    if (t->access_token.empty()) return fail(ErrorCode::Parse, "Google sent no access token.");
    return Tokens{t->access_token, t->expires_in, t->refresh_token.value_or(""), t->scope.value_or("")};
}

} // namespace

Result<Tokens> exchange_code(const Endpoints& ep, std::string_view client_id, std::string_view client_secret,
                             std::string_view code, std::string_view verifier, std::string_view redirect_uri) {
    return token_call(ep, form_encode({{"grant_type", "authorization_code"},
                                       {"code", code},
                                       {"code_verifier", verifier},
                                       {"client_id", client_id},
                                       {"client_secret", client_secret},
                                       {"redirect_uri", redirect_uri}}));
}

Result<Tokens> refresh(const Endpoints& ep, std::string_view client_id, std::string_view client_secret,
                       std::string_view refresh_token) {
    return token_call(ep, form_encode({{"grant_type", "refresh_token"},
                                       {"refresh_token", refresh_token},
                                       {"client_id", client_id},
                                       {"client_secret", client_secret}}));
}

Result<void> revoke(const Endpoints& ep, std::string_view token) {
    HttpRequest req;
    req.method = "POST";
    req.url = ep.revoke;
    req.headers = {"Content-Type: application/x-www-form-urlencoded"};
    req.body = form_encode({{"token", token}});  // in the body, never the URL (§10.1)
    req.timeout_ms = 15'000;
    auto r = http_perform(req);
    if (!r) return std::unexpected(r.error());
    if (r->status != 200) return std::unexpected(api_error_from(*r));
    return {};
}

} // namespace mpvx::cloud::oauth
