#include "Game/Things/Props/BreakableBlock.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Things/Pictures/Puff.hpp"

namespace game {

bool BreakableBlock::enter() {
    set_up();
    // Nobody sees this picture, it only says where the block can be hit
    ThingSprite::Flags flags{};
    flags.priority = 2;
    flags.keeps_colours = flags.keeps_tiles = true;
    it().sprite.set_up(ThingSprite::first_tile, 0, {130, 21}, 1, flags);
    it().shake_x = -4;
    hits_left_ = place().extra[2];
    start(&BreakableBlock::wait, 0);
    it().flags.hidden = it().flags.is_still = it().flags.goes_through = it().flags.never_falls = true;
    it().more().keeps_being_hit = it().more().cannot_be_held = true;
    return true;
}

void BreakableBlock::wait() {
    if (const auto& [x, y, width, height] = place().area; width != 0 || height != 0)
        it().flags.stays_when_far = opponent().body().is_at(place().x + x, place().y + y, width, height);
    if (!is_broken_) return;
    it().health = 0;
    it().flags.gone = true;
}

void BreakableBlock::crumble() {
    constexpr int first_colours = 4;
    for (int i = 0; i < 2; ++i)
        debris(around_, me(), {16, 16}, is(is_of_stone) ? Debris::Kind::any_of_five : Debris::Kind::any_of_three, Debris::Start::flies_up, first_colours + place().colour);
}

void BreakableBlock::hit_by(ThingState& other) {
    constexpr int side = 32;  // pixels
    if (is_broken_) return;
    it().guard_time = 18;
    if (!is(is_quiet)) flash_at(around_, &me(), meeting_point(other), {69, 0});
    if (hits_left_ != 0) {
        --hits_left_;
        if (!is(is_quiet)) crumble();
        around_.play(204);
        return;
    }
    around_.whole_level().change_block(((it().place.x >> 8) + 4) / side, ((it().place.y >> 8) + 8) / side, next_look_);
    if (!is(is_quiet)) {
        crumble();
        around_.play(is(is_of_stone) ? 608 : 609);
    }
    if (looks() > next_look_) {
        ++next_look_;
    } else if (is(begins_again)) {
        next_look_ = 0;
    } else {
        is_broken_ = true;
        if (is(is_quiet)) return;
        if (ThingState* const dust = flash(around_, &me(), {74, 0}); dust != nullptr) {
            dust->place.x += 16 * parts_of_pixel;
            dust->place.y += 16 * parts_of_pixel;
        }
    }
}

}  // namespace game
