#include "Game/Talks/AllActs.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Talks/TalkScript.hpp"
#include "Game/Things/Pictures/Puff.hpp"

namespace game::talks {
namespace {

using engine::Display;

// Who finds it first
class StoneOfKrillin final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { walk_left(0x107dff); }
    void has_come() override { cue(); }
    bool get_ready(int) override {
        const bool there = walk_left(0x107dff);
        if (there && !poses_) {
            pose(watches);
            poses_ = true;
        }
        return !move_camera_x(-0x100, -0x40) && there;
    }
    void between(int text, int step) override {
        if (text == 15 && step == 0) look(80, false);
        if (text == 15 && step == 20) look(81, true);
        if (text != 17) return;
        if (step == 0) {
            pose(61, false);
            me().speed.x = 0x280;
        }
        if (me().speed.x == 0) look(stands, true);
    }
    bool close(int step) override {
        constexpr int bars_go = 47;
        press(0);  // he waits for the end
        return step >= bars_go && close_usually(0, 0);
    }

private:
    bool poses_ = false;
};

class StubbornGuy final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin_picture() override { cue(); }
    void come(int step) override {
        walk_left(0xf7ff);
        if (step != 5) return;
        press(0);
        around().press_shortly(key::left);
    }
    bool get_ready(int) override {
        constexpr int turns = 7;
        const bool there = walk_left(0xf7ff);
        if (there && turned_ < turns) {
            ++turned_;
            press(key::right);
        }
        return !move_camera_x(-0x100, -64) && there;
    }

private:
    int turned_ = 0;
};

// On top of the Muscle Tower
class White final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void prepare() override { around().level().flags.scene_shifts_camera = false; }
    void come(int) override { get_there(); }
    bool get_ready(int) override { return get_there(); }
    void between(int text, int step) override {
        if (text != 23) return;
        if (step == 64) {
            cue();
            bars().hide_sprites();
        }
        if (step == 360) cue();
        if (step == 90) me().flags.goes_through = true;  // the floor opens
        if (step == 128) me().flags.goes_through = false;
        if (step >= 32 && step <= 120) {
            glide_camera_x(-0x400, 0);
            glide_camera_y(0x200, 0);
        }
        if (step > 199) glide_camera_y(64, 16);
    }
    bool close(int step) override {
        constexpr int hops = 0x47, bars_go = 0xb3;
        press(0);
        if (step >= bars_go) {
            const bool gone = bars().go();
            bars().draw();
            return gone;
        }
        if (step == hops) player().start(Act::hop_back);
        if (step >= hops) glide_camera_x(0x400, 0x48);
        return false;
    }
    void hand_over() override {
        TalkActs::hand_over();
        Point& shift = around().camera_shift();
        me().camera_shift.y = 0x20;
        me().camera_goal.y = static_cast<std::int16_t>(shift.y);
        shift.y = 0;
    }

private:
    bool get_there() {
        const bool there = walk_right(0x9800);
        const bool x_moves = move_camera_x(0x100, 0x3c);
        const bool y_moves = move_camera_y(-0x100, -0x10);
        return there && !x_moves && !y_moves;
    }
};

// He climbs up on his pole and strikes the last one down
class Mayor final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override {
        constexpr int place = 0x9800;
        const int x = me().place.x;
        press(x < place ? key::right : x > place ? key::left : 0);
        if (x == place) me().flags.looks_left = false;
        move_camera_x(0x100, 0x3c);
        move_camera_y(-0x100, -0x10);
    }
    bool get_ready(int) override { return walk_right(0x93ff) && walk_left(0x9c00); }
    void between(int text, int step) override {
        constexpr int begins = 32;
        if (text != 25) return;
        bars().hide_sprites();
        if (step >= begins) {
            move_camera_x(0x100, 60);
            move_camera_y(-0x100, -16);
            climb(step == begins);
        }
        if (step == 36) me().flags.goes_through = true;
    }
    bool close(int step) override {
        constexpr int strikes = 31, falls = 41, over = 89;
        constexpr int cry = 905, blow = 206;
        bars().draw();
        press(0);
        if (step >= over) return true;
        if (step == strikes) {
            pose(39, false);
            around().play(cry);
        }
        if (step >= strikes) me().speed.x = 0x400;
        if (step == falls) {
            around().play(blow);
            fade().begin_out(Display::Shade::white, {.speed = 2 * engine::Fade::usual_speed, .keeps_others = true});
            bars().show(Display::InBars::box);
        }
        if (step >= falls) shade();
        return false;
    }

private:
    void climb(bool begins) {
        constexpr std::uint16_t keys = key::up | key::jump;
        PlayerState& it = me();
        if (it.place.y > 0x9dff) {
            it.abilities |= PlayerState::can_use_pole;
            if (begins) around().press_shortly(keys);
            return press(keys);
        }
        it.flags.goes_through = false;
        press(it.place.x <= 0xbfff ? key::right : 0);
    }
};

// The cave falls in
class Blue final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { walk_right(0xbc00); }
    bool get_ready(int) override {
        if (!walk_right(0xbc00)) return false;
        if (!poses_) pose(watches);
        poses_ = true;
        return true;
    }
    void between(int text, int step) override {
        if (text == 11 && step == 0) {
            me().flags.looks_left = !me().flags.looks_left;
            me().action = 76;
        }
        if (text == 11) move_camera_x(-0x100, -48);
        if (text == 14) let_pieces_fall(step);
    }
    void end_talking() override { look(77, false); }

private:
    void let_pieces_fall(int step) {
        constexpr int rumble = 608;
        if (step % 8 == 0 && step <= 199) {
            around().shake(step > 64 && step <= 99 ? 2 : 3);
            around().play(rumble);
        }
        if (step % 16 != 0) return;
        const int beside = pieces_.at(next_piece_) + 7 - (around().tools().random.next() & 15);
        next_piece_ = (next_piece_ + 1) % pieces_.size();
        debris(around(), me(), {beside, -120}, Debris::Kind::any_of_two, Debris::Start::only_falls);
    }

    std::vector<int> pieces_ = falling_pieces(around().tools().assets);
    std::size_t next_piece_ = 0;
    bool poses_ = false;
};

// Up the tower of Korin, a level that moves by itself
class Climb final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override { around().level_speed() = 0; }
    void begin_picture() override { around().tools().sound.stop_player(0); }
    void come(int step) override {
        walk_right(0x3000);
        if (step != 15) return;
        around().change_level([](Level& level) { level.movement_limits().add_now(level.around_screen({})); });
        around().change_level([](Level& level) { level.camera_limits().add_now(level.around_screen({})); });
        is_held_ = true;
    }
    bool get_ready(int) override { return walk_right(0x3000); }
    void leave() override {
        around().level_speed() = 1;
        if (!is_held_) return;
        around().change_level([](Level& level) { level.movement_limits().remove(); });
        around().change_level([](Level& level) { level.camera_limits().remove(); });
    }

private:
    bool is_held_ = false;
};

// He sees the army far away, and jumps down
class EndOfClimb final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override {
        me().more().charges = false;
        player().stop_glowing();
        me().charging = me().free_charge;
    }
    void come(int) override {
        press(0);
        drift(0);
    }
    bool get_ready(int) override {
        press(0);
        if (!drift(0x200)) return false;
        bars().show(Display::InBars::box_and_sprites);
        return true;
    }
    bool close(int step) override {
        constexpr int gets_dark = 0x4f, over = 0x77;
        bars().draw();
        press(0);
        bars().show(Display::InBars::box);
        if (step >= over) return true;
        me().flags.is_still = false;
        me().flags.goes_through = true;
        me().speed.x = 0x200;
        me().set_acceleration(8, 0x10);
        if (step == gets_dark) {
            begin_shade(Display::Shade::black, engine::Fade::usual_speed);
            bars().show(Display::InBars::box_and_effects);
        }
        if (step >= gets_dark) shade();
        bars().draw();
        return false;
    }
    void hand_over() override {
        around().level().flags.no_lines = true;
        TalkActs::hand_over();
    }
    void leave() override { around().level().flags.no_lines = true; }

private:
    // A pixel in each step towards a square of this size. True when he is in it
    bool drift(int side) {
        const auto nearer = [side](int& now, int from) {
            const bool there = now >= from && now <= from + side;
            if (!there) now += now < from ? 0x100 : -0x100;
            return there;
        };
        me().flags.looks_left = false;
        const bool x_there = nearer(me().place.x, 0x165a00);
        const bool y_there = nearer(me().place.y, 0x8c00);
        return x_there && y_there;
    }
};

// On the cloud, and down from it
class WayToTheArmy final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override {
        around().call_cloud();
        me().flags.goes_through = true;
    }
    void begin_picture() override {
        constexpr int song = 13;
        if (!around().level().mode.no_music) around().tools().sound.start_or_continue(song);
        press(0);
    }
    void come(int) override { press(me().place.x <= place ? key::right | key::down : 0); }
    bool get_ready(int) override {
        constexpr int jumps = 13;
        if (me().place.x <= place) {
            me().set_speed(0x400, 0x18);
            press(0);
            return false;
        }
        ++since_there_;
        press(since_there_ <= jumps ? key::jump : 0);
        if (since_there_ <= jumps) me().speed.x = 0;
        if (since_there_ == jumps) {
            me().speed.y = 0;
            around().leave_cloud();
        }
        return true;
    }
    void leave() override {
        around().change_level([](Level& level) { level.camera_limits().add_now({0x480, 0x20, 0x1376, 0x278}); });
        around().leave_cloud();
    }

private:
    static constexpr int place = 0x55c00;
    int since_there_ = 0;
};

// Pilaf again, with his two helpers
class PilafsMachines final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override { around().call_cloud(); }
    void come(int) override { walk_right(place); }
    bool get_ready(int) override {
        constexpr int jumps = 7, stands_there = 0x38;
        if (me().place.x <= place) {
            me().speed.x = 0x280;
            press(0);
            return false;
        }
        ++since_there_;
        if (since_there_ <= jumps) {
            me().speed.x = 0;
            press(key::jump);
            if (since_there_ < jumps) return false;
            me().speed.y = 0;
            around().leave_cloud();
            return false;
        }
        press(0);
        if (since_there_ == stands_there) pose(watches);
        if (move_camera_x(0x100, 0x40)) {
            if (!clock().skipped()) clock().set_time(0);
            return false;
        }
        bars().show(Display::InBars::box_and_sprites);
        return true;
    }
    void between(int text, int step) override {
        PlayerState& it = me();
        if (text == 3 && step == 0) it.action = 76;
        if (text != 15) return;
        if (step == 0) {
            look(77, false);
            it.flags.ended = false;
        }
        if (it.flags.ended) look(stands, true);
    }
    // White for a moment, and there they are together
    bool close(int step) override {
        constexpr int gets_white = 97, white = 107, is_seen = 139, over = 199;
        constexpr Point at_machine{68, -30};
        constexpr int fast = 4 * engine::Fade::usual_speed;
        if (step >= over) {
            bars().draw();
            press(0);
            return bars().go();
        }
        press(0);
        bars().show(Display::InBars::box);
        const auto change = [&](auto begin) {
            around().tools().display.forget_shade();
            begin();
            bars().show(Display::InBars::box);
        };
        if (step == gets_white) change([&] { fade().begin_out(Display::Shade::white, {.speed = fast, .keeps_others = true}); });
        if (step >= gets_white && step <= white) shade();
        if (step == is_seen) {
            around().camera_shift() = at_machine;
            change([&] { fade().begin_in(Display::Shade::white, {.speed = fast, .keeps_others = true}); });
        }
        if (step >= is_seen) shade();
        bars().draw();
        return false;
    }
    void hand_over() override {
        TalkActs::hand_over();
        Point& shift = around().camera_shift();
        me().camera_shift.y = me().camera_goal.y = static_cast<std::int16_t>(shift.y);
        shift.y = 0;
    }
    void leave() override { around().leave_cloud(); }

private:
    static constexpr int place = 0xf000;
    int since_there_ = 0;
};

}  // namespace

std::unique_ptr<TalkActs> stone_of_krillin(const TalkActs::Stage& stage) { return make<StoneOfKrillin>(stage); }
std::unique_ptr<TalkActs> stubborn_guy(const TalkActs::Stage& stage) { return make<StubbornGuy>(stage); }
std::unique_ptr<TalkActs> white(const TalkActs::Stage& stage) { return make<White>(stage); }
std::unique_ptr<TalkActs> mayor(const TalkActs::Stage& stage) { return make<Mayor>(stage); }
std::unique_ptr<TalkActs> blue(const TalkActs::Stage& stage) { return make<Blue>(stage); }
std::unique_ptr<TalkActs> climb(const TalkActs::Stage& stage) { return make<Climb>(stage); }
std::unique_ptr<TalkActs> end_of_climb(const TalkActs::Stage& stage) { return make<EndOfClimb>(stage); }
std::unique_ptr<TalkActs> way_to_the_army(const TalkActs::Stage& stage) { return make<WayToTheArmy>(stage); }
std::unique_ptr<TalkActs> pilafs_machines(const TalkActs::Stage& stage) { return make<PilafsMachines>(stage); }

}  // namespace game::talks
