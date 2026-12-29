#include "Game/Versus/FighterChoice.hpp"

#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Versus/FighterCard.hpp"
#include "Game/Versus/FighterChoiceParts.hpp"
#include "Game/Versus/FighterPicture.hpp"
#include "Game/Versus/HealthPanel.hpp"
#include "Game/Versus/VersusScreen.hpp"

namespace game {
namespace {

constexpr int song = 4;

}  // namespace

FighterChoice::FighterChoice(const ScreenTools& tools, Mode mode)
    : tools_(tools), mode_(mode), looks_(read_fighter_looks(tools.assets)), unlocked_(unlocked_in_fights(tools.saves.now().unlocks)),
      list_(tools, mode == Mode::versus ? FighterList::Cursors::with_computer : FighterList::Cursors::one, {unlocked_, unlocked_}), fade_(tools.display) {
    contestants_[1].fighter = 1;
}

void FighterChoice::begin() {
    constexpr std::uint8_t from_fighter_choice = 2;
    Save& save = tools_.saves.now();
    save.map_reason = from_fighter_choice;
    save.fight.mode = static_cast<std::uint8_t>(mode_);
    tools_.display.begin_with_sprites(true);
    tools_.display.clear();
    for (const int background : {2, 3}) tools_.display.scroll(background, 0, 0);
    tools_.display.darken(engine::Display::black);
}

bool FighterChoice::step(const Input& input) {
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
        react(input);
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

void FighterChoice::load() {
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
        Save& save = tools_.saves.now();
        save.fight.options[0] = save.fight.options[1] = unlocked_.fighters;
        save.fight.options[2] = unlocked_.stages ? 1 : 0;
        state_ = State::fade_in;
        break;
    }
    default:
        break;
    }
}

void FighterChoice::show_contestants() {
    constexpr std::array sides{Side::left, Side::right};
    const std::uint32_t card_tiles = list_.free_tiles();
    const std::uint32_t picture_tiles = card_tiles + 2 * FighterCard::size;
    panel_tiles_ = picture_tiles + Halo::size;
    FightChoice& fight = tools_.saves.now().fight;
    const std::size_t count = mode_ == Mode::versus ? 2 : 1;
    for (std::size_t i = 0; i < count; ++i) {
        fight.fighters[i] = static_cast<std::uint8_t>(looks_[contestants_[i].fighter].number);
        fight.colours[i] = contestants_[i].other_colours ? 1 : 0;
        cards_[i] = tools_.stage.open(
            std::make_unique<FighterCard>(tools_, looks_, sides[i], contestants_[i], card_tiles + static_cast<std::uint32_t>(i) * FighterCard::size));
        pictures_[i] = tools_.stage.open(std::make_unique<FighterPicture>(tools_, looks_, sides[i], contestants_[i], picture_tiles));
    }
}

void FighterChoice::go_to(Choice choice) {
    choice_ = choice;
    contestants_[0].chooses_health = choice == Choice::first_health;
    contestants_[1].chooses_health = choice == Choice::second_health;
}

void FighterChoice::leave_to(Goal goal) {
    goal_ = goal;
    state_ = State::begin_fade_out;
}

void FighterChoice::react(const Input& input) {
    const Actions buttons = menu_buttons(input);
    switch (choice_) {
    case Choice::first_fighter: choose_fighter(0, input); break;
    case Choice::first_health: choose_health(0, buttons); break;
    case Choice::second_fighter: choose_fighter(1, input); break;
    case Choice::second_health: choose_health(1, buttons); break;
    case Choice::options: choose_options(buttons); break;
    }
}

void FighterChoice::choose_fighter(std::size_t side, const Input& input) {
    const Actions buttons = menu_buttons(input);
    if (switch_colours(side, input)) return;
    if (buttons.has(Action::confirm)) {
        accept_fighter(side);
    } else if (buttons.has(Action::back)) {
        cancel_fighter(side);
    } else {
        const std::size_t before = contestants_[side].fighter;
        contestants_[side].fighter = move_among(list_, tools_.sound, before, buttons, side);
        fix_colours(side, before);
    }
}

// With L or R held. True when these buttons do nothing else in this step.
bool FighterChoice::switch_colours(std::size_t side, const Input& input) {
    if (!asks_for_colours(input)) return false;
    // Two of the same keep different colours
    if (mode_ == Mode::survival || contestants_[0].fighter != contestants_[1].fighter) contestants_[side].other_colours = !contestants_[side].other_colours;
    return true;
}

void FighterChoice::fix_colours(std::size_t side, std::size_t fighter_before) {
    Contestant& contestant = contestants_[side];
    const Contestant& other = contestants_[1 - side];
    if (mode_ == Mode::versus && contestant.fighter == other.fighter)
        contestant.other_colours = !other.other_colours;
    else if (contestant.fighter != fighter_before)
        contestant.other_colours = false;
}

void FighterChoice::accept_fighter(std::size_t side) {
    tools_.sound.start(menu_sound::start);
    tools_.saves.now().fight.fighters[side] = static_cast<std::uint8_t>(looks_[contestants_[side].fighter].number);
    if (mode_ == Mode::survival)
        leave_to(Goal::fight);
    else
        go_to(side == 0 ? Choice::first_health : Choice::second_health);
    // Without a choice of the health it is never seen, but it takes its place among the others as in the original
    health_panels_[side] = tools_.stage.open(std::make_unique<HealthPanel>(tools_, side == 0 ? Side::left : Side::right, contestants_[side], panel_tiles_));
}

void FighterChoice::cancel_fighter(std::size_t side) {
    tools_.sound.start(menu_sound::back);
    if (side == 0)
        leave_to(Goal::menu);
    else
        go_to(Choice::first_health);
}

void FighterChoice::choose_health(std::size_t side, const Actions& buttons) {
    if (buttons.has(Action::confirm)) {
        tools_.sound.start(menu_sound::choose);
        if (side == 0) {
            go_to(Choice::second_fighter);
        } else {
            go_to(Choice::options);
            open_options();
        }
    } else if (buttons.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        go_to(side == 0 ? Choice::first_fighter : Choice::second_fighter);
        health_panels_[side].reset();
    } else if (buttons.has(Action::left) || buttons.has(Action::right)) {
        tools_.sound.start(menu_sound::move);
        int& health = contestants_[side].health;
        if (buttons.has(Action::left)) health = std::max(health - 1, 1);
        if (buttons.has(Action::right)) health = std::min(health + 1, HealthPanel::most);
    }
}

void FighterChoice::open_options() {
    constexpr std::uint32_t tiles_of_health = 0x1100;
    rules_.is_open = true;
    options_ = tools_.stage.open(
        std::make_unique<FightOptions>(tools_, rules_, unlocked_.stages, palette_beside(looks_[contestants_[0].fighter]), panel_tiles_ + tiles_of_health));
}

void FighterChoice::choose_options(const Actions& buttons) {
    if (buttons.has(Action::confirm)) {
        tools_.sound.start(menu_sound::start);
        leave_to(Goal::fight);
        return;
    }
    if (buttons.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        rules_.is_open = false;
        go_to(Choice::second_health);
        list_.load_colours(palette_beside(looks_[contestants_[0].fighter]));
        return;
    }
    if (buttons.has(Action::up) || buttons.has(Action::down)) {
        tools_.sound.start(menu_sound::move);
        rules_.is_at_time = !rules_.is_at_time;
    }
    if (buttons.has(Action::left)) change_option(-1);
    if (buttons.has(Action::right)) change_option(1);
}

void FighterChoice::change_option(int by) {
    tools_.sound.start(menu_sound::move);
    rules_.change(by, unlocked_.stages);
}

void FighterChoice::draw() {
    if (choice_ != Choice::options) list_.draw(contestants_);
}

void FighterChoice::close() {
    rules_.is_open = false;
    for (auto& card : cards_) card.reset();
    for (auto& picture : pictures_) picture.reset();
    for (auto& panel : health_panels_) panel.reset();
}

void FighterChoice::leave() {
    if (goal_ == Goal::menu) {
        tools_.stage.start(std::make_unique<MainMenu>(tools_, static_cast<int>(MainMenu::Item::fight)));
        return;
    }
    constexpr int survival_health = 2;
    if (mode_ == Mode::survival) contestants_[0].health = survival_health;
    keep_choice(tools_.saves.now().fight, looks_, contestants_, rules_);
    if (mode_ == Mode::survival)
        tools_.stage.start_survival();
    else
        tools_.stage.start(std::make_unique<VersusScreen>(tools_));
}

}  // namespace game
