#pragma once
// Everything that runs beside each other in the game: screens, their parts, and the things in a level. Each is a task of its own.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/Screens/Screen.hpp"

#include <functional>
#include <map>
#include <memory>

namespace game {

struct Parts;
class Thing;

class RunningScreens final : private engine::Worker {
public:
    explicit RunningScreens(Parts& parts) : parts_(parts) {}

    // `running`: counts how many such screens are left
    engine::TaskId start(std::unique_ptr<Screen> screen, std::shared_ptr<int> running = nullptr);
    // A thing gets its place, and begins by itself
    engine::TaskId add(std::shared_ptr<Thing> thing);
    // When the screen that runs now has ended
    void after_this(std::function<void()> what) { what_follows_ = std::move(what); }

    // Everything ends, and what waits for the picture is forgotten
    enum class First : bool { most_important, caller };
    void end_all(First first = First::most_important);
    // Everything goes away without ending any task: for the start of the game, whose list of tasks begins anew
    void forget_all();

    // A number that is never used again. 0: there is none
    int number_of(engine::TaskId task) const;
    // Whether the maps of the screen that runs now go to the picture only at the end of the step
    bool maps_wait() const;
    // Somebody plays: a level, a fight or a small game runs, also when it is paused
    bool is_played() const;

private:
    struct Running {
        std::shared_ptr<Screen> screen;
        std::shared_ptr<int> count;  // of the scene that waits for it
        int number = 0;
    };

    void step(engine::TaskId task) override;
    void end(engine::TaskId task) override;
    engine::TaskId add(std::shared_ptr<Screen> screen, std::shared_ptr<int> running, int turn);

    Parts& parts_;
    std::map<engine::TaskId, Running> all_;
    int last_number_ = 0;
    std::function<void()> what_follows_;
};

}  // namespace game
