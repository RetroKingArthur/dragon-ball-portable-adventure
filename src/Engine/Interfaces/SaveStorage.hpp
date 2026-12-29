#pragma once
// Where a machine keeps the saved games: all of them together, as bytes that mean nothing to it. Engine/Saving/Saver decides when, and tries again.
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace engine {

// For a machine that has a list of saved games of its own. Others ignore it.
struct SaveLook {
    std::string title;
    std::string text;  // what is in them, in a few lines
};

struct SavesInUse : std::runtime_error {
    using std::runtime_error::runtime_error;
};

enum class SaveState { done, goes_on, failed };

class SaveStorage {
public:
    virtual ~SaveStorage() = default;
    // Empty if there is nothing yet. Throws std::runtime_error when there is something that cannot be read: nobody may write over it. SavesInUse: another program has them
    virtual std::vector<std::uint8_t> load() = 0;
    // The one that was there before the last saving, where a machine keeps it; empty: there is none that can be read
    virtual std::vector<std::uint8_t> load_older() { return {}; }
    // The present one cannot be used, and perhaps the older one neither. True when they have other names now, so that nobody writes over them
    virtual bool put_aside([[maybe_unused]] bool older_too) { return false; }
    // Never leaves half of them behind, and `done` means that they were read again and are the same. While it goes on, it has to be called again in every step.
    virtual SaveState save(std::span<const std::uint8_t> bytes, const SaveLook& look) = 0;
};

}  // namespace engine
