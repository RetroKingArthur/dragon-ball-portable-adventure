#include "Backends/Network/PSP/HandheldPort.hpp"

#include "Engine/Network/Finding/AddressText.hpp"
#include "Platform/PSP/System/Platform.hpp"

#include <cstdint>

#include <pspkernel.h>
#include <pspnet.h>
#include <psppower.h>
#include <psputility_netmodules.h>
#include <pspwlan.h>

namespace platforms::psp {

void wait_a_tenth() { sceKernelDelayThread(100 * 1000); }

bool open_network_parts(OpenedParts& parts) {
    constexpr int pool = 128 * 1024;
    constexpr int priority = 42;
    constexpr int stack = 4 * 1024;
    return parts.add(sceNetInit(pool, priority, stack, priority, stack), [] { sceNetTerm(); });
}

HandheldPort::HandheldPort(Handheld& system, std::unique_ptr<Wireless> wireless) : system_(system), wireless_(std::move(wireless)) {
    if (sceWlanGetSwitchState() == 0) {
        state_ = State::failed;
        trouble_ = "THE WLAN SWITCH IS OFF";
        return;
    }
    system_.slow_down_for_network(true);
    constexpr int behind_the_game = 0x30;
    constexpr int stack = 32 * 1024;
    HandheldPort* self = this;
    thread_ = sceKernelCreateThread("network", run, behind_the_game, stack, PSP_THREAD_ATTR_USER, nullptr);
    if (thread_ >= 0 && sceKernelStartThread(thread_, sizeof self, static_cast<void*>(&self)) >= 0) return;
    if (thread_ >= 0) sceKernelDeleteThread(thread_);
    thread_ = -1;
    state_ = State::failed;
    trouble_ = "NOT ENOUGH MEMORY";
}

HandheldPort::~HandheldPort() {
    given_up_ = true;
    end_thread();
    if (is_open()) wait_a_tenth();  // the goodbye is still on its way
    wireless_.reset();
    system_.slow_down_for_network(false);
}

int HandheldPort::run(unsigned, void* argument) {
    HandheldPort& self = **static_cast<HandheldPort**>(argument);
    self.answer_ = self.wireless_->open(self.given_up_);
    self.is_done_ = true;
    return 0;
}

void HandheldPort::end_thread() {
    if (thread_ < 0) return;
    sceKernelWaitThreadEnd(thread_, nullptr);
    sceKernelDeleteThread(thread_);
    thread_ = -1;
}

engine::NetworkPort::State HandheldPort::step() {
    constexpr int about_a_second = 64;
    // Otherwise the PSP goes to sleep while a player only waits
    if (state_ != State::failed && steps_++ % about_a_second == 0) scePowerTick(PSP_POWER_TICK_ALL);
    if (state_ == State::opens && is_done_) {
        end_thread();
        trouble_ = answer_;
        state_ = trouble_ == nullptr ? State::open : State::failed;
    } else if (is_open() && (sceWlanGetSwitchState() == 0 || !wireless_->is_connected())) {
        // Also after sleep, which ends every connection
        trouble_ = "THE CONNECTION IS LOST";
        state_ = State::failed;
    }
    return state_;
}

void HandheldPort::send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) {
    if (is_open()) wireless_->send(to, bytes);
}

void HandheldPort::send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) {
    if (is_open()) wireless_->send_to_all(port, bytes);
}

std::optional<engine::NetworkPort::Received> HandheldPort::receive(std::span<std::uint8_t> into) { return is_open() ? wireless_->receive(into) : std::nullopt; }

std::string HandheldPort::own_address() const { return is_open() ? wireless_->own_address() : std::string{}; }

std::optional<engine::NetworkAddress> HandheldPort::address_of(std::string_view text, std::uint16_t usual_port) const {
    return engine::network::read_address(text, usual_port);
}

}  // namespace platforms::psp
