#include "Game/Enemies/PilafsMachines/BattleJacketWeapons.hpp"

#include "Game/Enemies/PilafsMachines/BattleJacket.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/StrikeBits.hpp"

namespace game {
namespace {
constexpr int pictures = 148;
constexpr engine::AnimationName light{75, 0};
constexpr engine::AnimationName colours_of_light{77, 0};
constexpr int palette_of_player = 2;
constexpr int explodes = 505;  // sounds
constexpr int shoots = 414;

void only_flies(ThingState::Flags& flags) { flags.never_falls = flags.goes_through = flags.no_hits = flags.stays_when_far = true; }
}  // namespace

bool AimMark::enter() {
    begin_as_shot();
    if (!give_picture(16, {pictures, 2})) return false;
    only_flies(me().flags);
    return true;
}

void AimMark::behave() {
    enum Look : std::uint8_t { opens = 2, is_open = 3, closes = 4, is_fixed = 5 };
    std::uint8_t& look = me().sprite.variant;
    if (look == opens && me().flags.ended) look = is_open;
    if (look == closes) {
        me().flags.repeats = false;
        if (me().flags.ended) me().flags.gone = true;
        return;
    }
    if (owner() == nullptr || !jacket_.shows_mark()) {
        look = closes;
        me().flags.repeats = false;
        return;
    }
    if (jacket_.has_fixed_mark()) {
        look = is_fixed;
        me().flags.repeats = true;
    }
    me().place = jacket_.mark();
}

bool SmallMissile::enter() {
    begin_as_shot();
    if (!give_picture(4, {pictures, 6})) return false;
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    only_flies(me().flags);
    me().timer = plan_.is_fast ? 1 : 0;
    around_.play(shoots);
    return true;
}

void SmallMissile::behave() {
    const auto is_time = [this](int steps) { return me().count == steps >> me().timer; };
    ++me().count;
    if (is_time(10)) me().sprite.variant = 7;
    if (is_time(20)) me().sprite.variant = 8;
    if (!me().contact.ground && !me().flags.has_struck && me().count < 32 >> me().timer) return;
    around_.shake(4);
    around_.make(std::make_unique<Explosion>(around_, me(), 114));
    me().flags.gone = true;
}

bool Shell::enter() {
    begin_as_shot();
    me().sprite.set_up(ThingSprite::first_tile + 0x1640, 9, {pictures, 8}, palette_of_player, {.priority = 2});
    me().nothing_from[ThingState::strike_box] = me().does[ThingState::strike_box] = 0;
    put_before(plan_.from);
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    me().flags.never_falls = me().flags.goes_through = me().flags.repeats = true;
    around_.play(shoots);
    return true;
}

void Shell::hit_by(ThingState&) {
    me().contact = {.ground = true};
    me().flags.no_hits = true;
}

void Shell::behave() {
    if (!me().contact.ground && !me().flags.has_struck) return;
    me().vanish();
    me().flags.no_hits = true;
    around_.shake(4);
    around_.make(std::make_unique<Explosion>(around_, me(), 114));
}

bool BigMissile::enter() {
    constexpr engine::AnimationName picture{pictures, 1};
    begin_as_shot();
    if (is_from_player()) {
        me().sprite.set_up(ThingSprite::first_tile + 0x600, 9, picture, palette_of_player, {.priority = 2});
        me().flags.belongs_to_scene = me().flags.no_hits = true;
    } else if (!give_picture(60, picture)) {
        return false;
    }
    me().sprite.flags.priority = 3;
    put_before(from_);
    only_meets_strikes();
    me().target = me().flags.strikes ? ThingName::nobody : static_cast<const PlacedState*>(maker())->opponent;
    me().flags.stays_when_far = true;
    begin_to_rise(Way::rises, 0x200);
    around_.play(401);
    return true;
}

void BigMissile::begin_to_rise(Way way, int speed) {
    way_ = way;
    ThingState::Flags& flags = me().flags;
    flags.never_falls = flags.goes_through = flags.no_hits = flags.repeats = true;
    me().speed.y = static_cast<std::int16_t>(-speed);
    me().sprite.flags.upside_down = true;
}

void BigMissile::hit_by(ThingState& other) {
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) {
        me().flags.no_hits = true;
        return;
    }
    around_.play(212);
    me().sprite.variant = 0;
    begin_to_rise(Way::rises_again, 0x800);
}

void BigMissile::behave() {
    switch (way_) {
        case Way::rises:
            if (is_above_screen()) begin_to_come_down();
            return;
        case Way::rises_again:
            if (is_above_screen()) begin_to_fall_back();
            return;
        case Way::comes_down: return come_down();
        case Way::falls_back: return fall_back();
        case Way::shines: return shine();
    }
}

// The original looks at the same place in the numbers of a player, and finds the lower half of his health there
bool BigMissile::has_strong_shooter() {
    if (owner() == nullptr) return false;
    return jacket_ != nullptr ? jacket_->is_strong_one() : (around_.player().health & 0xff) != 0;
}

void BigMissile::begin_to_come_down() {
    way_ = Way::comes_down;
    ThingState::Flags& flags = me().flags;
    me().sprite.variant = 0;
    flags.never_falls = flags.goes_through = flags.repeats = flags.is_still = true;
    flags.no_hits = false;
    const ThingState* const goal = around_.find(me().target);
    me().place.x = goal != nullptr ? goal->place.x : (around_.camera().x + 120) * parts_of_pixel;
    me().speed.y = around_.level().mode.is_easier ? 0x200 : has_strong_shooter() ? 0x400 : 0x300;
    me().sprite.flags.upside_down = false;
    me().sprite.flags.priority = 2;
    me().timer = 0;
    me().count = 32;
    if (flags.strikes) return;
    strike(112);
    around_.make(std::make_unique<BigMissileShadow>(around_, &me()));
}

void BigMissile::come_down() {
    if (me().count != 0 && --me().count <= 0) me().flags.is_still = false;
    if (me().flags.no_hits) {
        me().vanish();
        flash(around_, &me(), light);
        around_.play(explodes);
    } else if (me().flags.strikes) {
        if (around_.player().before.y < me().place.y) begin_to_shine();
    } else if (me().sprite.y > 0) {
        if (me().timer != 0 && me().contact.ground) return begin_to_shine();
        me().timer = 1;  // it was seen
    }
}

void BigMissile::begin_to_fall_back() {
    way_ = Way::falls_back;
    ThingState::Flags& flags = me().flags;
    me().sprite.variant = 1;
    flags.never_falls = flags.goes_through = flags.no_hits = flags.repeats = true;
    if (const ThingState* const shooter = owner(); shooter != nullptr) me().place.x = shooter->place.x;
    me().speed.y = 0x200;
    me().sprite.flags.upside_down = false;
    strike(115);
}

void BigMissile::fall_back() {
    const ThingState* const shooter = owner();
    if (shooter != nullptr && me().place.y <= shooter->place.y - 0x1000) return;
    flash(around_, &me(), {72, 2});
    if (shooter != nullptr && jacket_ != nullptr) jacket_->be_hit_by_own(me());
    me().flags.gone = true;
}

void BigMissile::begin_to_shine() {
    constexpr int last_palette = 15;
    way_ = Way::shines;
    ThingState::Flags& flags = me().flags;
    flags.never_falls = flags.hidden = flags.is_still = flags.goes_through = flags.no_hits = true;
    me().sprite.show({0, 0});
    me().timer = me().count = 0;
    if (flags.strikes) {
        around_.pictures().load_colours(colours_of_light, palette_of_player);
        colours_ = palette_of_player;
    } else {
        const ThingState* const keeper = around_.make(std::make_unique<LightColours>(around_, &me()));
        if (keeper != nullptr) around_.pictures().load_colours(colours_of_light, keeper->sprite.palette & 15);
        colours_ = keeper != nullptr ? keeper->sprite.palette : 0;
    }
    if (colours_ == 0) colours_ = last_palette;
    me().left = static_cast<std::int8_t>(colours_);  // for the original; it needs no box any more
    flash_beside(0);
    around_.shake(4);
    around_.play(explodes);
}

void BigMissile::flash_beside(int distance) {
    ThingState* const one = flash(around_, &me(), light);
    if (one == nullptr) return;
    one->sprite.palette = static_cast<std::uint8_t>(colours_);
    one->place.x += distance * parts_of_pixel;
}

// Everything but its light
void BigMissile::fade(bool to_white, int speed) {
    using Way = engine::ColourFades::Way;
    engine::ColourFade& fade = around_.tools().fades.start(me().flags.strikes ? 1 : 0, to_white ? Way::to_white : Way::from_white);
    fade.speed = static_cast<std::int16_t>(speed);
    fade.sprite_palettes = static_cast<std::uint16_t>(~(1 << colours_));
}

void BigMissile::shine() {
    constexpr Body::Pair middle{120, 80};
    switch (me().timer) {
        case 8: fade(true, 0x300); break;
        case 12:
        case 24:
            around_.play(explodes);
            for (const int side : {1, -1}) flash_beside(side * (me().timer == 12 ? 56 : 112));
            break;
        case 30:
            me().flags.no_hits = false;
            me().set_picture_box(ThingState::strike_box, {-middle.x, -middle.y, middle.x, middle.y});
            me().place = {(around_.camera().x + middle.x) * parts_of_pixel, (around_.camera().y + middle.y) * parts_of_pixel};
            strike(115, ThingState::strike_box, me().flags.strikes ? Power::own : Power::by_setting);
            break;
        case 32:
            fade(false, -0x200);
            me().flags.no_hits = true;
            break;
        case 52: me().flags.gone = true; return;
        default: break;
    }
    if (me().timer % 8 == 0) around_.shake(4);
    ++me().timer;
}

bool LightColours::enter() {
    begin_as_shot();
    const bool has_room = give_picture(0, colours_of_light);
    me().sprite.show({0, 0});
    ThingState::Flags& flags = me().flags;
    flags.never_falls = flags.goes_through = flags.hidden = flags.no_hits = flags.is_still = true;
    return has_room;
}

bool BigMissileShadow::enter() {
    constexpr int ground = 0x23200;
    begin_as_shot();
    ThingState::Flags& flags = me().flags;
    flags.shares_tiles = true;
    if (!give_picture(10, {132, 14}, InOrder{24})) return false;
    me().kind = ThingState::Kind::look;
    flags.goes_through = flags.no_hits = flags.is_still = flags.stays_when_far = true;
    me().place.y = ground;
    return true;
}

void BigMissileShadow::behave() {
    const ThingState* const missile = owner();
    if (missile == nullptr || missile->contact.ground || missile->flags.no_hits) me().vanish();
}

}  // namespace game
