#pragma once
/**
 * Hek voor de lokale beheer-UI tegen CSRF en DNS-rebinding.
 *
 * De beheer-acties (reboot, factory-reset, OTA-upload, PHY-registers) zitten
 * achter HTTP basic auth. Een browser stuurt die gegevens óók mee als een
 * willekeurige website een formulier naar het IP van de bridge post, en via
 * DNS-rebinding kan zo'n site zelfs antwoorden lezen. Daarom:
 *   - Host moet een lokaal adres zijn: IP-literal, naam zonder punt, of een
 *     naam op een thuisnetwerk-achtervoegsel (.local, .lan, .home, …).
 *     Een rebinding-aanval gebruikt een publieke domeinnaam en valt erbuiten.
 *   - Origin moet ontbreken (curl, oudere clients) of exact http(s)://<Host>
 *     zijn. "null" (sandboxed iframe, data:-URL) wordt geweigerd.
 *
 * Puur C++ zonder Arduino, zodat test/request_guard_test.cpp het op een
 * gewone computer kan testen.
 */
#include <cctype>
#include <string>

namespace request_guard {

inline std::string lower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

inline bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

// Host zonder poort; IPv6 blijft tussen [].
inline std::string stripPort(const std::string& host) {
    if (!host.empty() && host[0] == '[') {
        size_t end = host.find(']');
        return end == std::string::npos ? host : host.substr(0, end + 1);
    }
    size_t colon = host.find(':');
    return colon == std::string::npos ? host : host.substr(0, colon);
}

inline bool isIpv4Literal(const std::string& h) {
    if (h.empty()) return false;
    int dots = 0;
    for (char c : h) {
        if (c == '.') dots++;
        else if (!std::isdigit((unsigned char)c)) return false;
    }
    return dots == 3;
}

inline bool hostAllowed(const std::string& rawHost) {
    std::string h = lower(stripPort(rawHost));
    if (h.empty()) return false;
    if (h[0] == '[') return h.back() == ']';            // IPv6-literal
    if (isIpv4Literal(h)) return true;
    for (char c : h) {
        if (!(std::isalnum((unsigned char)c) || c == '-' || c == '.')) return false;
    }
    if (h.find('.') == std::string::npos) return true;  // naam zonder punt (router-DNS)
    static const char* kLocalSuffixes[] = {
        ".local", ".lan", ".home", ".home.arpa", ".localdomain", ".internal", ".fritz.box",
    };
    for (const char* suf : kLocalSuffixes) {
        if (endsWith(h, suf)) return true;
    }
    return false;
}

inline bool originAllowed(const std::string& origin, const std::string& host) {
    if (origin.empty()) return true;
    std::string o = lower(origin);
    std::string h = lower(host);
    return o == "http://" + h || o == "https://" + h;
}

inline bool requestAllowed(const std::string& host, const std::string& origin) {
    return hostAllowed(host) && originAllowed(origin, host);
}

}  // namespace request_guard
