#include "Game/Screens/RunningScreens.hpp"

#include "Game/Fight/Fight.hpp"
#include "Game/Opening/Opening.hpp"
#include "Game/Parts.hpp"
#include "Game/Screens/TimedFade.hpp"
#include "Game/Screens/TurnOrder.hpp"
#include "Game/SmallGames/CatchKorin.hpp"
#include "Game/SmallGames/RockCrushing.hpp"
#include "Game/Talks/Talk.hpp"
#include "Game/Things/Thing.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

template <class... Kinds>
bool is_one_of(const Screen& screen) {
    return ((dynamic_cast<const Kinds*>(&screen) != nullptr) || ...);
}

// What the opening fades goes on before everything else of it
constexpr int turn_of_fade_in_opening = 0x180;

}  // namespace

engine::TaskId RunningScreens::add(std::shared_ptr<Screen> screen, std::shared_ptr<int> running, int turn) {
    const engine::TaskId task = parts_.tasks.add(*this, turn, turn_of(*screen).in_pause);
    if (task == engine::TaskId::none) return task;
    if (running != nullptr) ++*running;
    all_[task] = {std::move(screen), std::move(running), ++last_number_};
    return task;
}

engine::TaskId RunningScreens::start(std::unique_ptr<Screen> made, std::shared_ptr<int> running) {
    const std::shared_ptr<Screen> screen{std::move(made)};
    const auto opener = all_.find(parts_.tasks.current());
    const bool is_in_opening = opener != all_.end() && is_one_of<Opening>(*opener->second.screen);
    const int turn = is_in_opening && is_one_of<TimedFade>(*screen) ? turn_of_fade_in_opening : turn_of(*screen).number;
    const engine::TaskId task = add(screen, std::move(running), turn);
    if (task != engine::TaskId::none) screen->begin();
    return task;
}

engine::TaskId RunningScreens::add(std::shared_ptr<Thing> thing) {
    const int turn = turn_of(*thing).number;
    return add(std::shared_ptr<Screen>(std::move(thing)), nullptr, turn);
}

void RunningScreens::step(engine::TaskId task) {
    Running now = all_.at(task);
    const bool goes_on = now.screen->step(parts_.input());
    if (goes_on || number_of(task) != now.number) return;  // it may have ended everything
    if (now.count != nullptr) --*now.count;
    now.screen.reset();  // what runs beside it has to end before it does
    parts_.tasks.end(task);
    if (const auto next = std::exchange(what_follows_, nullptr)) next();
}

void RunningScreens::end(engine::TaskId task) {
    const auto found = all_.find(task);
    if (found == all_.end()) return;
    std::shared_ptr<Screen> screen = found->second.screen;
    if (auto* const thing = dynamic_cast<Thing*>(screen.get()); thing != nullptr) {
        thing->leave();
        parts_.things.has_ended(*thing);
    }
    if (auto* const talk = dynamic_cast<Talk*>(screen.get()); talk != nullptr) talk->leave();
    all_.erase(found);
    screen.reset();  // while the level is still in use
    parts_.status.task_has_ended(task);
}

void RunningScreens::end_all(First first) {
    const auto found = all_.find(parts_.tasks.current());
    if (found != all_.end() && found->second.count != nullptr) --*found->second.count;
    if (first == First::caller) parts_.tasks.end(parts_.tasks.current());
    parts_.tasks.end_all(0, engine::TaskList::last_turn);
    parts_.graphics.forget_waiting_maps();
    parts_.graphics.forget_waiting_tiles();
}

void RunningScreens::forget_all() {
    {
        std::map<engine::TaskId, Running> old;
        std::swap(old, all_);
    }
    parts_.things.forget_all();
}

int RunningScreens::number_of(engine::TaskId task) const {
    const auto found = all_.find(task);
    return found == all_.end() ? 0 : found->second.number;
}

bool RunningScreens::maps_wait() const {
    const auto found = all_.find(parts_.tasks.current());
    return found != all_.end() && turn_of(*found->second.screen).maps_wait;
}

bool RunningScreens::is_played() const {
    return std::ranges::any_of(all_, [](const auto& one) { return is_one_of<LevelStepEnd, Fight, CatchKorin, RockCrushing>(*one.second.screen); });
}

}  // namespace game
