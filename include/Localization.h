#pragma once

#include <SFML/System/String.hpp>
#include <string>

enum class Language
{
    English,
    Vietnamese
};

inline sf::String to_sf(const std::string& str)
{
    return sf::String::fromUtf8(str.begin(), str.end());
}

inline sf::String to_sf(const char* str)
{
    std::string s(str ? str : "");
    return sf::String::fromUtf8(s.begin(), s.end());
}

inline sf::String to_sf(const sf::String& str)
{
    return str;
}

namespace Loc
{
    // Global language state
    inline Language current_language = Language::Vietnamese; // Default to Vietnamese or English

    inline void set_language(Language lang)
    {
        current_language = lang;
    }

    inline Language get_language()
    {
        return current_language;
    }

    // Helper: tr(english, vietnamese)
    inline sf::String tr(const std::string& en, const std::string& vi)
    {
        return to_sf(current_language == Language::Vietnamese ? vi : en);
    }

    inline std::string tr_str(const std::string& en, const std::string& vi)
    {
        return current_language == Language::Vietnamese ? vi : en;
    }
}
