#include "Game/Levels/MotionTasks.hpp"

#include "Game/Levels/Motions.hpp"
#include "Game/Parts.hpp"

#include <utility>

namespace game {

void MotionTasks::run(Kind kind, std::unique_ptr<Screen> motion) {
    const engine::TaskId task = parts_.screens.start(std::move(motion));
    motions_[static_cast<std::size_t>(kind)].push_back(task);
}

void MotionTasks::end_all() {
    for (const Kind kind : {Kind::tiles, Kind::colours}) {
        for (const engine::TaskId task : std::exchange(motions_[static_cast<std::size_t>(kind)], {})) parts_.tasks.end(task);
    }
}

void MotionTasks::limits_begin(Limits& limits) {
    if (task_that_moves(limits) == engine::TaskId::none) task_that_moves(limits) = parts_.screens.start(std::make_unique<LimitsMotion>(limits));
}

void MotionTasks::limits_end(Limits& limits) {
    parts_.tasks.end(std::exchange(task_that_moves(limits), engine::TaskId::none));
    limits.clear();
}

void MotionTasks::draw_in_blank() { parts_.level.draw_later(); }

void MotionTasks::forget() {
    motions_ = {};
    camera_limits_ = movement_limits_ = engine::TaskId::none;
}

engine::TaskId& MotionTasks::task_that_moves(const Limits& limits) { return &limits == &parts_.level.level().camera_limits() ? camera_limits_ : movement_limits_; }

}  // namespace game
