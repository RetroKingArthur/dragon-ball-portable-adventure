#include "Platform/PSP/System/Platform.hpp"

#include "Backends/Audio/PSPMediaEngine/Loudspeaker.hpp"
#include "Backends/Renderer/PSPGU/GuScreen.hpp"
#include "Engine/Interfaces/Services.hpp"

#include <pspctrl.h>
#include <pspge.h>
#include <pspkernel.h>
#include <psppower.h>
#include <psputility_sysparam.h>

#include <malloc.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

namespace platforms::psp {
namespace {

std::atomic<bool> wants_to_leave = false;
std::atomic<bool> woke_up = false;
std::atomic<bool> slept = false;

int leave(int, int, void*) {
    wants_to_leave = true;
    return 0;
}

int power_changed(int, int what, void* loudspeaker) {
    if ((what & PSP_POWER_CB_SUSPENDING) != 0) {
        slept = true;
        static_cast<Loudspeaker*>(loudspeaker)->fall_asleep();
    }
    if ((what & PSP_POWER_CB_RESUME_COMPLETE) != 0) slept = woke_up = true;
    return 0;
}

// The home button and sleep are told to a thread that sleeps for nothing else
int wait_for_news(SceSize, void* loudspeaker) {
    sceKernelRegisterExitCallback(sceKernelCreateCallback("home", leave, nullptr));
    constexpr int any_place = -1;
    scePowerRegisterCallback(any_place, sceKernelCreateCallback("power", power_changed, *static_cast<Loudspeaker**>(loudspeaker)));
    sceKernelSleepThreadCB();
    return 0;
}

constexpr int fastest = 333;

// The graphics chip and the memory stay at their full speed: to change that stops everything for 150 ms, the processor alone changes in between two steps
void run_at(int megahertz) { scePowerSetClockFrequency(fastest, megahertz, fastest / 2); }

// With the wireless network everything has to be slower
constexpr int fastest_with_network = 222;
void run_beside_network(int megahertz) { scePowerSetClockFrequency(fastest_with_network, std::min(megahertz, fastest_with_network), fastest_with_network / 2); }

std::size_t largest_block() {
    std::size_t good = 0;
    for (std::size_t step = 32u << 20; step >= 4096; step /= 2)
        if (void* volatile const block = std::malloc(good + step); block != nullptr) {  // volatile: otherwise the compiler leaves both calls out
            good += step;
            std::free(block);
        }
    return good;
}

}  // namespace

void Handheld::start() {
    all_memory_ = static_cast<std::size_t>(mallinfo().uordblks) + largest_block();
    run_at(clock_);
    const int thread = sceKernelCreateThread("news", wait_for_news, 0x11, 0x1000, PSP_THREAD_ATTR_USER, nullptr);
    if (thread >= 0) {
        Loudspeaker* loudspeaker = &loudspeaker_;
        sceKernelStartThread(thread, sizeof loudspeaker, static_cast<void*>(&loudspeaker));
    }
}

void Handheld::keep_awake(bool on) {
    if (on == kept_awake_) return;
    kept_awake_ = on;
    if (on)
        scePowerLock(0);
    else
        scePowerUnlock(0);
}

// The PSPSDK says of this button that a program sees it while the window of the home button is open
bool Handheld::has_slept() { return slept.exchange(false); }

bool leaving() { return wants_to_leave; }

std::vector<std::string> Handheld::languages() const {
    int number = 0;
    if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &number) < 0) return {};
    switch (number) {
    case PSP_SYSTEMPARAM_LANGUAGE_JAPANESE: return {"ja"};
    case PSP_SYSTEMPARAM_LANGUAGE_ENGLISH: return {"en"};
    case PSP_SYSTEMPARAM_LANGUAGE_FRENCH: return {"fr"};
    case PSP_SYSTEMPARAM_LANGUAGE_SPANISH: return {"es"};
    case PSP_SYSTEMPARAM_LANGUAGE_GERMAN: return {"de"};
    case PSP_SYSTEMPARAM_LANGUAGE_ITALIAN: return {"it"};
    case PSP_SYSTEMPARAM_LANGUAGE_KOREAN: return {"ko"};
    default: return {};
    }
}

bool Handheld::goes_on() {
    if (woke_up.exchange(false)) {
        set_clock(clock_);
        display_.wake_up();
        loudspeaker_.wake_up();
        engine::services().messages->note("woke up");
    }
    return !wants_to_leave;
}

int Handheld::full_clock() const { return fastest; }

// On a PSP-3000 a step of a fight takes 4 of its 16.7 ms at 333 MHz, 7 at 166 and 8.5 at 133. When one takes long, the program goes to full speed by itself.
int Handheld::usual_clock() const { return 166; }

void Handheld::set_clock(int megahertz) {
    clock_ = megahertz;
    if (has_network_)
        run_beside_network(clock_);
    else
        run_at(clock_);
}

void Handheld::slow_down_for_network(bool on) {
    if (on == has_network_) return;
    has_network_ = on;
    set_clock(clock_);
}

std::size_t Handheld::free_memory() const {
    const auto used = static_cast<std::size_t>(mallinfo().uordblks);
    return used < all_memory_ ? all_memory_ - used : 0;
}

std::span<std::byte> Handheld::quick_memory() {
    constexpr std::uintptr_t place = 0x00010000;
    constexpr std::size_t size = 16 * 1024;
    return {reinterpret_cast<std::byte*>(place), size};
}

std::string Handheld::about() const {
    std::array<char, 120> text{};
    std::snprintf(text.data(), text.size(), "PSP: system %08x, %u KB for the program, %u KB for the graphics chip, %d MHz", static_cast<unsigned>(sceKernelDevkitVersion()),
                  static_cast<unsigned>(all_memory_ / 1024), static_cast<unsigned>(sceGeEdramGetSize() / 1024), scePowerGetCpuClockFrequency());
    return text.data();
}

}  // namespace platforms::psp
