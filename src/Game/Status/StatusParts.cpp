#include "Game/Status/StatusParts.hpp"

#include "Engine/Assets/Formats/Json.hpp"
#include "Game/Parts.hpp"
#include "Game/Things/PlacedThing.hpp"

namespace game {
namespace {

constexpr int background = 0;

// The counter has 16 bits
int half(int number) { return static_cast<std::int16_t>(number); }

}  // namespace

template <class Kind>
void StatusParts::Current<Kind>::start(Parts& parts, std::unique_ptr<Kind> made) {
    screen = made.get();
    task = parts.screens.start(std::move(made));
    number = parts.screens.number_of(task);
}

template <class Kind>
Kind* StatusParts::Current<Kind>::get(const Parts& parts) const {
    return screen != nullptr && number != 0 && parts.screens.number_of(task) == number ? screen : nullptr;
}

void StatusParts::create() {
    task_ = engine::TaskId::none;
    bars_ = {};
    engine::Display& display = parts_.graphics.display();
    display.show_background(background, true);
    display.place(background, {.tiles = 2, .map = 28, .priority = 0});
    if (auto numbers = parts_.small_games.make_numbers()) {
        of_small_game_.start(parts_, std::move(numbers));
        task_ = of_small_game_.task;
    } else {
        of_level_.start(parts_, std::make_unique<StatusDisplay>(parts_.tools, course_, bars_));
        task_ = of_level_.task;
    }
}

void StatusParts::create_points() { points_.start(parts_, std::make_unique<RisingPoints>(parts_.tools, course_, parts_.world)); }

void StatusParts::remove() {
    if (task_ == engine::TaskId::none) return;
    parts_.graphics.display().fill_map(background, 0, 0, 32, 32, 0);
    parts_.tasks.end(task_);
}

void StatusParts::forget() { task_ = engine::TaskId::none; }

void StatusParts::task_has_ended(engine::TaskId task) {
    if (task_ == task) task_ = engine::TaskId::none;
    std::erase_if(tasks_of_bars_, [&](const auto& bar) { return bar.second == task; });
}


Signs* StatusParts::signs() const {
    if (auto* const display = of_level_.get(parts_)) return &display->signs();
    if (auto* const display = of_small_game_.get(parts_)) return &display->signs();
    return nullptr;
}

void StatusParts::draw_part(LevelCourse::Part part) {
    if (auto* const display = of_level_.get(parts_)) display->draw_part(part);
}

void StatusParts::draw() {
    if (auto* const numbers = of_small_game_.get(parts_); numbers != nullptr && !course_.paused()) numbers->draw_again();
    if (auto* const display = of_level_.get(parts_)) display->draw_again();
}

void StatusParts::draw_later() {
    parts_.graphics.later().add([this] { draw(); });
}

void StatusParts::load_colours() {
    // Together with the drawing: until then the pause menu is seen with these colours
    parts_.graphics.later().add([this] {
        if (auto* const shown = signs()) shown->load_colours(engine::Palettes::When::now);
    });
}

void StatusParts::load_sprites() {
    if (auto* const display = of_level_.get(parts_)) display->load_sprites();
}

void StatusParts::show_new_face() {
    auto* const display = of_level_.get(parts_);
    if (display == nullptr) return;
    display->load_face();
    display->draw_part(LevelCourse::Part::face);
}

void StatusParts::show_boss(const PlacedState& boss) {
    const int kind = parts_.things.place(boss.entry).kind;
    const engine::Json table = parts_.assets.table("status");
    const auto& scales = table["boss_scales"].list().at(static_cast<std::size_t>(kind - static_cast<int>(PlacedKind::first_boss))).list();
    const int scale = scales.at(static_cast<std::size_t>(course_.difficulty())).whole();
    auto made = std::make_unique<BossBar>(parts_.tools, course_, bars_, static_cast<LevelCourse::Somebody>(parts_.things.name_of(boss)), scale);
    const BossBar* const bar = made.get();
    tasks_of_bars_[bar] = parts_.screens.start(std::move(made));
}

void StatusParts::count_hits(const PlacedState& enemy) {
    if (auto* const display = of_level_.get(parts_)) display->count_hits(static_cast<LevelCourse::Somebody>(parts_.things.name_of(enemy)), enemy.hits);
}

void StatusParts::show_sign(StatusSign sign) {
    auto* const display = of_level_.get(parts_);
    if (display == nullptr) return;
    switch (sign) {
    case StatusSign::alert: return display->start_alert();
    case StatusSign::go_left: return display->show_the_way(true);
    case StatusSign::go_right: return display->show_the_way(false);
    case StatusSign::clear: return display->say_clear();
    }
}

void StatusParts::shine_energy() {
    if (auto* const display = of_level_.get(parts_)) display->shine_energy();
}

bool StatusParts::shows_hits() const {
    auto* const display = of_level_.get(parts_);
    return display != nullptr && display->signs().shows(Sign::hits);
}

void StatusParts::show_hit(const ThingState& thing, Body::Pair from, int health, bool short_time) {
    if (auto* const shown = points_.get(parts_)) shown->show_hit(thing.place, half(from.x), half(from.y), half(health), short_time, thing.kind == ThingState::Kind::player);
}

void StatusParts::show_won(const ThingState& thing, Body::Pair from, int points, bool in_front) {
    if (auto* const shown = points_.get(parts_)) shown->show_won(thing.place, thing.ahead(half(from.x)), half(from.y), half(points), in_front);
}

// --- What it shows

int StatusParts::RunningCourse::steps() const { return static_cast<int>(parts_.played.state.age()); }
int StatusParts::RunningCourse::difficulty() const { return parts_.played.state.difficulty; }
bool StatusParts::RunningCourse::in_story() const { return parts_.played.state.mode.story; }
bool StatusParts::RunningCourse::is_small_fry() const { return parts_.played.state.mode.small_fry; }

bool StatusParts::RunningCourse::gives_lives() const {
    const LevelState::Mode& mode = parts_.played.state.mode;
    return !mode.catch_korin && !mode.rock_crushing && !mode.boss_parade && !mode.small_fry;
}

bool StatusParts::RunningCourse::has_music() const { return !parts_.played.state.mode.no_music; }
bool StatusParts::RunningCourse::has_effects() const { return !parts_.played.state.mode.no_effects; }
bool StatusParts::RunningCourse::stands_still() const { return parts_.played.state.flags.most_stop || parts_.played.state.flags.everybody_stops; }
bool StatusParts::RunningCourse::shows_nothing() const { return parts_.played.state.flags.shows_nothing; }
bool StatusParts::RunningCourse::paused() const { return parts_.now.paused; }
bool StatusParts::RunningCourse::was_introduced() const { return parts_.played.state.flags.introduced; }

void StatusParts::RunningCourse::begin_introduction() {
    LevelState::Flags& flags = parts_.level_state().flags;
    flags.introduced = flags.nobody_moves = flags.stop_most = true;
}

void StatusParts::RunningCourse::keep_waiting() { parts_.level_state().flags.stop_most = true; }

void StatusParts::RunningCourse::end_introduction() {
    LevelState::Flags& flags = parts_.level_state().flags;
    flags.nobody_moves = flags.stop_most = false;
}

bool StatusParts::RunningCourse::has_clock() const { return parts_.played.state.flags.has_clock; }
int StatusParts::RunningCourse::seconds() const { return parts_.played.state.seconds; }

bool StatusParts::RunningCourse::clock_ends_it() const {
    const LevelState::Mode& mode = parts_.played.state.mode;
    return (!mode.boss_parade && !mode.small_fry) || mode.on_the_clock;
}

void StatusParts::RunningCourse::time_is_up() {
    parts_.world.flash();
    parts_.player_state().more().has_no_buttons = true;
    parts_.player_state().health = 0;
    parts_.player.player().start(Act::thrown);
}

LevelCourse::Player StatusParts::RunningCourse::player() const {
    const PlayerState& he = parts_.played.player;
    return {.health = he.health,
            .energy = he.energy,
            .cells = he.cells,
            .charging = he.charging,
            .points = static_cast<std::uint32_t>(he.points),
            .character = he.character,
            .song = he.song};
}

LevelCourse::Condition StatusParts::RunningCourse::condition(Somebody who) const {
    if (who == nobody) return {};
    const PlacedState& one = parts_.things.placed(ThingName{who});
    return {.health = one.health, .hits = one.hits, .gone = one.flags.gone};
}

void StatusParts::RunningCourse::draw_in_blank(Part part) {
    parts_.graphics.later().add([this, part] { parts_.status.draw_part(part); });
}

}  // namespace game
