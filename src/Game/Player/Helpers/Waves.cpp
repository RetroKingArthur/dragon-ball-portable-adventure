// The smaller waves, which fly: that of a Kamehameha, and the robot's.
#include "Game/Player/Helpers/Helpers.hpp"

namespace game {
namespace {

constexpr std::uint16_t waves = 5;  // the animation
// The variants for a small one; a large one has them from `large` on
enum Part : std::uint8_t { gathers = 0, flies = 1, fades = 2, large = 9 };

// Where a wave begins it is only a light that everybody sees
class WaveFlash final : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::last; }
    bool enter() override {
        constexpr int first_tile = 80, lasts = 16;
        begin_as_look();
        take_picture(first_tile, {waves, 3});
        me().flags.shares_tiles = me().flags.repeats = true;
        me().timer = lasts;
        return true;
    }

private:
    void behave() override {
        constexpr int gets_smaller = 6;
        ThingState& it = me();
        const PlayerState& by = player();
        const Body::Pair from = sheet().sent.flash_from;
        it.place = {by.place.x + it.ahead(from.x) * 256, by.place.y + from.y * 256};
        if (!by.more().sends) return it.vanish();
        if (it.timer == gets_smaller) it.sprite.variant = 4;
        if (--it.timer == 0) it.flags.gone = true;
    }
};

class FlyingWave : public PlayerHelper {
public:
    FlyingWave(Surroundings& around, PlayerState& who, const PlayerSheets& sheets, int charge) : PlayerHelper(around, who, sheets), charge_(charge) {}
    Turn turn() const override { return Turn::last; }

protected:
    void set_up(int first_tile, bool is_large, int steps) {
        begin_as_shot();
        take_picture(first_tile, {waves, static_cast<std::uint8_t>(is_large ? large : gathers)});
        ThingState& it = me();
        if (maker()->flags.belongs_to_scene) it.flags.belongs_to_scene = it.flags.no_hits = true;
        it.flags.goes_through = it.flags.is_still = it.flags.never_falls = it.flags.stays_when_far = true;
        it.timer = static_cast<std::int16_t>(steps);
        around_.shake(is_large ? 6 : 5);
    }
    bool is_large() { return me().sprite.variant >= large; }
    int part() { return me().sprite.variant - (is_large() ? large : 0); }
    void go_on() { ++me().sprite.variant; }

    // Until it flies it is not on the screen
    void wait_beside(Body::Pair place) {
        constexpr int far_away = 0x8200;
        if (part() == gathers || part() > fades) me().place = {place.x + me().ahead(far_away), place.y};
    }
    // True when it begins to fly
    bool fly(Body::Pair from, int speed) {
        ThingState& it = me();
        ++it.count;
        switch (part()) {
            case gathers:
                if (!it.flags.ended) return false;
                go_on();
                it.flags.repeats = true;
                it.flags.is_still = false;
                it.speed.x = static_cast<std::int16_t>(it.ahead(speed));
                it.place = {from.x + it.ahead(0x1c00), from.y - 0x500};
                return true;
            case flies:
                if (--it.timer != 0) return false;
                go_on();
                it.flags.repeats = false;
                it.speed.x = static_cast<std::int16_t>(it.speed.x >> 2);
                return false;
            case fades:
                // A large one can hit again and again
                if (is_large() && (it.count & 7) == 0) it.flags.has_struck = false;
                if (it.flags.ended) it.flags.gone = true;
                return false;
            default: return false;
        }
    }

    int charge_;
};

class Kamehameha final : public FlyingWave {
public:
    using FlyingWave::FlyingWave;
    bool enter() override {
        constexpr int steps = 12, small_strike = 13, large_strike = 14;
        set_up(sheet().sent.tiles, charge_ == 1, steps);
        strike(charge_ == 1 ? large_strike : small_strike);
        around_.flash();
        return true;
    }

private:
    void behave() override {
        constexpr int slow = 0x4a0, fast = 0x800;
        if (owner() == nullptr) {
            me().flags.gone = true;
            return;
        }
        PlayerState& by = player();
        if (!by.more().sends) return me().vanish();
        wait_beside(by.place);
        if (fly(by.place, is_large() ? fast : slow)) around_.make(std::make_unique<WaveFlash>(around_, by, sheets_));
    }
};

class RobotsWave final : public FlyingWave {
public:
    using FlyingWave::FlyingWave;
    bool enter() override {
        constexpr int first_tile = 49, steps = 24, small_strike = 138, small_sound = 312, weaker = 20;
        constexpr engine::AnimationName colours{146, 0};
        constexpr std::uint32_t hard = 0x8;
        const bool is_strong = charge_ > 1;
        set_up(first_tile, is_strong, steps);
        around_.pictures().load_colours(colours, light_colours);
        ThingState& it = me();
        strike(small_strike + (is_strong ? 1 : 0), ThingState::strike_box, Power::own);
        around_.play(small_sound + (is_strong ? 1 : 0));
        if (charge_ == 0 || charge_ == 2) it.extra_power[ThingState::strike_box] = static_cast<std::int16_t>(it.extra_power[ThingState::strike_box] - weaker);
        it.does[ThingState::strike_box] &= ~hard;
        return true;
    }

private:
    void behave() override {
        constexpr int fast = 0x680, above = 0x400;
        ThingState& it = me();
        if (owner() == nullptr) {
            it.flags.gone = true;
            return;
        }
        if (it.flags.has_struck) {
            it.vanish();
            it.flags.no_hits = true;
            return;
        }
        const Body::Pair from{player().place.x, player().place.y - above};
        wait_beside({from.x + it.before.x, from.y});
        fly(from, fast);
    }
};

}  // namespace

void send_beam(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge);

void send_wave(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge) {
    if (charge > 1) return send_beam(around, player, sheets, charge & 3);
    around.make(std::make_unique<Kamehameha>(around, player, sheets, charge));
}
ThingState* send_robots_wave(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge) {
    return around.make(std::make_unique<RobotsWave>(around, player, sheets, charge));
}

}  // namespace game
