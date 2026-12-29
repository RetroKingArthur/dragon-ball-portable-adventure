#include "Game/Fight/Fight.hpp"

#include "Game/Fight/StoryGoals.hpp"
#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Network/SharedSteps.hpp"
#include "Game/Outcome/GameOver.hpp"

namespace game {
namespace {

using Shade = engine::Display::Shade;
constexpr engine::Colour white = 0x7fff;
constexpr int full = engine::Display::full;

// Effects that show a word
constexpr int lost_sign = 68;
constexpr int beaten_sign = 69;
constexpr int won_sign = 70;
constexpr int both_beaten_sign = 71;
constexpr int time_over_sign = 72;
constexpr int draw_sign = 73;
constexpr int goal_sign = 74;

// Kept in the saved game
enum Result : std::uint8_t { won, lost, draw, both_beaten };

}  // namespace

Fight::Fight(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightMoment& moment, FightCast& cast, FightSetup setup, std::function<void()> then)
    : tools_(tools), data_(data), sight_(sight), moment_(moment), cast_(cast), setup_(setup), then_(std::move(then)) {}

void Fight::begin() {
    tools_.display.begin_without_effects();
    fade(full);
}

bool Fight::fade(int sixteenths) {
    tools_.display.shade(Shade::white, engine::Display::everything, sixteenths);
    return false;
}

bool Fight::step(const Input& input) {
    if (!entered_) {
        constexpr int wait = 4;
        if (count_++ == wait) enter();
        return true;
    }
    if (leaves_) return step_leaving();
    if (pause_begins_ || pause_) {
        step_pause(input);
        return true;
    }
    begin_step();
    if (is_story(setup_.kind)) ++tools_.saves.now().play_time;
    if (step_state(input)) {
        state_ = static_cast<State>(static_cast<int>(state_) + 1);
        begin_state();
    }
    return true;
}

void Fight::enter() {
    entered_ = true;
    // Twins do not wear the same
    const FightSetup::Contestant& first = setup_.contestants[0];
    FightSetup::Contestant& second = setup_.contestants[1];
    if (first.character == second.character && first.look == second.look) second.look = first.look == 0 ? 1 : 0;
    parts_ = cast_.enter(setup_);
    moment_.steps = 0;
    tools_.stage.start(std::make_unique<FightStepEnd>(*this));
    begin_state();
}

void Fight::begin_step() {
    tools_.palettes.show_backdrop(white);
    if (moment_.pause > 0) {
        if (!moment_.stands_still) {
            moment_.stands_still = true;
            cast_.stand_still();
        }
    } else if (moment_.stands_still) {
        cast_.go_on();
        moment_.pause = 0;
        moment_.stands_still = false;
    }
    tools_.display.begin_without_effects();
    if (!moment_.stands_still) parts_.beams->forget();
}

void Fight::end_step() {
    ++moment_.steps;
    if (moment_.flashes_white) {
        tools_.palettes.load_background({&white, 1}, 0);
        moment_.flashes_white = false;
    } else if (moment_.flashes_dark) {
        constexpr int all_but_backdrop = 0x1f;
        constexpr int strength = 8;
        tools_.palettes.load_background({&white, 1}, 0);
        moment_.flashes_dark = false;
        tools_.display.shade_and_mix_sprites(Shade::black, all_but_backdrop, strength, engine::Display::everything, {.front = full});
    }
    if (pause_ends_) {
        cast_.end_pause();
        pause_.reset();
        pause_ends_ = false;
    }
    moment_.slowness = 0;
}

void Fight::begin_state() {
    switch (state_) {
        case State::fades_in:
            fade(full);
            count_ = 0;
            break;
        case State::enters:
            for (const int side : {0, 1}) cast_.pose(side, FightCast::Pose::entrance);
            tools_.sound.start(setup_.song);
            break;
        case State::bars_come: parts_.bars->slide_in(); break;
        case State::sign: parts_.bars->say_time_is_over(); break;
        case State::fights: begin_fighting(); break;
        case State::somebody_is_beaten: count_ = 0; break;
        case State::result:
            if (setup_.kind == FightKind::story_series)
                begin_series_result();
            else
                begin_result();
            break;
        case State::fades_out:
            fade(0);
            tools_.sound.fade_out(1);
            count_ = 0;
            break;
    }
}

bool Fight::step_state(const Input& input) {
    switch (state_) {
        case State::fades_in:
            if (count_ <= full) return fade(full - count_++);
            tools_.display.stop_effect();
            return true;
        case State::enters: return !cast_.busy(0) && !cast_.busy(1);
        case State::bars_come:
        case State::sign: return parts_.bars->ready();
        case State::fights: return step_fighting(input);
        case State::somebody_is_beaten: return step_beaten();
        case State::result: return step_result();
        case State::fades_out:
            if (count_ <= full) return fade(count_++);
            leave(tools_.saves.now().fight.ended == won ? End::won : End::lost);
            return false;
    }
    return false;
}

void Fight::begin_fighting() {
    cast_.begin();
    parts_.bars->start_clock();
    if (setup_.goal == StoryGoal::none) return;
    moment_.goal_reached = false;
    tools_.stage.start(std::make_unique<GoalWatcher>(setup_.goal, sight_, moment_));
}

bool Fight::step_fighting(const Input& input) {
    if (setup_.kind == FightKind::story_goal && moment_.goal_reached) {
        moment_.flashes_white = true;
        return finish({.stands_still = false});
    }
    if (wants_pause(input)) {
        constexpr int pause_sound = 112;
        pause_begins_ = true;
        cast_.begin_pause();
        tools_.sound.start_effect(pause_sound);
        return false;
    }
    if (setup_.kind == FightKind::story_goal) return step_goal();
    return setup_.kind == FightKind::story_series ? step_series() : step_versus();
}

// Of two players either one. The menu is his, but the other one can go on too
bool Fight::wants_pause(const Input& input) {
    if (!setup_.two_players) return input.pressed.has(Action::pause) || cast_.pause_is_wanted();
    const auto presses = [&](std::size_t side) { return tools_.shared.input(side).pressed.has(Action::pause); };
    pauses_ = presses(0) ? 0 : 1;
    return presses(pauses_);
}

Input Fight::input_in_pause(const Input& input) const {
    if (!setup_.two_players) return input;
    Input used = tools_.shared.input(pauses_);
    if (tools_.shared.input(1 - pauses_).pressed.has(Action::pause)) used.pressed.set(Action::pause);
    return used;
}

bool Fight::step_versus() {
    if (time_is_over()) return finish({.stands_still = false, .slowly = false, .sign = time_over_sign});
    for (const int side : {0, 1})
        if (is_beaten(side)) return finish({.loser = side, .sign = beaten_sign});
    return false;
}

bool Fight::step_goal() {
    if (time_is_over()) return finish({.sign = time_over_sign});
    if (is_beaten(0)) return finish({.loser = 0, .stands_still = false, .slowly = false, .sign = beaten_sign});
    return is_beaten(1) && finish({.loser = 1, .sign = beaten_sign});
}

// Here the time does not count
bool Fight::step_series() {
    if (is_beaten(0)) return finish({.loser = 0, .sign = beaten_sign});
    return is_beaten(1) && finish({.loser = 1, .stands_still = false, .slowly = false, .cries = false});
}

bool Fight::finish(const Finish& how) {
    constexpr int pause = 30;
    if (how.loser == nobody) {
        for (const int side : {0, 1}) cast_.win(side);
    } else {
        cast_.lose(how.loser);
        if (setup_.kind == FightKind::story_series && how.loser == 0 && is_beaten(1)) cast_.revive(1);
        cast_.win(1 - how.loser);
    }
    if (how.stands_still) moment_.pause = pause;
    parts_.bars->stop_clock();
    parts_.effects->forget_hits();
    moment_.hits = {};
    cast_.stop_hits();
    if (how.slowly) tools_.stage.start(std::make_unique<SlowEnd>(moment_));
    count_ = 0;
    sign_ = how.sign;
    if (how.loser == nobody) return true;
    tools_.saves.now().fight.ended = lost;  // until the result is known
    const int cry = data_.fighter(sight_.fighter(how.loser).character).beaten_voice;
    if (how.cries && cry != 0) tools_.sound.start_effect(cry);
    return true;
}

bool Fight::step_beaten() {
    constexpr int wait = 30;
    if (!cast_.busy(0) && !cast_.busy(1)) {
        moment_.hits = {};
        if (++count_ >= wait) return true;
    }
    if (sign_ != 0) show_sign();
    return false;
}

void Fight::show_sign() { parts_.effects->show_for(FightEffects::Owner::sign, sign_, {}, {120, 80}); }

void Fight::win_versus(int side) {
    sign_ = side == setup_.own_side ? won_sign : lost_sign;
    tools_.saves.now().fight.ended = side == 0 ? won : lost;
}

void Fight::begin_result() {
    using Pose = FightCast::Pose;
    std::uint8_t& ended = tools_.saves.now().fight.ended;
    const std::array<int, 2> health{sight_.fighter(0).health, sight_.fighter(1).health};
    const auto pose = [&](Pose first, Pose second) {
        cast_.pose(0, first);
        cast_.pose(1, second);
    };
    if (setup_.kind == FightKind::story_goal) {
        constexpr int steps = 150;
        count_ = steps;
        if (moment_.goal_reached)
            pose(Pose::winner, Pose::calm);
        else if (health[0] <= 0)
            cast_.pose(1, Pose::calm);
        else if (health[1] <= 0)
            cast_.pose(0, Pose::calm);
        else if (time_is_over())
            pose(Pose::calm, Pose::calm);
        sign_ = moment_.goal_reached ? goal_sign : lost_sign;
        ended = moment_.goal_reached ? won : lost;
        return;
    }
    constexpr int steps = 300;
    count_ = steps;
    if (health[0] <= 0 && health[1] <= 0) {
        sign_ = both_beaten_sign;
        ended = both_beaten;
    } else if (health[0] <= 0 || health[1] <= 0) {
        const int winner = health[0] <= 0 ? 1 : 0;
        win_versus(winner);
        cast_.pose(winner, Pose::winner);
    } else if (time_is_over()) {
        if (health[0] == health[1]) {
            pose(Pose::calm, Pose::calm);
            sign_ = draw_sign;
            ended = draw;
        } else {
            const int winner = health[0] > health[1] ? 0 : 1;
            win_versus(winner);
            pose(winner == 0 ? Pose::winner : Pose::calm, winner == 0 ? Pose::calm : Pose::winner);
        }
    }
}

void Fight::begin_series_result() {
    if (is_beaten(0)) {
        constexpr int steps = 300;
        count_ = steps;
        sign_ = lost_sign;
        cast_.pose(1, FightCast::Pose::winner);
        tools_.saves.now().fight.ended = won;  // the story goes on even so
    } else if (is_beaten(1)) {
        count_ = -1;
        cast_.stop_hits();
        cast_.end_series();
    }
}

bool Fight::step_result() {
    constexpr int sign_comes = 180;
    constexpr int sign_goes = 90;
    if (setup_.kind == FightKind::story_series && count_ < 0) return !cast_.busy(0) && !cast_.busy(1);
    moment_.hits = {};
    --count_;
    if (count_ < sign_comes && count_ > sign_goes) show_sign();
    return count_ < 0;
}

void Fight::step_pause(const Input& input) {
    if (!pause_) {
        pause_.emplace(tools_, data_, parts_.effects->used_room(), is_story(setup_.kind) ? FightPauseMenu::Kind::story : setup_.two_players ? FightPauseMenu::Kind::two_players : FightPauseMenu::Kind::fight);
        pause_begins_ = false;
    }
    const FightPauseMenu::Answer answer = pause_->step(input_in_pause(input));
    pause_ends_ = answer.goes_on;
    if (!answer.leaves) return;
    leaves_ = true;
    quits_ = answer.to_main_menu;
    count_ = 0;
}

bool Fight::step_leaving() {
    if (count_ <= full) {
        tools_.display.darken(count_++);
        return true;
    }
    cast_.end_pause();
    leave(End::left);
    return true;
}

void Fight::clear_maps() {
    for (const int background : {0, 2, 3}) tools_.display.wipe_map(background);
    constexpr int never_wiped = 1;
    tools_.display.wipe_first_tile(never_wiped);
}

void Fight::leave(End end) {
    Save& save = tools_.saves.now();
    tools_.display.stop_effect();
    tools_.display.set_backdrop_black();
    moment_.flashes_white = false;
    const std::function<void()> then = std::move(then_);
    const ScreenTools& tools = tools_;
    const FightKind kind = setup_.kind;
    const bool quits = quits_;
    if (end == End::left) {
        cast_.leave();
        save.map_start = 0;
        clear_maps();
        if (is_story(kind)) {
            if (quits)
                tools.stage.quit_to_main_menu();
            else
                tools.stage.open_map();
            save.fight.ended = lost;
        } else if (kind == FightKind::survival) {
            tools.stage.start(std::make_unique<MainMenu>(tools, static_cast<int>(MainMenu::Item::fight)));
        } else {
            then();
        }
        return;
    }
    cast_.leave();
    const bool in_story = save.fight.story_fight >= 0;
    if (in_story && end == End::lost && kind != FightKind::story_series) {
        constexpr int only_one = 2;
        tools.display.wipe_map(only_one);
        save.map_start = 0;
        constexpr int after_lost_goal = 86;
        if (kind == FightKind::story_goal)
            tools.stage.open_scene(after_lost_goal);
        else
            tools.stage.start(std::make_unique<GameOver>(tools, kind == FightKind::survival ? GameOver::Lost::survival : GameOver::Lost::fight));
    } else {
        clear_maps();
        if (in_story || kind == FightKind::story_series) save.map_start = 1;
        then();
    }
    tools.palettes.show_backdrop(0);
}

bool SlowEnd::step(const Input&) {
    constexpr int normal_again = 120;
    constexpr int slowness = 2;
    const bool goes_on = left_ >= 0;
    if (left_ > normal_again) moment_.slowness = slowness;
    if (!moment_.stands_still) --left_;
    return goes_on;
}

}  // namespace game
