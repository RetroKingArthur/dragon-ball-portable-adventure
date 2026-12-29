#include "Backends/Network/Sockets/SystemSockets.hpp"

#ifdef _WIN32
#include <iphlpapi.h>
#else
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <unistd.h>

#include <cerrno>
#endif
#ifdef __APPLE__
#include <net/route.h>
#include <sys/sysctl.h>
#endif

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <string>

namespace platforms::sockets {

#ifdef _WIN32

SocketsInUse::SocketsInUse() {
    WSADATA about{};
    WSAStartup(MAKEWORD(2, 2), &about);
}

SocketsInUse::~SocketsInUse() { WSACleanup(); }

void close_socket(Socket socket) { closesocket(socket); }

bool never_wait(Socket socket) {
    u_long on = 1;
    return ioctlsocket(socket, FIONBIO, &on) == 0;
}

void never_signal(Socket) {}

bool nothing_there() { return WSAGetLastError() == WSAEWOULDBLOCK; }
bool port_is_taken() { return WSAGetLastError() == WSAEADDRINUSE; }

std::vector<in_addr> addresses_for_all() {
    std::vector<in_addr> addresses;
    const Socket socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket == no_socket) return addresses;
    std::array<INTERFACE_INFO, 32> all{};
    DWORD size = 0;
    if (WSAIoctl(socket, SIO_GET_INTERFACE_LIST, nullptr, 0, all.data(), static_cast<DWORD>(sizeof all), &size, nullptr, nullptr) == 0)
        for (std::size_t i = 0; i < size / sizeof(INTERFACE_INFO); ++i) {
            const INTERFACE_INFO& one = all[i];
            if ((one.iiFlags & IFF_UP) == 0 || (one.iiFlags & IFF_LOOPBACK) != 0 || (one.iiFlags & IFF_BROADCAST) == 0) continue;
            in_addr address{};
            address.s_addr = one.iiAddress.AddressIn.sin_addr.s_addr | ~one.iiNetmask.AddressIn.sin_addr.s_addr;
            addresses.push_back(address);
        }
    close_socket(socket);
    return addresses;
}

std::optional<in_addr> router_address() {
    MIB_IPFORWARDROW way{};
    if (GetBestRoute(0, 0, &way) != NO_ERROR || way.dwForwardNextHop == 0) return std::nullopt;
    in_addr router{};
    router.s_addr = way.dwForwardNextHop;
    return router;
}

#else

SocketsInUse::SocketsInUse() = default;
SocketsInUse::~SocketsInUse() = default;

void close_socket(Socket socket) { close(socket); }

bool never_wait(Socket socket) {
    const int flags = fcntl(socket, F_GETFL);
    return flags >= 0 && fcntl(socket, F_SETFL, flags | O_NONBLOCK) == 0;
}

void never_signal([[maybe_unused]] Socket socket) {
#ifdef SO_NOSIGPIPE
    const int on = 1;
    setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
}

bool nothing_there() { return errno == EAGAIN || errno == EWOULDBLOCK; }
bool port_is_taken() { return errno == EADDRINUSE; }

std::vector<in_addr> addresses_for_all() {
    std::vector<in_addr> addresses;
    ifaddrs* all = nullptr;
    if (getifaddrs(&all) != 0) return addresses;
    for (const ifaddrs* one = all; one != nullptr; one = one->ifa_next) {
        const bool is_usable = one->ifa_addr != nullptr && one->ifa_netmask != nullptr && one->ifa_addr->sa_family == AF_INET && (one->ifa_flags & IFF_UP) != 0 &&
                               (one->ifa_flags & IFF_LOOPBACK) == 0 && (one->ifa_flags & IFF_BROADCAST) != 0;
        if (!is_usable) continue;
        const auto part = [](const sockaddr* from) { return reinterpret_cast<const sockaddr_in*>(from)->sin_addr.s_addr; };
        in_addr address{};
        address.s_addr = part(one->ifa_addr) | ~part(one->ifa_netmask);
        addresses.push_back(address);
    }
    freeifaddrs(all);
    return addresses;
}

#ifdef __APPLE__

// The list of all ways that go through a router; the one for everything has the address 0
std::optional<in_addr> router_address() {
    std::array<int, 6> what{CTL_NET, PF_ROUTE, 0, AF_INET, NET_RT_FLAGS, RTF_GATEWAY};
    std::size_t size = 0;
    if (sysctl(what.data(), what.size(), nullptr, &size, nullptr, 0) != 0) return std::nullopt;
    std::vector<char> list(size);
    if (sysctl(what.data(), what.size(), list.data(), &size, nullptr, 0) != 0) return std::nullopt;
    for (std::size_t place = 0; place + sizeof(rt_msghdr) <= size;) {
        rt_msghdr way{};
        std::memcpy(&way, list.data() + place, sizeof way);
        if (way.rtm_msglen == 0 || place + way.rtm_msglen > size) break;
        constexpr int both = RTA_DST | RTA_GATEWAY;
        const std::size_t first = place + sizeof way;
        place += way.rtm_msglen;
        // An address that is 0 is cut short, but takes at least four bytes
        const std::size_t length = static_cast<std::uint8_t>(list[first]);
        const std::size_t second = first + (length == 0 ? 4 : (length + 3) / 4 * 4);
        if ((way.rtm_addrs & both) != both || (way.rtm_flags & RTF_IFSCOPE) != 0 || second + sizeof(sockaddr_in) > place) continue;
        sockaddr_in target{}, router{};
        std::memcpy(&target, list.data() + first, std::min(length, sizeof target));
        std::memcpy(&router, list.data() + second, sizeof router);
        if (target.sin_addr.s_addr == 0 && router.sin_family == AF_INET) return router.sin_addr;
    }
    return std::nullopt;
}

#else

// The table of Linux: a line for each way, the addresses in hexadecimal digits
std::optional<in_addr> router_address() {
    std::ifstream table("/proc/net/route");
    std::string line;
    std::getline(table, line);
    std::string name;
    std::uint32_t target = 0, router = 0;
    while (table >> name >> std::hex >> target >> router && std::getline(table, line))
        if (target == 0 && router != 0) {
            in_addr address{};
            address.s_addr = router;
            return address;
        }
    return std::nullopt;
}

#endif

#endif

}  // namespace platforms::sockets
