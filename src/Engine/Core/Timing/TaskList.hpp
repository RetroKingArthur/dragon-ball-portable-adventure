#pragma once
// Everything that runs beside each other: each task gets its turn in each step, those with the smaller number first.
#include <array>
#include <cstddef>
#include <cstdint>

namespace engine {

// The place of a task in the list. Others get it when the task has gone.
enum class TaskId : std::uint8_t { none = 0 };

// Does the work of one or many tasks
class Worker {
public:
    Worker() = default;
    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;
    virtual ~Worker() = default;
    virtual void step(TaskId task) = 0;
    // Whoever has ended it: the task itself, or somebody else
    virtual void end(TaskId) {}
};

class TaskList {
public:
    static constexpr std::size_t most = 128;
    static constexpr int last_turn = 0xffff;

    TaskList() { clear(); }

    // Nothing runs, and nothing hears of it
    void clear();
    // Behind those with the same turn. `none` if there are too many.
    enum class Pause : bool { stops, runs };  // what it does while the game is paused
    TaskId add(Worker& worker, int turn, Pause in_pause = Pause::stops);
    // Nothing happens if it has ended already
    void end(TaskId task);
    // Those with first <= turn < last
    void end_all(int first, int last);

    void run(bool paused);
    bool is_paused() const { return is_paused_; }  // in the step that runs, or the last one
    // The one that runs now, or whose place it was if it has ended itself
    TaskId current() const { return now_; }

private:
    struct Task {
        Worker* worker = nullptr;  // the first and the last one have none: all others come between them
        TaskId before = TaskId::none;
        TaskId next = TaskId::none;
        int turn = 0;
        bool runs_in_pause = false;
    };
    struct State {
        std::array<TaskId, most> places{};  // of all tasks, those in use first
        int count = 0;
        TaskId next_to_run = TaskId::none;
        TaskId next_to_end = TaskId::none;
    };

    Task& at(TaskId id) { return tasks_[static_cast<std::size_t>(id) - 1]; }

    std::array<Task, most> tasks_{};
    State state_;
    TaskId now_ = TaskId::none;
    bool is_paused_ = false;
};

}  // namespace engine
