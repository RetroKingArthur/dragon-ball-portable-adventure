#include "Game/Menus/Collection/CollectionPages.hpp"

namespace game {
namespace {

// The first fifteen things are waters and other gifts in sets of three; some sets have one text for all three
int text_of(int thing) {
    if (thing < 3) return 0;
    if (thing < 6) return thing - 2;
    if (thing < 9) return 4;
    if (thing < 12) return thing - 4;
    if (thing < 15) return 8;
    return thing - 6;
}

}  // namespace

void CollectionPages::load_sprites() {
    text_ = sprites_.add(layout_.sprite("text"));
    for (engine::Sprite& thing : things_) thing = sprites_.add(layout_.sprite("things"));
    for (int side = 0; side < 2; ++side) arrows_[static_cast<std::size_t>(side)].sprite = sprites_.add(layout_.sprite("arrows", side));
    cursor_ = sprites_.add(layout_.sprite("cursor"));
    sprites_.add_all(number_sign_, layout_, "number_sign");
    sprites_.add_all(digits_, layout_, "digits");
}

void CollectionPages::read_found() {
    for (int i = 0; i < Unlocks::count; ++i) found_[static_cast<std::size_t>(i)] = Unlocks::has(tools_.saves.now().unlocks.found, i);
}

void CollectionPages::turn(const Input& input) {
    constexpr int sound = 104;
    constexpr int pressed_time = 30;
    const auto to = [&](int page, Arrow& arrow) {
        if (page < 0 || page >= pages) return;
        page_ = page;
        arrow.pressed = pressed_time;
        tools_.sound.start(sound);
    };
    if (input.pressed.has(Action::guard)) to(page_ - 1, arrows_[0]);
    if (input.pressed.has(Action::charge)) to(page_ + 1, arrows_[1]);
}

CollectionPages::Move CollectionPages::move(const Input& input, bool open_ends) {
    const auto& keys = input.repeated;
    const bool up = keys.has(Action::up);
    if (up || keys.has(Action::down)) {
        tools_.sound.start(menu_sound::move);
        if (open_ends && line_ == (up ? 0 : lines - 1)) return up ? Move::over_the_top : Move::under_the_bottom;
        line_ = step_round(line_, up ? -1 : 1, lines);
    }
    const bool left = keys.has(Action::left);
    const bool right = keys.has(Action::right);
    if (left || right) tools_.sound.start(menu_sound::move);
    if (left) column_ = step_round(column_, -1, columns);
    if (right) column_ = step_round(column_, 1, columns);
    return Move::none;
}

void CollectionPages::draw(bool chosen) {
    draw_things(chosen);
    draw_text();
    if (!chosen) return;
    draw_arrow(arrows_[0], 0, page_ > 0);
    draw_arrow(arrows_[1], 1, page_ < pages - 1);
}

void CollectionPages::draw_things(bool chosen) {
    constexpr int distance = 29;
    for (int i = 0; i < on_page; ++i) {
        const int number = page_ * on_page + i;
        const int column = i % columns;
        const int line = i / columns;
        const int x = 47 + column * distance;
        const int y = 70 + line * distance;
        if (found_[static_cast<std::size_t>(number)]) {
            engine::Sprite& thing = things_[static_cast<std::size_t>(i)];
            const SpriteLook& look = layout_.sprite("things", number);
            thing.animation = look.animation;
            thing.palette = look.palette;
            sprites_.animate_and_show(thing, x, y);
        }
        if (chosen && column == column_ && line == line_) sprites_.show(cursor_, x - 16, y - 10);
    }
}

void CollectionPages::draw_text() {
    constexpr int y = 148;
    const int thing = page_ * on_page + line_ * columns + column_;
    if (!found_[static_cast<std::size_t>(thing)]) return;

    text_.animation.variant = static_cast<std::uint8_t>(layout_.sprite("text").animation.variant + text_of(thing));
    sprites_.animate_and_show(text_, 73, 147);
    for (int i = 0; i < 3; ++i) sprites_.animate_and_show(number_sign_[static_cast<std::size_t>(i)], 30 + i * 8, y);

    const auto digit = [&](engine::Sprite& sprite, int value, int x) {
        sprite.animation.variant = static_cast<std::uint8_t>(layout_.sprite("digits").animation.variant + value);
        sprites_.animate_and_show(sprite, x, y);
    };
    const int number = thing + 1;
    if (number >= 10) digit(digits_[0], number / 10, 52);
    digit(digits_[1], number % 10, number >= 10 ? 60 : 56);
}

void CollectionPages::draw_arrow(Arrow& arrow, int side, bool more) {
    if (!more && arrow.pressed == 0) return;
    arrow.sprite.animation = layout_.sprite(arrow.pressed != 0 ? "pressed_arrows" : "arrows", side).animation;
    if (arrow.pressed != 0) --arrow.pressed;
    sprites_.animate_and_show(arrow.sprite, side == 0 ? 16 : 224, 89);
}

}  // namespace game
