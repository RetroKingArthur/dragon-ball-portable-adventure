#include "Game/Scenes/LastBlow.hpp"

#include "Game/Scenes/LastBlowFigures.hpp"
#include "Game/Scenes/StoryScene.hpp"

#include <algorithm>

namespace game {
namespace {

using engine::Colour;
using Shade = engine::Display::Shade;
using Status = PictureTrack::Status;

constexpr Colour black = 0;
constexpr Colour white = 0xffff;
constexpr Colour red = 31;
constexpr int all_but_the_text = 0x2d;  // layers
constexpr int all_but_the_box = 0x3d;
constexpr int slow = engine::Fade::usual_speed / 4;
constexpr const char* data_of_blow = "scenes/70-blow";
constexpr int scene_never_ends = 5000;

void colour_behind(const ScreenTools& tools, Colour colour) { tools.palettes.load_background({&colour, 1}, 0); }

void hide_pictures(const ScreenTools& tools) {
    for (const int background : {0, 2, 3}) tools.display.show_background(background, false);
}

// Counted by the event itself. It is skipped with the scene.
class OwnClock final : public SceneClock {
public:
    explicit OwnClock(const SceneClock& scene) : scene_(scene) {}
    int time() const override { return time_; }
    void set_time(int time) override { time_ = time; }
    bool skipped() const override { return scene_.skipped(); }

private:
    const SceneClock& scene_;
    int time_ = 0;
};

class LastBlow final : public SceneEvent {
public:
    void begin(StoryScene& scene) override {
        const engine::Json data = scene.tools().assets.table(data_of_blow);
        clock_.emplace(scene.clock());
        pictures_.emplace(scene.tools(), *clock_, read_pictures(data["pictures"]), PictureTrack::Kind::on_top);
        fade_.emplace(scene.tools().display);
    }

    bool step(StoryScene& scene, const Input& input) override {
        if (scene.skipped()) {
            scene.box().draw(has_mark_);
            return true;
        }
        switch (state_) {
        case State::start:
            scene.box().draw();
            begin_white();
            state_ = State::whiten;
            break;
        case State::whiten:
            scene.box().draw();
            if (is_white(scene)) state_ = State::wait_for_picture;
            break;
        case State::wait_for_picture: wait_for_picture(scene); break;
        case State::strike: strike(scene, input); break;
        case State::whiten_strike: whiten_strike(scene); break;
        case State::shout: shout(scene, input); break;
        case State::whiten_shout:
            scene.box().draw(false);
            if (!is_white(scene)) break;
            clock_->set_time(0);
            waited_ = 0;
            state_ = State::flash;
            break;
        case State::flash: flash(scene); break;
        case State::quiet: be_quiet(scene); break;
        case State::picture_goes:
            if (pictures_->status() != Status::gone) break;
            scene.show_figure(std::make_unique<RisingGoku>(scene.tools(), scene.clock(), scene.figure_tiles(), goku_gone_));
            state_ = State::goku_rises;
            break;
        case State::goku_rises: wait_for_goku(scene); break;
        case State::new_picture:
            scene.tools().display.show_background(1, false);
            if (!scene.pictures().single.has_room()) break;
            scene.show_next_single();
            colour_behind(scene.tools(), white);
            state_ = State::new_picture_in_turn;
            break;
        case State::new_picture_in_turn: begin_new_story(scene); break;
        case State::arrive:
            if (waited_ > 0)
                --waited_;
            else
                return !fade_->step();
            break;
        }
        return true;
    }

private:
    enum class State : std::uint8_t {
        start,
        whiten,
        wait_for_picture,
        strike,
        whiten_strike,
        shout,
        whiten_shout,
        flash,
        quiet,
        picture_goes,
        goku_rises,
        new_picture,
        new_picture_in_turn,
        arrive
    };
    // Goku is mixed into the picture and out of it again
    struct Swing {
        int speed;
        int strength;  // at its end, in sixteenths
        int own_speed;  // the original has it too, but takes the one before on the way out
    };
    static constexpr std::array<Swing, 8> swings{
        {{1024, 16, 1024}, {1024, 4, 512}, {256, 16, 256}, {256, 3, 1024}, {512, 16, 512}, {512, 2, 256}, {256, 16, 256}, {256, 3, 16}}};

    void begin_white() { fade_->begin_out(Shade::white, {.layers = all_but_the_text}); }

    // Then nothing but the box is there any more
    bool is_white(StoryScene& scene) {
        if (!fade_->step()) return false;
        colour_behind(scene.tools(), white);
        hide_pictures(scene.tools());
        scene.tools().display.stop_effect();
        return true;
    }

    void show_picture(StoryScene& scene) {
        pictures_->show_next();
        scene.box().load_colours();
    }

    void wait_for_picture(StoryScene& scene) {
        constexpr int wind = 911;
        scene.box().draw(has_mark_);
        if (has_mark_) scene.begin_text();
        has_mark_ = false;
        pass_time();
        if (!scene.pictures().single.has_room()) return;
        show_picture(scene);
        colour_behind(scene.tools(), white);
        scene.tools().sound.start(wind);
        state_ = State::strike;
    }

    void pass_time() { clock_->set_time(clock_->time() + 1); }
    int last_moment() const { return pictures_->end(1) - 60; }

    void strike(StoryScene& scene, const Input& input) {
        constexpr int goku_comes = 905;
        constexpr int hits = 702;
        pass_time();
        if (clock_->time() > last_moment()) clock_->set_time(0);
        count_for_flashes();
        TextBox& box = scene.box();
        box.hide_mark();
        box.draw(false);
        box.silence();
        box.step(input);
        if (pictures_->count() == 1) {
            if (clock_->time() <= pictures_->start(1)) return;
            show_picture(scene);
            scene.tools().sound.start(goku_comes);
            return;
        }
        if (swing_ == 2) scene.tools().sound.start(hits);
        if (swinging_) {
            swinging_ = !swing(scene.tools());
        } else if (swing_ == swings.size()) {
            scene.end_text();
            begin_white();
            state_ = State::whiten_strike;
        } else if (pictures_->status() == Status::shown) {
            ++swing_;
            swinging_ = true;
        }
    }

    // The flashes later on do not begin with their first pause: that depends on how long all this took
    void count_for_flashes() {
        if (clock_->time() % 32 != 0) ++pause_;
        if (pause_ >= pauses.size() - 1) pause_ = 0;
    }

    // True when it has arrived
    bool swing(const ScreenTools& tools) {
        const Swing& now = swings[swing_ - 1];
        const bool comes = swing_ % 2 == 1;
        strength_ += comes ? now.speed : -now.own_speed;
        // It comes in faster than it goes: the first time it is still beyond the end when it turns
        const int reached = std::min(strength_ / 256, engine::Display::full);
        const bool arrived = comes ? reached >= now.strength : reached <= now.strength;
        tools.display.set_mix(ScenePicture::mix(arrived ? now.strength : reached));
        return arrived;
    }

    void whiten_strike(StoryScene& scene) {
        if (clock_->time() < last_moment()) pass_time();
        if (!is_white(scene)) return scene.box().draw(false);
        show_picture(scene);
        scene.begin_text();
        has_mark_ = true;
        clock_->set_time(pictures_->start(2));
        colour_behind(scene.tools(), white);
        state_ = State::shout;
    }

    void shout(StoryScene& scene, const Input& input) {
        constexpr int stays = 10;
        if (pictures_->status() != Status::shown) return;
        TextBox& box = scene.box();
        box.step(input);
        box.silence();
        const bool complete = box.complete();
        box.hide_mark();
        box.draw();
        if (!complete || ++waited_ <= stays) return;
        begin_white();
        state_ = State::whiten_shout;
    }

    void flash(StoryScene& scene) {
        constexpr int flashes = 8;
        if (++waited_ > pauses[pause_]) {
            colour_behind(scene.tools(), flash_ % 2 == 1 ? red : white);
            waited_ = 0;
            ++flash_;
        }
        clock_->set_time(waited_);
        if (flash_ < flashes) return;
        colour_behind(scene.tools(), white);
        fade_->begin_in(Shade::white, {.speed = slow, .layers = all_but_the_box});
        waited_ = 0;
        state_ = State::quiet;
    }

    void be_quiet(StoryScene& scene) {
        constexpr int lasts = 30;
        if (++waited_ <= lasts) return;
        clock_->set_time(pictures_->end(2));
        scene.tools().sound.stop_all();
        state_ = State::picture_goes;
    }

    void wait_for_goku(StoryScene& scene) {
        if (!*goku_gone_) return;
        scene.end_text();
        scene.tools().display.clear_pictures();
        scene.tools().display.stop_effect();
        state_ = State::new_picture;
    }

    void begin_new_story(StoryScene& scene) {
        constexpr int stays_white = 40;
        if (!scene.show_next_in_turn()) return;
        scene.box().open(scene_never_ends);
        fade_->begin_in(Shade::white, {.speed = slow});
        waited_ = stays_white;
        state_ = State::arrive;
    }

    // The original's list has eight; it can go one too far, and there lies a 10
    static constexpr std::array<int, 9> pauses{2, 1, 2, 2, 1, 1, 2, 1, 10};

    State state_ = State::start;
    std::optional<OwnClock> clock_;
    std::optional<PictureTrack> pictures_;
    std::optional<engine::Fade> fade_;
    bool has_mark_ = true;  // the text that is there
    std::size_t swing_ = 0;  // how many have begun
    bool swinging_ = false;
    int strength_ = engine::Display::full * 256;  // of Goku's picture, in 1/256 of a sixteenth
    std::size_t pause_ = 0;
    int flash_ = 0;
    int waited_ = 0;
    std::shared_ptr<bool> goku_gone_ = std::make_shared<bool>(false);
};

class PiccoloBursts final : public SceneEvent {
public:
    bool step(StoryScene& scene, const Input& input) override {
        if (scene.skipped()) {
            scene.box().draw();
            return true;
        }
        const ScreenTools& tools = scene.tools();
        switch (state_) {
        case State::start:
            fade_.emplace(tools.display).begin_out(Shade::black, {.layers = all_but_the_text});
            state_ = State::darken;
            break;
        case State::darken:
            if (fade_->step()) show_piccolo(scene);
            break;
        case State::brighten:
            if (still_dark_ > 0) {
                --still_dark_;
            } else if (fade_->step()) {
                scene.begin_text();
                state_ = State::read;
            }
            break;
        case State::read: read(scene, input); break;
        case State::burst: burst(); break;
        case State::whiten:
            if (!fade_->step()) break;
            fade_->begin_in(Shade::white, {.speed = slow, .layers = all_but_the_box});
            hide_pictures(tools);
            colour_behind(tools, black);
            scene.end_text();
            scene.take_single_away();
            state_ = State::arrive;
            break;
        case State::arrive: {
            constexpr int next_song = 25;
            if (!fade_->step()) break;
            tools.sound.start(next_song);
            return false;
        }
        }
        return true;
    }

private:
    enum class State : std::uint8_t { start, darken, brighten, read, burst, whiten, arrive };

    const Companion& show(StoryScene& scene, BlowFigure::Kind kind, std::shared_ptr<const Cue> cue) {
        const std::uint32_t place = kind == BlowFigure::Kind::piccolo ? 0 : BlowFigure::size_of_piccolo;
        return scene.show_figure(std::make_unique<BlowFigure>(scene.tools(), scene.clock(), scene.figure_tiles() + place, kind, std::move(cue)));
    }

    void show_piccolo(StoryScene& scene) {
        constexpr int stays_dark = 10;
        const ScreenTools& tools = scene.tools();
        colour_behind(tools, black);
        for (const int background : {2, 3}) tools.display.show_background(background, false);
        fade_->begin_in(Shade::black, {.layers = all_but_the_box});
        piccolo_ = &show(scene, BlowFigure::Kind::piccolo, cue_for_piccolo_);
        still_dark_ = stays_dark;
        state_ = State::brighten;
    }

    // The text goes on by itself
    void read(StoryScene& scene, const Input& input) {
        constexpr int first_explosion = 60;
        constexpr int all_over = 210;
        if (time_ < all_over) {
            TextBox& box = scene.box();
            box.step(input);
            box.hide_mark();
            box.silence();
            box.draw();
            ++time_;
        }
        if (time_ == first_explosion) {
            explosions_ = &show(scene, BlowFigure::Kind::explosions, cue_for_explosions_);
            cue_for_piccolo_->shakes = true;
        }
        if (time_ < all_over) return;
        cue_for_explosions_->ends = true;
        if (explosions_->running()) return;
        time_ = 0;
        show(scene, BlowFigure::Kind::last_explosion, std::make_shared<Cue>());
        state_ = State::burst;
    }

    void burst() {
        constexpr int piccolo_is_gone = 10;
        constexpr int all_over = 30;
        ++time_;
        if (time_ > piccolo_is_gone && piccolo_->running()) cue_for_piccolo_->ends = true;
        if (time_ <= all_over) return;
        fade_->begin_out(Shade::white, {.speed = slow, .layers = all_but_the_box});
        state_ = State::whiten;
    }

    State state_ = State::start;
    std::optional<engine::Fade> fade_;
    std::shared_ptr<Cue> cue_for_piccolo_ = std::make_shared<Cue>();
    std::shared_ptr<Cue> cue_for_explosions_ = std::make_shared<Cue>();
    const Companion* piccolo_ = nullptr;
    const Companion* explosions_ = nullptr;
    int still_dark_ = 0;
    int time_ = 0;
};

}  // namespace

std::unique_ptr<SceneEvent> last_blow() { return std::make_unique<LastBlow>(); }
std::unique_ptr<SceneEvent> piccolo_bursts() { return std::make_unique<PiccoloBursts>(); }

}  // namespace game
