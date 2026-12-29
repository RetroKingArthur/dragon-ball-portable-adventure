#include "Game/Scenes/SceneEvents.hpp"

#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Scenes/StoryScene.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

using engine::Colour;
using Shade = engine::Display::Shade;
constexpr Colour black = 0;
constexpr Colour white = 0xffff;
constexpr Colour red = 31;
constexpr int all_but_the_text = 0x2d;  // layers
void colour_behind(const ScreenTools& tools, Colour colour) { tools.palettes.load_background({&colour, 1}, 0); }

class RedFlashes final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input& input) override {
        constexpr int flashes = 5;
        const ScreenTools& tools = scene.tools();
        switch (state_) {
        case State::start:
            scene.box().hide_mark();
            fade_.emplace(tools.display).begin_out(Shade::white, {.layers = all_but_the_text});
            state_ = State::whiten;
            break;
        case State::whiten:
            if (!fade_->step()) break;
            scene.end_part();
            colour_behind(tools, white);
            tools.display.show_background(2, false);
            tools.display.show_background(3, false);
            tools.display.stop_effect();
            state_ = State::flash;
            break;
        case State::flash:
            colour_behind(tools, ++time_ > 2 ? red : white);
            if (time_ <= 6) break;
            time_ = 0;
            if (++flashes_ == flashes) state_ = State::white_again;
            break;
        case State::white_again:
            colour_behind(tools, white);
            state_ = State::first_text;
            break;
        case State::first_text:
            if (!read_by_itself(scene, input)) break;
            scene.end_text();
            scene.begin_text();
            state_ = State::second_text;
            break;
        case State::second_text:
            if (!scene.box().step(input)) break;
            scene.end_text();
            return false;
        }
        scene.box().draw(state_ == State::second_text);
        return true;
    }

private:
    enum class State : std::uint8_t { start, whiten, flash, white_again, first_text, second_text };

    static bool read_by_itself(StoryScene& scene, Input input) {
        if (scene.box().complete()) input.pressed.set(Action::confirm);
        return scene.box().step(input);
    }

    State state_ = State::start;
    std::optional<engine::Fade> fade_;
    int time_ = 0;
    int flashes_ = 0;
};

class NimbusComes final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input&) override {
        constexpr int changes = 11;
        constexpr int over = 40;
        const ScreenTools& tools = scene.tools();
        scene.box().draw(false);
        if (changes_ < 0) {
            engine::Fade{tools.display}.begin_out(Shade::white, {.layers = all_but_the_text});
            tools.sound.start(lightning);
            changes_ = 0;
        } else if (changes_ < changes) {
            if (++time_ % 4 == 0) return true;
            tools.display.set_fade(tools.display.fade() == 0 ? engine::Display::full : 0);
            ++changes_;
        } else {
            tools.display.set_fade(0);
            if (++time_ > over) {
                come(scene);
                return false;
            }
        }
        return true;
    }

private:
    static constexpr int lightning = 708;  // a sound

    static void come(StoryScene& scene) {
        const StoryPictures& pictures = scene.pictures();
        scene.tools().random.next();  // the original draws one for each figure; this one has no use for it
        scene.show_figure(std::make_unique<FlyingNimbus>(scene.tools(), scene.clock(), scene.figure_tiles(), pictures.in_turn.start(5), pictures.figure_there));
        scene.end_part();
    }

    int changes_ = -1;  // between bright and dark
    int time_ = 0;
};

// The picture stays for a while
class QuietMoment final : public SceneEvent {
public:
    void begin(StoryScene& scene) override { colour_behind(scene.tools(), black); }
    bool step(StoryScene& scene, const Input&) override {
        constexpr int steps = 120;
        if (++time_ <= steps) return true;
        scene.end_part();
        return false;
    }
    bool can_be_skipped() const override { return false; }

private:
    int time_ = 0;
};

class ShenronComes final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        colour_behind(scene.tools(), black);
        scene.box().draw();
    }
    bool step(StoryScene& scene, const Input&) override {
        switch (state_) {
        case State::wait_for_pictures: {
            const StoryPictures& pictures = scene.pictures();
            if (pictures.single.status() != PictureTrack::Status::gone || !story::no_turn_there(pictures)) return true;
            state_ = State::lightning;
            [[fallthrough]];
        }
        case State::lightning:
            flash(scene.tools().display);
            break;
        case State::whiten:
            if (fade_->step() && scene.pictures().single.has_room()) come(scene);
            break;
        case State::appear: {
            const bool bright = fade_->step();
            slide(scene.tools().display);
            if (bright) state_ = State::slide_down;
            break;
        }
        case State::slide_down:
            slide(scene.tools().display);
            return height_ > 0;
        }
        return true;
    }
    bool can_be_skipped() const override { return state_ == State::slide_down; }

private:
    enum class State : std::uint8_t { wait_for_pictures, lightning, whiten, appear, slide_down };
    static constexpr int only_behind = 0x20;  // layers

    void flash(engine::Display& display) {
        constexpr int times[]{10, 18, 26, 34};
        for (const int background : {0, 2, 3}) display.show_background(background, false);
        if (flashes_ == std::size(times)) {
            fade_.emplace(display).begin_out(Shade::white, {.layers = only_behind});
            state_ = State::whiten;
            return;
        }
        const int since = ++time_ - times[flashes_];
        if (since == 0) {
            display.begin_fade(Shade::white, engine::Display::full / 2, only_behind);
        } else if (since == 1) {
            display.set_fade(engine::Display::full);
            ++flashes_;
        } else {
            display.begin_fade(Shade::black, engine::Display::full, only_behind);
        }
    }

    void come(StoryScene& scene) {
        constexpr int roars = 610;  // a sound
        fade_->begin_in(Shade::white, {.layers = 1});
        scene.show_next_single();
        scene.end_part();
        if (!scene.skipped()) scene.tools().sound.start(roars);
        state_ = State::appear;
    }

    void slide(engine::Display& display) {
        constexpr int speed = 128;
        height_ -= speed;
        display.scroll_y(0, height_ >> 8);
    }

    State state_ = State::wait_for_pictures;
    std::optional<engine::Fade> fade_;
    int time_ = 0;
    std::size_t flashes_ = 0;
    int height_ = 100 * 256;
};

class WishFalls final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        constexpr int before_end = 5;
        const StoryPictures& pictures = scene.pictures();
        *pictures.figure_there = false;
        scene.tools().random.next();  // see NimbusComes
        scene.show_figure(std::make_unique<FallingWish>(scene.tools(), scene.clock(), scene.figure_tiles(), pictures.in_turn.end(6) - before_end, pictures.figure_there));
        scene.box().draw();
    }
    bool step(StoryScene& scene, const Input&) override {
        constexpr int steps = 120;
        if (time_ == 0) scene.box().draw();
        if (!story::figure_there(scene.pictures()) || ++time_ <= steps) return true;
        scene.end_part();
        return false;
    }

private:
    int time_ = 0;
};

class CrystalBall final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        constexpr int flashes = 708;  // a sound
        scene.tools().sound.start(flashes);
        colour_behind(scene.tools(), white);
    }
    bool step(StoryScene& scene, const Input&) override {
        constexpr int times[]{5, 2, 3, 4};
        scene.box().draw();
        const int half = times[flash_];
        scene.tools().display.show_background(0, ++time_ >= half);
        if (time_ > 2 * half) {
            time_ = 0;
            ++flash_;
        }
        if (flash_ < std::size(times)) return true;
        scene.end_part();
        return false;
    }
    bool can_be_skipped() const override { return false; }

private:
    std::size_t flash_ = 0;
    int time_ = 0;
};

class FiguresMelt final : public SceneEvent {
public:
    explicit FiguresMelt(StoryScene& scene) {
        constexpr int sprites = 0x10;  // layers
        constexpr int all_others = 0x2f;
        scene.tools().display.begin_mix(sprites, all_others, ScenePicture::mix(0));
    }
    bool step(StoryScene& scene, const Input&) override {
        constexpr int speed = 128;
        if (scene.skipped()) return true;
        engine::Display& display = scene.tools().display;
        strength_ += speed;
        display.set_mix(ScenePicture::mix(strength_ >> 8));
        if (strength_ >> 8 < engine::Display::full) return true;
        display.clear_effects();
        return false;
    }

private:
    int strength_ = 0;  // in 1/256 of a sixteenth
};

class LookAround final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input&) override {
        constexpr std::size_t first_part = 4;
        constexpr std::size_t last_part = 5;
        if (scene.part_number() < first_part) return true;
        if (scene.part_number() > last_part) return false;
        move();
        scene.tools().display.scroll_x(3, -(place_ >> 8));
        return true;
    }

private:
    enum class State : std::uint8_t { start, away, back, there };
    static constexpr int pixel = 256;

    void move() {
        constexpr int first = 16 * pixel;
        constexpr int furthest = -10 * pixel;
        constexpr int last = 20 * pixel;
        constexpr int stays = 30;
        switch (state_) {
        case State::start:
            place_ = first;
            state_ = State::away;
            break;
        case State::away:
            if (place_ > furthest)
                place_ -= 8 * pixel;
            else if (++time_ > stays)
                state_ = State::back;
            break;
        case State::back:
            place_ += 2 * pixel;
            if (place_ >= last) state_ = State::there;
            break;
        case State::there:
            place_ = last;
            break;
        }
    }

    State state_ = State::start;
    int place_ = 0;
    int time_ = 0;
};

class GoAcross final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input&) override {
        constexpr std::size_t part = 4;
        constexpr int speed = 16;
        constexpr int other_half = 240;
        if (scene.part_number() < part) return true;
        place_ = scene.part_number() == part ? std::min(place_ + speed, other_half) : other_half;
        scene.tools().display.scroll_x(0, place_);
        return true;
    }

private:
    int place_ = 0;
};

}  // namespace

std::unique_ptr<SceneEvent> crystal_ball() { return std::make_unique<CrystalBall>(); }
std::unique_ptr<SceneEvent> figures_melt(StoryScene& scene) { return std::make_unique<FiguresMelt>(scene); }
std::unique_ptr<SceneEvent> look_around() { return std::make_unique<LookAround>(); }
std::unique_ptr<SceneEvent> go_across() { return std::make_unique<GoAcross>(); }
std::unique_ptr<SceneEvent> quiet_moment() { return std::make_unique<QuietMoment>(); }
std::unique_ptr<SceneEvent> shenron_comes() { return std::make_unique<ShenronComes>(); }
std::unique_ptr<SceneEvent> wish_falls() { return std::make_unique<WishFalls>(); }
std::unique_ptr<SceneEvent> nimbus_comes() { return std::make_unique<NimbusComes>(); }
std::unique_ptr<SceneEvent> red_flashes() { return std::make_unique<RedFlashes>(); }

}  // namespace game
