#pragma once
// Saved games in the PSP's own list, where the player sees, copies and deletes them.
#include "Engine/Interfaces/SaveStorage.hpp"
#include "Platform/PSP/Pictures/MenuPictures.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace platforms::psp {

class GuScreen;

class SavedList final : public engine::SaveStorage {
public:
    // `program`: the file that was started. Its pictures are those of the saved games
    SavedList(GuScreen& display, std::string program);

    std::vector<std::uint8_t> load() override;
    // The system's program does it beside the game, which goes on: first it writes, then it reads all of it again
    engine::SaveState save(std::span<const std::uint8_t> bytes, const engine::SaveLook& look) override;

private:
    enum class Work { none, write, read_again };
    enum class Step { goes_on, ended, not_done };

    void start(Work work, std::span<const std::uint8_t> bytes, const engine::SaveLook* look);
    // Has to be called in every picture until it is over
    Step step();
    void note(const char* what) const;

    GuScreen& display_;
    std::string program_;
    MenuPictures pictures_;
    Work work_ = Work::none;
    std::vector<std::uint8_t> given_;  // the system may change its own copy
    int started_ = 0;       // what the system said to it
    bool was_seen_ = false;  // at work
    bool is_closing_ = false;
    std::uint32_t begun_at_ = 0;  // in microseconds
};

}  // namespace platforms::psp
