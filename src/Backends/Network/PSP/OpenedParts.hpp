#pragma once
// The system's network consists of many parts, each opened after another. What has been opened is closed in the opposite order, also when only half of it went well.
#include <array>
#include <cstddef>

namespace platforms::psp {

class OpenedParts {
public:
    OpenedParts() = default;
    OpenedParts(const OpenedParts&) = delete;
    OpenedParts& operator=(const OpenedParts&) = delete;
    ~OpenedParts() {
        while (count_ > 0) closing_[--count_]();
    }

    // `answer` is what the system said to the opening. True if it went well; then `close` belongs to it
    bool add(int answer, void (*close)()) {
        if (answer < 0) return false;
        closing_[count_++] = close;
        return true;
    }

private:
    static constexpr std::size_t most = 10;
    std::array<void (*)(), most> closing_{};
    std::size_t count_ = 0;
};

}  // namespace platforms::psp
