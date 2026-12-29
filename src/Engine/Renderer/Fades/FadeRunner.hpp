#pragma once
// Runs the fades beside everything else: one task for those of palettes, another one for the whole screen.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Engine/Renderer/Fades/RunningFades.hpp"
#include "Engine/Renderer/Graphics.hpp"

namespace engine {

class FadeRunner final : public RunningFades, private Worker {
public:
    FadeRunner(TaskList& tasks, Graphics& graphics) : tasks_(tasks), graphics_(graphics) {}

    // The list of tasks is empty by now
    void reset();
    ColourFade& start(int number, ColourFades::Way way) override { return colours_.begin(number, way); }
    ScreenFade& start(ScreenFade::Way way) override;
    bool screen_is_still() const { return screen_task_ == TaskId::none; }

private:
    void step(TaskId task) override;
    void end(TaskId task) override;
    void step_colours();

    TaskList& tasks_;
    Graphics& graphics_;
    ColourFades colours_{new_colours()};
    ScreenFade screen_{};
    TaskId colour_task_ = TaskId::none;
    TaskId screen_task_ = TaskId::none;

    ColourFades new_colours();
};

}  // namespace engine
