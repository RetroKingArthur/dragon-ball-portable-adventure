// Scenes in which something shakes, or everything goes dark: the second half of SceneEvents.hpp.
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

// Everything but the text goes into one colour
class Blank {
public:
    Blank(const ScreenTools& tools, Shade shade, int speed = engine::Fade::usual_speed) : tools_(tools), shade_(shade), fade_(tools.display) {
        fade_.begin_out(shade, {.speed = speed, .layers = all_but_the_text});
    }
    // True when nothing else is there any more
    bool step() {
        if (!fade_.step()) return false;
        colour_behind(tools_, shade_ == Shade::white ? white : black);
        for (const int background : {0, 2, 3}) tools_.display.show_background(background, false);
        tools_.display.stop_effect();
        return true;
    }

private:
    const ScreenTools& tools_;
    Shade shade_;
    engine::Fade fade_;
};

constexpr int rumbling = 707;  // a sound

class CaveCollapses final : public SceneEvent {
public:
    void begin(StoryScene& scene) override { scene.box().draw(); }
    bool step(StoryScene& scene, const Input& input) override {
        constexpr int slow = 64;
        const ScreenTools& tools = scene.tools();
        scene.box().draw();
        if (scene.skipped()) return true;
        if (state_ != State::read) scene.box().hide_mark();
        switch (state_) {
        case State::start:
            blank_.emplace(tools, Shade::white, slow);
            tools.sound.fade_out(8);
            state_ = State::whiten;
            break;
        case State::whiten:
            if (!blank_->step()) break;
            scene.end_part();
            tools.sound.stop(rumbling);
            state_ = State::white;
            break;
        case State::white:
            blank_.emplace(tools, Shade::black);
            state_ = State::blacken;
            break;
        case State::blacken: {
            constexpr int song = 22;
            if (!blank_->step()) break;
            scene.end_part();
            tools.sound.start(song);
            state_ = State::black;
            break;
        }
        case State::black:
            scene.begin_text();
            state_ = State::read;
            break;
        case State::read:
            if (!scene.box().step(input)) break;
            scene.end_text();
            return false;
        }
        return true;
    }

private:
    enum class State : std::uint8_t { start, whiten, white, blacken, black, read };
    State state_ = State::start;
    std::optional<Blank> blank_;
};

class ShakingGround final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        constexpr int before_picture_goes = 20;
        scene.tools().random.next();  // the original draws one for each figure
        scene.show_figure(std::make_unique<FallingStones>(scene.tools(), scene.clock(), scene.figure_tiles(),
                                                          scene.pictures().in_turn.end(0) - before_picture_goes));
        scene.tools().sound.start(rumbling);
    }
    bool step(StoryScene& scene, const Input&) override {
        constexpr std::size_t collapse_begins = 1;
        constexpr std::size_t collapse_ends = 3;
        const std::size_t part = scene.part_number();
        const bool collapses = part >= collapse_begins && part <= collapse_ends;
        if (!collapses) scene.tools().random.next();  // for the blasts of the other scene with the same code
        if (part <= collapse_ends && !(collapses && scene.skipped())) shake(scene.tools());
        return true;
    }

private:
    void shake(const ScreenTools& tools) {
        constexpr std::array offsets{-2, 3, -4, 3, -2, 5, 0, 3, -3, 4, 3, -4, 2, -4, 3, -1};
        const int offset = offsets[static_cast<std::size_t>(tools.random.next()) % offsets.size()];
        if (time_ % 8 != 0) {
            const int x = time_ % 2 == 1 ? -offset : offset;
            tools.display.scroll_x(0, x >> 1);
            tools.display.scroll_y(0, -x >> 1);
        }
        ++time_;
    }

    int time_ = 0;
};

class DistantBlasts final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input&) override {
        constexpr std::size_t first_part = 5;
        constexpr int blast = 503;  // a sound
        constexpr std::size_t times = 4;
        constexpr int patterns[][times]{{2, 2, 0, 40}, {2, 2, 2, 2}, {20, 0, 0, 20}, {2, 2, 2, 2}, {10, 0, 0, 30}, {40, 0, 0, 40}, {2, 2, 20, 60}, {10, 2, 2, 40}};
        const auto number = static_cast<std::size_t>(scene.tools().random.next());
        if (scene.part_number() < first_part) return true;
        const int wait = patterns[pattern_][now_];
        if (time_++ != wait) return true;
        if (wait != 0) scene.tools().sound.start(blast);
        time_ = 0;
        now_ = (now_ + 1) % times;
        pattern_ = number % std::size(patterns);
        return true;
    }

private:
    std::size_t pattern_ = 0;
    std::size_t now_ = 0;
    int time_ = 0;
};

class Knocking final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input&) override {
        constexpr std::size_t last_part = 2;
        constexpr int period = 60;
        constexpr int knock = 603;  // a sound
        if (scene.part_number() > last_part) return false;
        if (++time_ % period == 0) scene.tools().sound.start(knock);
        return true;
    }

private:
    int time_ = 0;
};

class PictureShakes final : public SceneEvent {
public:
    void begin(StoryScene& scene) override { scene.box().draw(); }
    bool step(StoryScene& scene, const Input& input) override {
        constexpr int background = 2;
        constexpr int places[]{-5, 3, -8, 6, -2, 10, 0, 3, -6, 4, 0};
        constexpr std::size_t last = std::size(places) - 1;
        constexpr int steps_for_each = 3;
        constexpr int rest = 60;
        engine::Display& display = scene.tools().display;
        if (place_ < last) {
            if (++time_ == steps_for_each) {
                time_ = 0;
                ++place_;
            }
            display.scroll_x(background, places[place_]);
        } else if (time_ <= rest) {
            if (++time_ <= rest) return true;
            scene.end_part();
            scene.begin_text();
        } else if (scene.box().step(input)) {
            scene.end_text();
            display.scroll_x(background, 0);
            return false;
        } else {
            scene.box().draw();
        }
        return true;
    }

private:
    std::size_t place_ = 0;
    int time_ = 0;
};

class WordsInTheDark final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        first_part_ = scene.part_number();
        scene.begin_text();
    }
    bool step(StoryScene& scene, const Input& input) override {
        constexpr std::size_t texts = 3;
        constexpr int stays_white = 60;
        scene.box().draw();
        switch (state_) {
        case State::start:
            blank_.emplace(scene.tools(), Shade::black);
            state_ = State::blacken;
            break;
        case State::blacken:
            if (blank_->step()) state_ = State::read;
            break;
        case State::read:
            if (!scene.box().step(input)) break;
            scene.end_text();
            if (scene.part_number() == first_part_ + texts) state_ = State::all_read;
            scene.begin_text();
            break;
        case State::all_read:
            blank_.emplace(scene.tools(), Shade::white);
            state_ = State::whiten;
            break;
        case State::whiten:
            if (blank_->step()) state_ = State::white;
            break;
        case State::white:
            if (++time_ <= stays_white) break;
            scene.end_part();
            return false;
        }
        return true;
    }

private:
    enum class State : std::uint8_t { start, blacken, read, all_read, whiten, white };
    State state_ = State::start;
    std::size_t first_part_ = 0;
    std::optional<Blank> blank_;
    int time_ = 0;
};

class PiccoloIsYoungAgain final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        scene.tools().sound.fade_out(4);
        first_part_ = scene.part_number();
        begin_text(scene);
    }
    bool step(StoryScene& scene, const Input& input) override {
        constexpr int stays_white = 60;
        if (text_is_seen(scene)) scene.box().draw();
        switch (state_) {
        case State::start:
            blank_.emplace(scene.tools(), Shade::black);
            state_ = State::blacken;
            break;
        case State::blacken:
            if (blank_->step()) state_ = State::read;
            break;
        case State::read:
            read(scene, input);
            break;
        case State::all_read:
            colour_behind(scene.tools(), black);
            scene.tools().display.show_background(0, false);
            blank_.emplace(scene.tools(), Shade::white);
            state_ = State::whiten;
            break;
        case State::whiten:
            if (blank_->step()) state_ = State::white;
            break;
        case State::white:
            if (++time_ <= stays_white) break;
            scene.end_part();
            return false;
        }
        return true;
    }

private:
    enum class State : std::uint8_t { start, blacken, read, all_read, whiten, white };
    enum Text : std::size_t { in_the_dark, still_in_the_dark, with_picture, with_red_picture, last };

    std::size_t text(const StoryScene& scene) const { return scene.part_number() - first_part_; }

    void begin_text(StoryScene& scene) {
        scene.begin_text();
        begun_ = true;
    }

    bool text_is_seen(const StoryScene& scene) const {
        const bool picture_there = story::single_shown(scene.pictures());
        if (text(scene) == with_picture) return waits_ == 0 && picture_there;
        return state_ <= State::read && (text(scene) < with_picture || picture_there);
    }

    void read(StoryScene& scene, const Input& input) {
        constexpr int picture_comes = 16;
        const PictureTrack& single = scene.pictures().single;
        if (text(scene) == with_picture && single.count() == 1) {
            if (!single.has_room()) return;
            scene.show_next_single();
        }
        if (waits_ > 0) {
            --waits_;
            return;
        }
        if (text(scene) == with_red_picture) {
            constexpr int first_background = 1;  // layers
            constexpr int all_others = 0x3e;
            constexpr int strength = 10;
            colour_behind(scene.tools(), red);
            scene.tools().display.begin_mix(first_background, all_others, ScenePicture::mix(strength));
        } else if (text(scene) == last) {
            state_ = State::all_read;
        }
        if (!begun_) begin_text(scene);
        if (!scene.box().step(input)) return;
        scene.end_text();
        begun_ = false;
        if (text(scene) == with_picture) waits_ = picture_comes;
    }

    State state_ = State::start;
    std::size_t first_part_ = 0;
    std::optional<Blank> blank_;
    bool begun_ = false;
    int waits_ = 0;
    int time_ = 0;
};

}  // namespace

std::unique_ptr<SceneEvent> cave_collapses() { return std::make_unique<CaveCollapses>(); }
std::unique_ptr<SceneEvent> shaking_ground() { return std::make_unique<ShakingGround>(); }
std::unique_ptr<SceneEvent> distant_blasts() { return std::make_unique<DistantBlasts>(); }
std::unique_ptr<SceneEvent> knocking() { return std::make_unique<Knocking>(); }
std::unique_ptr<SceneEvent> picture_shakes() { return std::make_unique<PictureShakes>(); }
std::unique_ptr<SceneEvent> words_in_the_dark() { return std::make_unique<WordsInTheDark>(); }
std::unique_ptr<SceneEvent> piccolo_is_young_again() { return std::make_unique<PiccoloIsYoungAgain>(); }

}  // namespace game
