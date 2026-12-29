#pragma once
// The sprites as rectangles of textures: the tiles of all sprites are one sheet, and those that are turned get a small texture of their own.
#include "Engine/Renderer/Chip/Canvas.hpp"

#include <vector>

namespace renderers::chip {

// What is drawn at once: neighbours that look alike
struct SpriteGroup {
    int priority = 0;
    int palette = 0;
    bool see_through = false;
    int top = 0;  // lines that it touches
    int bottom = 0;
    Texture texture;
    std::span<const Corner> corners;
    std::array<TurnedCorner, 8> turned{};  // instead of the corners
    int turned_corners = 0;
};

class SpriteGroups {
public:
    static constexpr int most_turned = 32;

    void notice_changes(const PictureMemory& memory);
    // The groups in the order in which they are drawn: what lies in front comes last
    std::span<const SpriteGroup> arrange(Canvas& canvas, const Frame& picture);
    bool any_see_through() const { return any_see_through_; }

private:
    void draw_tiles(const Frame& picture);
    void add(const Frame& picture, const Sprite& sprite, int priority, const Rect& area);
    void add_straight(const Frame& picture, const Sprite& sprite, int priority, const Rect& area);
    void add_turned(const Frame& picture, const Sprite& sprite, int priority, const Rect& area);
    void add_run(const Sprite& sprite, int tile, int row, int from, int count, int rows, const Rect& area);
    void add_pulled_forward(const Frame& picture, std::size_t by);

    static constexpr int tiles_ = 1024;
    static constexpr std::size_t most_corners = 3 * 128 * 16;  // 128 sprites with at most 8 rows, each in two pieces, and some of them again

    std::span<std::uint32_t> sheet_;  // 32 tiles in a row
    std::span<std::uint32_t> own_;    // for those that are turned
    std::span<Corner> corners_;
    std::size_t corners_used_ = 0;
    int turned_used_ = 0;
    std::uint16_t depth_ = 0;  // each sprite lies in front of those before
    std::array<std::uint32_t, tiles_ / 32> old_ = all_old();  // tiles that the sheet does not show yet
    std::vector<SpriteGroup> groups_;
    bool any_see_through_ = false;

    static constexpr std::array<std::uint32_t, tiles_ / 32> all_old() {
        std::array<std::uint32_t, tiles_ / 32> all{};
        all.fill(~0u);
        return all;
    }
};

// Cuts off what lies outside of `area`. Returns how many corners are left. All of them lie between whole pixels: the chip rounds other places.
int cut(std::array<TurnedCorner, 8>& corners, const Rect& area);

}  // namespace renderers::chip
