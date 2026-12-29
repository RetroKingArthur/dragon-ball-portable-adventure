#include "Game/Things/ThingStore.hpp"

#include "Game/Parts.hpp"
#include "Game/Things/PlacedThing.hpp"
#include "Game/Things/ThingKinds.hpp"

#include <stdexcept>

namespace game {
namespace {

constexpr std::uint32_t first_made = 1;

// A level's list has no room for larger numbers
ThingPlace as_in_a_list(const ThingPlace& what) {
    const auto byte = [](int value) { return static_cast<std::uint8_t>(value); };
    const auto half = [](int value) { return static_cast<std::int16_t>(value); };
    ThingPlace place = what;
    place.id = 0xff;
    place.kind = static_cast<std::uint16_t>(what.kind);
    place.list = ThingPlace::no_list;
    place.variant = byte(what.variant);
    place.level = byte(what.level);
    place.colour = byte(what.colour);
    place.start_x = half(what.start_x);
    place.area = {half(what.area.x), half(what.area.y), static_cast<std::uint16_t>(what.area.width), static_cast<std::uint16_t>(what.area.height)};
    place.find = {};
    return place;
}

}  // namespace

void ThingStore::forget_all() {
    all_.clear();
    names_.clear();
}

// Names that were not used for long, so that nobody takes something new for something old
ThingName ThingStore::new_name() {
    constexpr std::uint32_t names = 1024;
    const auto is_used = [this](ThingName name) {
        const auto found = all_.find(name);
        return found != all_.end() && found->second.thing != nullptr;
    };
    do last_name_ = last_name_ % names + 1;
    while (is_used(ThingName{last_name_}));
    return ThingName{last_name_};
}

ThingName ThingStore::start(std::unique_ptr<Thing> made, std::uint32_t entry) {
    const std::shared_ptr<Thing> thing{std::move(made)};
    const engine::TaskId task = parts_.screens.add(thing);
    if (task == engine::TaskId::none) return ThingName::nobody;
    const ThingName name = new_name();
    const auto [found, is_new] = all_.try_emplace(name);
    Stored& stored = found->second;
    if (is_new) names_[&stored.state] = name;
    stored.thing = thing.get();
    stored.is_placed = dynamic_cast<const PlacedThing*>(thing.get()) != nullptr;
    stored.number = ++last_number_;
    if (stored.is_placed) {
        PlacedThing::clear(stored.state);
        stored.state.entry = entry;
    } else {
        Thing::clear(stored.state);
    }
    stored.state.keep_in(parts_.world.space_for(stored.state));
    thing->give(stored.state);
    if (thing->enter()) return name;
    parts_.tasks.end(task);
    return ThingName::nobody;
}

void ThingStore::has_ended(const Thing& thing) {
    const ThingName name = name_of(thing.state());
    all_.at(name).thing = nullptr;
}

PlacedState& ThingStore::placed(ThingName name) {
    const auto [found, is_new] = all_.try_emplace(name);
    Stored& stored = found->second;
    if (is_new) names_[&stored.state] = name;
    return stored.state;
}

ThingState& ThingStore::at(ThingName name) {
    if (name == name_of_player()) return parts_.player_state();
    return placed(name);
}

ThingName ThingStore::name_of(const ThingState& thing) const { return &thing == &parts_.played.player ? name_of_player() : names_.at(&thing); }

Thing* ThingStore::running(ThingName name) const {
    const auto found = all_.find(name);
    return found == all_.end() ? nullptr : found->second.thing;
}

// Entries are numbers: first those that were made while the game runs, then those in the lists of the levels, others for each map
std::uint32_t ThingStore::entry_in_level(int number) const {
    constexpr std::uint32_t most_in_level = 0x10000;
    return static_cast<std::uint32_t>(parts_.level.level().map().number() + 1) * most_in_level + static_cast<std::uint32_t>(number);
}

std::optional<std::size_t> ThingStore::number_of_made(std::uint32_t entry) const {
    return entry >= first_made && entry - first_made < most_made ? std::optional<std::size_t>(entry - first_made) : std::nullopt;
}

ThingPlace ThingStore::place(std::uint32_t entry) const {
    const auto& in_level = parts_.level.level().map().things();
    const std::uint32_t first = entry_in_level(0);
    if (first != 0 && entry >= first && entry - first < in_level.size()) return in_level[entry - first];
    if (const auto number = number_of_made(entry); number) return made_[*number];
    throw std::logic_error("level: this thing has no place");
}

ThingName ThingStore::make(const ThingPlace& what) {
    for (std::size_t number = 0; number < most_made; ++number) {
        std::uint32_t& taken = taken_[number / 32];
        const std::uint32_t bit = 1u << number % 32;
        if ((taken & bit) != 0) continue;
        taken |= bit;
        made_[number] = as_in_a_list(what);
        return start(make_placed_thing(parts_.world, made_[number]), first_made + static_cast<std::uint32_t>(number));
    }
    return ThingName::nobody;
}

void ThingStore::give_place_back(std::uint32_t entry) {
    if (const auto number = number_of_made(entry); number) taken_[*number / 32] &= ~(1u << *number % 32);
}

}  // namespace game
