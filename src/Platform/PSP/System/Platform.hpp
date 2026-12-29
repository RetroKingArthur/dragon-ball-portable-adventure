#pragma once
// The PSP itself, through the open PSPSDK: the home button, sleep, memory, the speed of its processor.
#include "Engine/Interfaces/Platform.hpp"

#include <cstddef>
#include <span>
#include <string>

namespace platforms::psp {

class GuScreen;
class Loudspeaker;

class Handheld final : public engine::System {
public:
    Handheld(GuScreen& display, Loudspeaker& loudspeaker) : display_(display), loudspeaker_(loudspeaker) {}
    void start() override;
    bool goes_on() override;
    std::vector<std::string> languages() const override;
    std::size_t free_memory() const override;
    static std::span<std::byte> quick_memory();  // a few kilobytes that are faster than the rest, for one user
    int full_clock() const override;
    int usual_clock() const override;
    void set_clock(int megahertz) override;
    void keep_awake(bool on) override;
    bool has_slept() override;
    // While the wireless network is on the PSP must not run at its full speed
    void slow_down_for_network(bool on);
    std::string about() const override;

private:
    GuScreen& display_;
    Loudspeaker& loudspeaker_;
    bool kept_awake_ = false;
    std::size_t all_memory_ = 0;  // that the program can ever have
    int clock_ = full_clock();
    bool has_network_ = false;
};

bool leaving();  // the player has pressed the home button

}  // namespace platforms::psp
