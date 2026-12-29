#include "Game/Talks/AllActs.hpp"

namespace game::talks {
namespace {

using engine::Display;

class Tambourine final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { walk_right(0xfa00); }
    bool get_ready(int) override {
        const bool there = walk_right(0xfa00);
        if (move_camera_x(0x100, 100) || !there) return false;
        me().more().cloud_has_no_trail = true;
        return true;
    }
    void box_is_there(int text) override {
        constexpr int what = 6, strongest = 7, rumble = 608;
        if (text != what) return;
        around().shake(strongest);
        around().play(rumble);
    }
    // He flies up to him
    void between(int text, int step) override {
        constexpr int sound_of_cloud = 218;
        if (text != 1) return;
        if (step == 2) around().play(sound_of_cloud);
        int keys = me().place.x <= 0x15e00 ? key::right : 0;
        if (step > 40) {
            if (me().place.y > 0x9c00) keys |= key::up;
            move_camera_x(-0x100, 48);
        }
        press(static_cast<std::uint16_t>(keys));
    }
    void leave() override {
        me().more().cloud_has_no_trail = true;
        around().level().cue = 0;
    }
};

// Beaten, he bursts, and the cloud is lost
class EndOfTambourine final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void come(int) override { fly_to(0x16600, 0x8c00, 0); }
    bool get_ready(int) override {
        constexpr int waits = 120;
        if (!fly_to(0x16200, 0x8800, 0x800) || ++waited_ <= waits) return false;
        me().flags.looks_left = false;
        bars().show(Display::InBars::box_and_sprites);
        return true;
    }
    void between(int text, int step) override {
        if (text == 14 && step == 64) burst();
    }
    bool close(int step) override {
        constexpr int gets_white = 0x9f, over = 0xbf;
        bars().draw();
        press(0);
        bars().show(Display::InBars::box);
        if (step >= over) return true;
        if (step == gets_white) {
            begin_shade(Display::Shade::white, engine::Fade::usual_speed);
            bars().show(Display::InBars::box_and_effects);
        }
        if (step >= gets_white) shade();
        bars().draw();
        return false;
    }

private:
    // True when he is in a square of this size there
    bool fly_to(int x, int y, int side) {
        const Body::Pair& place = me().place;
        const auto towards = [side](int now, int from, int more, int less) { return now < from ? more : now > from + side ? less : 0; };
        const int sideways = towards(place.x, x, key::right, key::left);
        const int up_and_down = towards(place.y, y, key::down, key::up);
        if (sideways == 0) me().flags.looks_left = false;
        press(static_cast<std::uint16_t>(sideways | up_and_down));
        return (sideways | up_and_down) == 0;
    }
    void burst() {
        constexpr int cry = 908, bang = 505, falls = 64, strongest = 7;
        PlayerState& it = me();
        around().play(cry);
        pose(falls, false);
        it.speed.x = static_cast<std::int16_t>(it.speed.x - 0x380);
        it.speed.y = static_cast<std::int16_t>(it.speed.y - 0x200);
        it.contact = {};
        it.flags.goes_through = it.flags.falls = true;
        it.more().cloud_flies_off = true;
        it.more().has_cloud = it.more().rides_cloud = false;
        around().flash("demon-bursts");
        around().shake(strongest);
        around().play(bang);
        flash(around(), &it, {75, 0});
    }

    int waited_ = 0;
};

// Tien has lost already when he comes
class KingPiccolo final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void begin() override {
        constexpr int sound_of_cloud = 217;
        around().tools().sound.stop(sound_of_cloud);
        me().more().cloud_is_silent = true;
        around().call_cloud();
        camera_ = {0x9800, 0x4000};
        around().camera_shift() = {camera_.x >> 8, camera_.y >> 8};
    }
    bool get_ready(int) override {
        press(0);
        return true;
    }
    void begin_talking() override { bars().show(Display::InBars::box_and_sprites); }
    void between(int text, int step) override {
        if (text == 2) arrive(step);
        if (text == 4 && step == 0) look(0x53, false);
        if (text == 5 && step == 0) look(0x54, false);
        if (text == 5 && step == 6) look(angry, true);
        if (text == 12 && step == 0) look(0x4d, false);
        if (text == 12 && step == 12) look(stands, true);
    }
    bool close(int step) override {
        constexpr int bars_go = 29, over = 46;
        bars().draw();
        press(0);
        return step >= bars_go && bars().go() && step >= over;
    }
    void leave() override {
        around().leave_cloud();
        me().more().cloud_is_silent = false;
    }

private:
    static constexpr int angry = 0x4c;

    // He jumps from the cloud, leaps up and strikes, and dashes to Tien
    void arrive(int step) {
        constexpr int jumps = 0x33, leaps = 0x58, strikes = 0x5c, dashes = 0x78, there = 0xa0;
        PlayerState& it = me();
        move_camera_x(-0x280, 0x40);
        if (it.place.x <= 0x11800) {
            it.speed.x = 0x280;
            it.more().cloud_is_silent = false;
            return press(0);
        }
        if (step <= jumps) {
            it.speed.x = 0;
            press(key::jump);
            if (step < jumps) return;
            it.speed.y = 0;
            return around().leave_cloud();
        }
        press(step == leaps ? key::up | key::strike : 0);
        if (step == strikes) {
            constexpr int whoosh = 204;
            constexpr engine::AnimationName light{0x45, 0};
            around().play(whoosh);
            it.stops_for = 4;
            flash_at(around(), &it, {it.place.x + 0x1000, it.place.y}, light);
        }
        if (step == dashes) player().start(Act::dash);
        if (step == there) pose(angry);
    }
};

// Nobody talks: he ducks for a while
class Waiting final : public TalkActs {
public:
    using TalkActs::TalkActs;
    void prepare() override { around().level().flags.scene_shifts_camera = true; }
    void begin() override {
        player().reset();
        me().more().charges = false;
        player().stop_glowing();
        me().charging = me().free_charge;
        player().start(Act::stand);
        around().tools().display.show_background(0, false);
    }
    void come(int) override { duck(); }
    void has_come() override { cue(); }
    bool get_ready(int step) override {
        constexpr int lasts = 0x103;
        duck();
        return step >= lasts;
    }
    void leave() override { around().tools().display.show_background(0, true); }

private:
    void duck() {
        constexpr int cannot = 20;  // this character
        me().flags.looks_left = false;
        press(me().character != cannot ? key::down : 0);
    }
};

}  // namespace

std::unique_ptr<TalkActs> tambourine(const TalkActs::Stage& stage) { return make<Tambourine>(stage); }
std::unique_ptr<TalkActs> end_of_tambourine(const TalkActs::Stage& stage) { return make<EndOfTambourine>(stage); }
std::unique_ptr<TalkActs> king_piccolo(const TalkActs::Stage& stage) { return make<KingPiccolo>(stage); }
std::unique_ptr<TalkActs> waiting(const TalkActs::Stage& stage) { return make<Waiting>(stage); }

}  // namespace game::talks
