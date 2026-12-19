# Beveiliging — SlimHuys P1-bridge-firmware

Ronde van 19-12-2026 (branch `security/2026-12-audit`, nog niet uitgebracht).

## Gedaan (laag risico, lokaal)

| Punt | Wat | Waar |
|---|---|---|
| XSS in de beheer-UI | Alles wat van buiten komt (SSID, foutmeldingen, release-notes, IP's) gaat via `esc()` in `innerHTML`. Een SSID als `<img onerror=…>` draaide anders script met de sessie van de beheerder. | `src/management.cpp` |
| CSRF / DNS-rebinding | Beheer-acties (reboot, repair, factory-reset, OTA-upload, PHY) eisen een lokale `Host` (IP, naam zonder punt, `.local`, `.lan`, `.home`, `.home.arpa`, `.localdomain`, `.internal`, `.fritz.box`) en een `Origin` die ontbreekt of gelijk is aan die host. Basic auth alleen hield een formulier van een andere website niet tegen. | `include/request_guard.h`, test `test/request_guard_test.cpp` |
| Wachtwoord op serial | Het beheerwachtwoord wordt niet meer geprint; het staat in de app onder Integraties → "Toon gegevens". | `src/main.cpp` |
| Onbegrensde HTTP-bodies | Claim-respons max 4 kB, OTA-manifest max 16 kB, via `BoundedSink` + `writeToStream` (werkt ook met chunked). | `include/bounded_sink.h`, `src/portal.cpp`, `src/updater.cpp` |
| Dependencies | arduino-dsmr op commit `5a0b558` (was HEAD); GitHub Actions op commit-SHA. | `platformio.ini`, `.github/workflows/` |
| CI | Nieuwe `build.yml`: native tests + `pio run` op elke branch/PR. | `.github/workflows/build.yml` |

`/api/status` en `/api/log` blijven zonder login: ze bevatten geen sleutels of
wachtwoorden (gecontroleerd), wel netwerk- en meterinformatie voor wie op het
thuisnetwerk zit.

Native tests draaien: `c++ -std=c++17 -Iinclude test/request_guard_test.cpp -o /tmp/rg && /tmp/rg` (idem `url_guard_test.cpp`).

## TLS-controle en ondertekende OTA (zelfde branch, vraagt een hardwaretest)

Deze punten raken de verbinding met de server. Een fout erin kan de hele vloot
onbereikbaar maken, en een bridge zonder werkende OTA is alleen nog via USB te
herstellen. **Eerst testen op een eigen v3- én v4-bridge** (claim, push,
OTA met een ondertekende release, lokale upload) vóór een release.

| Punt | Wat | Waar |
|---|---|---|
| TLS-controle | Push, claim en OTA-manifest controleren het servercertificaat tegen een eigen rootbundel (ISRG Root X1 + X2 voor Let's Encrypt, USERTrust RSA + ECC voor Caddy's ZeroSSL-terugval). Geen leaf-pinning. Was `setInsecure()`: wie het verkeer onderschepte las de API-key mee. | `include/trust.h`, `src/trust.cpp` |
| Klok | mbedTLS in arduino-esp32 is gebouwd zonder `MBEDTLS_HAVE_TIME_DATE`: het controleert keten en hostnaam, niet de geldigheidsdatum. De controle werkt dus ook zonder NTP, en er is bewust **geen** terugval op ongecontroleerd (dan zou het blokkeren van NTP de controle uitzetten). `trust.cpp` breekt de build af als een framework-update de datumcontrole aanzet. NTP draait wel (pool.ntp.org, Cloudflare, Google) voor `clock_synced` in `/api/status`. | `src/trust.cpp` |
| Ondertekende OTA | De bridge accepteert alleen een update als het manifest een `signature` heeft (ECDSA P-256 over de sha256 van de image, base64-DER) die klopt met de ingebouwde publieke sleutel (`keys/ota-signing.pub.pem`). Controle vóór `Update.end(true)`; mislukt = afbreken, oude firmware blijft. Geen of foute handtekening = status `signature`. De download zelf mag ongecontroleerd (proxy/GitHub/CDN): sha256 én handtekening bewaken de inhoud. | `include/ota_verify.h`, `src/updater.cpp` |
| Sleutelbeheer | Privésleutel alleen in 1Password (vault 4Base.nl, "SlimHuys — P1-firmware OTA-signeersleutel (ECDSA P-256)") en als GitHub-secret `OTA_SIGNING_KEY`. `release.yml` ondertekent `firmware-v3/v4.bin`, controleert tegen de publieke sleutel in de repo en zet `.bin.sig` bij de release; zonder secret faalt de release. | `.github/workflows/release.yml` |
| Backend | `/v1/firmware/manifest` (slimhuys-app, commit 7595641) geeft `signature` door uit de `.sig`-sidecar. Oude releases zonder sidecar: veld ontbreekt, oude firmware werkt door. | slimhuys-app |
| base_url | Uit NVS en uit de claim-respons alleen `https://` op `slimhuys.nl` of een subdomein, zonder poort, pad of userinfo; anders de standaard. | `include/url_guard.h`, test `test/url_guard_test.cpp` |

Gevolgen:

- **Vanaf de eerste versie met deze code moet elke release ondertekend zijn**;
  `release.yml` doet dat. Sleutel kwijt = geen OTA meer voor die vloot, alleen
  nog USB of de lokale upload.
- **De lokale upload** via de beheerpagina (login + `request_guard`) blijft
  zonder handtekening: dat is het herstelpad.
- Een nieuwe sleutel uitrollen = eerst een (met de oude sleutel ondertekende)
  firmware met de nieuwe publieke sleutel, daarna pas wisselen.
- Andere CA dan Let's Encrypt/ZeroSSL voor `*.slimhuys.nl` = eerst een
  firmware met die root uitrollen, anders stopt de push.

CI (`build.yml`) draait de native tests, controleert dat de sleutel in
`trust.cpp` gelijk is aan `keys/ota-signing.pub.pem`, en test de
handtekeningcontrole echt: openssl ondertekent, mbedTLS (`ota_verify.h`)
controleert, en weigert een andere sleutel, een gewijzigde image en een
kapotte of lege handtekening.

## Nog open

- **Open setup-AP zonder tijdslimiet.** Voorstel: na 30 minuten zonder
  geslaagde claim de AP uit en opnieuw proberen na een herstart of
  knopdruk. Raakt bestaande installatiestappen, dus eerst afstemmen.

Uitrolvolgorde: eigen testbridge (v3 én v4) → bèta-kanaal → een week kijken
naar push-statussen in de admin → stabiel kanaal.
