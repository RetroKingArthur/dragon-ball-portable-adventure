#pragma once
// Tiles that wait for the end of the step, so that they do not change in the middle of a picture.
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace engine {

class TileCopies {
public:
    struct Copy {
        std::span<const std::uint8_t> from;
        std::uint32_t to;  // place in the picture memory, in bytes
    };

    // There is room for 127. One more, and all are forgotten, as in the original.
    void add(const Copy& copy) {
        copies_.push_back(copy);
        if (copies_.size() == 128) copies_.clear();
    }
    void clear() { copies_.clear(); }
    int count() const { return static_cast<int>(copies_.size()); }

    void run(const std::function<void(const Copy&)>& copy) {
        for (const Copy& one : copies_) copy(one);
        copies_.clear();
    }

private:
    std::vector<Copy> copies_;
};

}  // namespace engine
