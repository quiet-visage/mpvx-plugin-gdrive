// OAuth: PKCE, authorization URL (docs/google-drive-spec.md §4.3, §12.1).
#include "cloud/oauth.hpp"

#include <catch2/catch_test_macros.hpp>

#include <format>
#include <string>

using namespace mpvx::cloud;

TEST_CASE("SHA-256 matches the published values", "[gdrive][oauth]") {
    const auto hex = [](std::string_view data) {
        std::string out;
        for (const char c : oauth::sha256(data)) out += std::format("{:02x}", static_cast<unsigned char>(c));
        return out;
    };
    // FIPS 180-2, appendix B, and the empty text
    REQUIRE(hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    REQUIRE(hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    REQUIRE(hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    REQUIRE(hex(std::string(1'000'000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    // Every length around the end of a block: one hash over the hashes of 0 to 200 bytes (made with sha256sum)
    std::string all;
    for (std::size_t n = 0; n <= 200; ++n) all += hex(std::string(n, '\xe9'));
    REQUIRE(hex(all) == "d859d08630e82536becfafe64a001ea4ae463cf0aaff816ea3ee10d88001e52a");
}

TEST_CASE("PKCE matches the RFC 7636 Appendix B vector", "[gdrive][oauth]") {
    REQUIRE(oauth::challenge_s256("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk") == "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM");
    for (int i = 0; i < 20; ++i) {
        const std::string v = oauth::make_verifier();
        REQUIRE(v.size() >= 43);
        REQUIRE(v.size() <= 128);
        REQUIRE(v.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~") == std::string::npos);
    }
    REQUIRE(oauth::make_verifier() != oauth::make_verifier());
    REQUIRE(oauth::base64url("") == "");
    REQUIRE(oauth::base64url("f") == "Zg");
    REQUIRE(oauth::base64url("fo") == "Zm8");
    REQUIRE(oauth::base64url("foo") == "Zm9v");
    REQUIRE(oauth::base64url("\xfb\xff") == "-_8");
}

TEST_CASE("Authorization URL carries every required parameter", "[gdrive][oauth]") {
    Endpoints ep;
    const std::string url = oauth::authorization_url(ep, {"cid.apps.googleusercontent.com", "http://127.0.0.1:5555",
                                                          ScopeSet::ReadAndAppFiles, "CHAL", "STATE", "me@example.com"});
    REQUIRE(url.starts_with("https://accounts.google.com/o/oauth2/v2/auth?"));
    for (const char* part : {"client_id=cid.apps.googleusercontent.com", "redirect_uri=http%3A%2F%2F127.0.0.1%3A5555",
                             "response_type=code", "code_challenge=CHAL", "code_challenge_method=S256", "state=STATE",
                             "access_type=offline", "prompt=select_account%20consent", "login_hint=me%40example.com",
                             "drive.readonly", "drive.file"}) {
        INFO(part);
        REQUIRE(url.find(part) != std::string::npos);
    }
    const std::string full = oauth::authorization_url(ep, {"c", "r", ScopeSet::Full, "x", "y", ""});
    REQUIRE(full.find("auth%2Fdrive&") != std::string::npos);
    REQUIRE(full.find("login_hint") == std::string::npos);
}

TEST_CASE("Granted scopes are read from the token response", "[gdrive][oauth]") {
    auto g = oauth::parse_scopes("https://www.googleapis.com/auth/drive.file https://www.googleapis.com/auth/drive.readonly");
    REQUIRE(g.read);
    REQUIRE(g.write);
    REQUIRE_FALSE(g.full);
    auto r = oauth::parse_scopes("https://www.googleapis.com/auth/drive.readonly openid");
    REQUIRE(r.read);
    REQUIRE_FALSE(r.write);
    REQUIRE(oauth::parse_scopes("https://www.googleapis.com/auth/drive").full);
    REQUIRE_FALSE(oauth::parse_scopes("").read);
}
