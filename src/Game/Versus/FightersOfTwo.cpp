#include "Game/Versus/FightersOfTwo.hpp"

#include "Game/Network/NetworkScreen.hpp"
#include "Game/Network/SharedSteps.hpp"
#include "Game/Versus/FighterCard.hpp"
#include "Game/Versus/FighterChoiceParts.hpp"
#include "Game/Versus/FighterPicture.hpp"
#include "Game/Versus/HealthPanel.hpp"
#include "Game/Versus/VersusScreen.hpp"

namespace game {
namespace {

constexpr int song = 4;
constexpr std::array sides{Side::left, Side::right};

}  // namespace

FightersOfTwo::FightersOfTwo(const ScreenTools& tools)
    : tools_(tools), looks_(read_fighter_looks(tools.assets)), unlocked_(tools.shared.unlocked()), list_(tools, FighterList::Cursors::two_players, unlocked_), fade_(tools.display) {
    contestants_[1].fighter = 1;
}

void FightersOfTwo::begin() {
    constexpr std::uint8_t from_fighter_choice = 2;
    constexpr std::uint8_t two_players = 1;
    constexpr std::int16_t no_story_fight = -1;
    Save& save = tools_.saves.now();
    save.map_reason = from_fighter_choice;
    save.fight.mode = two_players;
    save.fight.story_fight = no_story_fight;
    keep_choice(save.fight, looks_, contestants_, rules_);  // whatever was there before is not the same on both machines
    tools_.display.begin_with_sprites(true);
    tools_.display.clear();
    for (const int background : {2, 3}) tools_.display.scroll(background, 0, 0);
    tools_.display.darken(engine::Display::black);
}

bool FightersOfTwo::step(const Input&) {
    switch (state_) {
    case State::load:
        load();
        break;
    case State::fade_in:
        draw();
        if (!fade_.step()) break;
        show_contestants();
        state_ = State::choose;
        break;
    case State::choose:
        draw();
        react();
        break;
    case State::begin_fade_out:
        fade_.begin_out(engine::Display::Shade::black);
        draw();
        state_ = State::fade_out;
        break;
    case State::fade_out:
        draw();
        if (!fade_.step()) break;
        close();
        state_ = State::leave;
        break;
    case State::leave:
        leave();
        return false;
    }
    return true;
}

void FightersOfTwo::load() {
    constexpr int background_palette = 8;
    switch (loaded_++) {
    case 1:
        tools_.display.clear_pictures();
        list_.load(0);
        tools_.display.scroll(0, 0, 0);
        tools_.display.show_background(0, true);
        tools_.display.place(0, {.tiles = 0, .map = 14, .priority = 2});
        tools_.display.show(tools_.assets.picture("115"), 0, background_palette);
        break;
    case 2:
        list_.load(1);
        fade_.begin_in(engine::Display::Shade::black);
        break;
    case 4: {
        list_.load_colours();
        tools_.sound.start(song);
        FightChoice& fight = tools_.saves.now().fight;
        for (const std::size_t side : {0u, 1u}) fight.options[side] = unlocked_[side].fighters;
        fight.options[2] = unlocked_[0].stages ? 1 : 0;
        state_ = State::fade_in;
        break;
    }
    default:
        break;
    }
}

void FightersOfTwo::show_contestants() {
    const std::uint32_t card_tiles = list_.free_tiles();
    const std::uint32_t picture_tiles = card_tiles + 2 * FighterCard::size;
    panel_tiles_ = picture_tiles + Halo::size;
    for (std::size_t i = 0; i < sides.size(); ++i) {
        cards_[i] = tools_.stage.open(
            std::make_unique<FighterCard>(tools_, looks_, sides[i], contestants_[i], card_tiles + static_cast<std::uint32_t>(i) * FighterCard::size));
        pictures_[i] = tools_.stage.open(std::make_unique<FighterPicture>(tools_, looks_, sides[i], contestants_[i], picture_tiles));
    }
}

void FightersOfTwo::set_choice(std::size_t side, Choice choice) {
    choices_[side] = choice;
    contestants_[side].chooses_health = choice == Choice::health;
}

void FightersOfTwo::leave_to(Goal goal) {
    goal_ = goal;
    state_ = State::begin_fade_out;
}

void FightersOfTwo::react() {
    if (rules_.is_open) return choose_options(menu_buttons(tools_.shared.input(0)));
    for (std::size_t side = 0; side < sides.size() && state_ == State::choose; ++side) react(side, tools_.shared.input(side));
    if (state_ == State::choose && choices_[0] == Choice::finished && choices_[1] == Choice::finished) open_options();
}

void FightersOfTwo::react(std::size_t side, const Input& input) {
    const Actions buttons = menu_buttons(input);
    switch (choices_[side]) {
    case Choice::fighter: choose_fighter(side, input); break;
    case Choice::health: choose_health(side, buttons); break;
    case Choice::finished:
        // As long as the other one has not finished too
        if (!buttons.has(Action::back)) break;
        tools_.sound.start(menu_sound::back);
        set_choice(side, Choice::health);
        break;
    }
}

void FightersOfTwo::choose_fighter(std::size_t side, const Input& input) {
    const Actions buttons = menu_buttons(input);
    if (asks_for_colours(input)) return switch_colours(side);
    if (buttons.has(Action::confirm)) {
        accept_fighter(side);
    } else if (buttons.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        leave_to(Goal::lobby);
    } else {
        const std::size_t before = contestants_[side].fighter;
        contestants_[side].fighter = move_among(list_, tools_.sound, before, buttons, side);
        fix_colours(side, before);
    }
}

// Two of the same keep different colours
void FightersOfTwo::switch_colours(std::size_t side) {
    if (contestants_[0].fighter != contestants_[1].fighter) contestants_[side].other_colours = !contestants_[side].other_colours;
}

// Who comes to a fighter whom the other one has already gets the colours that are left
void FightersOfTwo::fix_colours(std::size_t side, std::size_t fighter_before) {
    Contestant& contestant = contestants_[side];
    if (contestant.fighter == fighter_before) return;
    const Contestant& other = contestants_[1 - side];
    contestant.other_colours = contestant.fighter == other.fighter && !other.other_colours;
}

void FightersOfTwo::accept_fighter(std::size_t side) {
    tools_.sound.start(menu_sound::start);
    set_choice(side, Choice::health);
    health_panels_[side] = tools_.stage.open(std::make_unique<HealthPanel>(tools_, sides[side], contestants_[side], panel_tiles_));
}

void FightersOfTwo::choose_health(std::size_t side, const Actions& buttons) {
    if (buttons.has(Action::confirm)) {
        tools_.sound.start(menu_sound::choose);
        set_choice(side, Choice::finished);
    } else if (buttons.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        set_choice(side, Choice::fighter);
        health_panels_[side].reset();
    } else if (buttons.has(Action::left) || buttons.has(Action::right)) {
        tools_.sound.start(menu_sound::move);
        int& health = contestants_[side].health;
        health = std::clamp(health + (buttons.has(Action::right) ? 1 : -1), 1, HealthPanel::most);
    }
}

void FightersOfTwo::open_options() {
    constexpr std::uint32_t tiles_of_health = 0x1100;
    rules_.is_open = true;
    options_ = tools_.stage.open(
        std::make_unique<FightOptions>(tools_, rules_, unlocked_[0].stages, palette_beside(looks_[contestants_[0].fighter]), panel_tiles_ + tiles_of_health));
}

void FightersOfTwo::choose_options(const Actions& buttons) {
    if (buttons.has(Action::confirm)) {
        tools_.sound.start(menu_sound::start);
        return leave_to(Goal::fight);
    }
    if (buttons.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        rules_.is_open = false;
        for (const std::size_t side : {0u, 1u}) set_choice(side, Choice::health);
        list_.load_colours(palette_beside(looks_[contestants_[0].fighter]));
        return;
    }
    if (buttons.has(Action::up) || buttons.has(Action::down)) {
        tools_.sound.start(menu_sound::move);
        rules_.is_at_time = !rules_.is_at_time;
    }
    for (const auto& [action, by] : {std::pair{Action::left, -1}, std::pair{Action::right, 1}}) {
        if (!buttons.has(action)) continue;
        tools_.sound.start(menu_sound::move);
        rules_.change(by, unlocked_[0].stages);
    }
}

void FightersOfTwo::draw() {
    if (!rules_.is_open) list_.draw(contestants_);
}

void FightersOfTwo::close() {
    rules_.is_open = false;
    for (auto& card : cards_) card.reset();
    for (auto& picture : pictures_) picture.reset();
    for (auto& panel : health_panels_) panel.reset();
}

void FightersOfTwo::leave() {
    if (goal_ == Goal::lobby) {
        tools_.shared.end();
        tools_.stage.start(std::make_unique<NetworkScreen>(tools_, NetworkScreen::First::lobby));
        return;
    }
    keep_choice(tools_.saves.now().fight, looks_, contestants_, rules_);
    tools_.stage.start(std::make_unique<VersusScreen>(tools_));
}

}  // namespace game
