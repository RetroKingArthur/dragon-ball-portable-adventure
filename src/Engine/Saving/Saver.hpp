#pragma once
// Decides when the saved games go to the place that the machine has for them, and keeps trying when that fails.
#include "Engine/Interfaces/Services.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace engine {

class Saver {
public:
    // `are_good`: whether these bytes are saved games of this version, and whole
    using Check = bool (*)(std::span<const std::uint8_t> bytes);
    Saver(const Services& machine, Check are_good) : machine_(machine), are_good_(are_good) {}

    // Another place than the usual one
    void use_folder(const std::filesystem::path& folder);
    // Empty if there are none yet. When they are damaged, those from before the last saving; the damaged ones are put aside. Throws std::runtime_error when that is
    // not possible: then they stay as they are, and nobody writes over them
    std::vector<std::uint8_t> load();
    // Once in every step, with what is to be kept. `place`: of the player in the story, for the log
    void step(std::span<const std::uint8_t> saved, const SaveLook& look, bool& changed, int number, std::string_view place = {});
    // At the end: waits for it, but not for ever
    void finish(std::span<const std::uint8_t> saved, const SaveLook& look, bool& changed, int number);
    // Something that the player has to know; empty: nothing
    const std::string& news() const { return news_; }
    bool failing() const { return failed_ != 0; }
    bool take_saved() { return std::exchange(saved_now_, false); }  // since it was asked the last time
    bool is_writing() const { return calls_ != 0; }  // the machine should not fall asleep now

private:
    static constexpr int pause = 60;       // steps, before it is tried again
    static constexpr int told_each = 60;   // failures after the first
    static constexpr int too_long = 1200;  // calls; the log says it then

    const Services& machine_;
    Check are_good_;
    SaveStorage* saves_ = machine_.saves;
    std::unique_ptr<SaveStorage> other_place_;
    std::string news_;
    int wait_ = 0;
    int failed_ = 0;  // so many times one after the other
    bool saved_now_ = false;
    int calls_ = 0;  // for what is being written; 0: nothing is
};

}  // namespace engine
