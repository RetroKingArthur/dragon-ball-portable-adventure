#pragma once
// Which button of the machine does what. Every action always has at least one button, and a button has one action or none.
#include "Engine/Input/Actions.hpp"

#include <vector>

namespace engine {

class ButtonMap {
public:
    struct Use {
        int button = 0;  // in the numbers of the machine
        Action action = Action::jump;
    };

    // In the order in which they are told; the first one of an action is the one that the menus show
    explicit ButtonMap(std::vector<Use> usual) : usual_(std::move(usual)), uses_(usual_) {}

    const std::vector<Use>& uses() const { return uses_; }
    std::vector<int> buttons_of(Action action) const;
    std::vector<int> usual_buttons_of(Action action) const;

    // The action has only this button from now on. When another one loses its last button by that, it gets those that this one had
    void give(Action action, int button);
    // All at once, as they were kept. False, and nothing changes, when an action would have none or a button two
    bool take(std::vector<Use> uses);
    void take_usual() { uses_ = usual_; }

private:
    std::vector<Use> usual_;
    std::vector<Use> uses_;
};

}  // namespace engine
