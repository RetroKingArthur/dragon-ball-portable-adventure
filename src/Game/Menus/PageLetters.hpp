#pragma once
// The letters of our own pages, in all languages: the small capitals of MenuLetters with accents, and for Japanese and Korean those of the original's texts.
#include "Game/Texts/TextBooks.hpp"

#include <array>
#include <string_view>
#include <vector>

namespace game {

class PageLetters {
public:
    struct Point {
        int x;
        int y;
    };

    PageLetters(const TextBooks& books, const engine::SpriteData& sprites) : books_(books), sprites_(sprites) {}

    int width_of(std::string_view text) const;
    // What is painted, from the upper left corner of the first capital on. Accents and Japanese letters begin a little higher
    std::vector<Point> ink_of(std::string_view text) const;

private:
    struct Glyph {
        int width = 0;
        int to_next = 0;  // free columns behind it
        std::vector<Point> ink;
    };
    Glyph glyph(std::string_view letter) const;
    Glyph from_texts(const Letter& letter) const;

    const TextBooks& books_;
    const engine::SpriteData& sprites_;
};

}  // namespace game
