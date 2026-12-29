#pragma once
// What this program says besides the original: its own options, the pages of the network, the texts over the picture. In all languages, by the English words.
#include <string>
#include <string_view>

namespace game {

class OwnWords {
public:
    void speak(std::string_view language) { language_ = language; }
    const std::string& language() const { return language_; }

    // Itself, when it is not known or there is no translation. What it returns stays
    std::string_view operator()(std::string_view english) const;
    // For letters that the machine brings along: without accents, and in English where these letters are not enough
    std::string plain(std::string_view english) const;

    // How the people who speak it call it, "FRANÇAIS" for "fr"
    static std::string_view name_of_language(std::string_view language);

private:
    std::string language_ = "en";
};

}  // namespace game
