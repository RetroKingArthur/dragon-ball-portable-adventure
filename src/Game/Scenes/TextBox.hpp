#pragma once
// The box below the pictures of a scene, with the text that is read there.
#include "Game/Scenes/PictureTrack.hpp"

namespace game {

class TextBox {
public:
    static constexpr std::uint32_t mark_size = 0x80;  // of its tiles

    // Whether the tiles of the mark are in the picture memory already
    enum class Mark : std::uint8_t { loads, is_loaded };

    // `tiles`: room for the mark and behind it the letters, in bytes from the start of the picture memory. `book`: where the texts come from.
    // `higher`: so many lines above its usual place at the lower edge of the screen
    TextBox(const ScreenTools& tools, const SceneClock& clock, int book, std::uint32_t tiles, Mark mark = Mark::loads, int higher = 0);

    // It stays on the screen until this time
    void open(int end);
    void load_colours();
    // Then it comes with `move_in`, otherwise it is at its place from the start
    void wait_below();
    // One step on the way into the screen. True when it is there.
    bool move_in(int speed);
    // The same on the way out
    bool move_out(int speed);

    void begin(int text);
    // The button makes no sound
    void silence() { text_.sound = false; }
    // True when the text has been read and the button pressed
    bool step(const Input& input) { return tools_.texts.step(text_, input); }
    void draw(bool with_mark = true);
    bool complete() const { return text_.waiting; }
    int letters() const { return text_.letters; }
    void shift_letters(int x, int y) { text_.shift = {static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)}; }
    void hide_letters() { text_.letters = 0; }
    void hide_mark() { text_.waiting = false; }
    // The mark begins its animation anew
    void rewind_mark() { mark_.running = {}; }

private:
    static constexpr int background = 1;
    static constexpr int below = -160;
    static constexpr int lower_edge = -96;

    void place_at(int y);

    const ScreenTools& tools_;
    const SceneClock& clock_;
    std::unique_ptr<Companion> box_;
    std::vector<engine::Colour> colours_;
    int higher_;
    int usual_place_ = lower_edge + higher_;
    int y_ = usual_place_;
    int book_;
    Dialog text_;
    std::uint32_t letter_tiles_;
    engine::Sprite mark_;  // asks for the button
};

}  // namespace game
