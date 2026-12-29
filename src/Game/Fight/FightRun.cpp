#include "Game/Fight/FightRun.hpp"

#include "Game/Fight/Display/FightBars.hpp"
#include "Game/Fight/Display/FightBeams.hpp"
#include "Game/Fight/Display/FightCamera.hpp"
#include "Game/Fight/Display/FightEffects.hpp"
#include "Game/Fight/Fighters/FighterTurn.hpp"
#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"
#include "Game/Fight/Pilots/ComputerPilot.hpp"
#include "Game/Fight/Pilots/PlayerPilot.hpp"
#include "Game/Fight/Rules/BeamReach.hpp"
#include "Game/Fight/Rules/FightBoxes.hpp"
#include "Game/Parts.hpp"

#include <algorithm>
#include <utility>

namespace game {

FightRun::FightRun(game::Parts& parts)
    : parts_(parts),
      data_(parts.assets),
      moves_(parts.tools, data_, now_.moment,
             {.bars = bars_, .effects = effects_, .camera = camera_, .boxes = boxes_, .beams = beams_, .sight = *this,
              .start_beam = [this](const FightBeams::Beam& beam) { parts_.screens.start(std::make_unique<LoneBeam>(moves_, beam)); }},
             now_.two) {
    data_.load_songs(parts.music);
}

void FightRun::forget() {
    now_ = {};
    next_ = nullptr;
    course_ = nullptr;
    effects_ = nullptr;
    pilot_ = second_pilot_ = nullptr;
}

void FightRun::add_to(engine::Checksum& state) const {
    for (const Fighter& one : now_.two)
        for (const int value : {one.character, one.colours, one.state, one.health, one.guard, one.energy, one.charge, one.x, one.y, one.speed_x, one.speed_y, one.counter, one.power}) state.add(value);
    state.add(now_.moment.steps);
    state.add(now_.moment.pause);
}

template <class Part>
engine::TaskId FightRun::start_part(Part*& part, std::unique_ptr<Part> one) {
    part = one.get();
    return parts_.screens.start(std::move(one));
}

// --- Which fight

void FightRun::start(const FightSetup& setup, std::function<void()> then) {
    now_.setup = setup;
    now_.moment = {};
    parts_.save().fight.style = static_cast<std::uint8_t>(setup.style);
    if (then) next_ = std::move(then);
    FightCast& cast = *this;
    now_.task = start_part(course_, std::make_unique<Fight>(parts_.tools, data_, sight(), now_.moment, cast, setup, [this] {
                               const std::function<void()> next = next_;  // the next fight can bring another one
                               next();
                           }));
}

void FightRun::start_story(std::function<void()> then) { start(story_setup(data_, parts_.save()), std::move(then)); }
void FightRun::start_versus(std::function<void()> then) { start(versus_setup(data_, parts_.save()), std::move(then)); }

void FightRun::start_match(int own_side, std::function<void()> then) { start(match_setup(data_, parts_.save(), own_side), std::move(then)); }

void FightRun::start_survival() {
    Save& save = parts_.save();
    save.fight.kind = static_cast<std::uint16_t>(FightKind::survival);
    save.fight.story_fight = static_cast<std::int16_t>(survival::first_fight(save.difficulty));
    constexpr int less_by_difficulty = 256;
    constexpr int full_energy = 256;
    start(survival::setup(data_, save, survival::most_health - save.difficulty * less_by_difficulty, full_energy), [this] { go_on_with_survival(); });
}

void FightRun::go_on_with_survival() {
    Save& save = parts_.save();
    ++save.fight.story_fight;
    if (survival::is_over(save.fight.story_fight, save.difficulty)) return parts_.ways.show_result();
    const FighterSight first = fighter(0);
    start(survival::setup(data_, save, first.health, first.energy), [this] { go_on_with_survival(); });
}

// --- Who takes part

void FightRun::create_fighter(int side, const FightSetup::Contestant& one) {
    const auto number = static_cast<std::size_t>(side);
    Fighter& me = now_.two[number];
    FighterTurn::place(me, side, one, data_.sheets);
    now_.turns[number] = start_part(turns_[number], std::make_unique<FighterTurn>(parts_.tools, moves_, me));
    now_.figures[number] = parts_.screens.start(std::make_unique<FighterFigure>(parts_.tools, data_, moves_, me));
}

void FightRun::create_pilots() {
    constexpr int side = 1;
    const int style = now_.setup.style;
    if (style != FightSetup::no_computer)
        parts_.screens.start(std::make_unique<ComputerPilot>(data_, parts_.random, now_.moment, now_.two, side, style, [this] { return moves_.can_do_great_attack(now_.two[side]); }));
    now_.pilot = start_part(pilot_, std::make_unique<PlayerPilot>(now_.two, 0));
    if (now_.setup.two_players) start_part(second_pilot_, std::make_unique<PlayerPilot>(now_.two, side, &parts_.shared));
}

void FightRun::create_boxes() {
    now_.boxes = start_part(boxes_, std::make_unique<FightBoxes>(parts_.tools, data_, sight(), now_.moment, effects_, camera_, now_.two));
    now_.movement = start_part(movement_, std::make_unique<FightMovement>(data_, now_.moment, camera_, *boxes_, now_.two));
}

void FightRun::create_bars() {
    constexpr int with_unknown = 1;  // the kind of the fights of the story in which nobody knows Gohan
    constexpr int gohan = 4;
    const bool unknown = static_cast<int>(now_.setup.kind) == with_unknown && fighter(1).character == gohan;
    now_.bars = start_part(bars_, std::make_unique<FightBars>(parts_.tools, data_, sight(), *effects_, FightBars::Setup{.seconds = now_.setup.seconds, .second_is_unknown = unknown}));
}

FightCast::Parts FightRun::enter(const FightSetup& setup) {
    for (const int side : {0, 1}) create_fighter(side, setup.contestants[static_cast<std::size_t>(side)]);
    create_pilots();
    create_boxes();
    now_.camera = start_part(camera_, std::make_unique<FightCamera>(parts_.tools, data_, sight(), now_.setup.stage));
    now_.effects = start_part(effects_, std::make_unique<FightEffects>(parts_.tools, data_, sight(), *camera_));
    now_.beams = start_part(beams_, std::make_unique<FightBeams>(parts_.tools, data_, sight(), *camera_));
    create_bars();
    return {.bars = bars_, .beams = beams_, .effects = effects_};
}

void FightRun::leave() {
    engine::TaskList& tasks = parts_.tasks;
    tasks.end(std::exchange(now_.bars, engine::TaskId::none));
    bars_ = nullptr;
    for (std::size_t side = 0; side < 2; ++side) {
        tasks.end(now_.turns[side]);
        tasks.end(now_.figures[side]);
        now_.turns[side] = now_.figures[side] = engine::TaskId::none;
    }
    course_ = nullptr;
    turns_ = {};
    tasks.end(std::exchange(now_.pilot, engine::TaskId::none));
    pilot_ = second_pilot_ = nullptr;
    tasks.end(now_.boxes);
    tasks.end(now_.movement);
    boxes_ = nullptr;
    movement_ = nullptr;
    tasks.end(now_.camera);
    camera_ = nullptr;
    tasks.end(now_.effects);
    effects_ = nullptr;
    tasks.end(now_.task);
    constexpr int first_of_fight = 0x1000;
    constexpr int behind_fight = 0x2000;
    tasks.end_all(first_of_fight, behind_fight);
    now_.task = engine::TaskId::none;
}

// --- What the course of the fight tells them

void FightRun::pose(int side, Pose pose) { turn(side).pose(pose); }
bool FightRun::busy(int side) const { return now_.two[static_cast<std::size_t>(side)].is_busy; }

void FightRun::begin() {
    for (const int side : {0, 1}) turn(side).fight();
    pilot_->start();
    if (second_pilot_ != nullptr) second_pilot_->start();
}

void FightRun::win(int side) { turn(side).win(); }

void FightRun::lose(int side) {
    turn(side).lose();
    // When the first of two opponents in a row is beaten, the original writes through a pointer that was never set and hits the switch between its two
    // line tables. The next blank then takes the first one, whichever was in use, as in the original
    if (now_.setup.kind == FightKind::story_series && side == 1) parts_.graphics.prepared().lines.current = 1;
}

void FightRun::revive(int side) { ++now_.two[static_cast<std::size_t>(side)].health; }

void FightRun::end_series() {
    turn(0).end_series(true);
    turn(1).end_series(false);
}

void FightRun::stop_hits() { boxes_->stop_hits(); }

void FightRun::stand_still() {
    for (const int side : {0, 1}) turn(side).stand_still();
    boxes_->stand_still();
    movement_->stand_still();
}

void FightRun::go_on() {
    for (const int side : {0, 1}) turn(side).go_on();
    boxes_->go_on();
    movement_->go_on();
}

void FightRun::begin_pause() {
    parts_.now.paused = true;
}

void FightRun::end_pause() {
    if (!parts_.now.paused) return;
    parts_.now.paused = false;
}

// --- What they see of each other

FighterSight FightRun::fighter(int side) const {
    const Fighter& one = now_.two.at(static_cast<std::size_t>(side));
    return {.character = one.character,
            .x = one.x,
            .y = one.y,
            .looks_right = one.looks_right,
            .in_air = one.in_air,
            .weight = one.weight,
            .shake = one.shake,
            .shake_left = one.shake_left,
            .look = one.colours,
            .health = one.health,
            .guard = one.guard,
            .energy = one.energy,
            .energy_cells = one.energy_cells,
            .charge = one.charge,
            .energy_flashes = one.flash != 0,
            .guards_blow = one.has(found::guards),
            .turns_blow_away = one.has(found::breaks_guard),
            .is_hit = one.has(box::throws_down | box::throws_up),
            .is_thrown_up = one.has(box::throws_up),
            .is_hit_in_air = one.has(box::throws_from_above),
            .lies_down = one.state == act::lie,
            .age = one.age};
}

bool FightRun::stopped() const { return now_.moment.stands_still; }
int FightRun::slowness() const { return now_.moment.slowness; }
int FightRun::hits(int side) const { return now_.moment.hits.at(static_cast<std::size_t>(side)); }
bool FightRun::pause_is_wanted() const { return parts_.now.pause_is_wanted; }
bool FightRun::paused() const { return parts_.now.pause_goes_on; }

}  // namespace game
