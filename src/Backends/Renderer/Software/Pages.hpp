#pragma once
// Room for finished pictures. Two take turns: the machine may still be reading the one that was shown last.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <memory>

namespace renderers {

class Pages {
public:
    Pixels& next() {
        if (pages_ == nullptr) pages_ = std::make_unique<std::array<Page, 2>>();
        second_ = !second_;
        return (*pages_)[second_ ? 1 : 0].pixels;
    }

private:
    struct alignas(64) Page {
        Pixels pixels{};
    };
    std::unique_ptr<std::array<Page, 2>> pages_;  // from the first picture on
    bool second_ = true;
};

}  // namespace renderers
