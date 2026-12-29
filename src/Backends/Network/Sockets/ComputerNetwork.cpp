#include "Backends/Network/Sockets/ComputerNetwork.hpp"

#include "Backends/Network/Sockets/UpnpRouter.hpp"
#include "Engine/Network/Finding/AddressText.hpp"

#include <algorithm>
#include <cstring>
#include <random>

namespace platforms::sockets {
namespace {

using engine::NetworkAddress;

// Addresses and ports are in the order of the network, the highest byte first
std::uint16_t turned(std::uint16_t port) {
    const std::array<std::uint8_t, 2> bytes{static_cast<std::uint8_t>(port >> 8), static_cast<std::uint8_t>(port)};
    std::uint16_t value = 0;
    std::memcpy(&value, bytes.data(), sizeof value);
    return value;
}

sockaddr_in for_system(const NetworkAddress& address) {
    sockaddr_in result{};
    result.sin_family = AF_INET;
    result.sin_port = turned(address.port);
    std::memcpy(&result.sin_addr, address.machine.data(), sizeof result.sin_addr);
    return result;
}

NetworkAddress from_system(const sockaddr_in& address) {
    NetworkAddress result{.machine = {}, .port = turned(address.sin_port)};
    std::memcpy(result.machine.data(), &address.sin_addr, sizeof address.sin_addr);
    return result;
}

const sockaddr* plain(const sockaddr_in& address) { return reinterpret_cast<const sockaddr*>(&address); }
sockaddr* plain(sockaddr_in& address) { return reinterpret_cast<sockaddr*>(&address); }

}  // namespace

std::unique_ptr<engine::NetworkPort> ComputerNetwork::open(const engine::NetworkRequest& request) {
    return std::make_unique<UdpPort>(request.is_host ? request.port : std::uint16_t{0});
}

std::uint32_t ComputerNetwork::random_number() { return std::random_device{}(); }

std::unique_ptr<engine::RouterHelp> ComputerNetwork::ask_router(std::uint16_t port) {
    const auto router = router_address();
    return router ? std::make_unique<UpnpRouter>(*router, port) : nullptr;
}

UdpPort::UdpPort(std::uint16_t port) { open(port); }

void UdpPort::open(std::uint16_t port) {
    socket_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_ == no_socket) return fail("THE SYSTEM HAS NONE");
    const int on = 1;
    setsockopt(socket_, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&on), sizeof on);
    const sockaddr_in any = for_system({.machine = {}, .port = port});
    if (::bind(socket_, plain(any), sizeof any) != 0) return fail(port_is_taken() ? "THE PORT IS IN USE" : "THE PORT CANNOT BE USED");
    if (!never_wait(socket_)) fail("THE SYSTEM HAS NONE");
}

UdpPort::~UdpPort() {
    if (socket_ != no_socket) close_socket(socket_);
}

void UdpPort::fail(const char* why) {
    trouble_ = why;
    if (socket_ != no_socket) close_socket(socket_);
    socket_ = no_socket;
}

void UdpPort::send(const sockaddr_in& to, std::span<const std::uint8_t> bytes) const {
    if (socket_ != no_socket) ::sendto(socket_, reinterpret_cast<const char*>(bytes.data()), static_cast<Size>(bytes.size()), 0, plain(to), sizeof to);
}

void UdpPort::send(const NetworkAddress& to, std::span<const std::uint8_t> bytes) { send(for_system(to), bytes); }

// The address for everybody goes only through one of several networks, so each gets its own too. A host who hears it twice answers twice, which does no harm
void UdpPort::send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) {
    sockaddr_in to = for_system({.machine = {255, 255, 255, 255}, .port = port});
    send(to, bytes);
    for (const in_addr& address : addresses_for_all()) {
        to.sin_addr = address;
        send(to, bytes);
    }
}

std::optional<engine::NetworkPort::Received> UdpPort::receive(std::span<std::uint8_t> into) {
    if (socket_ == no_socket) return std::nullopt;
    // Some systems tell here that an earlier packet has not arrived. That says nothing about the next one
    constexpr int more_than_enough = 8;
    for (int i = 0; i < more_than_enough; ++i) {
        sockaddr_in from{};
        socklen_t size = sizeof from;
        const auto count = ::recvfrom(socket_, reinterpret_cast<char*>(into.data()), static_cast<Size>(into.size()), 0, plain(from), &size);
        if (count >= 0 && from.sin_family == AF_INET) return Received{static_cast<std::size_t>(count), from_system(from)};
        if (count < 0 && nothing_there()) return std::nullopt;
    }
    return std::nullopt;
}

// Asks the system which of its addresses it would use to reach another network. Nothing is sent for that; the address is one that nobody has
std::string UdpPort::own_address() const {
    const Socket asked = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (asked == no_socket) return {};
    const sockaddr_in far_away = for_system({.machine = {192, 0, 2, 1}, .port = 9});
    sockaddr_in own{};
    socklen_t size = sizeof own;
    const bool is_known = ::connect(asked, plain(far_away), sizeof far_away) == 0 && ::getsockname(asked, plain(own), &size) == 0;
    close_socket(asked);
    return is_known ? engine::network::write_address(from_system(own)) : std::string{};
}

std::optional<NetworkAddress> UdpPort::router() const {
    const auto address = router_address();
    if (!address) return std::nullopt;
    NetworkAddress result;
    std::memcpy(result.machine.data(), &*address, sizeof *address);
    return result;
}

std::optional<NetworkAddress> UdpPort::address_of(std::string_view text, std::uint16_t usual_port) const { return engine::network::read_address(text, usual_port); }

}  // namespace platforms::sockets
