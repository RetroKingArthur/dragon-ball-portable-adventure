#pragma once
// For a machine where somebody can play with a keyboard or with a controller, and may change between them at any time.
#include "Engine/Interfaces/Input.hpp"

#include <cstdint>
#include <string>

namespace engine {

enum class InputUse : std::uint8_t { automatic, keyboard, controller };

class InputChoice {
public:
    virtual ~InputChoice() = default;

    virtual bool has_controller() const = 0;  // now; it can come and go
    virtual bool uses_controller() const = 0;
    virtual std::string name_of_controller() const = 0;  // its make, in capitals, short

    // With `automatic` the one that is touched is used from then on. With the others only the chosen one can take over, and does so when it is touched for the
    // first time: until then the other one goes on, so nobody is left with something that does not work. Without a controller it is always the keyboard
    virtual InputUse use() const = 0;
    virtual void set_use(InputUse use) = 0;

    // Each with its own buttons, also when it is not used or not there
    virtual InputDevice& keyboard() = 0;
    virtual InputDevice& controller() = 0;
};

}  // namespace engine
