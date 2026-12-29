#pragma once
// A text that comes letter by letter.
#include "Engine/Renderer/Sprites/Animator.hpp"
#include "Engine/Renderer/Sprites/SpriteList.hpp"
#include "Engine/Audio/SoundMachine.hpp"
#include "Game/Input.hpp"
#include "Game/Texts/TextBooks.hpp"

#include <cstdint>

namespace game {

struct TextPlace {
    std::int16_t x = 0;
    std::int16_t y = 0;
};

// How far a text is
struct Dialog {
    // From where a new letter moves to its place
    enum class Slide : std::uint8_t { none, from_above, from_below, from_left };
    static constexpr int slow = 8;

    Dialog() = default;
    // `tiles`: the first ones for letters, in bytes from the start of the picture memory
    Dialog(const Text& what, std::uint32_t tiles) : text(&what), first_tiles(tiles), next_tiles(tiles) {}

    void move_to(TextPlace place) { corner = pen = place; }

    const Text* text = nullptr;
    int next = 0;        // number of the next code
    int page_start = 0;  // and of the first one on this page
    int letters = 0;     // so far
    int last_code = 0;
    bool waiting = false;  // the page is full: a button has to be pressed
    bool sound = true;     // for that button

    int delay = slow;  // half steps from letter to letter
    int timer = 0;
    Slide slide = Slide::none;
    int slide_time = 0;
    int value = 0;  // set by a command of the text (nobody reads it, a guess)

    static constexpr TextPlace usual_corner{14, 112};
    TextPlace corner = usual_corner;
    TextPlace pen = usual_corner;  // where the next letter goes
    TextPlace shift;               // of the whole text
    int line_shift = 0;
    TextPlace last_letter;

    std::uint32_t first_tiles = 0;
    std::uint32_t next_tiles = 0;
    engine::Sprite letter;
};

class Texts {
public:
    Texts(const engine::Assets& assets, engine::sound::SoundMachine& sound, engine::Animator& animator, engine::SpriteList& sprites)
        : books_(assets), sound_(sound), animator_(animator), sprites_(sprites) {}

    void load_again() { books_.load_again(); }  // in the language that the assets speak now; no text may be open
    const TextBooks& books() const { return books_; }

    // The scenes keep their texts in books
    Dialog open(int book, int number, std::uint32_t tiles) { return {books_.text(book, number), tiles}; }
    int count(int book) { return books_.count(book); }
    // True when the button after the last page has been pressed
    bool step(Dialog& dialog, const Input& input);
    void draw(Dialog& dialog);

private:
    enum class Next { wait, code, end };

    static int code(const Dialog& dialog, int number);
    Next look(Dialog& dialog, const Input& input);
    void next_page(Dialog& dialog) const;
    void add_letter(Dialog& dialog, int letter) const;
    void obey(Dialog& dialog, int command) const;
    void draw_page(Dialog& dialog);

    TextBooks books_;
    engine::sound::SoundMachine& sound_;
    engine::Animator& animator_;
    engine::SpriteList& sprites_;
};

}  // namespace game
