#pragma once
// The window, through SDL.
#include "Engine/Interfaces/Screen.hpp"

#include <string>
#include <string_view>

struct SDL_FPoint;
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Window;

namespace platforms::sdl {

class Window final : public engine::Screen {
public:
    Window() = default;
    ~Window() override;
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void open(const char* title) override;
    // For the whole screen; in a window the picture always keeps its proportions
    void set_size(engine::ScreenSize size) override { size_ = size; }
    engine::ScreenSize usual_size() const override { return engine::ScreenSize::stretched; }
    // On a large screen the others look like `full`
    bool has_size(engine::ScreenSize size) const override { return size == engine::ScreenSize::full || size == engine::ScreenSize::stretched; }
    void set_borders(engine::Borders borders) override { borders_ = borders; }
    bool has_filters() const override { return true; }
    void set_filter(engine::PictureFilter filter) override { filter_ = filter; }
    bool has_window() const override { return true; }
    void show(const renderers::Pixels& picture) override;
    void set_full(bool full) override;
    bool is_full() const override;
    void set_text(std::string_view text) override { text_ = text; }
    void show_saving(bool on) override { shows_saving_ = on; }

private:
    struct Place {  // on the screen, in its own pixels
        int x, y, width, height;
    };
    Place place_of_picture(int width, int height) const;
    void draw_on_picture(SDL_Texture* texture);
    SDL_FPoint begin_halves() const;
    void draw_grid();
    void draw_text() const;
    void draw_sign() const;

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;  // as the game draws it
    SDL_Texture* grid_ = nullptr;  // for a picture of this size
    int grid_width_ = 0, grid_height_ = 0;
    engine::ScreenSize size_ = engine::ScreenSize::stretched;
    engine::PictureFilter filter_ = engine::PictureFilter::none;
    engine::Borders borders_ = engine::Borders::black;
    Place place_{};
    SDL_Texture* glow_ = nullptr;
    std::string text_;
    bool shows_saving_ = false;
};

}  // namespace platforms::sdl
