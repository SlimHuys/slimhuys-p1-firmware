#pragma once
/**
 * Vertrouwen: TLS-roots voor *.slimhuys.nl en de publieke OTA-sleutel.
 *
 * TLS: onze certificaten komen van Let's Encrypt (keten YE2 → Root YE →
 * ISRG Root X2 → ISRG Root X1, de server stuurt de hele keten mee). Caddy kan
 * terugvallen op ZeroSSL (USERTrust). Geen leaf-pinning: dat certificaat
 * wisselt elke 90 dagen. Roots gecontroleerd op 19-12-2026 tegen de
 * macOS-truststore en een `openssl s_client -CAfile` op api.slimhuys.nl en
 * slimhuys.nl (zie docs/SECURITY.md).
 *
 * OTA: ECDSA P-256 (mbedTLS kent geen Ed25519). De privésleutel staat in
 * 1Password (vault 4Base.nl, "SlimHuys — P1-firmware OTA-signeersleutel")
 * en als GitHub-secret OTA_SIGNING_KEY voor release.yml.
 */
#include <Arduino.h>
#include <WiFiClientSecure.h>

extern const char SLIMHUYS_CA_BUNDLE[];
extern const char OTA_PUBLIC_KEY_PEM[];

// Klok gezet (via NTP)? Alleen voor diagnose: de TLS-controle hangt níet van
// de klok af (zie applyTrust).
bool clockIsSane();

// Start SNTP; aanroepen zodra er een netwerk is. Herhaald aanroepen is veilig.
void startTimeSync();

// Zet TLS-controle tegen SLIMHUYS_CA_BUNDLE aan. Altijd, ook zonder klok: de
// mbedTLS van arduino-esp32 is gebouwd zonder MBEDTLS_HAVE_TIME_DATE en kijkt
// dus niet naar de geldigheidsdatum, alleen naar de keten en de hostnaam.
// Een terugval op setInsecure() zonder klok zou iemand die NTP blokkeert de
// controle laten uitzetten. trust.cpp breekt de build af als een nieuwe
// framework-versie de datumcontrole aanzet: dan eerst opnieuw nadenken.
void applyTrust(WiFiClientSecure& client);

// Controleer een base64-DER ECDSA-handtekening over de sha256 van de image.
bool verifyOtaSignature(const uint8_t sha256[32], const String& signatureB64);
