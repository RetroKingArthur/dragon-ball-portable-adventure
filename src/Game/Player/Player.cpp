#include "Game/Player/Player.hpp"

#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Player/Acts/Pains.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {

constexpr int sound_of_cloud = 217;

std::int16_t whole(int value) { return static_cast<std::int16_t>(value); }

}  // namespace

void Player::take_up(Act act, int action) { take_up(Doing{act, 0}, action); }

void Player::take_up(Doing doing, int action) {
    doing_ = doing;
    PlayerState& player = it();
    player.action = whole(action);
    player.flags.repeats = player.flags.ended = false;
    player.timer = player.count = 0;
    player.sprite.speed = 16;
    player.charged_cells = 0;
    player.steps_in_act = 0;
    player.dash_window = 0;
}

void Player::reset() {
    PlayerState& player = it();
    around_.tools().sound.stop(sound_of_cloud);
    player.gravity = whole(sheet().speeds.gravity);
    player.fastest_fall = whole(sheet().speeds.fall);
    ThingState::Flags& flags = player.flags;
    flags.holds_still = flags.dashes = flags.falls = flags.never_falls = flags.only_on_slopes = flags.belongs_to_scene = flags.has_struck = flags.guards = flags.is_still =
        flags.no_hits = flags.hidden = flags.goes_through = false;
    PlayerFlags& more = player.more();
    more.charges = more.is_busy = more.sends = more.camera_waits = more.unused_7 = more.gets_stronger = more.is_off_cloud = more.has_jumped_again = more.is_hit_again =
        more.falls_faster = more.cloud_is_silent = false;
    if (more.has_no_buttons) {
        player.held = around_.buttons();
        player.pressed &= key::wave;
        more.has_no_buttons = false;
    }
    player.stops_for = 0;
    player.held_by = ThingName::nobody;
    player.safe_time = 0;
    be_touchable();
    shake(0);
    stop_glowing();
    if (player.character == 0) {
        constexpr engine::AnimationName light{4, 16};
        constexpr int palette = 2, colours = 6;
        around_.pictures().load_first_colours(light, palette, colours);
    }
    player.shake_x = player.shake_y = 0;
    player.cloud_dip = player.cloud_speed = 0;
    player.cloud_feet = player.cloud_height = player.hit_height = 0;
    player.blows_on_ground = player.blows_in_air = 0;
    player.air_time = 0;
    around_.level().flags.stop_most = false;
}

void Player::be_touchable() {
    it().nothing_from[ThingState::body_box] = 0x402;
    it().does[ThingState::body_box] = 0x40000421;
}

void Player::be_safe() {
    it().nothing_from[ThingState::body_box] = 0x405;
    it().does[ThingState::body_box] = 0x40000021;
}

void Player::begin_animation_at(int steps) {
    ThingSprite& sprite = it().sprite;
    engine::Sprite picture = sprite.read();
    around_.tools().animator.start_at(picture, steps, sprite.boxes);
    sprite.take(picture, true);
}

void Player::stop_glowing() {
    it().sprite.palette = 0;
    stop_flicker(around_, it());
}

void Player::flash(const char* flicker) {
    it().sprite.palette = 0;
    game::flicker(around_, it(), around_.data().flicker(flicker), ColourFlicker::Kind::once);
}

void Player::make_cloud() { begin_cloud(around_, it(), sheets_); }

void Player::hear_cloud() {
    if (!around_.level().mode.no_effects) around_.tools().sound.start_effect(sound_of_cloud, true);
}

void Player::dust(int x, int y) { game::dust(around_, it(), {x, y}); }

void Player::dust_at_feet() { game::puff(around_, it(), {-4, it().bottom + 9}, Puff::dust_at_feet()); }

void Player::short_dust(int x) { game::puff(around_, it(), {x, it().bottom + 9}, Puff::short_dust()); }

void Player::puff(Puff::From from, engine::AnimationName animation, Body::Pair speed, Body::Pair acceleration) {
    game::puff(around_, it(), from, Puff::moving(animation, speed, acceleration, around_));
}

void Player::hit_ceiling() {
    constexpr engine::AnimationName smoke{69, 2};
    constexpr int bump = 208, stops = 10;
    if ((it().place.y >> 8) + it().top - 8 <= it().limits[1]) return;  // the edge of the level is no ceiling
    puff({8, -12}, smoke, {0x1a0, 0x80}, {-8, 10});
    puff({-6, -12}, smoke, {-0x1a0, 0x80}, {8, 10});
    for (const int x : {5, -5}) debris(around_, it(), {x, -12}, Debris::Kind::any_of_three, Debris::Start::flies_aside);
    shake(3);
    play(bump);
    it().stops_for = stops;
}

void Player::maybe_cry(int of, PlayerSheet::Cries with) {
    const PlayerSheet::Voices& voices = sheet().voices;
    if (voices.cries < with || (of > 1 && random(of) != 0)) return;
    play(voices.blow.at(random(2) != 0 ? 0 : 1));
}

bool Player::step(const Input& input) {
    PlayerState& player = it();
    view_.forget(player);
    if (!goes_on()) return false;
    read_buttons(input);
    bool stood_still = false;
    if (!waits()) {
        count_down();
        if (player.stops_for != 0 && --player.stops_for != 0) {
            stood_still = player.flags.holds_still;
            player.shake_x = static_cast<std::int8_t>(around_.data().shaking((5 - player.stops_for) & 3));
            player.flags.holds_still = true;
            player.kept |= player.pressed;
            player.place.x = around_.go_round(player.place.x);
            around_.touch(player);
        } else {
            if (player.stops_for == 0 && was_stopped_) player.shake_x = 0;
            live();
            if (player.more().has_left) {
                player.more().has_left = false;
                return true;
            }
        }
        if (player.stun != 0 && (around_.level().steps & 3) == 0) --player.stun;
    }
    if (player.safe_time != 0) be_safe();
    if (player.invincible_time != 0) be_unbeatable();
    animate();
    if (player.stops_for == 0)
        player.kept = 0;
    else if (!stood_still)
        player.flags.holds_still = false;
    view_.follow(player);
    if ((player.safe_time & 2) == 0) show_at(player.place);
    around_.add_to_hits(player);
    return true;
}

void Player::read_buttons(const Input& input) {
    constexpr std::uint8_t first_wait = 16, next_wait = 8;
    PlayerState& player = it();
    const std::uint16_t before = player.held;
    player.held = player.more().has_no_buttons ? 0 : input.held.bits() & Actions::of_the_original;
    player.pressed = static_cast<std::uint16_t>(player.held & ~before);
    player.released = static_cast<std::uint16_t>(before & ~player.held);
    player.repeated = player.pressed & 0x30f;
    if (!held(key::directions)) {
        player.repeat_time = first_wait;
        return;
    }
    if (player.repeat_time == 0 || player.repeat_time == first_wait) {
        player.repeated |= player.held & key::directions;
        if (player.repeat_time == 0) player.repeat_time = next_wait;
    }
    --player.repeat_time;
}

void Player::be_unbeatable() {
    it().nothing_from[ThingState::body_box] = 0x1fdff;
    it().does[ThingState::body_box] = energy_counts() ? 0x33 : 0x40000021;
}

void Player::count_down() {
    PlayerState& player = it();
    const bool shows_nothing = around_.shows_nothing();
    if (player.free_charge_time != 0) {
        if (player.free_charge > player.energy || shows_nothing) player.free_charge_time = 0;
        if (player.free_charge_time == 0 || --player.free_charge_time == 0) player.free_charge = 0;
    }
    if (player.safe_time != 0) {
        --player.safe_time;
        if (shows_nothing) player.safe_time = 0;
        player.safe_time == 0 ? be_touchable() : be_safe();
    }
    if (player.invincible_time != 0) {
        --player.invincible_time;
        if (shows_nothing) player.invincible_time = 0;
        player.invincible_time == 0 ? be_touchable() : be_unbeatable();
    }
    if ((player.invincible_time != 0 || player.free_charge_time != 0) && (around_.level().steps & 7) == 0 && !player.flags.is_still) {
        constexpr int soon_over = 100;
        if (player.invincible_time > soon_over) {
            const int x = 15 - random(32);
            const int y = 15 - random(32);
            game::puff(around_, player, {x, y}, Puff::drop());
        }
        flash("player-1");
    }
    const auto shake_by = [&](int time) {
        constexpr int long_ones = 8;
        if (time <= long_ones) player.shake_x = static_cast<std::int8_t>(around_.data().shaking(long_ones - time));
    };
    if (player.shake_time != 0) {
        shake_by(player.shake_time);
        if (--player.shake_time == 0) {
            player.flags.guards = false;
            player.shake_x = 0;
        }
    }
    if (player.shake_time_2 != 0) {
        constexpr int glows = 8, glows_no_more = 4, red = 3;
        shake_by(player.shake_time_2);
        if (player.shake_time_2 <= glows_no_more)
            player.sprite.palette = 0;
        else if (player.shake_time_2 == glows)
            player.sprite.palette = red;
        if (--player.shake_time_2 == 0) player.shake_x = 0;
    }
    was_stopped_ = player.stops_for != 0;
}

void Player::be_crushed() {
    constexpr int bears = 16;  // steps
    PlayerState& player = it();
    if (player.more().rides_cloud || player.flags.is_still || player.flags.goes_through) return;
    const ThingState::Contact& contact = player.contact;
    if (!((contact.ground && contact.ceiling) || (contact.wall_ahead && contact.wall_behind))) {
        player.crushed_time = 0;
        return;
    }
    ++player.crushed_time;
    if (player.crushed_time > bears && player.health > 0) {
        player.health = 0;
        start(Act::thrown);
    }
}

void Player::live() {
    PlayerState& player = it();
    const Doing before = doing_;
    if (player.wall_jump_time != 0) {
        --player.wall_jump_time;
        if (!player.flags.falls) player.wall_jump_time = 0;
    }
    be_crushed();
    if (doing_.act != Act::none) {
        behave();
        if (player.more().has_left) return;
        if (doing_ != before) behave();
        if (player.more().has_left) return;
    }
    if (player.cloud_height != 0) {
        if (!player.more().is_off_cloud) {
            player.cloud_feet = player.cloud_height;
            player.more().is_off_cloud = true;
        }
        player.cloud_speed_before = player.cloud_speed;
    }
    player.speed.x = whole(player.speed.x + player.pushed);
    if (!player.flags.is_still) move();
    if (player.more().rides_cloud) player.place = {player.place.x + player.moved_by.x, player.place.y + player.moved_by.y};
    player.moved_by = {};
    player.speed_before = player.speed.y;
    if (player.cloud_speed != 0) {
        player.place.y += player.cloud_speed;
        player.cloud_speed = whole(slowed(player.cloud_speed, sheet().speeds.brake));
        stay_in_level();
    }
    around_.touch(player);
    player.speed.x = whole(player.speed.x - player.pushed);
    constexpr int wears_off = 20;
    player.pushed = whole(slowed(player.pushed, wears_off));
    if (player.cloud_height != 0)
        move_with_cloud();
    else if (player.more().rides_cloud)
        player.contact.ground = true;
    player.sprite.show(sheet().looks.at(static_cast<std::size_t>(player.action)));
}

void Player::hit_by(ThingState& other) { parts_->pains->be_hit_by(other); }

void Player::behave() { doing_.act == Act::own ? parts_->character->step(doing_.own) : part(doing_.act).step(doing_.act); }

// He has jumped from it
void Player::move_with_cloud() {
    constexpr int gives_way = 0x1500;
    PlayerState& player = it();
    player.cloud_feet += player.contact.ground && !player.flags.falls ? whole(player.place.y - player.before.y) : player.speed.y;
    if (player.contact.ground) {
        if (const int above = player.cloud_height - player.cloud_feet; player.more().rides_cloud && above < gives_way) {
            player.cloud_dip = whole((gives_way - above) >> 8);
            player.cloud_height += player.cloud_dip * 256;
        }
        player.more().rides_cloud = false;
    }
    stay_in_level();
    if (player.cloud_height >= player.cloud_feet) return;
    player.contact.ground = true;
    player.cloud_height = 0;
    player.more().is_off_cloud = false;
    player.more().rides_cloud = true;
}

void Player::stay_in_level() {
    constexpr int cloud = 16;  // needs so much below him
    PlayerState& player = it();
    if ((player.place.y >> 8) + cloud + player.bottom < player.limits[3]) return;
    player.place.y = (player.limits[3] - cloud - player.bottom) * 256;
    if (player.cloud_height != 0) player.cloud_height = player.cloud_feet - 1;
}

}  // namespace game
