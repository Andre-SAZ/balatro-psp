#pragma once

#include <cstdint>
#include <string>

namespace balatro {

enum class Language : uint8_t {
    English = 0,
    PortugueseBR = 1,
    Spanish = 2,
    Count = 3
};

class Localization {
public:
    static Localization& instance();

    // Load translation file for `lang` from `<baseDir>/<code >.txt`.
    // English is built-in (clears override table and always returns true).
    bool setLanguage(Language lang, const std::string& baseDir = "assets/lang");
    Language language() const { return lang_; }

    static const char* languageCode(Language lang);
    static const char* languageDisplayName(Language lang);
    static Language detectSystemLanguage();

    // Lookup generic UI key; returns fallbackEn if English or key not found.
    const char* get(const char* key, const char* fallbackEn) const;

    // Indexed content lookups (e.g. prefix="joker", idx=0, field="name" -> key "joker.0.name")
    const char* getIndexed(const char* prefix, int idx, const char* field, const char* fallbackEn) const;

    int loadedEntryCount() const;

private:
    Localization() = default;
    Language lang_ = Language::English;
};

// Shorthand helpers
inline const char* tr(const char* key, const char* fallbackEn) {
    return Localization::instance().get(key, fallbackEn);
}

inline const char* trIdx(const char* prefix, int idx, const char* field, const char* fallbackEn) {
    return Localization::instance().getIndexed(prefix, idx, field, fallbackEn);
}

} // namespace balatro
