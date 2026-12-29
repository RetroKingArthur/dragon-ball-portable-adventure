#include "Game/Things/Contacts.hpp"

#include "Game/Parts.hpp"
#include "Game/Things/Thing.hpp"

#include <cstdlib>
#include <utility>

namespace game {

Contacts::Contacts(Parts& parts) : parts_(parts), ground_(parts.level.level().map()) {}

void Contacts::begin() {
    forget_hits();
    nearest_enemy_ = ThingName::nobody;
    solids_.clear();
    next_solids_.clear();
}

void Contacts::settle() {
    hits_.check();
    forget_hits();
    if (nearest_enemy_ != ThingName::nobody && parts_.things.at(nearest_enemy_).flags.gone) nearest_enemy_ = ThingName::nobody;
    solids_ = std::exchange(next_solids_, {});
}

void Contacts::forget_hits() {
    hits_.clear();
    in_hits_.clear();
    nearest_distance_ = 0x7fffffff;
}

void Contacts::forget_nearest() {
    nearest_enemy_ = ThingName::nobody;
    nearest_distance_ = 0;
}

template <class Counts>
std::vector<Area> Contacts::solids(Counts counts) const {
    std::vector<Area> found;
    for (const ThingName solid : solids_)
        if (counts(solid)) found.push_back(parts_.things.at(solid).body().area());
    return found;
}

Ground& Contacts::around(const ThingState& thing) {
    const ThingName name = parts_.things.name_of(thing);
    ground_.look_around(thing.body(), thing.flags.passes_things ? std::vector<Area>{} : solids([&](ThingName solid) {
        return solid != name && parts_.things.at(solid).owner != name && thing.owner != solid;
    }));
    return ground_;
}

Ground& Contacts::around(const Body& body, ThingName maker) {
    ground_.look_around(body, solids([&](ThingName solid) { return solid != maker; }));
    return ground_;
}

void Contacts::add_solid(const ThingState& thing) {
    if (next_solids_.size() < most_solids) next_solids_.push_back(parts_.things.name_of(thing));
}

void Contacts::add_to_hits(const ThingState& thing) {
    if (parts_.level_state().flags.shows_nothing) return;
    const ThingName who = parts_.things.name_of(thing);
    Boxes& one = in_hits_.try_emplace(who, parts_, who).first->second;
    if (!one.takes_part() || (!one.box(Touchable::Box::body) && !one.box(Touchable::Box::strike))) return;
    if (thing.flags.can_be_struck) {
        if (thing.kind == ThingState::Kind::placed) {
            const Body::Pair player = parts_.player_state().place;
            const int distance = std::abs(player.x - thing.place.x) + std::abs(player.y - thing.place.y);
            if (distance < nearest_distance_) {
                nearest_distance_ = distance;
                nearest_enemy_ = who;
            }
        }
        hits_.add_target(one);
    }
    if (thing.flags.strikes) hits_.add_striker(one);
}

ThingState& Contacts::Boxes::thing() const { return parts_.things.at(name_); }

std::optional<Area> Contacts::Boxes::box(Box box) const {
    const auto which = static_cast<ThingState::Box>(box);
    if (thing().sprite.boxes[which].kind == engine::SpriteBox::none) return std::nullopt;
    return thing().picture_box(which);
}

Touchable::Power Contacts::Boxes::power(Box box) const {
    const auto which = static_cast<std::size_t>(box);
    return {thing().does[which], thing().nothing_from[which]};
}

void Contacts::Boxes::finish_check() {
    if (!thing().flags.strikes_now) return;
    thing().flags.has_struck = true;
    thing().flags.strikes_now = false;
}

void Contacts::Boxes::touched_by(Touchable& other) {
    const ThingName by = static_cast<Boxes&>(other).name_;
    if (name_ == parts_.things.name_of_player())
        parts_.player.player().hit_by(parts_.things.at(by));
    else if (Thing* const own = parts_.things.running(name_); own != nullptr)
        own->hit_by(parts_.things.at(by));
}

void Contacts::Boxes::stop_shortly() {
    constexpr std::uint8_t steps = 5;
    if (thing().kind == ThingState::Kind::player) static_cast<PlayerState&>(thing()).stops_for = steps;
    if (thing().kind == ThingState::Kind::placed) static_cast<PlacedState&>(thing()).stops_for = steps;
}

}  // namespace game
