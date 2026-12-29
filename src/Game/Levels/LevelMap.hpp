#pragma once
// What a level is made of: the blocks of its layers, and what the ground is like at each point. Blocks can break. It knows no screen.
#include "Engine/Assets/Assets.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace game {

// The layers have the numbers of the backgrounds that show them
enum class Layer : std::uint8_t { front = 1, middle = 2, back = 3 };
inline constexpr std::array all_layers{Layer::front, Layer::middle, Layer::back};

using PictureMap = engine::BlockMap<std::uint16_t>;

struct GroundPoint {
    int kind = 0;  // what kind of ground; only a solid point has its higher half
    bool solid = false;
};

// The tiles and colours of the middle and the front together, or those of the back
struct LayerLook {
    std::string tiles;
    std::vector<engine::TileCycle> moving_tiles;
    std::vector<engine::Colour> colours;
    std::vector<engine::ColourCycle> colour_cycles;
};

// Something that stands in a level, or can: it is made when the camera comes near
struct ThingPlace {
    enum Flag : std::uint32_t {
        always_there = 0x1,
        same_for_all_settings = 0x2,  // how strong it is
        // Fights that are closed wait until enough of one of these groups are beaten
        first_group = 0x4,
        second_group = 0x8,
        third_group = 0x10,
        stays_when_far = 0x20,
        // It is also made when only its height or only its column is near
        any_column = 0x40,
        any_row = 0x80,
        much_stronger = 0x800000,
    };
    static constexpr int no_list = -1;  // of those that come while the game runs

    int id = 0;  // in this level
    int kind = 0;
    int list = 0;
    int variant = 0;
    int level = 0;   // how strong it is, for some kinds how many
    int colour = 0;
    int x = 0;  // in pixels
    int y = 0;
    int start_x = 0;  // it begins this far beside its place
    struct {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
    } area;  // around the place
    std::uint32_t flags = 0;
    std::array<std::uint8_t, 8> extra{};  // each kind has its own meaning for it
    std::optional<int> find;              // the number of something that can be found only once
};

class LevelMap {
public:
    LevelMap() = default;
    LevelMap(const engine::Assets& assets, int number);

    int number() const { return number_; }
    std::uint32_t switches() const { return switches_; }  // that the level begins with, see Game/Levels/Level.hpp
    const PictureMap& layer(Layer layer) const { return layers_[static_cast<std::size_t>(layer) - 1]; }
    const LayerLook& near() const { return near_; }
    const LayerLook& far() const { return far_; }

    int width() const { return layer(Layer::middle).width(); }  // in blocks of 32 pixels
    int height() const { return layer(Layer::middle).height(); }
    // How far the back moves for each pixel of the camera, in 1/256
    int back_speed_x() const { return back_speed_x_; }
    int back_speed_y() const { return back_speed_y_; }

    const std::vector<ThingPlace>& things() const { return things_; }
    GroundPoint ground_at(int x, int y) const;
    // `state`: 0 is the block that was there first, 1 the first one that can replace it, and so on
    void change_block(int x, int y, int state);

private:
    struct Shape {
        int kind = 0;
        std::array<std::uint8_t, 8> solid{};  // a bit for each pixel of a line
    };
    struct Change {
        int x = 0;
        int y = 0;
        int block = 0;
        int ground = 0;
    };

    PictureMap& middle() { return layers_[static_cast<std::size_t>(Layer::middle) - 1]; }

    int number_ = 0;
    std::uint32_t switches_ = 0;
    std::array<PictureMap, 3> layers_;
    engine::BlockMap<std::uint8_t> ground_;
    std::vector<Shape> shapes_;
    PictureMap first_middle_;
    engine::BlockMap<std::uint8_t> first_ground_;
    std::vector<Change> changes_;
    std::vector<ThingPlace> things_;
    LayerLook near_;
    LayerLook far_;
    int back_speed_x_ = 0;
    int back_speed_y_ = 0;
};

}  // namespace game
