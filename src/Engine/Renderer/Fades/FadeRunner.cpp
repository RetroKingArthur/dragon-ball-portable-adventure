#include "Engine/Renderer/Fades/FadeRunner.hpp"

#include <algorithm>
#include <array>

namespace engine {
namespace {

constexpr int turn = 0xfffe;  // after everything that changes colours

}  // namespace

ColourFades FadeRunner::new_colours() {
    return ColourFades([this] { colour_task_ = tasks_.add(*this, turn, TaskList::Pause::runs); });
}

void FadeRunner::reset() {
    colours_ = new_colours();
    colour_task_ = screen_task_ = TaskId::none;
}

ScreenFade& FadeRunner::start(ScreenFade::Way way) {
    tasks_.end(screen_task_);
    screen_task_ = tasks_.add(*this, turn, TaskList::Pause::runs);
    screen_.begin(way);
    screen_.show(graphics_.display());
    return screen_;
}

void FadeRunner::step(TaskId task) {
    if (task == colour_task_)
        step_colours();
    else if (!screen_.step(graphics_.display()))
        tasks_.end(task);
}

void FadeRunner::step_colours() {
    PreparedPicture& picture = graphics_.prepared();
    std::array<Colour, 512> now;
    std::ranges::copy(picture.background_colours, now.begin());
    std::ranges::copy(picture.sprite_colours, now.begin() + 256);
    const ColourFades::Result result = colours_.step(now, tasks_.is_paused());
    if (result.changed) picture.new_background_colours = picture.new_sprite_colours = false;
    if (result.over)
        tasks_.end(colour_task_);
    else if (result.copied)
        graphics_.later().add([this] {
            if (colour_task_ != TaskId::none) graphics_.shown().load_colours(colours_.shown(), 0);
        });
}

void FadeRunner::end(TaskId task) {
    if (task == colour_task_) {
        graphics_.prepared().colours_have_changed();
        colour_task_ = TaskId::none;
        colours_.stop();
        return;
    }
    graphics_.display().end_shade();
    screen_task_ = TaskId::none;
}

}  // namespace engine
