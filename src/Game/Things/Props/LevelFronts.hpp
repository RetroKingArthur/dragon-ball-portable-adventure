#pragma once
// Fronts of a level that do not simply go with the camera: water that waves, and clouds that fly by.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Levels/BandedSky.hpp"
#include "Game/Things/PlacedThing.hpp"

#include <array>

namespace game {

class WavyFront final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void leave() override;

private:
    using Lines = std::array<std::uint16_t, engine::Display::lines>;
    // Two waves are shown in turn. Every third step one of them becomes the other one, moved by a line.
    Lines& wave_now() { return waves_.at(static_cast<std::size_t>(around_.tools().display.turn())); }
    Lines& other_wave() { return waves_.at(static_cast<std::size_t>(1 - around_.tools().display.turn())); }
    void wave();

    std::array<Lines, 2> waves_{};
    int time_ = 0;
};

class CloudyFront final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void leave() override;

private:
    enum Flag : std::uint32_t { begins_to_move = 0x100, only_back = 0x200 };
    bool only_moves_back() const { return (place().flags & only_back) != 0; }
    void show_front();
    void fly();
    void fly_front();
    void fly_back();
    void appear();

    BandedSky sky_;
    bool has_front_ = true;
    bool has_appeared_ = false;
    bool has_flown_ = false;
    int time_ = 0;
    int cells_ = 0;  // that the front has flown, 0 to 3 of a block
    int camera_x_ = 0;
    Body::Pair back_;  // its scroll, x in 1/65536 of a pixel
};

}  // namespace game
