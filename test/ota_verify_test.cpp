// Draait in build.yml op Ubuntu met libmbedtls-dev:
//   c++ -std=c++17 -Iinclude test/ota_verify_test.cpp -lmbedcrypto -o /tmp/ov
//   /tmp/ov pub.pem image.bin image.sig.b64 andere-pub.pem
// Controleert dat een openssl-handtekening (zoals release.yml die maakt)
// geaccepteerd wordt, en dat een gewijzigde image, een kapotte handtekening
// of een andere sleutel geweigerd worden.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <mbedtls/version.h>
#include <mbedtls/sha256.h>
#include "ota_verify.h"

static std::string slurp(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static void sha(const std::string& data, uint8_t out[32]) {
#if MBEDTLS_VERSION_MAJOR >= 3
    mbedtls_sha256((const unsigned char*)data.data(), data.size(), out, 0);
#else
    mbedtls_sha256_ret((const unsigned char*)data.data(), data.size(), out, 0);
#endif
}

int main(int argc, char** argv) {
    if (argc != 5) { std::printf("gebruik: pub.pem image sig.b64 andere-pub.pem\n"); return 2; }
    std::string pub = slurp(argv[1]), img = slurp(argv[2]), sig = slurp(argv[3]), other = slurp(argv[4]);
    while (!sig.empty() && (sig.back() == '\n' || sig.back() == '\r')) sig.pop_back();
    int failures = 0;
    uint8_t h[32];

    sha(img, h);
    if (!ota_verify::verify(pub.c_str(), h, sig.data(), sig.size())) { std::printf("FAIL: geldige handtekening geweigerd\n"); failures++; }
    if (ota_verify::verify(other.c_str(), h, sig.data(), sig.size())) { std::printf("FAIL: andere sleutel geaccepteerd\n"); failures++; }

    std::string tampered = img; tampered[tampered.size() / 2] ^= 0x01;
    uint8_t h2[32]; sha(tampered, h2);
    if (ota_verify::verify(pub.c_str(), h2, sig.data(), sig.size())) { std::printf("FAIL: gewijzigde image geaccepteerd\n"); failures++; }

    std::string bad = sig; bad[bad.size() / 2] = (bad[bad.size() / 2] == 'A') ? 'B' : 'A';
    if (ota_verify::verify(pub.c_str(), h, bad.data(), bad.size())) { std::printf("FAIL: kapotte handtekening geaccepteerd\n"); failures++; }
    if (ota_verify::verify(pub.c_str(), h, "", 0)) { std::printf("FAIL: lege handtekening geaccepteerd\n"); failures++; }

    if (failures) return EXIT_FAILURE;
    std::printf("ota_verify: alle tests geslaagd\n");
    return EXIT_SUCCESS;
}
