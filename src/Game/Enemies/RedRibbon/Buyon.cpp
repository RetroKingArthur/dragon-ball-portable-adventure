#include "Game/Enemies/RedRibbon/Buyon.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/Grip.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr int pictures = 130;
constexpr int spits_sound = 406;
constexpr int wobbles_sound = 407;
constexpr int wind_sound = 411;
}  // namespace

bool Buyon::enter() {
    if (!come({.looks = "buyon", .box = {-16, -120, 16, 36}, .first_hit_step = first_hit, .tiles = 121, .picture = {pictures, 0}})) return false;
    PlacedFlags& more = it().more();
    more.is_heavy = more.keeps_being_hit = more.cannot_be_held = more.cannot_turn = more.ends_in_own_way = more.is_solid = more.flies = true;
    it().flags.goes_through = it().flags.never_falls = true;
    around_.make(std::make_unique<BuyonsArm>(around_, &it()));
    around_.make(std::make_unique<Grip>(around_, it(), Grip::Plan{.looks = "buyon-grab-box", .reaches = reaches_out, .last = lets_go, .times = {24, 26, 32, 32, 30, -1}, .follows_age = true}));
    around_.add(std::make_unique<ColdWind>(around_, *this, place()));
    start(&Buyon::come_in, stands_there);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().count = 0x100;
    show_darker(it().count);
    return true;
}

void Buyon::show_darker(int strength) {
    constexpr int all = -31;
    const int palette = it().sprite.palette & 15;
    around_.pictures().load_colours({pictures, 0}, palette);
    around_.pictures().tint_colours(palette, {all, all, all, strength});
}

void Buyon::come_in() {
    if (talk_is_over()) {
        it().count = 0;
        show_darker(0);
        return recover();
    }
    if (it().timer == 0) {
        if (cue() <= 2) return;
        it().count = in_16_bits(std::max(it().count - 4, 0));
        show_darker(it().count);
        if (it().count != 0) return;
        it().flags.repeats = true;
        ++it().timer;
        it().charge = 0;
        it().path_time = 0;
    } else if (it().timer == 1 && cue() > 3) {
        if (it().step == spits && it().age == 32 && it().charge == 0) {
            it().charge = 1;
            around_.play(spits_sound);
            spit_quickly(3);
        }
        if (!follow(around_.data().path("buyon-intro"))) return;
        it().charge = 0;
        recover();
    }
}

// It is soft: a hit only makes it wobble
void Buyon::hit_by(ThingState& other) {
    if (freezes_) return Boss::hit_by(other);
    const ThingState::Box box = other.flags.uses_strike ? ThingState::strike_box : ThingState::body_box;
    const std::uint32_t does = other.does[box];
    PlacedFlags& more = it().more();
    it().shake_time = 8;
    if ((does & strikes::dooms) != 0) {
        around_.ray_has_hit(other, it());
        if (!more.safe_from_ray) be_doomed();
        return;
    }
    if ((does & strikes::makes_dizzy) != 0) {
        if (it().flags.looks_left != other.flags.looks_left && !more.never_dizzy) become_dizzy();
        return;
    }
    if ((does & strikes::hurts_and_makes_dizzy) != 0 && it().health > 0 && !more.never_dizzy) return become_dizzy();
    if (other.kind == ThingState::Kind::player) around_.player().pushed = in_16_bits(other.ahead(-other.push_x[box]));
    if (more.stands_firm) {
        it().guard_time = 18;
    } else {
        start(&Buyon::wobble, wobbles);
        it().flags.guards = true;
    }
    ++it().guarded;
    around_.play(wobbles_sound);
}

void Buyon::wobble() {
    constexpr int too_often = 8;
    if (it().guarded > too_often) {
        it().guarded = 0;
        return choose();
    }
    if (!ended()) return;
    it().flags.guards = false;
    recover();
}

void Buyon::choose() {
    const int number = chance(16);
    const int distance = distance_x();
    const int what = [&] {
        if (distance < 0x2000) return pick(number, {14, 2});
        if (distance < 0x4000) return it().level != 0 ? pick(number, {8, 5, 1, 8, 2}) : pick(number, {8, 7, 1, 8});
        return is_weakened() || it().level != 0 ? pick(number, {0, 4, 3, 5, 4}) : pick(number, {0, 4, 3, 9});
    }();
    if (what == 0) return begin_to_grab();
    if (what > 0) begin_to_attack(static_cast<Attack>(what - 1));
}

void Buyon::begin_to_wait() {
    if (it().health <= 0) return begin_to_melt();
    freezes_ = false;
    start(&Buyon::wait, stands_there);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(84, 42, 42, 42));
    if ((is_weakened() || (it().level != 0 && chance(2) != 0)) && chance(2) == 0) choose();
}

void Buyon::wait() {
    do_not_sink();
    if (--it().timer != 0) return;
    it().timer = in_16_bits(by_level(84, 42, 42, 42));
    choose();
}

void Buyon::begin_to_grab() {
    start(&Buyon::grab, opens_arms);
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(16, 12, 12, 12));
    it().more().stands_firm = true;
}

void Buyon::grab() {
    PlacedFlags& more = it().more();
    if (it().step == reaches_out && more.has_caught) {
        it().step = seizes;
        it().flags.picture_was_lost = true;
        it().timer = 3;
        strike(55);
        more.catches = true;
        return;
    }
    if (it().step == lets_go && it().age == 160) it().shake_time = 8;
    if (!ended()) return;
    switch (it().step) {
        case opens_arms:
            if (--it().timer == 0) it().step = reaches_out;
            return;
        case seizes:
            it().step = shakes_him;
            it().flags.repeats = true;
            it().timer = 6;
            return strike(56);
        case shakes_him:
            if (--it().timer != 0) return;
            it().step = lets_go;
            it().flags.repeats = false;
            return strike(57);
        case lets_go:
            more.catches = false;
            [[fallthrough]];
        case reaches_out:
            more.stands_firm = false;
            return begin_to_wait();
        default: return;
    }
}

void Buyon::begin_to_attack(Attack attack) {
    it().own_time = in_16_bits(attack);
    start(&Buyon::attack, breathes_in);
    it().set_speed(0, 0);
    it().timer = in_16_bits(attack >= spits_downwards ? by_level(12, 10, 8, 8) : by_level(4, 4, 3, 3));
    it().more().stands_firm = true;
}

void Buyon::attack() {
    switch (it().step) {
        case breathes_in:
            if (!ended()) return;
            it().step = holds_breath;
            it().flags.repeats = true;
            return;
        case holds_breath:
            if (ended() && --it().timer == 0) begin_to_spit();
            return;
        case spits: return spit();
        default: return;
    }
}

void Buyon::begin_to_spit() {
    it().step = spits;
    around_.play(spits_sound);
    switch (it().own_time) {
        case spits_once: it().timer = 3; return;
        case spits_quickly: it().timer = 5; return spit_quickly(5);
        case spits_downwards:
            it().timer = 12;
            it().count = 192;
            return;
        case spits_upwards:
            it().timer = 16;
            it().count = 448;
            return;
        default: return;
    }
}

void Buyon::spit_at_him(int speed, int waits) { around_.make(std::make_unique<Spittle>(around_, it(), Spittle::Plan{.speed = speed, .at_him = true, .waits = waits})); }

void Buyon::spit_quickly(int times) {
    for (int i = 0; i < times; ++i) spit_at_him(by_level(0x460, 0x4d0, 0x4e0, 0x4e0), 4 + i * 6);
}

void Buyon::spit_towards(int angle) {
    constexpr int straight_up = engine::full_turn * 3 / 4;
    around_.make(std::make_unique<Spittle>(around_, it(), Spittle::Plan{.speed = 0x280, .angle = (straight_up - angle) & (engine::full_turn - 1)}));
}

void Buyon::spit() {
    const bool is_time = it().age == 64;
    switch (it().own_time) {
        case spits_once:
            if (is_time) spit_at_him(by_level(0x320, 0x360, 0x3a0, 0x3a0), 0);
            break;
        case spits_downwards:
        case spits_upwards:
            it().count = in_16_bits(it().count + (it().own_time == spits_downwards ? 2 : -2));
            if (is_time) spit_towards(it().count);
            break;
        default: break;
    }
    if (ended() && --it().timer == 0) begin_to_rest();
}

void Buyon::begin_to_rest() {
    start(&Buyon::rest, rests);
    it().flags.repeats = false;
    it().set_speed(0, 0);
    it().timer = in_16_bits(it().own_time >= spits_downwards ? by_level(48, 32, 20, 20) : by_level(32, 24, 20, 16));
    it().more().stands_firm = false;
    it().own_time = 0;
}

void Buyon::rest() {
    if (ended() && --it().timer == 0) begin_to_wait();
}

void Buyon::feel_wind(bool blows) {
    const Reaction now = reaction();
    if (blows) {
        if (it().step < is_frozen || now == Reaction::dizzy) freeze();
        return;
    }
    const bool is_cold = it().step == is_frozen || it().step == first_hit || it().step == first_hit + 1;
    if (!is_cold || it().health <= 0 || it().held_by != ThingName::nobody) return;
    if (now == Reaction::dizzy || now == Reaction::doomed)
        it().step = thaws;
    else
        thaw();
}

void Buyon::freeze() {
    PlacedFlags& more = it().more();
    more.catches = false;
    if (it().health <= 0) return begin_to_melt();
    start(&Buyon::stay_frozen, is_frozen);
    it().set_speed(0, 0);
    freezes_ = true;
    more.never_dizzy = true;
    it().flags.no_hits = it().flags.guards = more.stands_firm = more.cannot_be_held = false;
    it().timer = 64;
}

void Buyon::thaw() {
    PlacedFlags& more = it().more();
    more.catches = false;
    start(&Buyon::end_thawing, thaws);
    it().set_speed(0, 0);
    more.never_dizzy = false;
    it().flags.no_hits = more.cannot_be_held = true;
}

void Buyon::end_thawing() {
    if (!ended()) return;
    it().flags.no_hits = false;
    freezes_ = false;
    begin_to_wait();
}

void Buyon::begin_to_melt() {
    start(&Buyon::melt, melts);
    it().set_speed(0, 0);
    it().flags.no_hits = true;
    it().more().is_solid = false;
}

void Buyon::melt() {
    if (it().step != melts || !ended()) return;
    count_beaten(it(), place(), around_);
    it().more().unknown_14 = true;
    it().step = is_gone;
}

bool BuyonsArm::enter() {
    begin_as_look();
    ThingState::Flags& flags = me().flags;
    flags.is_still = flags.stays_when_far = flags.goes_through = flags.goes_with_owner = true;
    me().sprite.palette = maker()->sprite.palette;
    give_picture(10, {0, 0}, InOrder{16});
    return true;
}

void BuyonsArm::behave() {
    const auto* const buyon = static_cast<const PlacedState*>(owner());
    if (buyon == nullptr) return;
    const bool is_seen = buyon->step == Buyon::reaches_out || buyon->step == Buyon::seizes;
    me().sprite.show({pictures, static_cast<std::uint8_t>(is_seen ? 5 : 0)});
    me().flags.hidden = !is_seen;
    me().sprite.flags.keeps_tiles = !is_seen;
}

bool Spittle::enter() {
    begin_as_shot();
    ThingState::Flags& flags = me().flags;
    flags.shares_tiles = true;
    if (!give_picture(128, {pictures, 23})) return false;
    flags.goes_through = flags.never_falls = flags.repeats = true;
    put_before({10, -30});
    strike(58);
    int angle = plan_.angle;
    if (plan_.at_him) {
        const ThingState& goal = *around_.find(static_cast<const PlacedState*>(maker())->opponent);
        angle = engine::direction(in_16_bits((goal.place.x - me().place.x) >> 8), in_16_bits((goal.place.y - me().place.y) >> 8)) >> 6;
    }
    const auto at = static_cast<std::size_t>(angle);
    me().set_speed(engine::sine_wave()[at + engine::full_turn / 4] * plan_.speed >> 14, engine::sine_wave()[at] * plan_.speed >> 14);
    me().timer = in_16_bits(plan_.waits);
    if (plan_.waits != 0) flags.is_still = flags.no_hits = flags.hidden = true;
    if (around_.shows_nothing()) flags.ends_with_level = flags.no_hits = true;
    return true;
}

void Spittle::behave() {
    if (me().timer != 0 && --me().timer == 0) me().flags.is_still = me().flags.no_hits = me().flags.hidden = false;
    if (owner() == nullptr || me().contact.ground) {
        me().flags.gone = true;
        return;
    }
    if (me().flags.ended) me().sprite.variant = me().sprite.variant == 23 ? 22 : 23;
}

ColdWind::~ColdWind() { around_.tools().display.hide_windows(); }

void ColdWind::begin() {
    name_ = around_.name_of(buyon_.state());
    for (int i = 0; i < 2; ++i) {
        const PlacedState* const ice = around_.place({.kind = static_cast<int>(PlacedKind::ice_block), .variant = 0, .level = place_.level, .colour = place_.colour, .x = place_.x - 212, .y = place_.y - i * 32 + 24});
        if (ice != nullptr) stripes_[static_cast<std::size_t>(i)].ice = around_.name_of(*ice);
    }
    if (around_.shows_nothing()) return;
    show_brighter();
    around_.tools().display.hide_windows();
    time_ = 64;
}

void ColdWind::show_brighter() {
    constexpr int but_the_first = 0x3e;
    around_.tools().display.shade_and_mix_sprites(engine::Display::Shade::white, but_the_first, 8, engine::Display::everything, {});
}

void ColdWind::forget_who_has_gone() {
    const auto look = [this](ThingName& name) {
        if (const ThingState* const thing = around_.find(name); thing == nullptr || thing->flags.gone) name = ThingName::nobody;
    };
    look(name_);
    for (Stripe& stripe : stripes_) look(stripe.ice);
}

bool ColdWind::blows_through(const Stripe& stripe) {
    const ThingState* const ice = around_.find(stripe.ice);
    return ice != nullptr && ice->count != 0;
}

bool ColdWind::step(const Input&) {
    if (!has_begun_) {
        forget_who_has_gone();
        if (around_.shows_nothing() || ++time_ <= 32) return true;
        show_brighter();
        around_.tools().display.hide_windows();
        has_begun_ = true;
        return true;
    }
    const bool blows = std::ranges::any_of(stripes_, [this](const Stripe& stripe) { return blows_through(stripe); });
    const bool was_seen = std::ranges::any_of(stripes_, &Stripe::is_seen);
    forget_who_has_gone();
    if (name_ != ThingName::nobody) buyon_.feel_wind(was_seen);
    if (blows || was_seen) {
        for (Stripe& stripe : stripes_) blow(stripe);
        show_stripes();
    } else {
        hide_stripes();
    }
    if (!is_over()) return true;
    around_.tools().sound.stop(wind_sound);
    if (name_ == ThingName::nobody || std::ranges::any_of(stripes_, [](const Stripe& stripe) { return stripe.steps != 0; })) return true;
    around_.tools().display.stop_effect();
    return false;
}

bool ColdWind::is_over() { return around_.player().health <= 0 || (name_ != ThingName::nobody && static_cast<const PlacedState&>(buyon_.state()).health <= 0); }

void ColdWind::blow(Stripe& stripe) {
    const ThingState* const ice = around_.find(stripe.ice);
    if (ice == nullptr) return;
    if (ice->count != 0 && !is_over()) {
        constexpr int longest = 0x200;
        stripe.is_seen = true;
        stripe.length = std::min(stripe.length + 16, longest);
        stripe.half_height = std::min(stripe.half_height + 2, stripe.length > 200 ? 16 : 4);
        stripe.steps = std::min(stripe.steps + 1, 8);
        return place(stripe, *ice);
    }
    if (!stripe.is_seen) return;
    if ((around_.level().steps & 1) != 0) stripe.half_height = std::max(stripe.half_height - 1, 0);
    place(stripe, *ice);
    if (stripe.half_height == 0) stripe = {.ice = stripe.ice, .right = stripe.right, .top = 160, .bottom = 160};
}

void ColdWind::place(Stripe& stripe, const ThingState& ice) {
    constexpr int screen_width = 240;
    stripe.right = std::min(ice.sprite.x + stripe.length, screen_width);
    stripe.top = std::max(ice.sprite.y - 1 - stripe.half_height, 0);
    stripe.bottom = std::max(ice.sprite.y - 1 + stripe.half_height, 0);
}

void ColdWind::show_stripes() {
    std::array<std::optional<engine::Display::Rectangle>, 2> where;
    for (std::size_t i = 0; i < where.size(); ++i)
        if (const Stripe& stripe = stripes_[i]; stripe.steps != 0) where[i] = {.top = stripe.top, .right = stripe.right, .bottom = stripe.bottom};
    around_.tools().display.show_effect_in(where);
    show_brighter();
}

void ColdWind::hide_stripes() {
    engine::Display& display = around_.tools().display;
    display.hide_windows();
    for (const int number : {0, 1}) display.move_window(number, 0, 0, 0, 0);
    display.set_fade(0);
}

}  // namespace game
