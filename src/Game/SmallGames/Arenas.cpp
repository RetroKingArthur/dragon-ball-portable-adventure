#include "Game/SmallGames/Arenas.hpp"

#include "Game/Parts.hpp"
#include "Game/SmallGames/CatchKorin.hpp"
#include "Game/SmallGames/RockCrushing.hpp"
#include "Game/Things/PlacedThing.hpp"

namespace game {

template <class Base>
void Arenas::InLevel<Base>::set_mode(bool on) {
    LevelState::Mode& mode = parts_.level_state().mode;
    if (kind_ == SmallGameKind::catch_korin)
        mode.catch_korin = on;
    else
        mode.rock_crushing = on;
}

template <class Base>
void Arenas::InLevel<Base>::open() {
    constexpr int left = 0x4600;
    constexpr int floor = 0xe000;
    set_mode(true);
    parts_.player_state().level = static_cast<std::int16_t>(level_);
    parts_.level.begin();
    parts_.player_state().place = {left, floor};
}

template <class Base>
void Arenas::InLevel<Base>::close() {
    task = engine::TaskId::none;
    set_mode(false);
}

template <class Base>
bool Arenas::InLevel<Base>::loading() const { return parts_.level.level().loading(); }
template <class Base>
bool Arenas::InLevel<Base>::counting_in() const { return parts_.played.state.flags.stop_most; }
template <class Base>
void Arenas::InLevel<Base>::set_counting_in(bool on) { parts_.level_state().flags.stop_most = on; }
template <class Base>
void Arenas::InLevel<Base>::free_level() { parts_.level.close(); }
template <class Base>
int Arenas::InLevel<Base>::steps() const { return static_cast<int>(parts_.played.state.age()); }
template <class Base>
int Arenas::InLevel<Base>::camera_x() const { return parts_.level.level().camera().x(); }
template <class Base>
int Arenas::InLevel<Base>::camera_y() const { return parts_.level.level().camera().y(); }

template <class Base>
void Arenas::InLevel<Base>::hold_sky() {
    constexpr std::uint32_t still = 0x440;
    if (!parts_.level.level().opening()) parts_.level.level().set_switches(still);
}

template <class Base>
int Arenas::InLevel<Base>::sky_x() const { return parts_.level.level().scroll(Layer::back).x; }
template <class Base>
void Arenas::InLevel<Base>::scroll_sky(int x, int y) { parts_.level.level().scroll(Layer::back) = {static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)}; }
template <class Base>
void Arenas::InLevel<Base>::stop_player() { parts_.player_state().more().has_no_buttons = true; }
template <class Base>
void Arenas::InLevel<Base>::let_nothing_hit_player() { parts_.player_state().flags.no_hits = true; }
template <class Base>
int Arenas::InLevel<Base>::player_order() const { return parts_.played.player.sprite.order / ThingSprite::order_step; }
template <class Base>
void Arenas::InLevel<Base>::set_player_order(int order) { parts_.player_state().sprite.set_order(order); }
template <class Base>
void Arenas::InLevel<Base>::flash() { parts_.world.flash(); }
template <class Base>
void Arenas::InLevel<Base>::remove_numbers() { parts_.status.remove(); }

// --- Korin

std::uint32_t& Arenas::WithKorin::flags() const { return parts_.things.at(korin_).more_flags; }
void Arenas::WithKorin::put_korin(int strength) { korin_ = parts_.things.make({.kind = static_cast<int>(PlacedKind::korin), .level = strength, .x = 140, .y = 224}); }
void Arenas::WithKorin::let_korin_go() { flags() &= ~static_cast<std::uint32_t>(waits); }
bool Arenas::WithKorin::korin_was_caught() const { return (flags() & is_caught) != 0; }

void Arenas::WithKorin::make_korin_stronger() {
    constexpr int most = 5;
    std::uint8_t& level = parts_.things.placed(korin_).level;
    if (level < most) ++level;
}

void Arenas::WithKorin::stop_korin() { flags() |= shall_stop; }
bool Arenas::WithKorin::korin_has_stopped() const { return (flags() & has_stopped) != 0; }

// --- Rocks

RockArena::Thing Arenas::WithRocks::drop_boulder(int x, int y) { return static_cast<Thing>(parts_.things.make({.kind = static_cast<int>(PlacedKind::boulder), .x = x, .y = y})); }

void Arenas::WithRocks::drop_stone(int x, int y, bool is_faster) {
    constexpr int order = 19;
    set_order(static_cast<Thing>(parts_.things.make({.kind = static_cast<int>(PlacedKind::stone), .level = is_faster ? 1 : 0, .x = x, .y = y})), order);
}

bool Arenas::WithRocks::has_gone(Thing boulder) const { return parts_.things.at(ThingName{boulder}).flags.gone; }
void Arenas::WithRocks::set_order(Thing boulder, int order) { parts_.things.at(ThingName{boulder}).sprite.set_order(order); }

// ---

void Arenas::start(SmallGameKind kind, std::function<void()> next) {
    const bool in_story = parts_.level_state().mode.story;
    parts_.graphics.tiles().clear();
    if (kind == SmallGameKind::catch_korin) {
        auto made = std::make_unique<CatchKorin>(parts_.tools, korin_, in_story, std::move(next));
        catch_korin_ = made.get();
        korin_.task = parts_.screens.start(std::move(made));
    } else {
        auto made = std::make_unique<RockCrushing>(parts_.tools, rocks_, in_story, std::move(next));
        rock_crushing_ = made.get();
        rocks_.task = parts_.screens.start(std::move(made));
    }
}

std::unique_ptr<NumberDisplay> Arenas::make_numbers() {
    if (const CatchKorin* const running = catch_korin()) return std::make_unique<NumberDisplay>(parts_.tools, korin_, *running);
    if (const RockCrushing* const running = rock_crushing()) return std::make_unique<NumberDisplay>(parts_.tools, rocks_, *running);
    return nullptr;
}

CatchKorin* Arenas::catch_korin() const { return parts_.played.state.mode.catch_korin ? catch_korin_ : nullptr; }
RockCrushing* Arenas::rock_crushing() const { return parts_.played.state.mode.rock_crushing ? rock_crushing_ : nullptr; }

}  // namespace game
