#pragma once
// Work that is done while the picture of the next step is prepared, right after the sprites.
#include <array>
#include <cstdint>
#include <functional>
#include <utility>

namespace engine {

class LaterWork {
public:
    static constexpr std::size_t room = 6;
    struct List {
        std::array<std::function<void()>, room> work;
        std::uint8_t count = 0;
    };

    void add(std::function<void()> work) {
        next_.work.at(next_.count++) = std::move(work);
        asked_ = true;
    }
    // What was asked for in this step comes with the next picture. In a pause the list stays, and comes again
    void run() {
        for (std::size_t i = 0; i < now_.count; ++i) now_.work[i]();
        now_.count = 0;
        if (asked_) now_ = next_;
    }
    void forget_new() {
        next_.count = 0;
        asked_ = false;
    }
    void forget_waiting() { now_.count = 0; }

private:
    List now_, next_;
    bool asked_ = false;
};

}  // namespace engine
