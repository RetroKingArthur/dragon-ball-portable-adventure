#include "Game/Scenes/StoryScene.hpp"

#include "Game/Scenes/Scripts/Scripts.hpp"

#include <algorithm>

namespace game {
namespace {

PictureTrack track_of(const ScreenTools& tools, const SceneClock& clock, const StoryScript& script, bool in_turn) {
    const engine::Json file = tools.assets.table("scenes/" + script.pictures);
    std::vector<TimedPicture> pictures = read_pictures(file[in_turn ? "pictures_in_turn" : "pictures"]);
    if (in_turn && script.turns.shares_fade) pictures.at(*script.turns.shares_fade).look.keeps_effects = true;
    return {tools, clock, std::move(pictures), in_turn ? PictureTrack::Kind::in_turn : PictureTrack::Kind::one,
            !in_turn || !script.turns.clear_effects ? PictureTrack::Before::nothing
            : script.turns.clear_kept_effects      ? PictureTrack::Before::clear
                                                   : PictureTrack::Before::clear_unless_kept,
            script.pictures_bring_backdrop};
}

}  // namespace

int Moment::time(const StoryPictures& pictures) const {
    switch (of) {
    case Of::single_comes: return pictures.single.start(number) + later;
    case Of::single_goes: return pictures.single.end(number) + later;
    case Of::turn_comes: return pictures.in_turn.start(number) + later;
    case Of::turn_goes: return pictures.in_turn.end(number) + later;
    case Of::clock: break;
    }
    return number + later;
}

StoryScene::StoryScene(const ScreenTools& tools, std::unique_ptr<SceneClock> clock, const StoryScript& script, std::uint32_t tiles)
    : tools_(tools),
      clock_(std::move(clock)),
      script_(script),
      pictures_{track_of(tools, *clock_, script, false), track_of(tools, *clock_, script, true)},
      figure_tiles_(tiles + script.unused_room),
      box_(tools, *clock_, script.book, tiles + script.unused_room + script.room_for_figures, script.goes_on ? TextBox::Mark::is_loaded : TextBox::Mark::loads),
      fade_(tools.display),
      text_(script.first_text) {
    if (script.flicker.first_text == StoryScript::Flicker::never) return;
    const engine::Json file = tools.assets.table("scenes/" + script.pictures);
    flicker_colours_[0] = engine::read_colours(file["colours"]["flicker_dark"]);
    flicker_colours_[1] = engine::read_colours(file["colours"]["flicker_bright"]);
}

void StoryScene::begin() {
    if (script_.clears_screen) {
        tools_.display.begin_with_sprites(true);
        tools_.display.clear();
    }
    if (script_.arrival.begins_at_once) fade_.begin_in(script_.arrival.shade, {.speed = script_.arrival.speed});
    if (script_.prepare != nullptr) script_.prepare(*this);
}

void StoryScene::open() {
    if (script_.clock_waits_for_opening && opened_ + 1 < script_.opening.size() && !skipped()) clock_->set_time(0);
    for (const StoryScript::Opening now : script_.opening[opened_++]) open(now);
    if (opened_ == script_.opening.size())
        state_ = State::fade_in;
    else if (script_.pictures_come_while_opening && pictures_.in_turn.is_time() && turn_has_place())
        show_next(pictures_.in_turn);
}

void StoryScene::open(StoryScript::Opening now) {
    using enum StoryScript::Opening;
    switch (now) {
    case only_sprites:
        tools_.display.begin_with_sprites(true);
        break;
    case darkness:
        fade_.begin_in(script_.arrival.shade, {.speed = script_.arrival.speed});
        break;
    case picture:
        if (pictures_.single.is_time()) show_next(pictures_.single);
        break;
    case picture_in_turn:
        if (pictures_.in_turn.is_time()) show_next(pictures_.in_turn);
        break;
    case low_box:
        box_.open(script_.box_ends.value_or(script_.end));
        box_.wait_below();
        break;
    case box_arrives:
        box_.move_in(StoryScript::at_once);
        break;
    case box:
        box_.open(script_.box_ends.value_or(script_.end));
        break;
    case music:
        if (script_.box_slides_in) box_.wait_below();
        tools_.sound.start(script_.song);
        tools_.display.show_sprites();
        break;
    }
}

bool StoryScene::step(const Input& input) {
    using enum State;
    switch (state_) {
    case opening:
        open();
        break;
    case fade_in:
        arrive();
        break;
    case State::read:
        this->read(input);
        break;
    case fade_out:
        draw_closing_text();
        if (all_read() && rings_ > 0) {
            --rings_;
            break;
        }
        if (skipped() && text_ == script_.closing.skip_waits.text && closing_waited_ < script_.closing.skip_waits.steps) {
            ++closing_waited_;
            break;
        }
        if (script_.closing.waits_for_pictures && (!story::no_turn_moves(pictures_) || pictures_.single.status() == PictureTrack::Status::moving)) break;
        begin_closing();
        state_ = fading_out;
        break;
    case fading_out:
        draw_closing_text();
        if (script_.closing.box_sinks != 0 ? !box_.move_out(script_.closing.box_sinks) : !fade_.step()) break;
        if (script_.closing.ends_with_sound != 0) tools_.sound.start(script_.closing.ends_with_sound);
        state_ = end;
        break;
    case end:
        if (script_.closing.stops_music) tools_.sound.stop_all();
        if (script_.closing.clears_effects) tools_.display.clear_effects();
        script_.closing.then(tools_);
        return false;
    }
    return true;
}

void StoryScene::take_pictures_away() {
    pictures_.single.clear();
    pictures_.in_turn.clear();
}

void StoryScene::arrive() {
    if (script_.arrival.skip_ends_scene && skipped()) {
        state_ = State::end;
        return;
    }
    if (arrival_time_ < script_.arrival.waits) {
        clock_->set_time(0);
        ++arrival_time_;
        return;
    }
    if (script_.arrival.holds_clock && !skipped()) clock_->set_time(0);
    const bool bright = fade_.step();
    const bool box_is_there = box_.move_in(script_.box_speed);
    if (!bright || !box_is_there) {
        if (script_.pictures_come_while_opening && pictures_.in_turn.is_time() && turn_has_place()) show_next(pictures_.in_turn);
        return;
    }
    if (script_.clock_after_opening && !skipped()) clock_->set_time(*script_.clock_after_opening);
    if (script_.beside != nullptr) (beside_ = script_.beside())->begin(*this);
    state_ = State::read;
}

void StoryScene::go_by_time() {
    if (part().lasts == 0 || ++timer_ <= part().lasts) return;
    ++part_;
    texts_of_part_ = 0;
}

void StoryScene::read(const Input& input) {
    if (event_ || part().pause != 0) {
        run_event(input);
        return;
    }
    for (const StoryScript::TimedSound& timed : script_.sounds)
        if (clock_->time() == timed.moment.time(pictures_)) tools_.sound.start(timed.sound);
    go_beside(input);
    go_by_time();
    if (rings_ > 0 && text_ != ringing_text_) --rings_;
    if (all_read())
        box_.hide_letters();  // there is no further text
    else if (!text_begun_)
        begin_text();
    if (!part_reads_until_end() && ends_by_itself()) end_part();
    if (!event_ && !all_read() && !read_text(input)) return;
    if (event_) return;
    if (is_over()) {
        if (script_.closing.draws_text_twice) box_.draw();
        if (script_.closing.box_sinks != 0 && all_read()) story::make_backdrop_black(*this);
        state_ = State::fade_out;
        return;
    }
    if (part_reads_until_end() && ends_by_itself()) end_part();
    if (next_pictures() && script_.always != nullptr) script_.always(*this);
    flicker();
}

bool StoryScene::is_over() const {
    if (script_.closing.box_sinks != 0 && all_read()) return pictures_.single.status() == PictureTrack::Status::gone;
    return skipped() || clock_->time() >= script_.end;
}

void StoryScene::begin_closing() {
    if (script_.closing.box_sinks != 0)
        for (const int background : {2, 3}) tools_.display.show_background(background, false);
    fade_.begin_out(closing_shade(), {.speed = script_.closing.speed, .keeps_others = script_.closing.keeps_effects});
    tools_.sound.fade_out(script_.closing.fades_music);
}

void StoryScene::go_beside(const Input& input) {
    if (beside_ && !beside_->step(*this, input)) beside_.reset();
}

void StoryScene::run_event(const Input& input) {
    hold_clock();
    go_beside(input);
    if (event_) {
        // It can end its part, and with that begin the next event
        std::unique_ptr<SceneEvent> now = std::move(event_);
        if (!now->step(*this, input)) return;
        event_ = std::move(now);
    } else if (++pause_ > part().pause) {
        pause_ = 0;
        end_part();
        return;
    }
    if (skipped() && (!event_ || event_->can_be_skipped())) state_ = State::fade_out;
}

bool StoryScene::read_text(Input input) {
    if (!script_.holds_clock_after_text) hold_clock();
    if (waited_ < part().waits) {
        if (++waited_ < part().waits) return true;
        tools_.sound.start(part().sound_after_wait);
    }
    if (text_is_held_back() || !text_may_go_on()) return true;
    play_letter_sounds();
    if (part().pressed_every != 0) {
        input.pressed = {};
        const bool now = ++timer_ > part().pressed_every;
        input.pressed.set(Action::confirm, now);
        if (now) timer_ = 0;
    }
    if (part().pressed_when != nullptr) {
        input.pressed = {};
        input.pressed.set(Action::confirm, part().pressed_when(pictures_));
        box_.silence();
    }
    if (!is(part().button_needs)) input.pressed = {};
    const std::size_t before = part_;
    const bool pressed = box_.step(input);
    const bool complete = box_.complete() && part().ends_when_complete;
    if (pressed && is(part().mark_needs))
        end_text();
    else if (complete)
        end_part();
    if (!all_read()) {
        if (part_ != before && (part().event != nullptr || part().pause != 0)) return false;
        if (!is(part().mark_needs)) box_.hide_mark();
    }
    const bool hidden = (script_.hides_text != nullptr && script_.hides_text(pictures_)) || (script_.closing.skip_hides_text && skipped());
    if (!hidden && (!pressed || script_.read_text_stays || (script_.closing.draws_read_text && all_read()))) box_.draw(is(part().shows_mark));
    if (complete) box_.hide_mark();
    if (script_.holds_clock_after_text && !pressed) hold_clock();
    return true;
}

void StoryScene::play_letter_sounds() {
    for (const StoryScript::LetterSound& sound : part().sounds) {
        if (box_.letters() != sound.letters) continue;
        tools_.sound.start(sound.sound);
        if (sound.rings == 0) continue;
        rings_ = sound.rings;
        ringing_text_ = text_;
    }
}

bool StoryScene::text_may_go_on() const { return part().needs != nullptr ? part().needs(pictures_) : story::turn_shown(pictures_); }

bool StoryScene::ends_by_itself() const {
    return (part().ends_when != nullptr && part().ends_when(pictures_)) ||
           (part().ends_after_complete && box_.complete() && text_may_go_on() && is(part().button_needs));
}

void StoryScene::hold_clock() {
    if (skipped() || all_read()) return;
    const Part& now = part();
    const int wait = (now.before ? now.before->time(pictures_) : script_.end) - now.gap;
    if (clock_->time() > wait || now.jumps_to_gap) clock_->set_time(wait);
}

void StoryScene::end_part() {
    if (skipped() || all_read()) return;
    const Part& over = part();
    if (over.stops_music) tools_.sound.stop_all();
    if (over.fades_music != 0) tools_.sound.fade_out(over.fades_music);
    if (over.ends_with_song != 0) tools_.sound.start(over.ends_with_song);
    if (const auto& moment = over.then ? over.then : over.before; moment && !over.clock_runs_on) clock_->set_time(moment->time(pictures_));
    ++part_;
    texts_of_part_ = 0;
    waited_ = 0;
    if (all_read())
        clock_->set_time(script_.end);
    else if (part().event != nullptr)
        (event_ = part().event())->begin(*this);
}

void StoryScene::end_text() {
    if (skipped()) return;
    const bool part_is_over = ++texts_of_part_ >= part().texts;
    const bool text_goes_on = part_is_over && part_ + 1 < script_.parts.size() && script_.parts[part_ + 1].same_text;
    if (!text_goes_on) {
        ++text_;
        text_begun_ = false;
        box_.rewind_mark();
    }
    if (part_is_over) end_part();
}

void StoryScene::begin_text() {
    box_.begin(text_);
    text_begun_ = true;
    text_held_back_ = false;
}

bool StoryScene::next_pictures() {
    static constexpr engine::Colour dark[]{0};
    if (!next_single() && script_.singles.hold_up_others) return false;
    using enum StoryScript::Backdrop;
    if (script_.backdrop == black_after_singles && pictures_.single.all_came()) tools_.palettes.load_background(dark, 0);
    next_in_turn();
    if (script_.backdrop == black) tools_.palettes.load_background(dark, 0);
    return true;
}

bool StoryScene::next_single() {
    if (!pictures_.single.is_time(script_.singles.later)) return true;
    if (!pictures_.single.has_room()) return false;
    show_next(pictures_.single);
    return true;
}

void StoryScene::next_in_turn() {
    PictureTrack& track = pictures_.in_turn;
    if (!track.is_time(script_.turns.later)) return;
    if (turn_has_place()) {
        show_next(track);
        if (script_.turns.restart_text) text_begun_ = text_held_back_ = false;
        if (script_.turns.came != nullptr) script_.turns.came(*this, track.count());
    } else if (!text_begun_ && script_.turns.restart_text) {
        hold_text_back();
    }
}

// The next text comes with a picture that has no room yet. Until then no button shall end it
void StoryScene::hold_text_back() {
    text_begun_ = true;
    box_.hide_letters();
    text_held_back_ = true;
    still_ = 0;
    box_.hide_mark();
}

// As long as others are on their way. When all stand still for a while the picture may wait for the reader, so he gets the text
bool StoryScene::text_is_held_back() {
    constexpr int a_while = 10;
    if (!text_held_back_) return false;
    const auto moves = [](const PictureTrack& track) { return track.status() == PictureTrack::Status::moving; };
    still_ = moves(pictures_.single) || moves(pictures_.in_turn) ? 0 : still_ + 1;
    if (still_ > a_while) begin_text();
    return text_held_back_;
}

bool StoryScene::turn_has_place() const {
    const PictureTrack& track = pictures_.in_turn;
    return track.has_room() && (script_.turns.may_come != nullptr ? script_.turns.may_come(pictures_, track.count()) : story::no_turn_moves(pictures_));
}

bool StoryScene::show_next_in_turn() {
    if (!turn_has_place()) return false;
    show_next(pictures_.in_turn);
    return true;
}

engine::Display::Shade StoryScene::closing_shade() const {
    const StoryScript::Closing& closing = script_.closing;
    return skipped() ? closing.shade_when_skipped.value_or(closing.shade) : closing.shade;
}

void StoryScene::draw_closing_text() {
    if (script_.closing.box_sinks != 0 && !all_read()) return;
    const StoryScript::Condition shown = script_.closing.shows_text;
    if (shown == nullptr || (all_read() ? shown(pictures_) : text_may_go_on())) box_.draw();
}

void StoryScene::show_next(PictureTrack& track) {
    track.show_next();
    box_.load_colours();
}

void StoryScene::flicker() {
    constexpr int period = 6;
    constexpr int bright = 3;
    const int text = text_ - script_.first_text;
    if (text < script_.flicker.first_text || text > script_.flicker.last_text || pictures_.single.count() != script_.flicker.picture ||
        pictures_.single.status() != PictureTrack::Status::shown)
        return;
    flicker_time_ = flicker_time_ % period + 1;
    tools_.palettes.load_background(flicker_colours_[flicker_time_ < bright ? 1 : 0], 0);
}

}  // namespace game
