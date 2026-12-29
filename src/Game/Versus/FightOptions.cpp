#include "Game/Versus/FightOptions.hpp"

#include "Game/Menus/FrameBox.hpp"

namespace game {
namespace {

constexpr int frame_x = 74;
constexpr int frame_y = 20;

}  // namespace

void FightRules::change(int by, bool has_stages) {
    if (is_at_time)
        time = step_round(time, by, times);
    else if (has_stages)
        stage = step_round(stage, by, stages);
}

int FightRules::seconds() const {
    constexpr std::array<int, times> seconds{30, 60, 90, 255};
    return seconds[static_cast<std::size_t>(time)];
}

bool FightOptions::step(const Input&) {
    switch (state_) {
    case State::load_sprites:
        load_sprites();
        state_ = State::load_frame;
        break;
    case State::load_frame:
        frame_ = tools_.stage.open(std::make_unique<FrameBox>(tools_, sprites_, FrameBox::Look{.palette = 3, .order = 6, .columns = 2, .rows = 2}, frame_x, frame_y));
        state_ = State::shown;
        break;
    case State::shown:
        draw();
        break;
    }
    return rules_.is_open;
}

void FightOptions::load_sprites() {
    cursor_ = sprites_.add(layout_.sprite("cursor"));
    sprites_.add_all(lines_, layout_, "lines");
    SpriteLook picture = layout_.sprite("stages");
    picture.palette = picture_palette_;
    stage_ = sprites_.add(picture, MenuSprites::Colours::own);
    sprites_.add_all(arrows_, layout_, "arrows");
    arrows_[1].mirrored = arrows_[3].mirrored = true;
    digits_ = {sprites_.add(layout_.sprite("digits")), sprites_.add(layout_.sprite("no_end"))};
}

void FightOptions::show(engine::Sprite& sprite, int x, int y) { sprites_.show(sprite, frame_x + x, frame_y + y); }

void FightOptions::draw() {
    show(lines_[0], 48, 17);
    show(lines_[1], 49, 63);
    const MenuPlace cursor = layout_.place("cursor", rules_.is_at_time ? 1 : 0);
    sprites_.animate_and_show(cursor_, cursor.x, cursor.y);
    draw_arrows();
    stage_.animation = layout_.sprite("stages", rules_.stage).animation;
    sprites_.animate(stage_);
    show(stage_, 49, 38);
    draw_time();
}

void FightOptions::draw_arrows() {
    constexpr int stage_y = 38;
    constexpr int time_y = 80;
    if (stages_) {
        show(arrows_[0], 14, stage_y);
        show(arrows_[1], 83, stage_y);
    }
    show(arrows_[2], 27, time_y);
    show(arrows_[3], 72, time_y);
}

// 30, 60 or 90 seconds, or no end
void FightOptions::draw_time() {
    constexpr int y = 80;
    constexpr int tens = 3;
    const auto draw = [&](engine::Sprite& sprite, engine::AnimationName animation, int x) {
        sprite.animation = animation;
        sprites_.animate(sprite);
        show(sprite, x, y);
    };
    if (rules_.time == FightRules::no_end) {
        draw(digits_[0], layout_.sprite("no_end").animation, 49);
        return;
    }
    const engine::AnimationName zero = layout_.sprite("digits").animation;
    engine::AnimationName first = zero;
    first.variant = static_cast<std::uint8_t>(first.variant + (rules_.time + 1) * tens);
    draw(digits_[0], first, 44);
    draw(digits_[1], zero, 55);
}

}  // namespace game
