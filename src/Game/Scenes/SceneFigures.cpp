#include "Game/Scenes/SceneFigures.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Scenes/StoryScene.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int flies = 218;  // sounds
constexpr int brakes = 219;

constexpr int pixel = 256;
constexpr int fast = 4 * pixel;
constexpr int slow = 2 * pixel;
constexpr int right_of_screen = 400 * pixel;
constexpr int too_far = 116 * pixel;
constexpr int middle = 120 * pixel;
constexpr int left_of_screen = -80 * pixel;
constexpr int height = 30 * pixel;

}  // namespace

FlyingNimbus::FlyingNimbus(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int leaves, std::shared_ptr<bool> there)
    : tools_(tools), clock_(clock), leaves_(leaves), there_(std::move(there)), x_(right_of_screen), y_(height) {
    cloud_.animation = {172, 0};
    cloud_.place = tiles;
    cloud_.order = 1;
    cloud_.priority = 3;
    cloud_.mirrored = true;
}

bool FlyingNimbus::step(const Input&) {
    switch (state_) {
    case State::load:
        tools_.animator.step(cloud_);
        state_ = State::ready;
        return true;
    case State::ready:
        state_ = State::comes;
        return true;
    default:
        break;
    }
    move();
    draw();
    if (clock_.time() > leaves_ && state_ < State::leaves) state_ = state_ == State::comes ? State::goes : State::leaves;
    return state_ != State::gone;
}

void FlyingNimbus::move() {
    switch (state_) {
    case State::comes:
        if (x_ == right_of_screen) tools_.sound.start(flies);
        x_ -= fast;
        if (x_ <= too_far) state_ = State::turns_back;
        break;
    case State::turns_back:
        if (x_ == too_far) tools_.sound.start(brakes);
        x_ += slow;
        if (x_ < middle) break;
        *there_ = !clock_.skipped();
        state_ = State::waits;
        break;
    case State::waits: {
        constexpr int speed = 8;
        constexpr int up_and_down = 8;  // pixels
        angle_ = (angle_ + speed) % engine::full_turn;
        y_ = height + (engine::sine(angle_) >> 6) * up_and_down;
        break;
    }
    case State::leaves:
        tools_.sound.start(flies);
        state_ = State::goes;
        [[fallthrough]];
    case State::goes:
        x_ -= fast;
        y_ = height;
        if (x_ < left_of_screen) state_ = State::gone;
        break;
    default:
        break;
    }
}

void FlyingNimbus::draw() {
    cloud_.x = static_cast<std::int16_t>(x_ >> 8);
    cloud_.y = static_cast<std::int16_t>(y_ >> 8);
    const bool goes_on = tools_.animator.step(cloud_);
    tools_.sprites.show(cloud_);
    if (!goes_on) cloud_.running = {};
}

FallingWish::FallingWish(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int ends, std::shared_ptr<bool> landed)
    : tools_(tools), clock_(clock), ends_(ends), landed_(std::move(landed)) {
    constexpr int place = 133;
    constexpr int above_screen = -30;
    wish_.animation = {174, 0};
    wish_.place = tiles;
    wish_.order = 1;
    wish_.x = place;
    wish_.y = above_screen;
}

bool FallingWish::step(const Input&) {
    constexpr int speed = 2;
    constexpr int ground = 34;
    constexpr int lands = 706;  // a sound
    ++steps_;
    if (steps_ == 1) tools_.animator.step(wish_);
    if (steps_ <= 2) return true;
    if (wish_.y < ground) {
        wish_.y = static_cast<std::int16_t>(wish_.y + speed);
    } else if (!lies_) {
        lies_ = true;
        tools_.sound.start(lands);
        *landed_ = !clock_.skipped();
        wish_.animation.variant = 1;
        tools_.animator.step(wish_);
    }
    const bool goes_on = tools_.animator.step(wish_);
    tools_.sprites.show(wish_);
    if (!goes_on) wish_.running = {};
    return clock_.time() <= ends_;
}

namespace {

// For each of the two groups: where its clouds begin, and how far each rises in a step, in quarters of a pixel
struct CloudsLook {
    int x[Clouds::groups][Clouds::clouds];
    int y[Clouds::groups][Clouds::clouds];
    int speed[Clouds::groups][Clouds::clouds];
};
constexpr CloudsLook looks[]{
    {{{35, 48, 60, 65}, {30, 45, 65, 85}}, {{96, 96, 96, 96}, {96, 96, 96, 96}}, {{1, 2, 1, 3}, {3, 1, 2, 2}}},
    {{{165, 178, 190, 195}, {160, 175, 195, 215}}, {{96, 96, 96, 96}, {96, 96, 96, 96}}, {{1, 2, 1, 3}, {3, 1, 2, 2}}},
    {{{175, 188, 200, 205}, {170, 185, 205, 225}}, {{85, 55, 60, 95}, {75, 60, 55, 70}}, {}},
};
constexpr int gas_palette = 8;

}  // namespace

Clouds::Clouds(const ScreenTools& tools, std::uint32_t tiles, Kind kind, std::function<Now()> now) : tools_(tools), kind_(kind), now_(std::move(now)) {
    for (std::size_t i = 0; i < groups; ++i) {
        engine::Sprite& cloud = groups_[i].cloud;
        cloud.animation = {171, 0};
        cloud.place = tiles + static_cast<std::uint32_t>(i) * size / 2;
        cloud.order = 2;
        cloud.priority = 1;
        cloud.keeps_colours = kind != Kind::smoke;
    }
}

void Clouds::begin() {
    constexpr int half_speed = 8;
    for (Group& group : groups_) tools_.animator.step(group.cloud);
    if (kind_ == Kind::smoke) return;
    const engine::Json table = tools_.assets.table("scenes/35");
    tools_.palettes.load_sprites(engine::read_colours(table["colours"]["gas"]), gas_palette * 16);
    for (Group& group : groups_) group.cloud.speed = half_speed;
}

bool Clouds::step(const Input&) {
    constexpr int period = 48;
    constexpr int sound_period = 16;
    constexpr int hisses = 410;  // a sound
    constexpr int enough = 2;
    const Now now = now_();
    if (now == Now::not_yet) return true;
    rise();
    if (kind_ == Kind::smoke ? now == Now::over && time_ == 0 : now == Now::over || ended_ > enough) return false;
    for (Group& group : groups_) draw(group);
    time_ = (time_ + 1) % period;
    if (kind_ != Kind::smoke && ++sound_time_ == sound_period) {
        tools_.sound.start(hisses);
        sound_time_ = 0;
    }
    return true;
}

void Clouds::rise() {
    const CloudsLook& look = looks[static_cast<std::size_t>(kind_)];
    for (std::size_t i = 0; i < groups; ++i)
        for (std::size_t cloud = 0; cloud < clouds; ++cloud) {
            Group& group = groups_[i];
            if (time_ == 0) {
                group.x[cloud] = look.x[i][cloud];
                group.y[cloud] = look.y[i][cloud] * pixel;
            }
            group.y[cloud] -= look.speed[i][cloud] * (pixel / 4);
        }
}

void Clouds::draw(Group& group) {
    const bool goes_on = tools_.animator.step(group.cloud);
    if (!goes_on) ++ended_;
    for (std::size_t i = 0; i < clouds; ++i) {
        group.cloud.x = static_cast<std::int16_t>(group.x[i]);
        group.cloud.y = static_cast<std::int16_t>(group.y[i] >> 8);
        if (goes_on) tools_.sprites.show(group.cloud);
    }
    if (!goes_on) group.cloud.running = {};
}

void show_clouds(StoryScene& scene, std::uint32_t tiles, Clouds::Kind kind, std::size_t first_part, std::size_t last_part) {
    const auto now = [&scene, first_part, last_part] {
        const std::size_t part = scene.part_number();
        return part < first_part ? Clouds::Now::not_yet : part > last_part ? Clouds::Now::over : Clouds::Now::there;
    };
    scene.show_figure(std::make_unique<Clouds>(scene.tools(), tiles, kind, now));
}

Halo::Halo(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int ends, Side side)
    : tools_(tools), clock_(clock), ends_(ends), side_(side) {
    constexpr int usual_order = 9;
    constexpr int order_after_map = 29;
    ring_.animation = {176, 0};
    ring_.place = tiles;
    ring_.order = tools.saves.now().map_reason == 0 ? usual_order : order_after_map;
    ring_.palette = palette;
    ring_.keeps_colours = true;
    ring_.mirrored = side == Side::left;
}

bool Halo::step(const Input&) {
    if (++steps_ == 1) {
        follow();
        tools_.animator.step(ring_);
    }
    if (steps_ <= 2) return true;
    follow();
    const bool goes_on = tools_.animator.step(ring_);
    tools_.sprites.show(ring_);
    if (!goes_on) ring_.running = {};
    return clock_.time() <= ends_ || clock_.skipped();
}

void Halo::follow() {
    const int background = side_ == Side::left ? 2 : 3;
    const int above_head_x = side_ == Side::left ? 67 : 189;
    constexpr int above_head_y = 56;
    ring_.x = static_cast<std::int16_t>(above_head_x - tools_.display.scroll_x(background));
    ring_.y = static_cast<std::int16_t>(above_head_y - tools_.display.scroll_y(background));
}

FallingStones::FallingStones(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int ends)
    : tools_(tools), clock_(clock), ends_(ends) {
    constexpr std::uint32_t tiles_of_stone = 9 * 32;
    constexpr int first_places[stones]{-41, 66, -27, 15, -68, -13, 34, -79};
    constexpr int below = 120;
    for (std::size_t i = 0; i < stones; ++i) {
        engine::Sprite& sprite = stones_[i].sprite;
        sprite.animation = {139, static_cast<std::uint8_t>(40 + i % 2)};
        sprite.place = tiles + static_cast<std::uint32_t>(i) * tiles_of_stone;
        sprite.order = 2;
        sprite.palette = 1;
        sprite.priority = 3;
        stones_[i].x = first_places[i];
        stones_[i].y = below;
    }
}

bool FallingStones::step(const Input&) {
    if (loaded_ < stones) {
        tools_.animator.step(stones_[loaded_++].sprite);
        return true;
    }
    move();
    if (loaded_ == stones) {
        ++loaded_;
        return true;
    }
    draw();
    return clock_.time() <= ends_;
}

void FallingStones::move() {
    constexpr int lowest = 110;
    constexpr int waits[]{6, 3, 4, 5, 2, 8, 4, 2, 5, 2, 5, 3, 1, 4, 7, 1};
    const int number = static_cast<int>(tools_.random.next() % 256);
    for (std::size_t i = 0; i < stones; ++i) {
        Stone& stone = stones_[i];
        if (stone.y <= lowest) {
            stone.y += stone.speed + static_cast<int>(i % 2);
            continue;
        }
        switch (stone.state) {
        case State::falls:
            stone.wait = waits[number % 16] * 8;
            stone.state = State::waits;
            break;
        case State::waits:
            if (--stone.wait <= 0) stone.state = State::starts;
            break;
        case State::starts:
            stone.x = number > 220 ? number - 220 : number;
            if (stone.x <= 10) stone.x += 20;
            stone.y = 0;
            stone.speed = number % 4 + 2;
            stone.state = State::falls;
            break;
        }
    }
}

void FallingStones::draw() {
    for (Stone& stone : stones_) {
        stone.sprite.x = static_cast<std::int16_t>(stone.x);
        stone.sprite.y = static_cast<std::int16_t>(stone.y);
        const bool goes_on = tools_.animator.step(stone.sprite);
        tools_.sprites.show(stone.sprite);
        if (!goes_on) stone.sprite.running = {};
    }
}

}  // namespace game
