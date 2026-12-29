#include "Game/Player/Moves/MovePlan.hpp"

#include "Game/Things/Hits.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>
#include <string_view>
#include <utility>

namespace game {
namespace {

using engine::Json;

const Json* part(const Json& one, std::string_view name) {
    const Json* const found = one.find(name);
    return found == nullptr || found->empty() ? nullptr : found;
}
int number(const Json& one, std::string_view name, int otherwise = 0) {
    const Json* const found = part(one, name);
    return found == nullptr ? otherwise : found->whole();
}
bool yes(const Json& one, std::string_view name, bool otherwise = false) {
    const Json* const found = part(one, name);
    return found == nullptr ? otherwise : found->yes();
}
std::string text(const Json& one, std::string_view name) {
    const Json* const found = part(one, name);
    return found == nullptr ? std::string{} : found->text();
}
std::optional<bool> perhaps(const Json& one, std::string_view name) {
    const Json* const found = part(one, name);
    return found == nullptr ? std::nullopt : std::optional{found->yes()};
}
std::optional<int> element(const Json& one, std::string_view name, std::size_t at) {
    const Json* const found = part(one, name);
    if (found == nullptr || at >= found->list().size() || found->list()[at].empty()) return std::nullopt;
    return found->list()[at].whole();
}

template <std::size_t count>
std::size_t place_in(const std::array<std::string_view, count>& names, std::string_view name) {
    const auto found = std::ranges::find(names, name);
    if (found == names.end()) std::abort();
    return static_cast<std::size_t>(found - names.begin());
}

std::uint32_t bits_of(const Json& one, std::string_view name) {
    constexpr std::array<std::pair<std::string_view, std::uint32_t>, 5> known{{{"hard", strikes::hard}, {"flings_at_others", strikes::flings_at_others}, {"sends_missiles_back", strikes::sends_missiles_back},
                                                                               {"shakes_level", strikes::shakes_level}, {"stops_shortly", Touchable::stops_shortly}}};
    std::uint32_t result = 0;
    if (const Json* const list = part(one, name))
        for (const Json& bit : list->list()) result |= std::ranges::find(known, std::string_view{bit.text()}, &std::pair<std::string_view, std::uint32_t>::first)->second;
    return result;
}

MovePlan::Keeps keeps_of(const Json& one, std::string_view name, MovePlan::Keeps otherwise) {
    constexpr std::array<std::string_view, 4> names{"goes_on", "begins", "ends", "unless_on_cloud"};
    const std::string wanted = text(one, name);
    return wanted.empty() ? otherwise : static_cast<MovePlan::Keeps>(place_in(names, wanted));
}

MovePlan::Changes changes_of(const Json& one) {
    MovePlan::Changes changes;
    changes.runs = perhaps(one, "runs");
    changes.from_blow = number(one, "from");
    changes.half = yes(one, "half");
    changes.half_push = yes(one, "half_push");
    changes.power = number(one, "power");
    if (part(one, "power_is") != nullptr) changes.power_is = number(one, "power_is");
    changes.push_x_is = element(one, "push_is", 0);
    changes.push_y_is = element(one, "push_is", 1);
    changes.push_x = element(one, "push", 0).value_or(0);
    changes.push_y = element(one, "push", 1).value_or(0);
    changes.adds = bits_of(one, "adds");
    changes.without = bits_of(one, "without");
    return changes;
}

std::uint16_t key_of(std::string_view name) {
    constexpr std::array<std::string_view, 5> names{"", "up", "down", "sideways", "wave"};
    constexpr std::array<std::uint16_t, 5> keys{0, 0x40, 0x80, 0x30, 0x100};
    return keys.at(place_in(names, name));
}

}  // namespace

MovePlan::MovePlan(std::string name_, const Json& one)
    : name(std::move(name_)),
      kind(one["kind"].text()),
      goes_on_as(text(one, "as_")),
      look(one["look"].whole()),
      turns(yes(one, "turns", true)),
      dash(keeps_of(one, "dash", Keeps::goes_on)),
      falls(keeps_of(one, "falls", Keeps::goes_on)),
      floats(keeps_of(one, "floats", Keeps::unless_on_cloud)),
      ends_box(text(one, "box") == "ends"),
      least_speed(number(one, "at_least")),
      notes_air(yes(one, "notes_air")),
      shows(yes(one, "shows")),
      is_safe(yes(one, "safe")),
      sends(yes(one, "sends")),
      takes_charge(yes(one, "takes_charge")),
      costs(number(one, "costs")),
      flash(number(one, "flash")),
      in_air(yes(one, "in_air")),
      brakes_fast(text(one, "brakes") == "fast" || part(one, "brakes_from") != nullptr),
      brakes_from(number(one, "brakes_from")),
      dash_ends(yes(one, "dash_ends")),
      waits_for_box(text(one, "ready") == "box"),
      notes_box(yes(one, "notes_box")),
      no_strike_with(PlayerSheet::ability(text(one, "no_strike_with"))),
      strikes_first_only(yes(one, "strikes_first_only")),
      looks(1),
      more(one) {
    if (const std::string how = text(one, "animation"); !how.empty()) {
        constexpr std::array<std::string_view, 4> names{"again", "goes_on", "from_start", "age"};
        animation = static_cast<Animation>(place_in(names, how));
    }
    if (const Json* const falls_by = part(one, "gravity")) {
        usual_gravity = falls_by->is_text();
        if (!usual_gravity) {
            gravity = element(one, "gravity", 0);
            fastest_fall = element(one, "gravity", 1);
        }
    }
    if (part(one, "fastest_fall") != nullptr) fastest_fall = number(one, "fastest_fall");
    if (const Json* const how = part(one, "rise")) {
        if (how->is_text()) {
            constexpr std::array<std::string_view, 5> names{"goes_on", "halved", "halved_less", "limited", "limited_and_stands"};
            rise = static_cast<Rise>(place_in(names, how->text()));
        } else {
            rise = Rise::set;
            speed_x = element(one, "rise", 0);
            speed_y = element(one, "rise", 1);
        }
    }
    if (const Json* const blow = part(one, "strike")) {
        strike = Strike{.number = (*blow)["number"].whole(), .by_setting = yes(*blow, "by_setting"), .changes = changes_of(*blow), .then = {}};
        if (const Json* const then = part(*blow, "then"))
            for (const Json& change : then->list()) strike->then.push_back(changes_of(change));
    }
    if (const Json* const list = part(one, "sounds"))
        for (const Json& sound : list->list()) sounds.push_back(sound.whole());
    if (const Json* const how = part(one, "cries")) {
        constexpr std::array<std::string_view, 4> names{"never", "when_running", "with_light_blows", "always"};
        cries = {.one_time_in = how->list().at(0).whole(), .who = static_cast<PlayerSheet::Cries>(place_in(names, how->list().at(1).text())), .special = how->list().size() > 2};
    }
    if (const std::string where = text(one, "counts"); !where.empty()) {
        constexpr std::array<std::string_view, 6> names{"nowhere", "on_ground", "in_air", "by_place", "everywhere", "once_in_air"};
        counts = static_cast<Counts>(place_in(names, where));
    }
    if (part(one, "paces") != nullptr) {
        const int usual = element(one, "paces", 0).value_or(16);
        paces = {usual, element(one, "paces", 1).value_or(usual), element(one, "paces", 2).value_or(usual)};
    }
    if (const Json* const list = part(one, "next"))
        for (const Json& then : list->list()) next.push_back(static_cast<Next>(place_in(std::array<std::string_view, 3>{"strike", "jump", "wave"}, then.text())));
    if (const Json* const list = part(one, "pushes"))
        for (const Json& push : list->list())
            pushes.push_back({.from = push["from"].whole(), .to = push["to"].whole(), .speed = push["speed"].whole(), .runs = perhaps(push, "runs"), .from_blow = number(push, "from_blow"), .only = yes(push, "only")});
    if (const Json* const how = part(one, "shock")) shock = {.stop = how->list().at(0).whole(), .shake = how->list().at(1).whole(), .first = yes(one, "shock_first")};
    if (const Json* const count = part(one, "looks"); count != nullptr && count->is_number()) looks = count->whole();
}

Answer::Answer(const Json& one)
    : move(one["do"].text()),
      held(key_of(text(one, "held"))),
      doing(text(one, "doing")),
      energy(number(one, "energy")),
      needs(PlayerSheet::ability(text(one, "needs"))),
      runs(yes(one, "runs")),
      can_catch(yes(one, "can_catch")),
      charges(yes(one, "charges")),
      is_odd(yes(one, "odd")),
      not_in_small_games(yes(one, "not_in_small_games")) {
    if (const std::string which = text(one, "button"); !which.empty()) button = static_cast<Button>(place_in(std::array<std::string_view, 3>{"strike", "guard", "jump"}, which));
    if (const std::string place = text(one, "where"); !place.empty()) where = static_cast<Where>(place_in(std::array<std::string_view, 4>{"anywhere", "ground", "air", "falling"}, place));
    if (const Json* const others = part(one, "not_doing")) {
        if (others->is_text())
            not_doing.push_back(others->text());
        else
            for (const Json& other : others->list()) not_doing.push_back(other.text());
    }
    const auto range = [&](std::string_view name) -> std::optional<Range> {
        const Json* const found = part(one, name);
        return found == nullptr ? std::nullopt : std::optional{Range{found->list().at(0).whole(), found->list().at(1).whole()}};
    };
    blows = range("blows");
    blows_on_ground = range("blows_on_ground");
    blows_in_air = range("blows_in_air");
    if (part(one, "counts_as") != nullptr) counts_as = number(one, "counts_as");
}

}  // namespace game
