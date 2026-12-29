#include "Game/Enemies/Machines/SpyCamera.hpp"

#include "Engine/Assets/Assets.hpp"
#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Levels/Level.hpp"
#include "Game/Things/Shots.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int front = static_cast<int>(Layer::front);
constexpr std::uint32_t switches = Level::switches_of(Layer::front, Level::own_scroll | Level::not_drawn);
constexpr int side = 32;  // of the map, in cells
constexpr int rows = 8;   // of the light
constexpr int first_tile = 0x3df;

void clear_light(engine::Display& display) {
    constexpr std::array<std::uint16_t, side> nothing{};
    for (int y = 0; y < rows; ++y) display.show_cells_in(map_of(Layer::front), y, nothing);
}

}  // namespace

bool SpyCamera::enter() {
    set_up();
    it_calls_ = it().variant;
    use_looks(it().variant != shoots ? "spy-camera" : "spy-camera-2");
    it().more().is_machine = it().more().cannot_turn = true;
    look_at_player();
    if ((place().flags & looks_the_other_way) != 0) it().flags.looks_left = !it().flags.looks_left;
    it().set_box({-8, -8, 8, 8});
    if (!give_picture(it().variant != shoots ? 9 : 20, {154, 0})) return false;
    begin_to_watch();
    return true;
}

void SpyCamera::leave() {
    if (it().more().own_30 && calls()) around_.count_beaten(group(), -1);
    if (it().more().own_29) fade_back(-0xf00);
    Enemy::leave();
}

void SpyCamera::redden() {
    engine::ColourFade& fade = around_.tools().fades.start(0, engine::ColourFades::Way::to_white);
    fade.kind = engine::ColourFade::Kind::redder;
    fade.speed = 0x100;
    fade.target = 8;
    it().more().own_29 = true;
}

void SpyCamera::fade_back(int speed) {
    engine::ColourFade& fade = around_.tools().fades.start(0, engine::ColourFades::Way::from_white);
    fade.kind = engine::ColourFade::Kind::redder;
    fade.speed = static_cast<std::int16_t>(speed);
    fade.position = 0x800;
    fade.level = 8;
}

void SpyCamera::hang_there() { it().flags.repeats = it().flags.never_falls = it().flags.is_still = true; }

void SpyCamera::begin_to_watch() {
    if (is_off()) return switch_off();
    if (!does(&SpyCamera::shoot)) around_.make(std::make_unique<SpyLight>(around_, *this, it()));
    start(&SpyCamera::watch, 0);
    hang_there();
    it().timer = static_cast<std::int16_t>(by_level(180, 120, 90, 60));
}

bool SpyCamera::sees_player() {
    constexpr int far_below = 72;
    const auto pixels = [](int distance) { return static_cast<std::int16_t>(distance >> 8); };
    const int x = pixels(opponent().place.x - it().place.x);
    const int y = pixels(opponent().place.y - it().place.y);
    if (y > far_below) return false;
    // A full circle is 256 here
    const int angle = static_cast<std::int16_t>(engine::direction(static_cast<std::int16_t>(x), static_cast<std::int16_t>(y))) >> 8;
    const int from_edge = angle - (it().flags.looks_left ? 87 : 19);
    return from_edge >= 0 && from_edge <= 24;
}

void SpyCamera::watch() {
    if (sees_player()) return raise_alarm();
    if (--it().timer == 0) begin_to_turn();
}

void SpyCamera::begin_to_turn() {
    start(&SpyCamera::turn, 1);
    it().flags.never_falls = it().flags.is_still = true;
    if (it().level > 1) it().sprite.speed = 32;
}

void SpyCamera::turn() {
    if (!it().flags.ended) return;
    it().flags.looks_left = !it().flags.looks_left;
    begin_to_watch();
}

void SpyCamera::raise_alarm() {
    start(&SpyCamera::alarm, 2);
    hang_there();
    it().timer = static_cast<std::int16_t>(by_level(3, 2, 1, 1));
    redden();
    around_.play(603);
}

void SpyCamera::alarm() {
    constexpr int fades_back = 8;
    constexpr int is_over = 24;
    if (++it().count == fades_back) {
        fade_back(-0x100);
        it().more().own_29 = false;
    }
    if (it().count != is_over) return;
    it().count = 0;
    if (--it().timer != 0) return redden();
    if (!calls()) return begin_to_shoot();
    around_.count_beaten(group());
    it().more().own_30 = true;
    switch_off();
}

void SpyCamera::begin_to_shoot() {
    start(&SpyCamera::shoot, 3);
    hang_there();
    it().flags.no_hits = false;
    it().timer = 3;
}

void SpyCamera::shoot() {
    if (!it().flags.ended) return;
    constexpr int quarter = engine::full_turn / 4;
    const int speed = chance(256) + 0x300;
    const int angle = chance(64) + 48;
    const auto part = [&](int at) { return speed * engine::sine_wave()[static_cast<std::size_t>(at)] >> 14; };
    around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {10, 10}, .speed = {part(angle + quarter), part(angle)}, .acceleration = {}, .strike = 45}));
    if (--it().timer == 0) begin_to_watch();
}

void SpyCamera::switch_off() {
    start(&SpyCamera::be_off, 0);
    hang_there();
    it().more().own_28 = true;
    it().flags.no_hits = false;
}

SpyLight::~SpyLight() { std::erase(all_, this); }

bool SpyLight::enter() {
    all_.push_back(this);
    begin_as_shot();
    me().kind = ThingState::Kind::placed;
    ThingState::Flags& flags = me().flags;
    flags.goes_through = flags.is_still = flags.never_stops = flags.belongs_to_scene = flags.never_falls = flags.no_hits = flags.stays_when_far = true;
    picture_ = around_.tools().assets.picture(flags.looks_left ? "level/light-to-the-left" : "level/light-to-the-right");
    picture_.move_tiles(first_tile);
    show_light();
    return true;
}

void SpyLight::show_light() {
    constexpr int tile_size = 32;
    around_.whole_level().set_switches(switches);
    around_.tools().display.load_tiles(front, picture_.tiles, first_tile * tile_size);
}

void SpyLight::take_place() {
    constexpr int width = 72 * parts_of_pixel;
    constexpr int beside = 4 * parts_of_pixel;
    // If the camera went in the same step, the original asks nobody for a place, and gets this number. The light is far away then, and goes with the next step.
    constexpr auto of_nobody = static_cast<std::int32_t>(0xe3a02004);
    const ThingState* const lamp = owner();
    const Body::Pair place = lamp == nullptr ? Body::Pair{of_nobody, of_nobody} : lamp->place;
    me().flags.looks_left = lamp != nullptr && lamp->flags.looks_left;
    me().place = {place.x + (me().flags.looks_left ? -width - beside : beside), place.y - beside};
    const Body::Pair camera = around_.camera();
    around_.whole_level().scroll(Layer::front) = {camera.x - (me().place.x >> 8), camera.y - (me().place.y >> 8)};
}

void SpyLight::behave() {
    if (begins_) {
        begins_ = false;
        take_place();
        me().timer = 1;  // it has to be drawn, wherever it is
        return;
    }
    if (owner() == nullptr || !camera_.has_light()) return end();
    if (this != all_.back()) return;
    engine::Display& display = around_.tools().display;
    constexpr int all_but_it = 0x3d;
    display.show_background(front, true);
    display.choose_mixed(1 << front, all_but_it);
    display.set_mix({12, 8});
    const Point& scroll = around_.whole_level().scroll(Layer::front);
    me().before = {scroll.x, scroll.y};
    take_place();
    me().set_speed(scroll.x, scroll.y);
    const bool is_seen = scroll.x >= -240 && scroll.x <= 64 && scroll.y >= -224 && scroll.y <= 64;
    if (!is_seen) display.show_background(front, false);
    display.call_in_blank([] {
        if (!all_.empty()) all_.back()->draw_cells();
    });
}

void SpyLight::end() {
    engine::Display& display = around_.tools().display;
    me().flags.gone = true;
    const bool was_drawn = this == all_.back();
    std::erase(all_, this);
    if (!all_.empty()) {
        if (!was_drawn) return;
        SpyLight& next = *all_.back();
        next.show_light();
        next.me().timer = 1;  // all of it has to be drawn
        return;
    }
    around_.whole_level().clear_switches(switches);
    around_.whole_level().show_layers();
    display.show_background(0, true);
    around_.whole_level().scroll(Layer::front) = {0, 0};
    display.set_mix({0, 0});
    display.stop_effect();
    clear_light(display);
}

// Only the part that is on the screen, because the map begins again beyond its edge
void SpyLight::draw_cells() {
    constexpr int cell = 8;
    const auto cells_of = [](int pixels) { return pixels >> 3; };
    const int x = cells_of(me().speed.x);
    const int y = cells_of(me().speed.y);
    if (me().timer == 0 && x == cells_of(me().before.x) && y == cells_of(me().before.y)) return;
    me().timer = 0;
    engine::Display& display = around_.tools().display;
    clear_light(display);
    constexpr int seen_columns = 240 / cell + 1;
    constexpr int seen_rows = 160 / cell + 1;
    const int left = std::max(x, 0);
    const int top = std::max(y, 0);
    const int right = std::min(picture_.width, x + seen_columns);
    const int bottom = std::min(picture_.height, y + seen_rows);
    for (int row = top; row < bottom; ++row) {
        std::array<std::uint16_t, side> cells{};
        for (int column = left; column < right; ++column)
            cells[static_cast<std::size_t>(column)] = picture_.map[static_cast<std::size_t>(row * picture_.width + column)];
        display.show_cells_in(map_of(Layer::front), row, cells);
    }
}

}  // namespace game
