#include "Game/Menus/Collection/CollectionVisit.hpp"

#include "Game/Menus/Collection/Collection.hpp"

namespace game {
namespace {

constexpr int sound = 112;
constexpr int music = 6;
constexpr std::int16_t fade_speed = 0x400;

}  // namespace

void CollectionVisit::begin() {
    level_.begin();
    fade_ = &tools_.fades.start(engine::ScreenFade::Way::to_white);
    fade_->speed = fade_speed;
    if (level_.has_effects()) tools_.sound.start_effect(sound);
}

bool CollectionVisit::step(const Input&) {
    constexpr int last_picture = 8;  // what the level has asked for is still drawn until then
    constexpr int white = 9;
    if (++steps_ >= last_picture) tools_.display.forget_new_calls();
    if (steps_ < white) return true;
    open();
    return false;
}

void CollectionVisit::open() {
    tools_.display.forget_lines();
    tools_.sound.stop(level_.song());
    if (level_.has_music()) tools_.sound.start_or_continue(music);
    fade_->flags |= engine::ScreenFade::over;

    std::function<void()> bring_back = tools_.display.keep();
    constexpr int backgrounds = 4;
    for (int i = 0; i < backgrounds; ++i) tools_.display.scroll(i, 0, 0);
    constexpr int white = 0xffff;
    tools_.display.set_backdrop(white);
    level_.give_away();
    tools_.stage.start(std::make_unique<Collection>(tools_, [&tools = tools_, &level = level_, bring_back = std::move(bring_back), character = level_.character()] {
        if (level.has_effects()) tools.sound.start_effect(sound);
        tools.fades.start(engine::ScreenFade::Way::from_white).speed = -fade_speed;
        bring_back();
        if (level.has_music()) tools.sound.start_or_continue(level.song());
        level.take_back(character);
    }));
}

}  // namespace game
