#include "Backends/Network/PSP/WifiPort.hpp"

#include "Engine/Network/Finding/AddressText.hpp"

#include <pspkernel.h>
#include <pspnet.h>
#include <pspnet_apctl.h>
#include <pspnet_inet.h>
#include <psputility_netmodules.h>

#include <netinet/in.h>
#include <sys/socket.h>

#include <algorithm>
#include <cstring>

namespace platforms::psp {
namespace {

using engine::NetworkAddress;

constexpr int without_waiting = 0x80;  // for a single call

int connection_state() {
    int state = 0;
    return sceNetApctlGetState(&state) < 0 ? PSP_NET_APCTL_STATE_DISCONNECTED : state;
}

// The PSP has the lowest byte first, the network the highest
constexpr std::uint16_t turned(std::uint16_t port) { return static_cast<std::uint16_t>(port << 8 | port >> 8); }

sockaddr_in for_system(const NetworkAddress& address) {
    sockaddr_in result{};
    result.sin_len = sizeof result;
    result.sin_family = AF_INET;
    result.sin_port = turned(address.port);
    std::memcpy(&result.sin_addr, address.machine.data(), sizeof result.sin_addr);
    return result;
}

const sockaddr* plain(const sockaddr_in& address) { return reinterpret_cast<const sockaddr*>(&address); }

std::optional<std::array<std::uint8_t, 6>> told(int what) {
    SceNetApctlInfo info{};
    if (sceNetApctlGetInfo(what, &info) < 0) return std::nullopt;
    char(&text)[16] = what == PSP_NET_APCTL_INFO_SUBNETMASK ? info.subNetMask : what == PSP_NET_APCTL_INFO_GATEWAY ? info.gateway : info.ip;
    text[sizeof text - 1] = 0;
    std::string_view numbers = text;
    return engine::network::take_four_numbers(numbers);
}

}  // namespace

const char* WifiPort::open(const std::atomic<bool>& given_up) {
    constexpr const char* not_started = "WLAN DOES NOT START";
    if (connection_ <= 0) return "NO CONNECTION IS SAVED";
    const bool loaded = parts_.add(sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON), [] { sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON); }) &&
                        parts_.add(sceUtilityLoadNetModule(PSP_NET_MODULE_INET), [] { sceUtilityUnloadNetModule(PSP_NET_MODULE_INET); });
    if (!loaded || !open_network_parts(parts_) || !parts_.add(sceNetInetInit(), [] { sceNetInetTerm(); })) return not_started;
    constexpr int stack = 0x8000;
    constexpr int priority = 48;
    if (!parts_.add(sceNetApctlInit(stack, priority), [] { sceNetApctlTerm(); })) return not_started;
    if (!parts_.add(sceNetApctlConnect(connection_), [] { sceNetApctlDisconnect(); })) return not_started;
    constexpr int half_a_minute = 300;
    if (!wait_until([] { return connection_state() == PSP_NET_APCTL_STATE_GOT_IP; }, half_a_minute, given_up)) return "THE ROUTER DOES NOT ANSWER";
    find_address_for_all();
    return open_socket();
}

const char* WifiPort::open_socket() {
    socket_ = sceNetInetSocket(AF_INET, SOCK_DGRAM, 0);
    if (socket_ < 0) return "WLAN DOES NOT START";
    const int on = 1;
    sceNetInetSetsockopt(socket_, SOL_SOCKET, SO_BROADCAST, &on, sizeof on);
    const sockaddr_in any = for_system({.machine = {}, .port = port_});
    return sceNetInetBind(socket_, plain(any), sizeof any) < 0 ? "THE PORT CANNOT BE USED" : nullptr;
}

void WifiPort::find_address_for_all() {
    all_.machine = {255, 255, 255, 255};
    const auto own = told(PSP_NET_APCTL_INFO_IP);
    const auto mask = told(PSP_NET_APCTL_INFO_SUBNETMASK);
    if (!own || !mask) return;
    for (std::size_t i = 0; i < sizeof(in_addr); ++i) all_.machine[i] = static_cast<std::uint8_t>((*own)[i] | ~(*mask)[i]);
}

WifiPort::~WifiPort() {
    if (socket_ >= 0) sceNetInetClose(socket_);
}

bool WifiPort::is_connected() const { return connection_state() == PSP_NET_APCTL_STATE_GOT_IP; }

void WifiPort::send(const NetworkAddress& to, std::span<const std::uint8_t> bytes) {
    const sockaddr_in address = for_system(to);
    sceNetInetSendto(socket_, bytes.data(), bytes.size(), without_waiting, plain(address), sizeof address);
}

void WifiPort::send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) {
    NetworkAddress to = all_;
    to.port = port;
    send(to, bytes);
}

std::optional<engine::NetworkPort::Received> WifiPort::receive(std::span<std::uint8_t> into) {
    sockaddr_in from{};
    socklen_t size = sizeof from;
    const int count = static_cast<int>(sceNetInetRecvfrom(socket_, into.data(), into.size(), without_waiting, reinterpret_cast<sockaddr*>(&from), &size));
    if (count < 0) return std::nullopt;
    engine::NetworkPort::Received received{.size = std::min(static_cast<std::size_t>(count), into.size()), .from = {.machine = {}, .port = turned(from.sin_port)}};
    std::memcpy(received.from.machine.data(), &from.sin_addr, sizeof from.sin_addr);
    return received;
}

std::optional<NetworkAddress> WifiPort::router() const {
    const auto router = told(PSP_NET_APCTL_INFO_GATEWAY);
    return router ? std::optional(NetworkAddress{.machine = *router, .port = 0}) : std::nullopt;
}

std::string WifiPort::own_address() const {
    const auto own = told(PSP_NET_APCTL_INFO_IP);
    return own ? engine::network::write_address({.machine = *own, .port = 0}) : std::string{};
}

}  // namespace platforms::psp
