#include "Game/Things/Props/Visitor.hpp"

namespace game {

bool Visitor::is_dismissed() {
    if (!around_.is_over()) return false;
    it().vanish();
    return true;
}

bool Walker::enter() {
    struct Plan {
        const char* looks;
        int tiles;
        std::uint16_t animation;
        const char* path;
        const char* next_path;
        int next_cue;
        Body::Pair shift;  // in pixels
    };
    static constexpr Plan turtle{"turtle", 30, 167, "turtle", "turtle-2", 2, {5, 0}};
    static constexpr Plan tien{"tien", 49, 14, "tien", "tien-2", 3, {0, -40}};
    static constexpr Plan piccolo{"piccolo", 91, 21, "piccolo", "piccolo-2", 3, {-20, -38}};
    const Plan& plan = is(PlacedKind::turtle) ? turtle : is(PlacedKind::tien) ? tien : piccolo;
    path_ = plan.path;
    next_path_ = plan.next_path;
    next_cue_ = plan.next_cue;

    set_up();
    use_looks(plan.looks);
    it().flags.looks_left = !is(PlacedKind::tien) || it().variant == 1;
    if (!give_picture(plan.tiles, {plan.animation, 0})) return false;
    if (is(PlacedKind::turtle)) it().sprite.set_order(12);
    it().health = 0;
    start(&Walker::walk, 0);
    it().flags.no_hits = it().flags.goes_through = it().flags.repeats = true;
    if (!is(PlacedKind::turtle)) it().flags.never_falls = it().flags.belongs_to_scene = true;
    it().place.x += plan.shift.x * parts_of_pixel;
    it().place.y += plan.shift.y * parts_of_pixel;
    return true;
}

void Walker::walk() {
    if (is_dismissed()) return;
    const bool begins = it().timer == 0;
    if (it().timer > 1 || cue() < (begins ? 1 : next_cue_) || !follow(around_.data().path(begins ? path_ : next_path_))) return;
    if (begins || !is(PlacedKind::piccolo)) it().flags.repeats = true;
    ++it().timer;
    if (begins)
        it().path_step = it().path_time = 0;
    else if (!is(PlacedKind::turtle))
        it().vanish();
}

bool CloudRider::enter() {
    set_up();
    use_looks("cloud-rider");
    constexpr int before_the_change = 6;
    const bool early = around_.level().mode.story && around_.save().progress.levels <= before_the_change;
    if (!(early ? give_picture(9, {179, 0}) : give_picture(9, {178, 2}))) return false;
    it().sprite.animation = 0;
    start(&CloudRider::ride, 0);
    it().flags.no_hits = it().flags.goes_through = it().flags.repeats = it().flags.looks_left = it().flags.hidden = true;
    it().place.x -= 40 * parts_of_pixel;
    it().health = 0;
    return true;
}

void CloudRider::ride() {
    if (is_dismissed()) return;
    if (it().timer == 0 && cue() > 0) {
        if (it().count == 0) {
            flash(around_, &me(), {79, 1});
            around_.play(218);
        }
        if (++it().count <= 24) return;
        it().flags.hidden = false;
        it().speed.x = -384;
        it().set_acceleration(-19, -2);
        ++it().timer;
    } else if (it().timer == 1 && cue() > 1) {
        ++it().timer;
    }
}

bool PilafCrew::enter() {
    // The second time all three have room in the tiles of the woman
    constexpr std::uint32_t second_pilaf = 0x06015820;
    constexpr std::uint32_t second_shu = 0x06015500;
    const bool is_pilaf = is(PlacedKind::pilaf);
    const bool is_mai = is(PlacedKind::mai);
    set_up();
    use_looks(is_pilaf ? "pilaf" : is_mai ? "mai" : "shu");
    const bool second = !is_mai && it().variant != 0;
    it().flags.looks_left = is_pilaf ? it().variant == 1 : !is_mai;
    if (!give_picture(is_mai ? 168 : second ? 0 : 25, {168, static_cast<std::uint8_t>(is_pilaf ? 0 : is_mai ? 6 : 3)}, Colours::own)) return false;
    if (is_mai) it().sprite.set_order(18);
    if (second) {
        it().sprite.tiles = is_pilaf ? second_pilaf : second_shu;
        it().flags.shares_tiles = true;
    }
    it().flags.stays_when_far = true;
    it().health = 0;
    if (is_mai)
        start(&PilafCrew::mai, 0);
    else if (is_pilaf)
        start(second ? &PilafCrew::pilaf_second : &PilafCrew::pilaf_first, 0);
    else
        start(second ? &PilafCrew::shu_second : &PilafCrew::shu_first, 0);
    it().flags.no_hits = it().flags.is_still = it().flags.goes_through = it().flags.repeats = true;
    if (second) it().flags.looks_left = false;
    if (second || is_mai) it().flags.belongs_to_scene = true;
    return true;
}

void PilafCrew::go_on_after(int cue_before, int step) {
    if (cue() <= cue_before) return;
    it().flags.repeats = false;
    it().step = static_cast<std::uint8_t>(step);
    ++it().timer;
}

int PilafCrew::get_in() {
    if (!it().flags.ended) return 0;
    ++it().count;
    if (it().count == 2) around_.play(109);
    if (it().count == 2) burst(around_, me(), 0, 4);
    if (it().count == 4) burst(around_, me(), 4, 8);
    if (it().count == 6) burst(around_, me(), 8, 10);
    return it().count;
}

void PilafCrew::machines_come(int variant, int colour, std::uint32_t flags) {
    const auto machine = [&](PlacedKind kind, int x, int y) {
        around_.place({.kind = static_cast<int>(kind), .variant = variant, .colour = colour, .x = place().x + x, .y = place().y + y, .flags = flags});
    };
    machine(PlacedKind::round_robot, 0, 0);
    machine(PlacedKind::walker_robot, 36, -32);
}

void PilafCrew::great_robot_comes() {
    around_.place({.kind = static_cast<int>(PlacedKind::great_robot), .x = place().x + 36, .y = place().y - 64, .flags = ThingPlace::first_group});
}

void PilafCrew::pilaf_first() {
    if (around_.is_over()) {
        if (!it().flags.gone) machines_come(0, 0, ThingPlace::first_group);
        it().vanish();
        return;
    }
    switch (it().timer) {
        case 0:
            if (cue() == 0) return;
            it().flags.looks_left = !it().flags.looks_left;
            ++it().timer;
            break;
        case 1: go_on_after(1, 1); break;
        case 2: go_on_after(2, 2); break;
        case 3:
            if (get_in() != 14) return;
            machines_come(0, 0, ThingPlace::first_group);
            it().flags.gone = true;
            break;
        default: break;
    }
}

void PilafCrew::pilaf_second() {
    if (around_.is_over()) {
        it().sprite.tiles = ThingSprite::nowhere;
        if (++it().charge <= 2 || it().flags.gone) return;
        it().vanish();
        great_robot_comes();
        return;
    }
    switch (it().timer) {
        case 0:
            if (cue() == 0 || ++it().count <= 48) return;
            it().flags.looks_left = !it().flags.looks_left;
            ++it().timer;
            it().count = 0;
            break;
        case 1: go_on_after(1, 1); break;
        case 2: go_on_after(2, 2); break;
        case 3: {
            const int steps = get_in();
            if (steps == 12) {
                it().step = 3;
                it().flags.hidden = true;
            }
            if (steps != 14) return;
            machines_come(1, 1, 0);
            it().count = 0;
            ++it().timer;
            break;
        }
        case 4:
            if (cue() <= 3 || ++it().count != 120) return;
            great_robot_comes();
            it().flags.gone = true;
            break;
        default: break;
    }
}

void PilafCrew::shu_first() {
    if (is_dismissed()) return;
    if (it().timer == 0)
        go_on_after(2, 1);
    else if (it().timer == 1 && it().flags.ended && ++it().count == 14)
        it().vanish();
}

void PilafCrew::shu_second() {
    if (is_dismissed()) return;
    if (it().timer == 0) {
        if (cue() == 0) return;
        it().flags.looks_left = true;
        ++it().timer;
    } else if (it().timer == 1) {
        go_on_after(2, 1);
    } else if (it().timer == 2 && it().flags.ended && ++it().count == 14) {
        it().vanish();
    }
}

void PilafCrew::mai() {
    if (is_dismissed()) return;
    switch (it().timer) {
        case 0:
            if (cue() == 0 || ++it().count != 16) return;
            it().flags.looks_left = true;
            ++it().timer;
            it().count = 0;
            break;
        case 1: go_on_after(2, 1); break;
        case 2:
            if (it().flags.ended && ++it().count == 8) {
                ++it().timer;
                it().step = 2;
                it().place.x -= 32 * parts_of_pixel;
                it().place.y -= 8 * parts_of_pixel;
                around_.pictures().load_colours({169, 0}, it().sprite.palette & 15);
                it().count = 0;
            }
            [[fallthrough]];
        case 3:
            if (cue() > 3 && ++it().count == 102) it().vanish();
            break;
        default: break;
    }
}

bool OldMan::enter() {
    set_up();
    use_looks("old-man");
    if (!give_picture(48, {170, 0})) return false;
    start(&OldMan::talk, 0);
    it().flags.no_hits = it().flags.is_still = it().flags.goes_through = it().flags.repeats = it().flags.looks_left = true;
    return true;
}

void OldMan::talk() {
    if (around_.beaten()[0] != 0) {
        it().flags.looks_left = it().flags.repeats = true;
        it().timer = 1;
        it().step = 2;
    }
    constexpr int beats_floor = 14 * 16;
    if (it().timer == 0 && cue() > 0) {
        it().flags.repeats = false;
        it().step = 1;
        it().age = 0;
        ++it().timer;
    } else if (it().timer == 1 && it().age == beats_floor) {
        around_.play(801);
    }
}

bool Platform::enter() {
    set_up();
    use_looks("platform");
    it().flags.looks_left = it().variant == 1;
    if (!give_picture(12, {159, 0})) return false;
    start(&Platform::wait, 1);
    it().flags.no_hits = it().flags.is_still = it().flags.goes_through = it().flags.hidden = true;
    it().health = 0;
    return true;
}

void Platform::wait() {
    if (around_.beaten()[0] != 0) {
        it().timer = 1;
        it().step = 1;
        it().flags.hidden = false;
    }
    if (it().timer != 0 || cue() <= 1) return;
    it().flags.hidden = false;
    it().step = 0;
    ++it().timer;
    around_.play(412);
}

}  // namespace game
