#pragma once
// What goes on in a level by itself: each of these runs as a small task of its own.
#include "Engine/Renderer/Sprites/Cycles.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Game/Levels/Limits.hpp"
#include "Game/Screens/Screen.hpp"

namespace game {

class TileMotion final : public Screen {
public:
    // `first`: where the tiles of the layer begin among those of the background
    TileMotion(engine::Display& display, const engine::TileCycle& cycle, int background, int first)
        : display_(display), cycle_(cycle), background_(background), first_(first + cycle.first) {}
    bool step(const Input&) override {
        if (const int next = clock_.step(cycle_.steps); next >= 0) display_.load_tiles(background_, cycle_.pictures[static_cast<std::size_t>(next)], first_);
        return true;
    }

private:
    engine::Display& display_;
    engine::TileCycle cycle_;
    int background_;
    int first_;
    engine::CycleClock clock_;
};

class ColourMotion final : public Screen {
public:
    ColourMotion(engine::Palettes& palettes, const engine::ColourCycle& cycle) : palettes_(palettes), cycle_(cycle) {}
    bool step(const Input&) override {
        if (const int next = clock_.step(cycle_.steps); next >= 0) palettes_.load_background(cycle_.colours[static_cast<std::size_t>(next)], cycle_.first);
        return true;
    }

private:
    engine::Palettes& palettes_;
    engine::ColourCycle cycle_;
    engine::CycleClock clock_;
};

class LimitsMotion final : public Screen {
public:
    explicit LimitsMotion(Limits& limits) : limits_(limits) {}
    bool step(const Input&) override {
        limits_.step();
        return true;
    }

private:
    Limits& limits_;
};

}  // namespace game
