#pragma once
/**
 * De claim-respons bepaalt de `base_url` waar de bridge daarna z'n API-key
 * heen stuurt. Alleen https op slimhuys.nl of een subdomein daarvan, zonder
 * inloggegevens, poort of rare tekens; anders kan een vervalste respons de
 * key naar een andere server laten lekken. Puur C++ (test: test/url_guard_test.cpp).
 */
#include <cctype>
#include <string>

namespace url_guard {

inline bool isTrustedBaseUrl(const std::string& url) {
    const std::string prefix = "https://";
    if (url.size() <= prefix.size() || url.compare(0, prefix.size(), prefix) != 0) return false;
    std::string rest = url.substr(prefix.size());
    while (!rest.empty() && rest.back() == '/') rest.pop_back();  // "https://api.slimhuys.nl/"
    if (rest.empty() || rest.size() > 100) return false;
    // Alleen een host: geen pad, poort, query of userinfo.
    for (char& c : rest) {
        if (!(std::isalnum((unsigned char)c) || c == '-' || c == '.')) return false;
        c = (char)std::tolower((unsigned char)c);
    }
    const std::string root = "slimhuys.nl";
    if (rest == root) return true;
    const std::string suffix = "." + root;
    return rest.size() > suffix.size()
        && rest.compare(rest.size() - suffix.size(), suffix.size(), suffix) == 0
        && rest[0] != '.';
}

}  // namespace url_guard
