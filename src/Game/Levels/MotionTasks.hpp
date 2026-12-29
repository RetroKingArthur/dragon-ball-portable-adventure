#pragma once
// Runs what moves in a level by itself: its tiles, its colours, and the edges that the camera and the things have to respect.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/Levels/Level.hpp"

#include <array>
#include <vector>

namespace game {

struct Parts;

class MotionTasks final : public LevelMotions {
public:
    explicit MotionTasks(Parts& parts) : parts_(parts) {}

    void run(Kind kind, std::unique_ptr<Screen> motion) override;
    void end_all() override;
    void limits_begin(Limits& limits) override;
    void limits_end(Limits& limits) override;
    void draw_in_blank() override;

    // The tasks have gone already
    void forget();

private:
    engine::TaskId& task_that_moves(const Limits& limits);

    Parts& parts_;
    std::array<std::vector<engine::TaskId>, 2> motions_;  // of each kind
    engine::TaskId camera_limits_ = engine::TaskId::none;
    engine::TaskId movement_limits_ = engine::TaskId::none;
};

}  // namespace game
