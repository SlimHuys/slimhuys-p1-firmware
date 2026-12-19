#pragma once
/**
 * Controle van een OTA-handtekening: base64(DER ECDSA P-256) over de sha256
 * van de image, zoals `openssl dgst -sha256 -sign` die maakt (release.yml).
 * Alleen mbedTLS, geen Arduino: test/ota_verify_test.cpp draait dezelfde code
 * op Linux tegen echte openssl-handtekeningen (build.yml).
 */
#include <cstdint>
#include <cstring>
#include <mbedtls/base64.h>
#include <mbedtls/pk.h>

namespace ota_verify {

inline bool verify(const char* publicKeyPem, const uint8_t sha256[32],
                   const char* signatureB64, size_t signatureB64Len) {
    if (signatureB64 == nullptr || signatureB64Len == 0 || signatureB64Len > 200) return false;

    unsigned char sig[150];
    size_t sigLen = 0;
    if (mbedtls_base64_decode(sig, sizeof(sig), &sigLen,
                              (const unsigned char*)signatureB64, signatureB64Len) != 0) {
        return false;
    }

    mbedtls_pk_context pk;
    mbedtls_pk_init(&pk);
    int rc = mbedtls_pk_parse_public_key(&pk, (const unsigned char*)publicKeyPem,
                                         std::strlen(publicKeyPem) + 1);
    // Alleen EC-sleutels: een RSA-sleutel hoort hier nooit te staan.
    if (rc == 0 && !mbedtls_pk_can_do(&pk, MBEDTLS_PK_ECDSA)) rc = -1;
    if (rc == 0) {
        rc = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, sha256, 32, sig, sigLen);
    }
    mbedtls_pk_free(&pk);
    return rc == 0;
}

}  // namespace ota_verify
