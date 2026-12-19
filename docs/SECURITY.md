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

Native test draaien: `c++ -std=c++17 -Iinclude test/request_guard_test.cpp -o /tmp/rg && /tmp/rg`.

## Open — vraagt een hardwaretest vóór een OTA-release

Deze punten raken de verbinding met de server. Een fout erin kan de hele vloot
onbereikbaar maken, en een bridge zonder werkende OTA is alleen nog via USB te
herstellen. Daarom niet in deze ronde.

1. **TLS-controle (nu `setInsecure()`)** in `updater.cpp` (manifest + download),
   `main.cpp` (push) en `portal.cpp` (claim). Gevolg nu: wie het verkeer kan
   onderscheppen (bv. een kwaadaardig wifi-netwerk of DNS) leest de API-key en
   het beheerwachtwoord en kan een eigen firmware aanbieden.
   Plan: een kleine CA-bundel in de firmware (ISRG Root X1 + X2 voor Let's
   Encrypt, plus één reserve-root), via `WiFiClientSecure::setCACert`. Nooit
   een leaf-certificaat pinnen (verloopt elke 90 dagen). Klok: TLS-controle
   heeft de juiste tijd nodig, dus eerst NTP; zonder tijd niet pushen.
2. **Ondertekende OTA.** Ed25519-publieke sleutel in de firmware; het
   manifest van `/v1/firmware/manifest` krijgt per bestand een `sha256` en een
   `signature` over (versie, bestand, sha256). De bridge controleert de
   handtekening vóór `Update.end(true)`. De privésleutel staat alleen in
   1Password en in een GitHub-secret van release.yml (beslissing Robin).
   Een eerste release moet beide vormen accepteren (overgang).
3. **`base_url` uit de claim-respons** (`portal.cpp`) alleen accepteren als
   `https://` op `*.slimhuys.nl`.
4. **Open setup-AP zonder tijdslimiet.** Voorstel: na 30 minuten zonder
   geslaagde claim de AP uit en opnieuw proberen na een herstart of
   knopdruk. Raakt bestaande installatiestappen, dus eerst afstemmen.

Uitrolvolgorde: eigen testbridge (v3 én v4) → bèta-kanaal → een week kijken
naar push-statussen in de admin → stabiel kanaal.
