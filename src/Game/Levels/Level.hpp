#pragma once
// A level: its map, the camera, and the limits for the camera and for everybody who moves.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Levels/Camera.hpp"
#include "Game/Levels/LevelLayer.hpp"
#include "Game/Levels/LevelMap.hpp"
#include "Game/Levels/Limits.hpp"
#include "Game/Screens/Screen.hpp"

#include <array>
#include <cstdint>
#include <memory>

namespace game {

// Where the parts of a level run that go on by themselves
class LevelMotions {
public:
    virtual ~LevelMotions() = default;
    enum class Kind : std::uint8_t { tiles, colours };
    virtual void run(Kind kind, std::unique_ptr<Screen> motion) = 0;
    virtual void end_all() = 0;
    // From now on their edges move
    virtual void limits_begin(Limits& limits) = 0;
    virtual void limits_end(Limits& limits) = 0;
    virtual void draw_in_blank() = 0;
};

class Level {
public:
    // Things that can be switched off for each layer: these for the front, twice as much for the middle, four times for the back
    enum Switch : std::uint32_t {
        not_drawn = 0x1,
        // The background stands where `scroll` says, whatever the camera does
        own_scroll = 0x10,
        not_moved = 0x100,
        // Its tiles and colours are not loaded. The front has them together with the middle, whose switch counts.
        not_loaded = 0x100000,
    };

    Level(const engine::Assets& assets, engine::Display& display, engine::Palettes& palettes, LevelMotions& motions)
        : assets_(assets), display_(display), palettes_(palettes), motions_(motions) {}

    // The backgrounds stand as the layers need them, and the middle and the back are on
    void set_up_backgrounds();
    // No level any more, and an empty screen
    void clear();
    void load(int number);
    void use(LevelMap map);
    // Its things have to be forgotten before that
    void free();

    // Pictures and colours come in parts, one in a step, so that the original has the time for it. `camera` has to have its place by then.
    static constexpr int parts = 8;
    void load_part(int part);

    void start_camera(Point follows, Point centre);
    // Neither moves nor draws anything while the level is loading
    void follow(Point point);
    void draw_in_blank() { motions_.draw_in_blank(); }
    // That is when this comes, in the pause between two pictures
    void draw() const;
    void show_layers();
    // Those with a scroll of their own go there
    void scroll_free_layers();

    static constexpr std::uint32_t switches_of(Layer layer, std::uint32_t switches) { return switches << (static_cast<int>(layer) - 1); }
    void set_switches(std::uint32_t switches) { switches_ |= switches; }
    void clear_switches(std::uint32_t switches) { switches_ &= ~switches; }

    bool loading() const { return loading_; }
    void set_loading(bool loading) { loading_ = loading; }
    // The task that loads it is still there
    bool opening() const { return opening_; }
    void set_opening(bool opening) { opening_ = opening; }

    const LevelMap& map() const { return map_; }
    void change_block(int x, int y, int state) { map_.change_block(x, y, state); }
    int width() const { return map_.width() * block_size; }  // in pixels
    int height() const { return map_.height() * block_size; }
    Camera& camera() { return camera_; }
    const Camera& camera() const { return camera_; }
    Limits& camera_limits() { return camera_limits_; }
    Limits& movement_limits() { return movement_limits_; }
    // `beside`: how far each edge is from that of the screen
    Area around_screen(const Area& beside) const;
    // Where somebody may go, in pixels. Those with `beyond` may also go a little outside of the movement limits, but not out of the level.
    enum class Freedom : std::uint8_t { usual, boss, beyond, enemy };
    Area space_for(Freedom freedom) const;
    LevelLayer& layer(Layer layer) { return layers_[static_cast<std::size_t>(layer) - 1]; }
    // Added to where the camera puts a layer
    Point& scroll(Layer layer) { return scroll_[static_cast<std::size_t>(layer) - 1]; }

private:
    static constexpr int block_size = 32;

    bool is_set(Switch what, Layer layer) const { return (switches_ & static_cast<std::uint32_t>(what) << (static_cast<int>(layer) - 1)) != 0; }
    // Where the camera is for this layer: the back moves more slowly
    Point camera_for(Layer layer) const;
    void scroll_layer(Layer layer);
    void load_look(const LayerLook& look, Layer layer, int first_tile, int first_colour);
    void start_layer(Layer layer);

    const engine::Assets& assets_;
    engine::Display& display_;
    engine::Palettes& palettes_;
    LevelMotions& motions_;
    LevelMap map_;
    Camera camera_;
    Limits camera_limits_{Limits::NewOnes::keep_speed};
    Limits movement_limits_{Limits::NewOnes::reset_speed};
    std::array<LevelLayer, 3> layers_{LevelLayer{Layer::front}, LevelLayer{Layer::middle}, LevelLayer{Layer::back}};
    std::array<Point, 3> scroll_{};
    std::uint32_t switches_ = 0;
    bool loading_ = false;
    bool opening_ = false;
};

}  // namespace game
