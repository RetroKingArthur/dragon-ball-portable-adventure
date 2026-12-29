#include "Backends/Renderer/SDL/Window.hpp"

#include "Backends/Renderer/SDL/PixelGrid.hpp"
#include "Engine/Renderer/Overlays/BorderGlow.hpp"
#include "Engine/Renderer/Overlays/SavingSign.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <stdexcept>
#include <string>

namespace platforms::sdl {
namespace {

[[noreturn]] void fail(const char* what) { throw std::runtime_error(std::string(what) + ": " + SDL_GetError()); }

constexpr int start_scale = 4;

}  // namespace

// Not seen before the first picture: by then it has its size, and nobody sees it grow
void Window::open(const char* title) {
    if (!SDL_CreateWindowAndRenderer(title, renderers::screen_width * start_scale, renderers::screen_height * start_scale,
                                     SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN, &window_, &renderer_))
        fail("no window");
    SDL_SetRenderVSync(renderer_, 1);
    texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_XBGR1555, SDL_TEXTUREACCESS_STREAMING, renderers::screen_width, renderers::screen_height);
    glow_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, renderers::border_glow::width, renderers::border_glow::height);
    if (texture_ == nullptr || glow_ == nullptr) fail("no texture");
    SDL_SetTextureScaleMode(glow_, SDL_SCALEMODE_LINEAR);
    SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_PIXELART);  // squares of the same size, also where they do not fit whole pixels
}

Window::~Window() {
    SDL_DestroyTexture(grid_);
    SDL_DestroyTexture(glow_);
    SDL_DestroyTexture(texture_);
    SDL_DestroyRenderer(renderer_);
    SDL_DestroyWindow(window_);
}

// Not with the "logical presentation" of SDL: that paints its borders black
Window::Place Window::place_of_picture(int width, int height) const {
    if (size_ == engine::ScreenSize::stretched && is_full()) return {0, 0, width, height};
    using renderers::screen_height, renderers::screen_width;
    const bool is_wide = width * screen_height > height * screen_width;
    const int wide = is_wide ? height * screen_width / screen_height : width, high = is_wide ? height : width * screen_height / screen_width;
    return {(width - wide) / 2, (height - high) / 2, wide, high};
}

void Window::show(const renderers::Pixels& picture) {
    if ((SDL_GetWindowFlags(window_) & SDL_WINDOW_HIDDEN) != 0) {
        SDL_ShowWindow(window_);
        SDL_SyncWindow(window_);
    }
    int width = 0, height = 0;
    SDL_GetCurrentRenderOutputSize(renderer_, &width, &height);
    place_ = place_of_picture(width, height);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    if (borders_ == engine::Borders::glow && (place_.width < width || place_.height < height)) {
        const renderers::border_glow::Glow glow = renderers::border_glow::glow_of(picture);
        SDL_UpdateTexture(glow_, nullptr, glow.data(), renderers::border_glow::width * static_cast<int>(sizeof glow[0]));
        SDL_RenderTexture(renderer_, glow_, nullptr, nullptr);
    }
    SDL_UpdateTexture(texture_, nullptr, picture.data(), renderers::screen_width * static_cast<int>(sizeof(renderers::Colour)));
    draw_on_picture(texture_);
    if (filter_ == engine::PictureFilter::grid) draw_grid();
    if (!text_.empty()) draw_text();
    if (shows_saving_) draw_sign();
    SDL_RenderPresent(renderer_);
}

void Window::draw_on_picture(SDL_Texture* texture) {
    const SDL_FRect place{static_cast<float>(place_.x), static_cast<float>(place_.y), static_cast<float>(place_.width), static_cast<float>(place_.height)};
    SDL_RenderTexture(renderer_, texture, nullptr, &place);
}

void Window::draw_grid() {
    const int width = place_.width, height = place_.height;
    if (width != grid_width_ || height != grid_height_) {
        grid_width_ = width;
        grid_height_ = height;
        SDL_DestroyTexture(grid_);
        grid_ = nullptr;
        const std::vector<std::uint32_t> grid = pixel_grid(width, height);
        if (grid.empty()) return;
        grid_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, width, height);
        if (grid_ == nullptr) return;
        SDL_UpdateTexture(grid_, nullptr, grid.data(), width * static_cast<int>(sizeof(std::uint32_t)));
        SDL_SetTextureBlendMode(grid_, SDL_BLENDMODE_MOD);
        SDL_SetTextureScaleMode(grid_, SDL_SCALEMODE_NEAREST);
    }
    if (grid_ != nullptr) draw_on_picture(grid_);
}

// For what is drawn in halves of the picture's pixels. Gives the place of its upper left corner
SDL_FPoint Window::begin_halves() const {
    const float across = static_cast<float>(place_.width) / (2 * renderers::screen_width), down = static_cast<float>(place_.height) / (2 * renderers::screen_height);
    SDL_SetRenderScale(renderer_, across, down);
    return {static_cast<float>(place_.x) / across, static_cast<float>(place_.y) / down};
}

void Window::draw_text() const {
    const SDL_FPoint corner = begin_halves();
    float y = corner.y + 4;
    for (std::string_view rest = text_; !rest.empty(); y += SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2) {
        const std::string line(rest.substr(0, rest.find('\n')));
        rest.remove_prefix(std::min(line.size() + 1, rest.size()));
        const SDL_FRect behind{corner.x + 2, y - 1, static_cast<float>(line.size() * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 4), SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2};
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
        SDL_RenderFillRect(renderer_, &behind);
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
        SDL_RenderDebugText(renderer_, corner.x + 4, y, line.c_str());
    }
    SDL_SetRenderScale(renderer_, 1, 1);
}

void Window::draw_sign() const {
    using namespace renderers::saving_sign;
    constexpr int left = 2 * renderers::screen_width - width - 6, top = 2 * renderers::screen_height - height - 6;
    const SDL_FPoint corner = begin_halves();
    for_each_piece([&](int x, int y, int wide, bool is_bright) {
        const std::uint8_t colour = is_bright ? bright : 0;
        const SDL_FRect piece{corner.x + static_cast<float>(left + x), corner.y + static_cast<float>(top + y), static_cast<float>(wide), 1};
        SDL_SetRenderDrawColor(renderer_, colour, colour, colour, 255);
        SDL_RenderFillRect(renderer_, &piece);
    });
    SDL_SetRenderScale(renderer_, 1, 1);
}

void Window::set_full(bool full) { SDL_SetWindowFullscreen(window_, full); }
bool Window::is_full() const { return (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN) != 0; }

}  // namespace platforms::sdl
