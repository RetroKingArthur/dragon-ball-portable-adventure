#pragma once
// Shows one layer of a level's map: the part around the camera.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Levels/LevelMap.hpp"

#include <functional>

namespace game {

// Of the 32 maps that backgrounds can show; it stays with its layer when a background shows another one
constexpr int map_of(Layer layer) { return 28 + static_cast<int>(layer); }

class LevelLayer {
public:
    explicit LevelLayer(Layer layer) : layer_(layer) {}

    // The first cell that is shown
    struct Place {
        int column = 0;
        int row = 0;
    };
    const Place& place() const { return place_; }
    void set_place(Place place) { place_ = place; }

    // `x`, `y`: of the camera, in this layer's own pixels
    void start(int x, int y);
    void move(int x, int y);
    // Until the next start it is drawn in another way
    using Painter = std::function<void()>;
    void set_painter(Painter painter) { painter_ = std::move(painter); }
    void draw(engine::Display& display, const PictureMap& map) const;

private:
    Layer layer_;
    Place place_;
    bool started_ = false;
    Painter painter_;
};

}  // namespace game
