#pragma once
// Everything that is made of sprites in one step, cut into the pieces that the renderer draws.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace engine {

struct SpritePiece {
    bool shown = false;
    int x = 0;  // 0 to 511, goes round
    int y = 0;  // 0 to 255, goes round
    FramePiece::Shape shape = FramePiece::Shape::square;
    int size = 0;  // 0 to 3
    Sprite::Kind kind = Sprite::Kind::normal;
    bool turned = false;
    bool double_area = false;
    int matrix = 0;
    bool mosaic = false;
    bool mirrored = false;
    bool upside_down = false;
    int tile = 0;
    int priority = 0;
    int palette = 0;
};

// How a sprite is turned and scaled
struct SpriteTurn {
    int angle = 0;  // 1024 is a full turn
    int scale_x = 256;  // 256 is the normal size; negative: mirrored
    int scale_y = 256;
    int x = 0;
    int y = 0;
};

class SpriteList {
public:
    static constexpr int room = 128;
    static constexpr int orders = 32;
    static constexpr std::uint32_t sprite_tiles = 0x10000;  // where the tiles of sprites begin in the picture memory
    using Matrix = std::array<std::int16_t, 4>;
    using Waves = std::span<const std::int16_t>;  // a sine for each of 1280 angles

    explicit SpriteList(const SpriteData& data) : data_(data) { forget(); }

    // Puts the sprite's frame on the list. Returns how many pieces the frame has; nothing if it shows no frame.
    // `piece_by_piece`: leaves out every piece that is off the screen; otherwise the frame goes in as a whole or not at all.
    std::optional<int> show(const Sprite& sprite, bool piece_by_piece = false);

    // Fills the sprite's matrix and moves the sprite so that its middle stays where it would be without turning
    void turn(Sprite& sprite, const SpriteTurn& how, Waves sine);

    int count() const { return count_; }

    // Pieces of two orders that stay as they are can be kept for the next step instead of being shown again. Only in a step in which nothing else has
    // been shown before.
    struct Kept {
        struct Order {
            int number = 0;
            int first = none;
            int last = none;
        };
        int count = 0;
        std::array<Order, 2> orders;
    };
    Kept keep(int order, int other) const;
    void show_again(const Kept& kept);

    // The end of a step: brings the pieces in order. While the game pauses, the last picture stays behind what the pause itself shows.
    enum class Pause { none, begins, goes_on };
    void finish(Pause pause);
    // In a pause: how many of the places belong to the pause. All of them: the picture behind goes away.
    void set_pause_room(int pieces) { pause_room_ = pieces; }

    std::span<const SpritePiece> pieces() const { return pieces_; }
    std::span<const Matrix> matrices() const { return matrices_; }
    // Empty for the next step. The list of pieces that were shown stays, for `show_again`.
    void clear();
    // Also what was shown for a step that never came to its end
    void begin_anew();

private:
    static constexpr int none = -1;
    struct Entry {
        SpritePiece piece;
        int next = none;  // of the same order
    };
    struct Look;

    bool add(int order, const SpritePiece& piece);
    static Look look_of(const Sprite& sprite, const Frame& frame);
    void forget();

    const SpriteData& data_;
    std::array<Entry, room> list_{};
    std::array<int, orders> first_{};
    std::array<int, orders> last_{};
    int count_ = 0;
    int pause_room_ = 0;
    std::array<SpritePiece, room> pieces_{};
    std::array<Matrix, orders> matrices_{};
};

}  // namespace engine
