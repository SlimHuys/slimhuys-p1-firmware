// Draaien op de Mac/Linux (geen ESP32 nodig):
//   c++ -std=c++17 -Iinclude test/request_guard_test.cpp -o /tmp/rg && /tmp/rg
#include <cstdio>
#include <cstdlib>
#include "request_guard.h"

using namespace request_guard;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main() {
    // Toegestane hosts: IP's, naam zonder punt, thuisnetwerk-achtervoegsels.
    CHECK(hostAllowed("192.168.1.50"));
    CHECK(hostAllowed("192.168.1.50:80"));
    CHECK(hostAllowed("[fe80::1]"));
    CHECK(hostAllowed("[fd00::5]:80"));
    CHECK(hostAllowed("slimhuys-p1-ab12"));
    CHECK(hostAllowed("slimhuys-p1-ab12.local"));
    CHECK(hostAllowed("SLIMHUYS-P1.LOCAL"));
    CHECK(hostAllowed("bridge.fritz.box"));
    CHECK(hostAllowed("bridge.home.arpa"));

    // DNS-rebinding en rommel.
    CHECK(!hostAllowed("evil.example"));
    CHECK(!hostAllowed("192.168.1.50.evil.example"));
    CHECK(!hostAllowed("local.evil.com"));
    CHECK(!hostAllowed(""));
    CHECK(!hostAllowed("bridge.local\r\nX: y"));
    CHECK(!hostAllowed("[fe80::1"));

    // Origin.
    CHECK(originAllowed("", "192.168.1.50"));
    CHECK(originAllowed("http://192.168.1.50", "192.168.1.50"));
    CHECK(originAllowed("http://Bridge.Local", "bridge.local"));
    CHECK(!originAllowed("null", "192.168.1.50"));
    CHECK(!originAllowed("https://evil.example", "192.168.1.50"));
    CHECK(!originAllowed("http://192.168.1.50.evil.example", "192.168.1.50"));

    CHECK(requestAllowed("192.168.1.50", ""));
    CHECK(!requestAllowed("evil.example", "http://evil.example"));
    CHECK(!requestAllowed("192.168.1.50", "https://evil.example"));

    if (failures) { std::printf("%d failures\n", failures); return EXIT_FAILURE; }
    std::printf("request_guard: alle tests geslaagd\n");
    return EXIT_SUCCESS;
}
