#include "Game/Talks/AllActs.hpp"

#include "Game/Levels/Level.hpp"

namespace game::talks {
namespace {

using engine::Display;

class BearThief final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { walk_right(0x8000); }
    bool get_ready(int) override { return walk_right(0x8000); }
    void between(int text, int) override {
        if (text == 1 && clock().time() > 120) move_camera_x(0x100, 50);
    }
};

class Yamcha final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { walk_right(0x11000); }
    bool get_ready(int) override {
        if (!walk_right(0x11000)) return false;
        const bool moves = move_camera_x(0x100, 0x40);
        if (!poses_) pose(watches);
        poses_ = true;
        return !moves;
    }
    void between(int text, int step) override {
        if (text == 7 && step == 0) look(82, false);
    }
    bool close(int step) override {
        constexpr int hops = 0x47, bars_go = 0x77;
        bars().draw();
        press(0);
        if (step == hops) player().start(Act::hop_back);
        return step >= bars_go && bars().go();
    }

private:
    bool poses_ = false;
};

// Goku flies after him
class Oolong final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override {
        PlayerState& it = me();
        around().tools().sound.stop(sound_of_cloud);
        it.more().cloud_is_silent = true;
        around().level().flags.stands_still = true;
        around().level_speed() = 0;
        it.more().camera_waits = it.flags.is_still = it.flags.goes_through = true;
        it.place.x -= 0x6400;
    }
    void come(int step) override {
        constexpr int cry = 912;
        press(0);
        if (step == 5) around().play(cry);
    }
    bool get_ready(int step) override {
        PlayerState& it = me();
        press(0);
        if (step == 40) cue();
        if (step < 140) return false;
        if (step == 140) {
            it.flags.is_still = false;
            it.set_speed(0x200, -0x180);
            it.acceleration.y = 10;
            it.more().cloud_is_silent = false;
        }
        it.speed.x = 0x200;
        if (it.speed.y < 0) return false;
        it.set_speed(0, 0);
        it.acceleration.y = 0;
        return true;
    }
    void begin_talking() override { bars().show(Display::InBars::box_and_sprites); }
    void leave() override {
        PlayerState& it = me();
        around().level().flags.stands_still = false;
        around().level_speed() = 1;
        it.more().camera_waits = it.flags.is_still = it.flags.goes_through = it.more().cloud_is_silent = false;
        it.acceleration.y = 0;
    }

private:
    static constexpr int sound_of_cloud = 217;
};

// He learns the Kamehameha, and has to send one before the talk goes on
class KamehamehaLesson final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void prepare() override { around().level().flags.cannot_be_skipped = true; }
    void begin() override {
        constexpr std::uint32_t kamehameha = 0x4020;
        fill_cell();
        if (me().character == 0) me().abilities |= kamehameha;
    }
    void come(int step) override {
        press(0);
        if (step == 0) {
            pose(watches, false);
            me().flags.looks_left = true;
        }
        move_camera_x(-0x100, -0x30);
    }
    bool get_ready(int) override {
        press(0);
        return !move_camera_x(-0x100, -0x30);
    }
    bool shows_tail() override { return around().camera().x >= 0 && around().camera().x <= 0x4f; }
    void end_talking() override { look(77, false); }
    bool close(int step) override { return has_sent_ ? go_dark(step) : let_him_play(step); }
    void hand_over() override {
        around().level().flags.cannot_be_skipped = false;
        TalkActs::hand_over();
    }
    bool has_break() const override { return true; }
    bool take_break() override {
        constexpr int first_of_charge = 0x29, last_of_charge = 0x2b, sends = 0x2e, sends_up = 0x33;
        constexpr int soon = 2, enough = 0x20;
        if (waited_ < soon) {
            press(0);
            ++waited_;
        }
        const int now = me().action;
        if (now < first_of_charge || now > last_of_charge) fill_cell();
        if (now == sends || now == sends_up) ++waited_;
        if (waited_ <= soon) return false;
        ++waited_;
        press(0);
        has_sent_ = waited_ > enough;
        return has_sent_;
    }
    void leave() override { around().level().begin_again(); }

private:
    void fill_cell() {
        if (me().energy < PlayerState::cell) me().energy = PlayerState::cell;
    }
    // The bars are drawn only when they have gone
    bool let_him_play(int step) {
        press(0);
        const bool gone = bars().go();
        if (step < 32) return false;
        bars().draw();
        return gone;
    }
    bool go_dark(int step) {
        press(0);
        bars().show(Display::InBars::box);
        const bool over = step >= 0x4f;
        if (step == 0x27) {
            begin_shade(Display::Shade::black, engine::Fade::usual_speed);
            bars().show(Display::InBars::box_and_effects);
        }
        if (step >= 0x27 && !over) shade();
        bars().draw();
        return over;
    }

    int waited_ = 0;
    bool has_sent_ = false;
};

class Pilaf final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { walk_right(0xd800); }
    bool get_ready(int) override {
        const bool there = walk_right(0xd800);
        return !move_camera_x(0x100, 0x40) && there;
    }
};

// At the beginning he falls out of the sky
class Fall final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override {
        me().place.x -= 0x6000;
        me().place.y -= 0x800;
        float_there();
    }
    void begin_picture() override { around().tools().sound.stop_all(); }
    void come(int step) override {
        press(0);
        float_there();
        if (step != 2) return;
        around().change_level([](Level& level) { level.camera_limits().add_now(level.around_screen({0x10, -1, 0x10, -1})); });
        holds_camera_ = true;
    }
    bool get_ready(int step) override {
        constexpr int cry = 201, thud = 203;
        PlayerState& it = me();
        press(0);
        if (step == 0) {
            pose(78);
            it.flags.is_still = false;
            it.speed.y = -0x240;
            it.flags.goes_through = true;
            around().play(cry);
        }
        if (step <= 58) {
            it.speed.x = 0x200;
        } else if (!has_landed_ && it.contact.ground) {
            has_landed_ = true;
            player().dust_at_feet();
            around().play(thud);
            it.held = it.pressed = 0;
            player().start(Act::stand);
        }
        if (step == 19) {
            it.contact = {};
            it.flags.goes_through = false;
        }
        return true;
    }
    bool close(int) override { return close_usually(0, 0); }
    void leave() override {
        PlayerState& it = me();
        if (holds_camera_) around().change_level([](Level& level) { level.camera_limits().remove(); });
        it.flags.is_still = it.flags.goes_through = false;
        it.set_speed(0, 0);
        it.contact.ground = true;
        it.held = around().buttons();
        it.pressed = 0;
        player().start(Act::stand);
        it.action = stands;
    }

private:
    void float_there() { me().flags.goes_through = me().flags.is_still = true; }

    bool holds_camera_ = false;
    bool has_landed_ = false;
};

}  // namespace

std::unique_ptr<TalkActs> bear_thief(const TalkActs::Stage& stage) { return make<BearThief>(stage); }
std::unique_ptr<TalkActs> yamcha(const TalkActs::Stage& stage) { return make<Yamcha>(stage); }
std::unique_ptr<TalkActs> oolong(const TalkActs::Stage& stage) { return make<Oolong>(stage); }
std::unique_ptr<TalkActs> kamehameha_lesson(const TalkActs::Stage& stage) { return make<KamehamehaLesson>(stage); }
std::unique_ptr<TalkActs> pilaf(const TalkActs::Stage& stage) { return make<Pilaf>(stage); }
std::unique_ptr<TalkActs> fall(const TalkActs::Stage& stage) { return make<Fall>(stage); }

}  // namespace game::talks
