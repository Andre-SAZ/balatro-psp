#include "localization.hpp"

#include <cstdio>
#include <fstream>
#include <unordered_map>

#if defined(__psp__) || defined(PSP)
#include <psputility.h>
#endif

namespace balatro {

namespace {

std::unordered_map<std::string, std::string> gTable;

std::string trimCr(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
    return s;
}

} // namespace

Localization& Localization::instance() {
    static Localization inst;
    return inst;
}

const char* Localization::languageCode(Language lang) {
    switch (lang) {
        case Language::PortugueseBR: return "pt_BR";
        case Language::Spanish:      return "es";
        default:                     return "en";
    }
}

const char* Localization::languageDisplayName(Language lang) {
    switch (lang) {
        case Language::PortugueseBR: return "Portugues (BR)";
        case Language::Spanish:      return "Espanol";
        default:                     return "English";
    }
}

Language Localization::detectSystemLanguage() {
#if defined(__psp__) || defined(PSP)
    int sysLang = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
    if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &sysLang) == 0) {
        if (sysLang == PSP_SYSTEMPARAM_LANGUAGE_PORTUGUESE) return Language::PortugueseBR;
        if (sysLang == PSP_SYSTEMPARAM_LANGUAGE_SPANISH) return Language::Spanish;
    }
#endif
    return Language::English;
}

bool Localization::setLanguage(Language lang, const std::string& baseDir) {
    const uint8_t raw = static_cast<uint8_t>(lang);
    lang_ = (raw < static_cast<uint8_t>(Language::Count)) ? lang : Language::English;
    gTable.clear();

    if (lang_ == Language::English) {
        return true;
    }

    const std::string path = baseDir + "/" + languageCode(lang_) + ".txt";
    std::ifstream in(path);
    if (!in) {
        return false;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (firstLine) {
            firstLine = false;
            // Strip UTF-8 BOM if present
            if (line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        line = trimCr(std::move(line));
        if (line.empty() || line[0] == '#') continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos || eq == 0) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        gTable[std::move(key)] = std::move(val);
    }
    return !gTable.empty();
}

const char* Localization::get(const char* key, const char* fallbackEn) const {
    if (lang_ == Language::English || !key || gTable.empty()) {
        return fallbackEn ? fallbackEn : "";
    }
    auto it = gTable.find(key);
    if (it != gTable.end() && !it->second.empty()) {
        return it->second.c_str();
    }
    return fallbackEn ? fallbackEn : "";
}

const char* Localization::getIndexed(const char* prefix, int idx, const char* field, const char* fallbackEn) const {
    if (lang_ == Language::English || !prefix || !field || gTable.empty()) {
        return fallbackEn ? fallbackEn : "";
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s.%d.%s", prefix, idx, field);
    auto it = gTable.find(buf);
    if (it != gTable.end() && !it->second.empty()) {
        return it->second.c_str();
    }
    return fallbackEn ? fallbackEn : "";
}

int Localization::loadedEntryCount() const {
    return static_cast<int>(gTable.size());
}

} // namespace balatro
