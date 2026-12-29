#include "Game/Scenes/SceneRun.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

constexpr int never_skipped = 70;

// In these the level is still seen
bool belongs_to_level(int scene) {
    constexpr std::array in_level{43, 45, 63, 81};
    return std::ranges::find(in_level, scene) != in_level.end();
}

}  // namespace

void SceneRun::begin() {
    level_.scene_skipped = 0;
    if (belongs_to_level(scene_)) return;
    constexpr int backgrounds_of_scenes = 3;
    tools_.display.turn_off();
    for (int background = 0; background < backgrounds_of_scenes; ++background) tools_.display.wipe_map(background);
    tools_.display.clear_pictures();
}

bool SceneRun::step(const Input& input) {
    switch (state_) {
    case State::start:
        state_ = host_->start(scene_) ? State::wait : State::end;
        break;
    case State::wait:
        host_->add_step();
        if (scene_ != never_skipped && input.pressed.has(Action::pause)) {
            if (level_.flags.shows_nothing && !level_.flags.is_over && !level_.flags.cannot_be_skipped) {
                // The level comes back at once, whether the scene has ended or not
                level_.flags.is_over = true;
                tools_.fades.start(engine::ScreenFade::Way::from_white);
                tools_.display.close_window();
                skip();
                break;
            }
            if (!level_.flags.shows_nothing) skip();
        }
        if (!host_->running()) state_ = State::end;
        break;
    case State::end:
        tools_.display.set_backdrop_black();
        if (then_) then_();
        return false;
    }
    return true;
}

void SceneRun::skip() {
    host_->skip();
    level_.scene_skipped = 1;
}

}  // namespace game
