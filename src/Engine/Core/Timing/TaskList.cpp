#include "Engine/Core/Timing/TaskList.hpp"

namespace engine {

void TaskList::clear() {
    tasks_ = {};
    state_ = {};
    now_ = TaskId::none;
    for (std::size_t number = 0; number < most; ++number) state_.places[number] = static_cast<TaskId>(number + 1);
    state_.count = 2;
    Task& first = at(state_.places[0]);
    Task& last = at(state_.places[1]);
    first.next = state_.places[1];
    last.before = state_.places[0];
    last.turn = last_turn;
}

TaskId TaskList::add(Worker& worker, int turn, Pause in_pause) {
    if (state_.count >= static_cast<int>(most)) return TaskId::none;
    const TaskId id = state_.places[static_cast<std::size_t>(state_.count++)];
    Task& task = at(id);
    task = {.worker = &worker, .turn = turn, .runs_in_pause = in_pause == Pause::runs};
    TaskId before = state_.places[0];
    for (TaskId next = at(before).next; next != TaskId::none; before = next, next = at(next).next) {
        if (at(next).turn <= turn) continue;
        task.before = before;
        task.next = next;
        at(before).next = at(next).before = id;
        if (next == state_.next_to_run) state_.next_to_run = id;
        break;
    }
    return id;
}

void TaskList::end(TaskId id) {
    if (id == TaskId::none) return;
    Task& task = at(id);
    if (task.worker == nullptr) return;
    task.worker->end(id);
    if (id == state_.next_to_run) state_.next_to_run = task.next;
    if (id == state_.next_to_end) state_.next_to_end = task.next;
    at(task.before).next = task.next;
    at(task.next).before = task.before;
    state_.places[static_cast<std::size_t>(--state_.count)] = id;
    task = {.next = task.next};
}

void TaskList::end_all(int first, int last) {
    TaskId id = state_.places[0];
    while (id != TaskId::none && at(id).turn < first) id = at(id).next;
    while (id != TaskId::none && at(id).turn < last) {
        state_.next_to_end = at(id).next;  // the end of a task can end others
        end(id);
        id = state_.next_to_end;
    }
    state_.next_to_end = TaskId::none;
}

void TaskList::run(bool paused) {
    is_paused_ = paused;
    for (now_ = state_.places[0]; now_ != TaskId::none; now_ = state_.next_to_run) {
        const Task& task = at(now_);
        state_.next_to_run = task.next;
        if (task.worker == nullptr || (paused && !task.runs_in_pause)) continue;
        task.worker->step(now_);
    }
}

}  // namespace engine
