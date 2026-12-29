#pragma once
// Boxes that open over a menu to ask for one more thing. The answer goes to a variable of the menu.
#include "Game/Menus/FrameBox.hpp"
#include "Game/Menus/MenuSprites.hpp"

#include <vector>

namespace game {

// What a box writes as its answer when it is closed without one
inline constexpr std::uint8_t box_closed = 0xff;
// ... and when the saved game was erased
inline constexpr std::uint8_t save_erased = 0xfe;

// Common to all: the hand, the frame around it, and loading in two steps
class Box : public Screen {
public:
    bool step(const Input& input) override;

protected:
    // `place`: the first tiles that the menu below does not use
    Box(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer) : tools_(tools), layout_(tools.assets, "boxes"), sprites_(tools, place), answer_(answer) {}

    virtual void load_sprites() = 0;
    virtual void load_frame() = 0;
    virtual void draw() = 0;
    // False when the box closes
    virtual bool react(const Input& input) = 0;

    static constexpr int first_digit = 13;  // variant of the digit 0

    // `columns`, `rows`: how often the middle of the frame is repeated
    void open_frame(int columns, int rows, int x, int y);
    void show_hand(MenuPlace at);
    engine::Sprite add(const char* name, int number = 0) { return sprites_.add(layout_.sprite(name, number)); }
    void show_arrow(engine::Sprite& arrow, int x, int y, bool to_the_right);

    const ScreenTools& tools_;
    MenuLayout layout_;
    MenuSprites sprites_;
    std::uint8_t& answer_;
    engine::Sprite hand_;
    std::unique_ptr<Companion> frame_;
    bool loads_at_once_ = false;  // the sprites of both steps in the first one

private:
    int loaded_ = 0;
};

// A few lines, one of them is chosen. The menu below looks at the buttons that confirm and go back, and closes the box.
class ChoiceBox final : public Box {
public:
    enum class Kind { story_character, fight, extra };

    ChoiceBox(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer, Kind kind) : Box(tools, place, answer), kind_(kind) {}

private:
    struct Line {
        engine::Sprite text;
        bool shown = true;
    };

    void load_sprites() override;
    void load_frame() override;
    void draw() override;
    bool react(const Input& input) override;

    int unlocked_extras() const;
    int shown_lines() const;

    Kind kind_;
    std::vector<Line> lines_;
};

// Plays every song and every sound of the game
class SoundTest final : public Box {
public:
    SoundTest(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer);

private:
    void load_sprites() override;
    void load_frame() override;
    void draw() override;
    bool react(const Input& input) override;

    void draw_number(int list);

    std::array<std::vector<int>, 2> lists_;  // numbers of the songs, of the sounds
    std::array<int, 2> numbers_{};           // where in the lists
    std::array<engine::Sprite, 2> texts_;
    engine::Sprite arrow_;
    std::array<engine::Sprite, 6> digits_;
};

// Asks twice before it erases the saved game in use
class EraseBox final : public Box {
public:
    EraseBox(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer) : Box(tools, place, answer) {}

    void begin() override;

private:
    enum class State { ask, ask_again, erase, erased };

    void load_sprites() override;
    void load_frame() override;
    void draw() override;
    bool react(const Input& input) override;

    bool confirm();
    void erase();
    void draw_slot();

    State state_ = State::ask;
    int time_ = 0;
    int slot_ = 0;
    std::array<int, 4> play_time_{};
    std::array<engine::Sprite, 2> texts_;
    engine::Sprite yes_, no_;
    std::array<engine::Sprite, 8> digits_;
};

// Who plays: one of the characters that were found, as a moving figure. The answer is the number in the row of them.
class CharacterBox final : public Box {
public:
    // The collection opens it with its frame a little lower, and closes it by itself
    enum class Opener { main_menu, collection };

    CharacterBox(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer, Opener opener);

    // The place of a character in the row
    static int number_of(const ScreenTools& tools, int character);

    void begin() override;
    bool step(const Input& input) override;

private:
    void load_sprites() override;
    void load_frame() override;
    void draw() override;
    bool react(const Input& input) override;

    struct Choice {
        int character;
        engine::AnimationName figure;
        MenuPlace shift;
    };
    static std::vector<Choice> read_choices(const engine::Assets& assets);
    const Choice& choice(int number) const { return choices_[static_cast<std::size_t>(number)]; }
    int y() const { return opener_ == Opener::collection ? 47 : 30; }

    Opener opener_;
    std::vector<Choice> choices_;
    bool done_ = false;
    engine::Sprite arrow_, figure_;
    std::array<engine::Sprite, 2> buttons_;
};

}  // namespace game
