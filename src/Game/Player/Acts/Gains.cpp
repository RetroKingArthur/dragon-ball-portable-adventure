#include "Game/Player/Acts/Gains.hpp"

#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Things/PlacedThing.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

enum Look : std::int16_t {
    stands = 0,
    gets_ready = 19,
    strikes = 20,
    lowers_fist = 21,
    first_blow = 22,
    last_blow = 23,
    third_blow = 24,
    lifts_hands = 44,
    charges = 45,
    turns_hands = 46,
    sends = 47,
    lowers_hands = 48,
};

constexpr int stands_for = 8;       // steps, before he shows it
constexpr int shows_strength = 115;  // a sound

}  // namespace

void PlayerGains::step(Act act) {
    switch (act) {
        case Act::get_healthier: return glow();
        case Act::get_more_energy: return send_wave();
        case Act::get_stronger: return strike();
        default: return;
    }
}

void PlayerGains::find(PlacedKind what) {
    PlayerState& it = me();
    player_.reset();
    it.set_speed(0, 0);
    ThingState::Flags& flags = it.flags;
    flags.dashes = flags.falls = false;
    flags.never_falls = flags.no_hits = flags.belongs_to_scene = true;
    it.more().gets_stronger = true;
    player_.around().level().flags.stop_most = true;
    darken();
    if (what == PlacedKind::more_energy) return find_energy();
    if (what == PlacedKind::more_strength) return find_strength();
    find_health();
}

void PlayerGains::find_health() {
    constexpr int sound = 108, more = 128, everything = 0x400;
    PlayerState& it = me();
    player_.take_up(Act::get_healthier, stands);
    it.flags.repeats = true;
    player_.play(sound);
    ++player_.around().save().progress.health_ups;
    it.most_health = static_cast<std::int16_t>(it.most_health + more);
    shine(everything);
}

void PlayerGains::find_energy() {
    constexpr int most_cells = 4;
    constexpr std::array<std::int16_t, most_cells> steps{4, 4, 42, 58};
    PlayerState& it = me();
    player_.take_up(Act::get_more_energy, stands);
    ++player_.around().save().progress.charge_ups;
    it.cells = static_cast<std::int8_t>(std::min(it.cells + 1, most_cells));
    it.energy = static_cast<std::int16_t>(it.cells * PlayerState::cell);
    it.timer = steps.at(static_cast<std::size_t>(it.cells - 1));
    player_.play(shows_strength);
    shine(0);
}

void PlayerGains::find_strength() {
    player_.take_up(Act::get_stronger, stands);
    ++me().strike_ups;
    ++player_.around().save().progress.other_ups;
    shine(0);
}

void PlayerGains::shine(int health) {
    me().add_health(health);
    player_.flash("energy");
}

// The colours of everything but him
void PlayerGains::darken() {
    engine::ColourFade& fade = player_.around().tools().fades.start(0, engine::ColourFades::Way::to_white);
    fade.sprite_palettes = 0xffc0;
    fade.background_palettes = 0x1fff;
    fade.kind = engine::ColourFade::Kind::darker;
    fade.speed = 0x100;
    fade.target = 8;
}

void PlayerGains::brighten() {
    engine::ColourFade& fade = player_.around().tools().fades.start(0, engine::ColourFades::Way::from_white);
    fade.sprite_palettes = 0xffc0;
    fade.background_palettes = 0x1fff;
    fade.kind = engine::ColourFade::Kind::darker;
    fade.speed = -0x100;
    fade.position = 0x800;
    fade.level = 8;
}

void PlayerGains::go_on() {
    ThingState::Flags& flags = me().flags;
    flags.belongs_to_scene = flags.no_hits = flags.never_falls = false;
    player_.around().level().flags.stop_most = false;
    player_.start(Act::stand);
}

void PlayerGains::glow() {
    constexpr int gets_brighter = 64, lasts = 72;
    PlayerState& it = me();
    if ((it.timer & 3) == 0) {
        const int x = 8 - player_.random(16);
        const int y = 16 - player_.random(32);
        puff(player_.around(), it, {x, y}, Puff::drop());
    }
    if (it.timer == gets_brighter) brighten();
    if (++it.timer > lasts) go_on();
}

void PlayerGains::send_wave() {
    constexpr int charges_for = 32;
    PlayerState& it = me();
    Surroundings& around = player_.around();
    switch (it.action) {
        case stands:
            if (++it.count > stands_for) {
                it.action = lifts_hands;
                it.count = 0;
            }
            [[fallthrough]];
        case lifts_hands:
            if (!it.flags.ended) return;
            it.action = charges;
            it.flags.repeats = true;
            it.more().charges = true;
            begin_charge_light(around, it, player_.sheets());
            it.sprite.palette = 0;
            flicker(around, it, around.data().flicker("player-2"), ColourFlicker::Kind::until_stopped);
            return;
        case charges:
            if (++it.count <= charges_for) return;
            it.action = turns_hands;
            it.flags.repeats = false;
            player_.stop_glowing();
            return;
        case turns_hands:
            if (!it.flags.ended) return;
            it.action = sends;
            it.flags.repeats = true;
            it.more().sends = true;
            it.more().charges = false;
            game::send_wave(around, it, player_.sheets(), it.cells - 1);
            return;
        case sends:
            if (--it.timer != 0) return;
            it.action = lowers_hands;
            it.flags.repeats = false;
            return brighten();
        case lowers_hands:
            if (!it.flags.ended) return;
            it.more().sends = false;
            return go_on();
        default: return;
    }
}

void PlayerGains::strike() {
    constexpr int cries = 306, waits = 12;
    PlayerState& it = me();
    switch (it.action) {
        case stands:
            if (++it.count > stands_for) {
                it.action = gets_ready;
                it.count = 0;
                player_.play(cries);
            }
            [[fallthrough]];
        case gets_ready:
            if (it.flags.ended) it.action = strikes;
            return;
        case strikes:
            if (++it.timer <= waits) return;
            player_.play(shows_strength);
            if (it.strike_ups == 0) return go_on();
            it.action = it.strike_ups == 1 ? first_blow : it.strike_ups == 2 ? third_blow : last_blow;
            return;
        case first_blow:
        case last_blow:
        case third_blow:
            if (!it.flags.ended) return;
            it.action = lowers_fist;
            return brighten();
        case lowers_fist:
            if (it.flags.ended) go_on();
            return;
        default: return;
    }
}

}  // namespace game
