#pragma once
// The blue panel of the options in any size, with lines of text: for pages that the original does not have. The frame is taken from the original's picture.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Menus/PageLetters.hpp"
#include "Game/Screens/Stage.hpp"

#include <string_view>

namespace game {

class MenuPanel {
public:
    // Place and size in pixels; the sizes are multiples of four, because the pattern repeats after so many
    struct Box {
        int x;
        int y;
        int width;
        int height;
    };

    enum class Frame { panel, none };  // none: empty, with room for buttons

    MenuPanel(const ScreenTools& tools, Box box, Frame frame = Frame::panel);

    // Empty again
    void clear();
    enum class Look { chosen, other };
    void write(std::string_view text, int x, int y, Look look);
    int width_of(std::string_view text) const { return letters_.width_of(text); }
    enum class Way { up, down };
    void draw_arrow(Way way, int y);  // a small one in the middle
    // A small one with its own frame, its text in the middle
    void draw_button(std::string_view text, Box at, Look look);
    void show(engine::Display& display) const;
    static void hide(engine::Display& display) { display.show_background(background, false); }

private:
    static constexpr int background = 1;
    static constexpr int width = 240;
    static constexpr int height = 160;
    using Pixels = std::vector<std::uint8_t>;  // colours in the palette, 240 in a row

    static std::size_t at(int x, int y) { return static_cast<std::size_t>(y * width + x); }

    void paint(const std::vector<PageLetters::Point>& ink, int x, int y, Look look);  // with an edge around it

    const PageLetters& letters_;
    Box box_;
    std::vector<engine::Colour> colours_;
    Pixels empty_;
    Pixels pixels_;
};

}  // namespace game
