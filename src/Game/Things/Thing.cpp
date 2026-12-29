#include "Game/Things/Thing.hpp"

#include "Game/Things/Hits.hpp"

#include <algorithm>

namespace game {
namespace {

void forget_boxes(ThingSprite& sprite) {
    for (engine::SpriteBox& box : sprite.boxes) box.kind = engine::SpriteBox::none;
}

// Something of the player's, which is the same for every setting
bool is_players(const ThingState& thing, Surroundings& around) {
    const ThingState* const owner = around.find(thing.owner);
    return thing.kind == ThingState::Kind::player || (owner != nullptr && owner->kind == ThingState::Kind::player);
}

}  // namespace

void Thing::clear(ThingState& state) {
    state = {};
    state.sprite.order = 16 * ThingSprite::order_step;
    state.sprite.begin_again();
    state.sprite.speed = 16;
    state.sprite.flags.priority = 2;
    forget_boxes(state.sprite);
    state.gravity = 40;
    state.fastest_fall = 0x300;
}

bool Thing::waits() {
    const ThingState::Flags& flags = me().flags;
    return (!flags.never_stops && around_.everybody_stops()) || (!flags.belongs_to_scene && around_.most_stop());
}

bool Thing::goes_on() {
    ThingState::Flags& flags = me().flags;
    if (flags.gone) return false;
    if (flags.goes_next || (flags.ends_with_level && around_.is_over())) flags.gone = true;
    for (ThingName* const other : {&me().owner, &me().target})
        if (const ThingState* const found = around_.find(*other); found != nullptr && found->flags.gone) *other = ThingName::nobody;
    return true;
}

bool Thing::step(const Input&) {
    if (!waits() && !goes_on()) return false;
    if (me().flags.goes_with_owner) go_with_owner();
    if (is_far()) me().flags.gone = true;
    if (!waits()) behave_and_move();
    if (me().sprite.animation != 0) draw();
    around_.add_to_hits(me());
    return true;
}

bool Thing::is_far() { return !me().flags.stays_when_far && !around_.is_near(me().place); }

void Thing::go_with_owner() {
    ThingState::Flags& flags = me().flags;
    const ThingState* const leader = owner();
    if (leader == nullptr) {
        flags.gone = true;
        return;
    }
    me().place = leader->place;
    me().shake_x = leader->shake_x;
    me().shake_y = leader->shake_y;
    flags.looks_left = leader->flags.looks_left;
    flags.repeats = leader->flags.repeats;
    flags.holds_still = leader->flags.holds_still;
    flags.belongs_to_scene = leader->flags.belongs_to_scene;
    flags.has_struck = leader->flags.has_struck;
}

void Thing::behave_and_move() {
    behave();
    if (!me().flags.is_still) move();
    around_.touch(me());
}

void Thing::move() {
    ThingState& it = me();
    const auto wrapped = [](int value) { return static_cast<std::int16_t>(value); };
    if (it.flags.falls && (!it.contact.ground || it.flags.goes_through)) it.speed.y = std::min(wrapped(it.speed.y + it.gravity), it.fastest_fall);
    it.before = it.place;
    it.speed = {wrapped(it.speed.x + it.acceleration.x), wrapped(it.speed.y + it.acceleration.y)};
    it.place = {around_.go_round(it.place.x + it.speed.x), it.place.y + it.speed.y};
}

void Thing::draw() {
    animate();
    show_at(me().place);
}

void Thing::animate(ThingSprite& sprite) {
    if (sprite.tiles == ThingSprite::nowhere) return;
    engine::Animator& animator = around_.tools().animator;
    ThingState::Flags& flags = me().flags;
    const auto step_animation = [&] {
        engine::Sprite picture = sprite.read();
        const bool waits_for_next = picture.running == picture.animation && picture.time > 0;
        const bool goes_on = animator.step(picture, sprite.boxes);
        sprite.take(picture, goes_on && !waits_for_next);
        return goes_on;
    };
    const auto has_ended = [&] {
        flags.ended = true;
        if (!flags.repeats || sprite.speed == 0) return;
        sprite.begin_again();
        me().age = 0;
        forget_boxes(sprite);
        step_animation();
    };
    if (flags.picture_was_lost || around_.pictures_were_lost()) {
        engine::Sprite picture = sprite.read();
        const bool goes_on = animator.start_at(picture, static_cast<std::uint16_t>(me().age) >> 4, sprite.boxes);
        sprite.take(picture, true);
        if (!goes_on) has_ended();
        flags.picture_was_lost = false;
    }
    sprite.flags.mirrored = flags.looks_left;

    const bool stands = flags.holds_still || waits();
    const std::uint8_t speed = sprite.speed;
    if (stands) sprite.speed = 0;
    if (sprite.speed != 0 && (sprite.running_variant != sprite.variant || sprite.running != sprite.animation)) {
        me().age = 0;
        forget_boxes(sprite);
    }
    if (step_animation()) {
        me().age = static_cast<std::int16_t>(me().age + sprite.speed);
        flags.ended = false;
    } else {
        has_ended();
    }
    if (stands) sprite.speed = speed;
}

bool Thing::animate_apart(ThingSprite& sprite) {
    if (sprite.tiles == ThingSprite::nowhere) return false;
    engine::Animator& animator = around_.tools().animator;
    const ThingState::Flags& flags = me().flags;
    const auto step_animation = [&] {
        engine::Sprite picture = sprite.read();
        const bool waits_for_next = picture.running == picture.animation && picture.time > 0;
        const bool goes_on = animator.step(picture, sprite.boxes);
        sprite.take(picture, goes_on && !waits_for_next);
        return goes_on;
    };
    if (flags.picture_was_lost || around_.pictures_were_lost()) {
        engine::Sprite picture = sprite.read();
        animator.start_at(picture, static_cast<std::uint16_t>(me().age) >> 4, sprite.boxes);
        sprite.take(picture, true);
    }
    sprite.flags.mirrored = flags.looks_left;
    const std::uint8_t speed = sprite.speed;
    if (flags.holds_still) sprite.speed = 0;
    if (sprite.speed != 0 && (sprite.running_variant != sprite.variant || sprite.running != sprite.animation)) forget_boxes(sprite);
    const bool has_ended = !step_animation();
    if (has_ended && flags.repeats && sprite.speed != 0) {
        sprite.begin_again();
        forget_boxes(sprite);
        step_animation();
    }
    sprite.speed = speed;
    return has_ended;
}

void Thing::show_at(Body::Pair place, ThingSprite& sprite) {
    const Body::Pair corner = around_.corner();
    sprite.x = static_cast<std::int16_t>((place.x >> 8) - corner.x + me().shake_x);
    sprite.y = static_cast<std::int16_t>((place.y >> 8) - corner.y + me().shake_y);
    if (!me().flags.hidden) around_.show(sprite, me().flags.shares_tiles);
}

void Thing::begin_animation(engine::AnimationName animation) {
    me().sprite.show(animation);
    me().sprite.begin_again();
}

void Thing::set_strike(ThingState& thing, Surroundings& around, int number, ThingState::Box box, Power power) {
    const Strike& what = around.data().strike(number);
    int strength = what.power;
    if (power == Power::by_setting) {
        const LevelState& level = around.level();
        strength += what.power_step * level.difficulty;
        if (!is_players(thing, around)) {
            if (level.mode.is_easier) strength -= strength >> 2;
            if (level.mode.chosen_level && !level.mode.boss_parade && !level.mode.small_fry) strength += strength >> 4;
        }
    }
    thing.extra_power[box] = static_cast<std::int16_t>(strength);
    thing.push_x[box] = static_cast<std::int16_t>(what.push_x);
    thing.push_y[box] = static_cast<std::int16_t>(what.push_y);
    thing.does[box] = what.does;
    thing.flags.has_struck = false;
}

int Thing::vary_damage(int damage) {
    switch (damage) {
        case 1: return 1 + chance(4);
        case 2: {
            const int first = chance(2);
            return 2 + first + chance(2);
        }
        case 3: return 3 + chance(2);
        default: return damage - 1 + chance(4);
    }
}

Body::Pair Thing::meeting_point(const ThingState& other) {
    const auto box_in_use = [](const ThingState& it) { return it.picture_box(it.flags.uses_strike ? ThingState::strike_box : ThingState::body_box); };
    return {x_between(box_in_use(me()), box_in_use(other), around_.tools().random), y_between(box_in_use(me()), box_in_use(other), around_.tools().random)};
}

void Helper::begin_as_shot() {
    ThingState& it = me();
    it.kind = ThingState::Kind::helper;
    it.does[ThingState::body_box] = 0x40000001;
    it.nothing_from[ThingState::body_box] = 0x402;
    it.does[ThingState::strike_box] = 0x13;
    it.nothing_from[ThingState::strike_box] = 0x1fdff;
    it.power = around_.level().mode.is_easier ? 15 : 20;
    it.flags.can_be_struck = true;
    if (maker_ == nullptr) return;
    it.owner = around_.name_of(*maker_);
    it.place = maker_->place;
    it.flags.looks_left |= maker_->flags.looks_left;
    it.flags.goes_through = true;
    it.power = maker_->power;
    it.defence = maker_->defence;
    if (maker_->kind == ThingState::Kind::player || maker_->flags.strikes) {
        it.flags.can_be_struck = false;
        it.flags.strikes = true;
    }
}

void Helper::begin_as_look() {
    ThingState& it = me();
    it.kind = ThingState::Kind::helper;
    it.flags.goes_through = it.flags.no_hits = true;
    if (maker_ == nullptr) return;
    it.owner = around_.name_of(*maker_);
    it.place = maker_->place;
    it.flags.looks_left |= maker_->flags.looks_left;
    it.flags.belongs_to_scene |= maker_->flags.belongs_to_scene;
}

bool Flash::enter() {
    begin_as_look();
    if (look_.place) me().place = *look_.place;
    give_picture(ThingPictures::tiles_always_there, look_.animation);
    me().kind = ThingState::Kind::look;
    me().flags.ends_with_level |= around_.shows_nothing();
    me().flags.belongs_to_scene = true;
    return true;
}

ThingState* flash(Surroundings& around, ThingState* maker, engine::AnimationName animation) { return around.make(std::make_unique<Flash>(around, maker, Flash::Look{animation, {}})); }
ThingState* flash_at(Surroundings& around, ThingState* maker, Body::Pair place, engine::AnimationName animation) {
    return around.make(std::make_unique<Flash>(around, maker, Flash::Look{animation, place}));
}

void burst(Surroundings& around, ThingState& maker, int first, int end) {
    for (int i = first; i < end; ++i) {
        ThingState* const one = flash(around, &maker, {73, 0});
        if (one == nullptr) continue;
        const Body::Pair beside = around.data().burst()[static_cast<std::size_t>(i)];
        one->place.x += beside.x * parts_of_pixel;
        one->place.y += beside.y * parts_of_pixel;
        one->sprite.flags.priority = 0;
        one->sprite.order = 0;
        one->sprite.palette = static_cast<std::uint8_t>(one->sprite.palette + 2);
    }
}

}  // namespace game
