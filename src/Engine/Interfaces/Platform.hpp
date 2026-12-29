#pragma once
// The machine itself: how the program starts and ends on it.
#include <cstddef>
#include <string>
#include <vector>

namespace engine {

class System {
public:
    virtual ~System() = default;
    // Called once, when everything the game needs has been found and before screen, sound and buttons are used
    virtual void start() = 0;
    // Called before every step. Takes notice of what the machine tells: a closed window, the home button, sleep. False when the player wants to leave.
    virtual bool goes_on() = 0;
    // Codes of two letters, "fr" for example: what the owner of the machine reads, the best one first. Empty: it does not say
    virtual std::vector<std::string> languages() const { return {}; }
    // In bytes; 0: more than anybody would ask for
    virtual std::size_t free_memory() const { return 0; }
    // The speed of the processor in MHz, where it can be chosen: slower asks less of the battery. 0: there is only one
    virtual int full_clock() const { return 0; }
    virtual int usual_clock() const { return 0; }  // enough for the game
    virtual void set_clock(int /*megahertz*/) {}
    // While something is read the machine should not fall asleep
    virtual void keep_awake(bool /*on*/) {}
    // Whether it has slept since the last call: then the time that went by says nothing
    virtual bool has_slept() { return false; }
    // Which machine it is, for the log; empty: nothing worth saying
    virtual std::string about() const { return {}; }
};

}  // namespace engine
