#pragma once
// How good the connection is: how long a packet takes, and which of the two machines is ahead of the other.
#include <cstdint>

namespace engine::network {

// The way there and back. Every packet says when it was sent, and when the last one of the other side was
class RoundTrip {
public:
    void add(int milliseconds);
    int milliseconds() const { return static_cast<int>(usual_); }
    // So many steps the buttons need for their way, with some room for packets that come late
    int steps_of_delay() const;

private:
    bool is_known_ = false;
    float usual_ = 0;
    float differs_ = 0;  // so much single ones are usually away from it
};

// Both make their steps with their own clocks, which never agree completely, and did not begin at the same moment. Who is ahead waits for the other's buttons
// again and again; so he goes a little slower instead
class Rhythm {
public:
    // Once in each step, also in one that could not be made: how many of the other's steps are in store
    void add(int store);
    std::int8_t own_store() const;  // for the other one, in eighths
    void take_other_store(std::int8_t eighths) { other_ = static_cast<float>(eighths) / 8; }

    // In steps, below zero: behind
    float ahead() const { return (other_ - own_) / 2; }
    // So many steps the delay should be longer or, below zero, shorter: 1, 0 or -1. After a change not again for a while. `measured`: what the way needs now.
    // Longer when both have hardly anything in store, and quickly when the way has become longer too; shorter when it has become shorter and both have plenty
    int change_of_delay(int now, int measured);
    // Going slower is not enough, or this machine cannot do that because it goes with its screen: one step is left out. Not again for a while
    bool wants_to_wait();

private:
    float own_ = 2;
    float other_ = 2;
    int steps_ = 0;         // since the last change
    int since_longer_ = 0;  // since the last one to a longer delay
    int went_on_ = 0;       // steps since the last one that was left out
};

}  // namespace engine::network
