#include "Game/Scenes/Announcement.hpp"

#include <map>

namespace game {
namespace {
constexpr int end = 3000;  // of the clock
}

const Announcement* find_announcement(int scene) {
    static const std::map<int, Announcement> announcements{{21, {7, 11, 6}},   {22, {7, 20, 8}},   {23, {7, 27, 10}},
                                                           {24, {14, 10, 14}}, {25, {14, 17, 16}}, {26, {14, 23, 18}}};
    const auto found = announcements.find(scene);
    return found == announcements.end() ? nullptr : &found->second;
}

AnnouncementScene::AnnouncementScene(const ScreenTools& tools, std::unique_ptr<SceneClock> clock, const Announcement& announcement, std::uint32_t tiles)
    : tools_(tools), clock_(std::move(clock)), announcement_(announcement), box_(tools, *clock_, announcement.book, tiles), fade_(tools.display) {}

void AnnouncementScene::begin() {
    static constexpr engine::Colour black[]{0};
    for (const int background : {0, 2, 3}) tools_.display.show_background(background, false);
    tools_.palettes.load_background(black, 0);
}

bool AnnouncementScene::step(const Input& input) {
    switch (state_) {
    case State::start:
        tools_.display.show_sprites();
        fade_.begin_in(engine::Display::Shade::black);
        tools_.sound.stop_all();
        box_.open(end);
        state_ = State::fade_in;
        break;
    case State::fade_in:
        if (!fade_.step()) break;
        box_.begin(announcement_.text);
        box_.silence();
        state_ = State::read;
        break;
    case State::read:
        if (read(input)) state_ = State::begin_fade_out;
        break;
    case State::begin_fade_out:
        fade_.begin_out(engine::Display::Shade::black);
        state_ = State::fade_out;
        break;
    case State::fade_out:
        if (fade_.step()) state_ = State::end;
        break;
    case State::end:
        tools_.stage.go_on_in_scene(announcement_.next_scene);
        return false;
    }
    return true;
}

bool AnnouncementScene::read(const Input& input) {
    constexpr int stays = 90;
    box_.draw();
    box_.step(input);
    if (box_.complete()) {
        complete_ = true;
        box_.hide_mark();
    }
    if (complete_) ++time_;
    if (!clock_->skipped()) clock_->set_time(time_ >= stays ? end : 0);
    return clock_->time() >= end;
}

}  // namespace game
