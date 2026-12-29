#include "Game/Things/Pictures/Puff.hpp"

#include "Game/Things/ThingData.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int smoke = 79;
constexpr int sparks = 69;
constexpr int trail_of_dust = 70;
constexpr int pieces = 74;
constexpr int usual_speed = 16;
constexpr std::uint32_t tiles = engine::SpriteList::sprite_tiles + 0x1800;  // all of these pictures are always there
constexpr int palette = 4;

Body::Pair turned(Body::Pair pair, bool left) { return {left ? -pair.x : pair.x, pair.y}; }

}  // namespace

Puff::Plan Puff::dust(const Maker& maker) {
    return {.animation = {smoke, 5}, .speed = {-160, -128}, .acceleration = {2, 2}, .end = Plan::End::hides_last, .belongs_to_scene = true, .leaves_trail = maker.is_player};
}
Puff::Plan Puff::short_dust() { return {.animation = {smoke, 5}, .speed = {-160, -128}, .acceleration = {2, 2}, .end = Plan::End::hides_last, .belongs_to_scene = true}; }
Puff::Plan Puff::dust_at_feet() {
    return {.animation = {smoke, 5}, .speed = {-416, -128}, .acceleration = {22, 4}, .end = Plan::End::stays_then, .belongs_to_scene = true, .twin = true};
}
Puff::Plan Puff::trail() { return {.animation = {trail_of_dust, 0}, .speed = {-160, -256}, .acceleration = {8, 8}, .end = Plan::End::hides_last, .belongs_to_scene = true}; }
Puff::Plan Puff::drop() {
    return {.animation = {smoke, 1}, .acceleration = {0, 16}, .end = Plan::End::time, .steps = 9, .repeats = true, .belongs_to_scene = true, .early = true};
}
Puff::Plan Puff::moving(engine::AnimationName animation, Body::Pair speed, Body::Pair acceleration, Surroundings& around) {
    return {.animation = animation, .speed = speed, .acceleration = acceleration, .belongs_to_scene = true, .goes_with_level = around.shows_nothing()};
}

Puff::Puff(const ScreenTools& tools, Surroundings& around, const Maker& maker, From from, const Plan& plan)
    : tools_(tools), around_(around), maker_(maker.name), plan_(plan), start_(maker.place), left_(plan.steps) {
    const int animation = plan.animation.number;
    const bool in_front = animation == sparks || (animation >= 71 && animation <= 74);
    sprite_ = {.animation = plan.animation, .running = {0, 0xff}, .order = in_front ? 6 : 7, .priority = in_front ? 1 : 2, .mirrored = maker.looks_left, .place = tiles,
               .palette = palette, .keeps_tiles = true, .keeps_colours = true};
    const Body::Pair offset = turned({from.x * parts_of_pixel, from.y * parts_of_pixel}, maker.looks_left);
    body_.place = body_.before = {maker.place.x + offset.x, maker.place.y + offset.y};
    body_.speed = turned(plan.speed, maker.looks_left);
    body_.acceleration = turned(plan.acceleration, maker.looks_left);
    body_.looks_left = maker.looks_left;
    body_.goes_through = true;
    plan_.belongs_to_scene |= maker.belongs_to_scene;
}

bool Puff::step(const Input&) {
    const bool runs = !around_.everybody_stops() && (plan_.belongs_to_scene || !around_.most_stop());
    if (runs) {
        if (gone_) return false;
        if (plan_.goes_with_level && around_.is_over()) gone_ = true;
    }
    if (!around_.is_near(body_.place)) gone_ = true;
    if (runs) {
        behave();
        if (plan_.end != Plan::End::stays_then || !ended_) move();
    }
    if (plan_.twin && gone_) return true;
    animate();
    show(body_.place);
    if (plan_.twin) {
        sprite_.mirrored = !sprite_.mirrored;
        show({2 * start_.x - body_.place.x, body_.place.y});
        sprite_.mirrored = !sprite_.mirrored;
    }
    return true;
}

void Puff::behave() {
    constexpr int age_of_trail = 3 * usual_speed;
    if (plan_.leaves_trail && age_ == age_of_trail)
        around_.add(std::make_unique<Puff>(tools_, around_, Maker{.place = body_.place, .looks_left = body_.looks_left, .belongs_to_scene = true, .is_player = false, .name = 0}, From{}, trail()));
    if (plan_.end == Plan::End::time) {
        if (--left_ < 0) gone_ = true;
    } else if (ended_) {
        gone_ = true;
        if (plan_.end == Plan::End::hides_last) hidden_ = true;
    }
}

void Puff::move() {
    body_.before = body_.place;
    body_.speed.x += body_.acceleration.x;
    body_.speed.y += body_.acceleration.y;
    body_.place.x += body_.speed.x;
    if (!plan_.twin) body_.place.x = around_.go_round(body_.place.x);
    body_.place.y += body_.speed.y;
}

void Puff::animate() {
    const auto begin_again = [&] {
        sprite_.running.variant = 0xff;
        age_ = 0;
        tools_.animator.step(sprite_);
    };
    if (around_.pictures_were_lost() && !tools_.animator.start_at(sprite_, age_ / usual_speed) && plan_.repeats) begin_again();

    const bool waits = around_.everybody_stops() || (!plan_.belongs_to_scene && around_.most_stop());
    sprite_.speed = waits ? 0 : usual_speed;
    if (!waits && sprite_.running != sprite_.animation) age_ = 0;
    ended_ = !tools_.animator.step(sprite_);
    if (!ended_)
        age_ += sprite_.speed;
    else if (plan_.repeats && !waits)
        begin_again();
    sprite_.speed = usual_speed;
}

void Puff::show(Body::Pair place) {
    if (hidden_) return;
    const Body::Pair corner = around_.corner();
    sprite_.x = static_cast<std::int16_t>((place.x >> 8) - corner.x);
    sprite_.y = static_cast<std::int16_t>((place.y >> 8) - corner.y);
    tools_.sprites.show(sprite_, true);
}

Spark::Spark(const ScreenTools& tools, Surroundings& around, const Maker& maker, Body::Pair place)
    : Puff(tools, around, maker, {}, {.animation = {sparks, 3}, .end = Plan::End::time, .steps = 8}) {
    body_.place = body_.before = place;
}

void Spark::begin() {
    const SparkWay& way = around_.data().sparks().at(static_cast<std::size_t>(tools_.random.next() % 4));
    body_.speed = turned(way.speed, body_.looks_left);
    body_.acceleration = turned({-way.slowing.x, -way.slowing.y}, body_.looks_left);
    if (tools_.random.next() % 2 != 0) {
        body_.speed.y = -body_.speed.y;
        body_.acceleration.y = -body_.acceleration.y;
    }
}

Debris::Debris(const ScreenTools& tools, Surroundings& around, const Maker& maker, From from, Kind kind, Start start)
    : Puff(tools, around, {.place = maker.place, .looks_left = maker.looks_left, .belongs_to_scene = false, .is_player = false, .name = maker.name}, from,
           {.animation = {pieces, static_cast<std::uint8_t>(kind == Kind::any_of_five ? 4 : 1)}, .end = Plan::End::time, .repeats = true, .goes_with_level = around.shows_nothing(), .early = true}),
      kind_(kind), start_kind_(start) {
    body_.gravity = 64;
    body_.fastest_fall = 0x680;
}

void Debris::begin() {
    const auto one_of = [&](int count) {
        const int part = 0xffff / count;
        const int chance = tools_.random.next();
        return std::min(chance / part, count - 1);
    };
    const int which = kind_ == Kind::any_of_two ? tools_.random.next() % 2 : one_of(kind_ == Kind::any_of_three ? 3 : 5);
    sprite_.animation.variant = static_cast<std::uint8_t>(sprite_.animation.variant + which);
    if (start_kind_ == Start::only_falls) return;
    const int aside = tools_.random.next() % 1024 - 512;
    body_.speed.x = body_.looks_left ? -aside : aside;
    if (start_kind_ == Start::flies_up) body_.speed.y = tools_.random.next() % 512 - 1088;
}

void Debris::behave() {
    constexpr int slowing = 6;
    constexpr int blinks_after = 12;
    int& aside = body_.speed.x;
    aside = aside < 0 ? std::min(aside + slowing, 0) : std::max(aside - slowing, 0);
    if (since_jump_ == 0) {
        if (body_.speed.y > 0 && body_.contact.ground) {
            body_.speed.y = tools_.random.next() % 256 - 640;
            since_jump_ = 1;
        }
    } else if (++since_jump_ > blinks_after) {
        hidden_ = (since_jump_ & 2) == 0;
    }
}

void Debris::move() {
    body_.speed.y = std::min(body_.speed.y + body_.gravity, body_.fastest_fall);
    Puff::move();
    around_.touch(body_, maker_);
}

Puff::Maker Puff::Maker::of(const ThingState& thing, Surroundings& around) {
    return {.place = thing.place, .looks_left = thing.flags.looks_left, .belongs_to_scene = thing.flags.belongs_to_scene, .is_player = thing.kind == ThingState::Kind::player,
            .name = static_cast<std::uint32_t>(around.name_of(thing))};
}

void puff(Surroundings& around, const ThingState& maker, Puff::From from, const Puff::Plan& plan) {
    around.add(std::make_unique<Puff>(around.tools(), around, Puff::Maker::of(maker, around), from, plan));
}

void dust(Surroundings& around, const ThingState& maker, Puff::From from) { puff(around, maker, from, Puff::dust(Puff::Maker::of(maker, around))); }

void spark(Surroundings& around, const ThingState& maker, Body::Pair place) { around.add(std::make_unique<Spark>(around.tools(), around, Puff::Maker::of(maker, around), place)); }

void debris(Surroundings& around, const ThingState& maker, Puff::From from, Debris::Kind kind, Debris::Start start, int colours) {
    auto piece = std::make_unique<Debris>(around.tools(), around, Puff::Maker::of(maker, around), from, kind, start);
    if (colours != 0) piece->set_palette(colours);
    around.add(std::move(piece));
}

}  // namespace game
