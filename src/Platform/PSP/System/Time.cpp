#include "Platform/PSP/System/Time.hpp"

#include <pspdisplay.h>
#include <pspkernel.h>

namespace platforms::psp {

void ScreenClock::wait_for_step(double) {
    const unsigned now = sceDisplayGetVcount();
    constexpr unsigned most = 6;  // more is not caught up
    if (due_ == 0 || static_cast<int>(now - due_) > static_cast<int>(most)) due_ = now;
    if (static_cast<int>(now - due_) <= 0) sceDisplayWaitVblankStart();
    ++due_;
}

// due_ is the picture of the screen in which this step began, if it began in time
bool ScreenClock::is_late() const { return due_ != 0 && static_cast<int>(sceDisplayGetVcount() - due_) > 0; }

std::uint64_t ScreenClock::microseconds() const { return static_cast<std::uint64_t>(sceKernelGetSystemTimeWide()); }

}  // namespace platforms::psp
