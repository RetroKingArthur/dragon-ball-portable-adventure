#pragma once
// The screen of the PSP and its graphics chip.
#include "Backends/Renderer/PSPGU/ChipCanvas.hpp"
#include "Engine/Interfaces/Screen.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace platforms::psp {

// Three pictures in the memory of the graphics chip, which enlarges what the game has drawn. It does so while the game goes on, and shows its picture itself:
// one is seen, one may wait for the screen to begin anew, one is drawn.
class GuScreen final : public engine::Screen {
public:
    void open(const char* title) override;
    void set_size(engine::ScreenSize size) override;
    engine::ScreenSize usual_size() const override { return engine::ScreenSize::stretched; }
    bool has_size(engine::ScreenSize) const override { return true; }
    void set_borders(engine::Borders borders) override;
    void set_text(std::string_view text) override { text_ = text; }
    void show_saving(bool on) override { shows_saving_ = on; }
    void show(const renderers::Pixels& picture) override;
    void show_drawn() override;

    // For GuRenderer: begins the list of commands. Its picture will lie at `picture`, and show_drawn() enlarges it from there
    void begin_drawing(const void* picture);
    void wait_for_chip() const;
    void wake_up();  // after sleep: tells the chip everything anew
    // At once over what is seen, when no picture can be drawn
    void write_over(std::string_view text);

private:
    static std::uint8_t* memory_of(int which);
    static void chip_is_done(int number);
    void set_up();
    // A picture of the game that lies there, with so many pixels in a row, onto the whole screen
    void enlarge(const void* picture, int row);
    void draw_glow(const void* picture, int row);
    struct Crisp {
        int times_wide;      // so often it draws every pixel beside itself first
        int part_on_screen;  // how wide a quarter of the picture gets
    };
    void draw_crisp(const void* picture, int row, Crisp how);
    void draw_on_screen();  // from here on
    void draw_sign();
    // The chip begins to draw what it was told
    void finish();

    static constexpr int stride = 512;
    static constexpr int height = 272;
    static constexpr std::uint32_t picture_bytes = stride * height * 2;
    static constexpr int pictures = 3;

public:
    static constexpr std::uint32_t place_for_canvas = pictures * picture_bytes;  // behind them, in the memory of the chip

private:
    int last_drawn() const { return (drawn_ + pictures - 1) % pictures; }

    engine::ScreenSize size_ = engine::ScreenSize::full;
    engine::Borders borders_ = engine::Borders::black;
    int cleared_ = 0;  // so many pictures have their border yet to be cleared
    int drawn_ = 0;    // which of them is drawn next
    std::string text_;
    bool shows_saving_ = false;
    const void* drawn_picture_ = nullptr;  // by the renderer
};

}  // namespace platforms::psp
