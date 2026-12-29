#pragma once
// A camera on a wall that turns from side to side. Whoever comes into its light is shot at, or others are called.
#include "Engine/Renderer/Pictures/Picture.hpp"
#include "Game/Enemies/Enemy.hpp"

#include <vector>

namespace game {

class SpyCamera final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;
    void leave() override;

    bool has_light() const { return !does(&SpyCamera::turn) && !does(&SpyCamera::be_off); }

private:
    // What it does when it has seen somebody: it shoots, or counts as one of these groups being beaten, for which others wait
    enum Variant : int { shoots = 0, calls_first_group = 2, calls_second_group = 3 };
    enum Flag : std::uint32_t { looks_the_other_way = 0x200 };

    int group() const { return it_calls_ - calls_first_group; }
    bool calls() const { return it_calls_ == calls_first_group || it_calls_ == calls_second_group; }
    bool is_off() { return it().more().own_28; }
    bool sees_player();
    void hang_there();

    void begin_to_watch();
    void watch();
    void begin_to_turn();
    void turn();
    void raise_alarm();
    void alarm();
    void begin_to_shoot();
    void shoot();
    void switch_off();
    void be_off() {}

    // The whole picture gets red and back
    void redden();
    void fade_back(int speed);

    int it_calls_ = 0;
};

// Drawn with the front of the level
class SpyLight final : public Helper {
public:
    SpyLight(Surroundings& around, SpyCamera& camera, ThingState& state) : Helper(around, &state), camera_(camera) {}
    ~SpyLight() override;
    bool enter() override;

private:
    void behave() override;
    void take_place();
    void show_light();
    void end();
    void draw_cells();

    const SpyCamera& camera_;  // only as long as it is the owner
    engine::Picture picture_;
    bool begins_ = true;
    inline static std::vector<SpyLight*> all_;  // there is one picture for them, so only the last one is drawn
};

}  // namespace game
