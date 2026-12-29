// The larger waves: beams that grow from the player on and stay for a while.
#include "Game/Player/Helpers/Helpers.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

constexpr int piece = 32;  // pixels
constexpr int left_edge = -32, right_edge = 0x110;  // what is beside the screen need not be shown

class Beam : public PlayerHelper {
public:
    Beam(Surroundings& around, PlayerState& who, const PlayerSheets& sheets, int charge) : PlayerHelper(around, who, sheets), charge_(charge) {}
    Turn turn() const override { return Turn::among_others; }
    int more_pictures() const override { return 3; }

protected:
    struct Part {
        int tiles;  // after the first one of the beam
        engine::AnimationName animation;
    };
    // `from`: beside him, in pixels
    void set_up(Body::Pair from, std::initializer_list<Part> parts, engine::AnimationName own = {5, 5}) {
        begin_as_shot();
        ThingState& it = me();
        const int first = sheet().sent.tiles;
        take_picture(first, own);
        it.sprite.flags.keeps_colours = false;
        ThingSprite::Flags how{};
        how.priority = 2;
        how.keeps_colours = true;
        auto* sprite = parts_.data();
        for (const Part& part : parts) sprite++->set_up(tile(first + part.tiles), 9, part.animation, light_colours, how);
        it.flags.goes_through = it.flags.is_still = it.flags.never_falls = it.flags.stays_when_far = true;
        it.set_speed(it.ahead(from.x), from.y);
        it.charge = static_cast<std::int8_t>(charge_);
        start_ = (maker()->place.x >> 8) + it.speed.x;
        it.place.y = maker()->place.y + it.speed.y * 256;
    }
    void set_box(const Area& box) {
        engine::SpriteBox& strikes = me().sprite.boxes[ThingState::strike_box];
        strikes = {.kind = 0, .left = static_cast<std::int8_t>(box.left), .top = static_cast<std::int8_t>(box.top), .right = static_cast<std::int8_t>(box.right), .bottom = static_cast<std::int8_t>(box.bottom)};
    }
    void strike_with(int number, int weaker = 0) {
        strike(number, ThingState::strike_box, Power::own);
        std::int16_t& power = me().extra_power[ThingState::strike_box];
        power = static_cast<std::int16_t>(power - weaker);
    }
    void grow(int top, int bottom) {
        constexpr int farthest = 125;
        ++length_;
        const int one = std::max(-16 - length_ * 16, -farthest), other = std::min(length_ * 16 - 16, farthest);
        set_box({std::min(one, other), top, std::max(one, other), bottom});
    }
    void follow() {
        ThingState& it = me();
        const ThingState& by = *owner();
        start_ = (by.place.x >> 8) + it.speed.x;
        it.place = {(start_ + it.ahead((length_ + 1) * 16)) * 256, by.place.y + it.speed.y * 256};
    }
    bool is_sent() { return owner() != nullptr && player().more().sends; }

    ThingSprite& part(int number) { return parts_.at(static_cast<std::size_t>(number)); }
    void set_variants(std::initializer_list<int> variants) {
        auto* sprite = parts_.data();
        for (const int variant : variants) sprite++->variant = static_cast<std::uint8_t>(variant);
    }
    bool shows(int variant) { return parts_.front().variant == variant; }
    void show_part(int number, int ahead, int down = 0) { show_at({(start_ + me().ahead(ahead)) * 256, me().place.y + down * 256}, part(number)); }
    // Those in the middle. False if the beam goes on beside the screen
    bool show_pieces() {
        for (int i = 1; i < length_; ++i) {
            show_part(1, i * piece - 8);
            if (me().flags.looks_left ? part(1).x < left_edge : part(1).x > right_edge) return false;
        }
        return true;
    }
    int end() const { return std::max(length_, 1) * piece; }

    int charge_;
    int length_ = 0;  // in half pieces for the box, in pieces for the picture

private:
    std::array<ThingSprite, 3> parts_{};
    int start_ = 0;  // in pixels
};

// The great Kamehameha
class GreatBeam final : public Beam {
public:
    using Beam::Beam;
    int more_pictures() const override { return 2; }
    bool enter() override {
        set_up(sheet().sent.from, {{0, {5, 23}}, {24, {5, 23}}});
        set_box({-48, -16, 16, 16});
        if (charge_ >= 2) {
            set_variants({look().begins, look().begins + 3});
            me().count = charge_ == 2 ? 40 : 46;
            around_.shake(charge_ + 1);
            strike_with(charge_ + 13);
        }
        if (charge_ == 3) around_.pictures().load_first_colours({5, 13}, light_colours, own_colours);
        around_.flash();
        if (maker()->flags.belongs_to_scene) me().flags.belongs_to_scene = me().flags.no_hits = true;
        return true;
    }

private:
    static constexpr int own_colours = 6;
    struct Look {
        int begins;  // and the next ones: stays, ends
    };
    Look look() const { return {charge_ == 2 ? 20 : 14}; }

    void end_beam() {
        me().vanish();
        if (charge_ > 2) around_.pictures().load_first_colours({4, 16}, light_colours, own_colours);
    }
    void behave() override {
        constexpr int gathers = 8, longest = 7;
        ThingState& it = me();
        if (!is_sent()) return end_beam();
        const int begins = look().begins, stays = begins + 1, ends = begins + 2;
        if (it.timer == gathers) {
            it.flags.repeats = true;
            if (!it.flags.belongs_to_scene) it.flags.no_hits = false;
            set_variants({stays, stays + 3});
        }
        if (shows(ends) && it.flags.ended) return end_beam();
        if (shows(stays) && it.timer >= it.count + gathers) {
            it.flags.ended = false;
            set_variants({ends, ends + 3});
            it.flags.repeats = false;
        }
        if (it.timer > 3 && length_ < longest && (it.timer & 1) == 0) grow(-16, 16);
        follow();
        if ((++it.timer & 7) != 0) return;
        around_.shake(charge_ > 2 ? 4 : 3);
        // A weaker one does not hit again while it ends
        if (charge_ <= 2 && shows(ends)) return;
        it.flags.has_struck = false;
    }
    void draw() override {
        constexpr int gathers = 4;
        animate(part(0));
        animate(part(1));
        show_part(0, 0);
        if (me().timer <= gathers && shows(20)) return;
        part(0).flags.mirrored = !part(0).flags.mirrored;
        if (show_pieces()) show_part(0, end() + 16);
    }
};

// As wide as Piccolo
class WideBeam final : public Beam {
public:
    using Beam::Beam;
    bool enter() override {
        set_up(sheet().sent.from, {{0, {23, 0}}, {20, {23, 1}}, {32, {23, 2}}});
        set_box({-48, -16, 16, 16});
        if (charge_ < 2) {
            set_variants({ends, ends + 1, ends + 2});
            length_ = charge_ == 0 ? 2 : 6;
        } else {
            me().count = charge_ == 2 ? 40 : 46;
            around_.shake(charge_ + 1);
            me().flags.repeats = true;
        }
        strike_with(charge_ + 13);
        around_.flash();
        return true;
    }

private:
    static constexpr int ends = 3;

    void behave() override {
        constexpr int gathers = 8, longest = 8;
        ThingState& it = me();
        if (!is_sent() || (shows(ends) && it.flags.ended)) return it.vanish();
        if (it.timer > 1 && it.timer >= it.count + gathers) {
            it.flags.ended = false;
            set_variants({ends, ends + 1, ends + 2});
            it.flags.repeats = false;
        }
        if (it.timer > 1 && length_ < longest && ((it.timer & 1) == 0 || charge_ <= 1)) grow(-16, 16);
        follow();
        if ((++it.timer & 7) != 0) return;
        around_.shake(charge_ > 2 ? 4 : 3);
        it.flags.has_struck = false;
    }
    void draw() override {
        for (const int number : {0, 1, 2}) animate(part(number));
        show_part(0, 0);
        if (!show_pieces()) return;
        show_part(2, end() - 8);
    }
};

// From a finger
class LongBeam final : public Beam {
public:
    LongBeam(Surroundings& around, PlayerState& who, const PlayerSheets& sheets, int charge, Body::Pair from) : Beam(around, who, sheets, charge), from_(from) {}
    bool enter() override {
        constexpr int strike = 16;
        set_up(from_, {{0, {17, 0}}, {9, {17, 3}}, {21, {17, 5}}}, {17, 0});
        set_box({-48, 16, 16, 24});
        strike_with(strike, look().weaker);
        around_.shake(6);
        set_variants({look().gathers, look().begins, look().begins + 2});
        if (const std::vector<int>& hum = sheet().sent.hum; !hum.empty()) around_.play(charge_ <= 1 ? hum.front() : hum.back());
        around_.flash();
        return true;
    }

private:
    struct Look {
        int gathers;  // and the next ones: stays, ends
        int begins;   // the beam itself; its end is two farther
        int weaker;
    };
    const Look& look() const {
        static constexpr std::array<Look, 4> all{{{0, 3, 15}, {7, 10, 11}, {14, 17, 7}, {14, 23, 2}}};
        return all.at(static_cast<std::size_t>(charge_));
    }

    void behave() override {
        constexpr int gathers_for = 4, stays_for = 19, longest = 8;
        ThingState& it = me();
        if (!is_sent()) {
            it.flags.gone = true;
            return;
        }
        const int stays = look().gathers + 1, ends = look().gathers + 2;
        if ((it.timer & 3) == 0) it.flags.has_struck = false;
        if (it.timer == gathers_for) {
            it.flags.repeats = true;
            it.flags.no_hits = false;
            set_variants({stays});
        }
        if (shows(ends) && it.flags.ended) return it.vanish();
        if (shows(stays)) {
            if (it.timer > stays_for) {
                it.flags.ended = it.flags.repeats = false;
                set_variants({ends, look().begins + 1, look().begins + 3});
            } else if (length_ < longest && (it.timer & 1) != 0) {
                grow(16, 32);
            }
        }
        follow();
        ++it.timer;
    }
    void draw() override {
        constexpr int lower = 8;
        animate(part(0));
        if (shows(look().gathers)) return show_part(0, 0);
        animate(part(1));
        animate(part(2));
        show_part(0, 0);
        for (int i = 1; i < length_; ++i) show_part(1, i * piece - 8, lower);
        show_part(2, end() - 8);
    }

    Body::Pair from_;
};

}  // namespace

void send_beam(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge) { around.make(std::make_unique<GreatBeam>(around, player, sheets, charge)); }
void send_wide_beam(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge) { around.make(std::make_unique<WideBeam>(around, player, sheets, charge & 3)); }
void send_long_beam(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge, Body::Pair from) {
    around.make(std::make_unique<LongBeam>(around, player, sheets, charge & 3, from));
}

}  // namespace game
