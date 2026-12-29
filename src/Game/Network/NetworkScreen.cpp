#include "Game/Network/NetworkScreen.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Network/Pages/LobbyPage.hpp"
#include "Game/Network/Pages/MessagePage.hpp"
#include "Game/Network/Pages/WaysPage.hpp"

namespace game {
namespace {

constexpr MenuPanel::Box panel{20, 48, 200, 104};

std::unique_ptr<NetworkPage> first_page(const ScreenTools& tools, NetworkScreen::First first) {
    if (tools.network->state() == NetworkPlay::State::ended) return std::make_unique<MessagePage>(tools);
    if (first == NetworkScreen::First::lobby) return std::make_unique<LobbyPage>(tools);
    return std::make_unique<WaysPage>(tools);
}

}  // namespace

NetworkScreen::NetworkScreen(const ScreenTools& tools, First first)
    : tools_(tools), layout_(tools.assets, "main-menu"), fade_(tools.display), sprites_(tools), panel_(tools, panel), page_(first_page(tools, first)) {}

void NetworkScreen::begin() { tools_.display.begin_with_sprites(true); }

bool NetworkScreen::step(const Input& input) {
    switch (state_) {
    case State::load:
        load();
        state_ = State::wait_for_background;
        break;
    case State::wait_for_background: {
        // As with the options: it comes in parts, and until it is there the screen is black
        constexpr int until_it_is_there = Level::parts + 4;
        if (++waited_ < until_it_is_there) break;
        tools_.palettes.load_sprites(layout_.colours("sprites"), 0);
        write();
        tools_.sound.start(menu_sound::music);
        state_ = State::fade_in;
        break;
    }
    case State::fade_in:
        draw();
        if (fade_.step()) state_ = State::runs;
        break;
    case State::runs:
        step_page(input);
        draw();
        break;
    case State::begin_fade_out:
        fade_.begin_out(engine::Display::Shade::black);
        draw();
        state_ = State::fade_out;
        break;
    case State::fade_out:
        draw();
        if (!fade_.step()) break;
        background_.reset();
        state_ = State::leave;
        break;
    case State::leave:
        leave();
        return false;
    }
    return true;
}

void NetworkScreen::load() {
    constexpr int link_mode = 2;  // of the main menu's items
    MenuPanel::hide(tools_.display);
    title_ = {sprites_.add(layout_.sprite("title")), sprites_.add(layout_.sprite("items", link_mode))};
    ball_ = sprites_.add(layout_.sprite("unused"));
    sprites_.add_all(signs_, layout_, "buttons");
    background_ = tools_.stage.open(Scenery::menu);
    fade_.begin_in(engine::Display::Shade::black);
}

void NetworkScreen::write() {
    panel_.clear();
    page_->write(panel_);
    panel_.show(tools_.display);
}

void NetworkScreen::step_page(const Input& input) {
    using What = NetworkPage::Next::What;
    NetworkPage::Next next = page_->step(input);
    switch (next.what) {
    case What::stays: return;
    case What::other_page: page_ = std::move(next.page); break;
    case What::looks_different: break;
    case What::main_menu:
    case What::match:
        to_match_ = next.what == What::match;
        state_ = State::begin_fade_out;
        return;
    }
    write();
}

void NetworkScreen::draw() {
    for (engine::Sprite& part : title_) sprites_.show(part, 120, 27);
    sprites_.show_buttons(signs_);
    const MenuPlace place = page_->ball();
    sprites_.animate_on(ball_);
    sprites_.show(ball_, place.x, place.y);
}

void NetworkScreen::leave() {
    if (!to_match_)
        tools_.stage.start(std::make_unique<MainMenu>(tools_, static_cast<int>(MainMenu::Item::link)));
    else if (tools_.network->match())
        tools_.stage.begin_match();
    else  // the other one has gone in the meantime
        tools_.stage.start(std::make_unique<NetworkScreen>(tools_, First::ways));
}

}  // namespace game
