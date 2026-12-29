#include "Backends/Network/PSP/AdhocPort.hpp"

#include <pspkernel.h>
#include <pspnet.h>
#include <pspnet_adhoc.h>
#include <pspnet_adhocctl.h>
#include <psputility_netmodules.h>

#include <algorithm>
#include <cstring>

namespace platforms::psp {
namespace {

constexpr int without_waiting = 1;
constexpr int in_group = 1;

int group_state() {
    int state = 0;
    return sceNetAdhocctlGetState(&state) < 0 ? -1 : state;
}

}  // namespace

const char* AdhocPort::open(const std::atomic<bool>& given_up) {
    constexpr const char* not_started = "AD HOC DOES NOT START";
    const bool loaded = parts_.add(sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON), [] { sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON); }) &&
                        parts_.add(sceUtilityLoadNetModule(PSP_NET_MODULE_ADHOC), [] { sceUtilityUnloadNetModule(PSP_NET_MODULE_ADHOC); });
    if (!loaded || !open_network_parts(parts_) || !parts_.add(sceNetAdhocInit(), [] { sceNetAdhocTerm(); })) return not_started;

    productStruct product{};
    std::memcpy(product.product, "DBAA00001", sizeof product.product);
    constexpr int stack = 32 * 1024;
    constexpr int priority = 0x20;
    if (!parts_.add(sceNetAdhocctlInit(stack, priority, &product), [] { sceNetAdhocctlTerm(); })) return not_started;

    // Just started, it says for a while that it is busy
    constexpr int busy = static_cast<int>(0x80410b10);
    constexpr int ten_seconds = 100;
    int answer = busy;
    wait_until([&answer] { return (answer = sceNetAdhocctlConnect("DBAA")) != busy; }, ten_seconds, given_up);
    if (!parts_.add(answer, [] { sceNetAdhocctlDisconnect(); })) return not_started;
    if (!wait_until([] { return group_state() == in_group; }, ten_seconds * 2, given_up)) return "AD HOC GIVES NO ANSWER";

    engine::NetworkAddress own;
    if (sceNetGetLocalEtherAddr(own.machine.data()) < 0) return not_started;
    constexpr unsigned room = 0x4000;
    socket_ = sceNetAdhocPdpCreate(own.machine.data(), port_, room, 0);
    return socket_ < 0 ? not_started : nullptr;
}

AdhocPort::~AdhocPort() {
    if (socket_ >= 0) sceNetAdhocPdpDelete(socket_, 0);
}

bool AdhocPort::is_connected() const { return group_state() == in_group; }

void AdhocPort::send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) {
    engine::NetworkAddress address = to;
    // The system wants to be allowed to write to what it only reads
    std::array<std::uint8_t, 256> copy;
    const std::size_t size = std::min(bytes.size(), copy.size());
    std::copy_n(bytes.begin(), size, copy.begin());
    sceNetAdhocPdpSend(socket_, address.machine.data(), address.port, copy.data(), size, 0, without_waiting);
}

void AdhocPort::send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) { send({.machine = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, .port = port}, bytes); }

std::optional<engine::NetworkPort::Received> AdhocPort::receive(std::span<std::uint8_t> into) {
    engine::NetworkPort::Received received;
    int size = static_cast<int>(into.size());
    if (sceNetAdhocPdpRecv(socket_, received.from.machine.data(), &received.from.port, into.data(), &size, 0, without_waiting) < 0 || size < 0) return std::nullopt;
    received.size = std::min(static_cast<std::size_t>(size), into.size());
    return received;
}

}  // namespace platforms::psp
