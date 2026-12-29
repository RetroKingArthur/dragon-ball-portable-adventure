#include "Game/Talks/Talk.hpp"

#include "Game/Scenes/ScenePicture.hpp"
#include "Game/Talks/TalkEnd.hpp"

#include <algorithm>

namespace game {
namespace {

using engine::Display;

constexpr int background = 0;
constexpr int away = -64;  // where the box is not seen
constexpr int box_speed = 16;
constexpr int colours_of_box = 240;  // the last sixteen

class SceneOfBox final : public ScenePicture::Scene {
public:
    explicit SceneOfBox(std::shared_ptr<const SceneClock> clock) : clock_(std::move(clock)) {}
    int time() const override { return clock_->time(); }
    bool skipped() const override { return clock_->skipped(); }
    void picture_is(ScenePicture::Status) override {}

private:
    std::shared_ptr<const SceneClock> clock_;
};

}  // namespace

Talk::Talk(Surroundings& around, Player& player, std::shared_ptr<SceneClock> clock, const TalkScript& script, std::uint32_t tiles)
    : around_(around), player_(player), clock_(std::move(clock)), script_(script), data_(around.tools().assets, script.number), bars_(around.tools().display),
      acts_(make_talk_acts(script.number, {around, player, *clock_, bars_})), fade_(around.tools().display), text_(data_.first_text) {
    tail_.animation = {163, 0};
    tail_.palette = 15;
    tail_.place = tiles + script.unused_room;
    tail_.order = 11;
    tail_.x = 40;
    tail_.y = 52;
    mark_.animation = {165, 0};
    mark_.palette = 15;
    mark_.place = tail_.place + tail_size;
    letter_tiles_ = mark_.place + tail_size;
}

void Talk::begin() {
    constexpr int only_bars = 43;  // its original does not even load the mark
    if (script_.number != only_bars) around_.tools().animator.step(mark_);
}

void Talk::go_to(State state) {
    state_ = state;
    step_ = 0;
}

bool Talk::step(const Input& input) {
    switch (state_) {
        case State::start: start(); break;
        case State::come: come(); break;
        case State::get_ready: get_ready(); break;
        case State::box_comes: let_box_come(); break;
        case State::read: read(input); break;
        case State::between: wait_for_text(); break;
        case State::close: close(); break;
        case State::take_break:
            if (acts_->take_break()) {
                had_break_ = true;
                around_.remove_status();
                open_bars(TalkBars::Begin::gone);
                text_ = text_after_break;
                if (const int x = around_.camera().x; x > 0x20 && x <= 0x4f) tail_.x = static_cast<std::int16_t>(tail_.x - (x - 0x20));
                go_to(State::come_back);
            }
            break;
        case State::come_back: come_back(); break;
        case State::stay: return stay();
    }
    return true;
}

// --- The picture

void Talk::open_bars(TalkBars::Begin how) {
    bars_.open(how, script_.in_bars);
    around_.tools().display.set_backdrop_black();
}

void Talk::start() {
    const ScreenTools& tools = around_.tools();
    PlayerState& me = player_.it();
    constexpr int slow = 64;
    acts_->prepare();
    around_.level().flags.shows_nothing = true;
    me.next_scene = static_cast<std::uint8_t>(script_.number);
    if (script_.level != TalkScript::none) me.level = static_cast<std::int16_t>(script_.level);
    if (script_.opens_level) tools.stage.open_level();
    acts_->begin();
    if (script_.opens_level) fade_.begin_in(Display::Shade::black, {.speed = slow});
    open_bars(script_.opens_level ? TalkBars::Begin::there : TalkBars::Begin::gone);
    tools.animator.step(tail_);
    if (script_.song != TalkScript::none) tools.sound.start(script_.song);
    acts_->begin_picture();
    go_to(State::come);
}

void Talk::come() {
    acts_->come(step_++);
    bool there = false;
    if (script_.opens_level) {
        there = fade_.step();
    } else {
        there = bars_.come();
        bars_.draw();
    }
    if (!there) return;
    if (!clock_->skipped()) clock_->set_time(0);
    acts_->has_come();
    go_to(State::get_ready);
}

void Talk::get_ready() {
    bars_.draw();
    const bool ready = acts_->get_ready(step_++);
    if (!has_texts()) {
        if (ready && clock_->time() > script_.begins_after) go_to(State::close);
        return;
    }
    if (!ready) return;
    around_.press(0);
    if (clock_->time() <= script_.begins_after) return;
    acts_->begin_talking();
    open_box();
    begin_text();
    go_to(State::box_comes);
}

// --- The box

void Talk::open_box() {
    const ScreenTools& tools = around_.tools();
    tools.stage.start(std::make_unique<ScenePicture>(tools.assets, tools.display, std::make_unique<SceneOfBox>(clock_),
                                                     ScenePicture::Look{.picture = "032",
                                                                        .background = background,
                                                                        .place = {.tiles = 3, .map = 28, .priority = 0},
                                                                        .columns = 28,
                                                                        .rows = 6,
                                                                        .coming = {},
                                                                        .going = {},
                                                                        .effect_layers = 1 << background,
                                                                        .end = data_.end,
                                                                        .hides_background = true}));
    tools.display.scroll(background, 0, 100);
    tools.palettes.load_background(talk_colours(tools.assets), colours_of_box);
}

void Talk::place_box(int y) {
    box_y_ = y;
    around_.tools().display.scroll_y(background, -y);
}

void Talk::let_box_come() {
    constexpr int sound = 405;
    around_.press(0);
    const int place = data_.box_of(text_).place.y;
    if (box_y_ >= place) {
        place_box(place);
        place_mark();
        show_tail();
        acts_->box_is_there(text_);
        return go_to(State::read);
    }
    place_box(std::min(box_y_ + box_speed, place));
    show_tail();
    if (step_++ == 0) {
        around_.play(sound);
        if (script_.shows_box_at_once) around_.tools().display.show_background(background, true);
    }
    if (is_over() && script_.late != TalkScript::Late::talks) {
        if (script_.late == TalkScript::Late::ends_with_cue) ++around_.level().cue;
        go_to(State::close);
    }
}

void Talk::show_tail() {
    constexpr int below = 52, above = -4;
    tail_.y = static_cast<std::int16_t>(box_y_ + (data_.box_of(text_).from_above ? above : below));
    if (acts_->shows_tail()) around_.tools().sprites.show(tail_);
}

// --- The texts

void Talk::begin_text() {
    constexpr int to_text = 14;
    const ScreenTools& tools = around_.tools();
    const TalkData::Box& box = data_.box_of(text_);
    const TextPlace last_letter = dialog_.last_letter;
    dialog_ = tools.texts.open(script_.book, text_, letter_tiles_);
    dialog_.last_letter = last_letter;
    dialog_.move_to({static_cast<std::int16_t>(box.place.x + to_text), static_cast<std::int16_t>(box.place.y + to_text)});
    tools.display.scroll_x(background, -box.place.x);
    if (had_break_) return;
    tail_.x = static_cast<std::int16_t>(box.tail);
    tail_.mirrored = box.mirrored;
    if (box.from_above) {
        tail_.animation.variant = 1;
        tools.animator.step(tail_);
    }
}

// In the corner of the box. Something else may have moved the background since the last text
void Talk::place_mark() {
    constexpr int mark_x = 212;
    constexpr int mark_y = 36;
    engine::Display& display = around_.tools().display;
    display.scroll(background, 0, -box_y_);
    mark_.x = static_cast<std::int16_t>(mark_x - display.scroll_x(background));
    mark_.y = static_cast<std::int16_t>(mark_y - display.scroll_y(background));
}

void Talk::draw_text() {
    const ScreenTools& tools = around_.tools();
    tools.texts.draw(dialog_);
    if (dialog_.waiting && dialog_.letters != 0) {
        tools.animator.step(mark_);
        tools.sprites.show(mark_);
    }
    show_tail();
}

bool Talk::is_last_text() const { return acts_->has_break() ? text_ >= text_before_break : text_ == data_.last_text(); }

// Time stands still while somebody reads
void Talk::hold_clock() {
    constexpr int reading = 14;
    constexpr int never_skipped = 63;
    if (clock_->skipped() && script_.number != never_skipped) return;
    if (!had_break_ && clock_->time() >= reading) clock_->set_time(reading);
}

void Talk::read(const Input& input) {
    bars_.draw();
    const bool has_read = around_.tools().texts.step(dialog_, input);
    if (has_read && (clock_->skipped() || !is_last_text())) {
        mark_.running = {};
        draw_text();
        ++text_;
        around_.press(0);
        return go_to(State::between);
    }
    if (has_read)
        clock_->set_time(data_.end);
    else
        hold_clock();
    draw_text();
    around_.press(0);
    if (is_over()) end_talking();
}

void Talk::end_talking() {
    if (script_.cue_after_talk) ++around_.level().cue;
    if (script_.hides_sprites_at_end) bars_.show(Display::InBars::box);
    acts_->end_talking();
    go_to(State::close);
}

void Talk::wait_for_text() {
    using Between = TalkScript::SpritesBetween;
    if (text_ > data_.last_text()) return end_talking();  // it was skipped
    around_.press(0);
    if (script_.sprites_between == Between::go_at_once) bars_.hide_sprites();
    const bool gone = !other_box() || box_y_ <= away;
    if (other_box()) place_box(gone ? away : box_y_ - box_speed);
    show_tail();
    if (is_over()) return end_talking();
    if (!gone) return;
    if (script_.sprites_between == Between::go_with_box) bars_.hide_sprites();
    if (step_ == 0 && std::ranges::find(script_.cues, text_) != script_.cues.end()) ++around_.level().cue;
    acts_->between(text_, step_);
    if (++step_ < data_.text(text_).waits) return;
    bars_.show_sprites_again();
    begin_text();
    place_mark();
    go_to(other_box() ? State::box_comes : State::read);
}

// --- The end

void Talk::close() {
    if (!acts_->close(step_++)) return;
    around_.level().flags.shows_nothing = false;
    if (script_.cue_at_end) ++around_.level().cue;
    if (script_.gives_camera) acts_->hand_over();
    go_to(acts_->has_break() && !had_break_ ? State::take_break : State::stay);
}

void Talk::come_back() {
    around_.press(0);
    bars_.show(Display::InBars::box);
    const bool there = bars_.come();
    bars_.draw();
    PlayerState& me = player_.it();
    if (!there || !me.contact.ground) return;
    bars_.show(Display::InBars::box_and_sprites);
    acts_->prepare();
    around_.level().flags.shows_nothing = true;
    around_.camera_shift().x = me.camera_shift.x;
    me.camera_shift.x = me.camera_goal.x = 0;
    open_box();
    begin_text();
    box_y_ = away;
    if (!clock_->skipped()) clock_->set_time(0);
    go_to(State::box_comes);
}

bool Talk::stay() {
    constexpr int usual = 3, longer = 6;
    around_.press(0);
    if (script_.next_scene != TalkScript::none) {
        leave_after_talk(around_, script_);
        return false;
    }
    if (++step_ < (script_.forgets_cue ? longer : usual)) return true;
    if (script_.forgets_cue) around_.level().cue = 0;
    return false;
}

}  // namespace game
