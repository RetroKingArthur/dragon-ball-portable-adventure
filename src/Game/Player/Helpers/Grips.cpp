// Boxes in front of the player that catch an enemy, and pictures that go with him: his pole, and parts of the round robot in front of it.
#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Enemies/PilafsMachines/RoundRobot.hpp"
#include "Game/Things/PlacedState.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {

class Grip : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::then; }

protected:
    static constexpr int only_boxes_palette = 1;

    void set_up(ThingState::Kind kind, engine::AnimationName boxes, std::uint32_t nothing_from, int strike_number) {
        begin_as_look();
        ThingState& it = me();
        it.kind = kind;
        take_picture(usual_tiles, boxes, only_boxes_palette, Has::only_boxes);
        it.nothing_from[ThingState::strike_box] = nothing_from;
        it.flags.is_still = it.flags.hidden = it.flags.stays_when_far = it.flags.strikes = true;
        strike(strike_number);
    }
    void go_along(bool repeats_too) {
        const PlayerState& by = player();
        ThingState::Flags& flags = me().flags;
        flags.looks_left = by.flags.looks_left;
        flags.no_hits = by.flags.no_hits;
        flags.belongs_to_scene = by.flags.belongs_to_scene;
        if (repeats_too) flags.repeats = by.flags.repeats;
        flags.has_struck = false;
        me().place = by.place;
    }
    void hold(const char* how) { around_.hold_enemy(*around_.find(me().target), me(), sheets_.holds.at(how)); }
    // Whom he has caught may be busy by now
    void hold_if_possible(const char* how) {
        const ThingState* const enemy = around_.find(me().target);
        if (enemy == nullptr) return;
        const bool can_be_held = (enemy->does[ThingState::body_box] & strikes::can_be_caught) != 0;
        if (can_be_held) {
            hold(how);
            me().flags.no_hits = true;
        }
        me().target = ThingName::nobody;
    }
    void has_caught(const ThingState& somebody) {
        me().target = around_.name_of(somebody);
        me().flags.no_hits = true;
    }
};

// He whirls round the one whom he has grabbed
class Grab final : public Grip {
public:
    using Grip::Grip;
    bool enter() override {
        constexpr int strike = 18;
        set_up(ThingState::Kind::other_grip, {6, 1}, 0x1fdd8, strike);
        return true;
    }
    void hit_by(ThingState& other) override {
        if (other.kind != ThingState::Kind::placed || static_cast<PlacedState&>(other).more().cannot_be_held) return;
        player().more().has_grabbed = true;
        has_caught(other);
    }

private:
    void behave() override {
        enum : std::int16_t { grabs = 39, whirls = 40 };
        PlayerState& by = player();
        by.more().has_grabbed = false;
        go_along(true);
        if (by.action == whirls && me().target != ThingName::nobody) whirl(by);
        me().place = by.place;
        if (by.action == whirls) {
            if (me().target != ThingName::nobody) hold("grab");
            me().flags.no_hits = true;
        } else if (by.action == grabs) {
            me().flags.no_hits = false;
            me().target = ThingName::nobody;
        } else {
            me().flags.gone = me().flags.no_hits = true;
        }
    }

    void whirl(PlayerState& by) {
        const auto& him = static_cast<const PlacedState&>(*around_.find(me().target));
        const engine::SpriteBox& body = him.sprite.boxes[ThingState::body_box];
        const bool is_solid = him.more().is_solid;
        const int top = is_solid ? body.top : him.top, bottom = is_solid ? body.bottom : him.bottom;
        const auto stand_at = [&](int x, int y) {
            const Body::Pair middle{(him.place.x >> 8) + him.left + ((him.right - him.left) >> 1), (him.place.y >> 8) + top + ((bottom - top) >> 1)};
            by.place = {(middle.x + by.ahead(x)) * 256, (middle.y + y) * 256};
        };
        const auto turn = [&] { by.flags.looks_left = !by.flags.looks_left; };
        const int before = him.left, behind = -18 - him.right;
        switch (by.age >> 4) {
            case 1:
                by.set_speed(0, 0);
                return stand_at(before - 18, 0);
            case 4: turn(); return stand_at(behind, 0);
            case 9: turn(); return stand_at(before - 16, top);
            case 13: turn(); return stand_at(behind, top);
            case 18: turn(); return stand_at(before - 24, 0);
            case 22: turn(); return stand_at(behind, (top >> 1) - 8);
            case 26: turn(); return stand_at(before - 12, top - 6);
            case 30: return stand_at(before - 22, 0);
            case 36: turn(); return stand_at(behind + 6, top - 8);
            case 40:
                turn();
                by.place = by.before;
                return;
            case 45: me().target = ThingName::nobody; return;
            default: return;
        }
    }
};

// For the last blow of a row
class OtherGrab final : public Grip {
public:
    using Grip::Grip;
    bool enter() override {
        constexpr int strike = 12;
        set_up(ThingState::Kind::grip, {2, 12}, 0x1f9f8, strike);
        return true;
    }
    void hit_by(ThingState& other) override {
        if (other.kind != ThingState::Kind::placed || static_cast<PlacedState&>(other).more().is_heavy) return;
        player().more().can_catch = true;
        has_caught(other);
    }

private:
    void behave() override {
        enum : std::int16_t { reaches_out = 20, before_holding = 21, holds_last = 24 };
        PlayerState& by = player();
        by.more().can_catch = false;
        go_along(false);
        const bool holds = by.action > before_holding && by.action <= holds_last;
        me().sprite.show(sheets_.catches.at(holds ? static_cast<std::size_t>(by.action - before_holding) : 0));
        if (holds) return hold_if_possible("catch");
        if (by.action != reaches_out) {
            me().flags.gone = me().flags.no_hits = true;
            return;
        }
        me().flags.repeats = true;
        me().flags.no_hits = false;
        me().target = ThingName::nobody;
    }
};

// Goku's, always there: it tells whether somebody is near enough for his follow-up
class FollowUpGrip final : public Grip {
public:
    using Grip::Grip;
    bool enter() override {
        constexpr int strike = 10;
        set_up(ThingState::Kind::grip, {2, 12}, 0x1f9f8, strike);
        return true;
    }
    void hit_by(ThingState& other) override {
        constexpr int moves_in_walls = 6;
        if (other.kind != ThingState::Kind::placed) return;
        const PlacedFlags& more = static_cast<PlacedState&>(other).more();
        if (more.is_heavy || more.keeps_being_hit) return;
        if ((!other.flags.is_still && !other.contact.ground) || (other.contact.inside & moves_in_walls) != 0) return;
        player().more().can_catch = true;
        has_caught(other);
    }

private:
    void behave() override {
        enum : std::int16_t { before_holding = 24, holds_last = 26 };
        PlayerState& by = player();
        if (by.character != 0) {
            me().vanish();
            me().flags.no_hits = true;
            return;
        }
        by.more().can_catch = false;
        go_along(true);
        const bool holds = by.action > before_holding && by.action <= holds_last;
        me().sprite.show(sheets_.follow_up_catches.at(holds ? static_cast<std::size_t>(by.action - before_holding) : 0));
        if (holds) return hold_if_possible("follow_up");
        me().flags.no_hits = !around_.is_player_on_foot();
        me().target = ThingName::nobody;
    }
};

// Reaches out and burns whom it has met
class RobotsArm final : public Grip {
public:
    RobotsArm(Surroundings& around, PlayerState& who, const PlayerSheets& sheets, int charge) : Grip(around, who, sheets), charge_(charge) {}
    Turn turn() const override { return Turn::after_these; }
    bool enter() override {
        constexpr int strike = 62;
        set_up(ThingState::Kind::grip, {}, 0x1fdd8, strike);
        take_picture(0, {}, only_boxes_palette, Has::only_boxes, 0);
        me().flags.never_falls = true;
        me().does[ThingState::strike_box] = strikes::shakes_level | strikes::flings_at_others;
        return true;
    }
    void hit_by(ThingState& other) override {
        if (owner() == nullptr || other.kind != ThingState::Kind::placed) return;
        const PlacedFlags& more = static_cast<PlacedState&>(other).more();
        if (more.is_heavy || more.keeps_being_hit) return;
        player().more().can_catch = true;
        has_caught(other);
    }

private:
    void behave() override {
        enum : std::int16_t { reaches = 20, has_somebody = 21, squeezes = 22 };
        ThingState& it = me();
        if (owner() == nullptr) {
            it.flags.gone = true;
            return;
        }
        PlayerState& by = player();
        it.place = by.place;
        it.flags.looks_left = by.flags.looks_left;
        it.flags.repeats = by.flags.repeats;
        it.flags.has_struck = by.more().can_catch = false;
        const bool is_busy = by.action == has_somebody || by.action == squeezes;
        it.sprite.show(around_.data().looks("round-robot-hit-box")[is_busy ? static_cast<std::size_t>(by.action - reaches) : 0]);
        if (by.action == has_somebody) {
            if (it.target != ThingName::nobody) burn(by);
            it.flags.no_hits = true;
        } else if (by.action != reaches) {
            it.flags.no_hits = true;
            if (!is_seen(by)) it.flags.gone = true;
        } else if (it.flags.no_hits) {
            it.sprite.begin_again();
            it.flags.no_hits = false;
        }
        it.target = ThingName::nobody;
    }
    static bool is_seen(const PlayerState& by) {
        constexpr int first = 4, last = 7;  // pictures
        return by.sprite.variant >= first && by.sprite.variant <= last;
    }
    // He may have begun before it has met them: the first time is shorter by that
    void burn(const PlayerState& by) {
        constexpr std::array<int, 4> pains{31, 18, 17, 16};
        me().flags.picture_was_lost = true;
        me().age = by.age;
        std::vector<int> times(pains.begin(), pains.begin() + 1 + charge_);
        times.front() = std::max(times.front() - (by.age >> 4), 1);
        times.push_back(-1);
        around_.hold_enemy(*around_.find(me().target), me(), times);
    }
    int charge_;
};

// Pictures that are always with him, and have something to show with some of his actions
class Attached : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::next; }

protected:
    void set_up(int palette, int in_order) {
        begin_as_look();
        take_picture(usual_tiles, {}, palette, Has::picture, in_order);
        ThingState::Flags& flags = me().flags;
        flags.is_still = flags.stays_when_far = flags.shares_tiles = flags.goes_with_owner = true;
    }
    void show(engine::AnimationName what, int first_tile) {
        ThingState& it = me();
        if (player().stops_for != 0) it.flags.holds_still = true;
        it.sprite.show(what);
        it.flags.hidden = what.number == 0 && what.variant == 0;
        if (it.flags.hidden) it.sprite.begin_again();
        if (!it.flags.hidden) it.sprite.tiles = tile(first_tile);
    }
    void go_away() {
        me().vanish();
        me().flags.no_hits = true;
    }
};

class Pole final : public Attached {
public:
    using Attached::Attached;
    bool enter() override {
        set_up(light_colours, 9);
        return true;
    }

private:
    void behave() override {
        const PlayerState& by = player();
        if (by.character != 0) return go_away();
        show(sheets_.pole.at(static_cast<std::size_t>(by.action)), usual_tiles);
        if (me().flags.hidden) me().sprite.tiles = ThingSprite::nowhere;
        me().flags.no_hits = by.more().hides_pole;
    }
};

class Cover final : public Attached {
public:
    using Attached::Attached;
    bool enter() override {
        set_up(0, 11);
        me().flags.no_hits = true;
        return true;
    }

private:
    void behave() override {
        constexpr int first_tile = 48;
        const PlayerState& by = player();
        const auto& covers = sheet().covers;
        if (covers.empty()) return go_away();
        me().sprite.speed = by.sprite.speed;
        const auto found = covers.find(by.action);
        show(found == covers.end() ? engine::AnimationName{} : found->second, first_tile);
    }
};

class RobotsBomb final : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::after_others; }
    bool enter() override {
        constexpr int first_tile = 72, in_order = 8;
        constexpr engine::AnimationName bomb{138, 8};
        begin_as_look();
        take_picture(first_tile, bomb, light_colours, Has::picture, in_order);
        me().sprite.flags.keeps_colours = false;
        ThingState::Flags& flags = me().flags;
        flags.is_still = flags.stays_when_far = flags.goes_with_owner = true;
        return true;
    }

private:
    void behave() override {
        constexpr int throws = 41;
        if (owner() == nullptr) return;
        const PlayerState& by = player();
        const Body::Pair hand = BombInHand::place_at(by.age);
        me().place.x += by.ahead(hand.x) * 256;
        me().place.y += hand.y * 256;
        if (hand.x == 0) me().timer = 1;
        if (by.flags.ended || me().timer != 0 || by.action != throws) me().vanish();
    }
};

}  // namespace

void begin_grip(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, GripKind kind) {
    switch (kind) {
        case GripKind::grab: around.make(std::make_unique<Grab>(around, player, sheets)); return;
        case GripKind::other_grab: around.make(std::make_unique<OtherGrab>(around, player, sheets)); return;
        case GripKind::follow_up: around.make(std::make_unique<FollowUpGrip>(around, player, sheets)); return;
    }
}
void begin_robots_arm(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge) { around.make(std::make_unique<RobotsArm>(around, player, sheets, charge)); }
void begin_robots_bomb(Surroundings& around, PlayerState& player, const PlayerSheets& sheets) { around.make(std::make_unique<RobotsBomb>(around, player, sheets)); }
void begin_pole(Surroundings& around, PlayerState& player, const PlayerSheets& sheets) { around.make(std::make_unique<Pole>(around, player, sheets)); }
void begin_cover(Surroundings& around, PlayerState& player, const PlayerSheets& sheets) { around.make(std::make_unique<Cover>(around, player, sheets)); }

}  // namespace game
