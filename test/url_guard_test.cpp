// c++ -std=c++17 -Iinclude test/url_guard_test.cpp -o /tmp/ug && /tmp/ug
#include <cstdio>
#include <cstdlib>
#include "url_guard.h"

using url_guard::isTrustedBaseUrl;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %d %s\n", __LINE__, #c); failures++; } } while (0)

int main() {
    CHECK(isTrustedBaseUrl("https://api.slimhuys.nl"));
    CHECK(isTrustedBaseUrl("https://api.slimhuys.nl/"));
    CHECK(isTrustedBaseUrl("https://slimhuys.nl"));
    CHECK(isTrustedBaseUrl("https://API.SlimHuys.NL"));

    CHECK(!isTrustedBaseUrl("http://api.slimhuys.nl"));
    CHECK(!isTrustedBaseUrl("https://api.slimhuys.nl.evil.com"));
    CHECK(!isTrustedBaseUrl("https://evilslimhuys.nl"));
    CHECK(!isTrustedBaseUrl("https://api.slimhuys.nl:8443"));
    CHECK(!isTrustedBaseUrl("https://user@api.slimhuys.nl"));
    CHECK(!isTrustedBaseUrl("https://api.slimhuys.nl/v1"));
    CHECK(!isTrustedBaseUrl("https://.slimhuys.nl"));
    CHECK(!isTrustedBaseUrl("https://"));
    CHECK(!isTrustedBaseUrl(""));

    if (failures) return EXIT_FAILURE;
    std::printf("url_guard: alle tests geslaagd\n");
    return EXIT_SUCCESS;
}
