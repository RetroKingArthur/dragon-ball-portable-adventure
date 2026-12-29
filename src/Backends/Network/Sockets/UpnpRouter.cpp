#include "Backends/Network/Sockets/UpnpRouter.hpp"

#include "Engine/Network/Finding/AddressText.hpp"

#ifndef _WIN32
#include <sys/select.h>
#endif

#include <array>
#include <charconv>
#include <chrono>
#include <cstring>
#include <system_error>

namespace platforms::sockets {
namespace {

using Clock = std::chrono::steady_clock;

const sockaddr* plain(const sockaddr_in& address) { return reinterpret_cast<const sockaddr*>(&address); }
sockaddr* plain(sockaddr_in& address) { return reinterpret_cast<sockaddr*>(&address); }

sockaddr_in at(in_addr machine, std::uint16_t port) {
    sockaddr_in result{};
    result.sin_family = AF_INET;
    result.sin_port = htons(port);
    result.sin_addr = machine;
    return result;
}

std::string written(in_addr address) {
    engine::NetworkAddress result;
    std::memcpy(result.machine.data(), &address, sizeof address);
    return engine::network::write_address(result);
}

// What stands between the two, from `from` on
std::string_view between(std::string_view text, std::string_view before, std::string_view after, std::size_t from = 0) {
    const std::size_t begin = text.find(before, from);
    if (begin == std::string_view::npos) return {};
    const std::size_t end = text.find(after, begin + before.size());
    return end == std::string_view::npos ? std::string_view{} : text.substr(begin + before.size(), end - begin - before.size());
}

// It goes into a request as it is
bool is_plain(std::string_view text) {
    for (const char letter : text)
        if (letter <= ' ' || letter > '~' || letter == '"' || letter == '<' || letter == '>') return false;
    return !text.empty();
}

// The router closes this again with the time, should the program break off
constexpr int an_hour = 3600;

}  // namespace

UpnpRouter::UpnpRouter(in_addr router, std::uint16_t port) : router_(router), port_(port) {
    try {
        thread_ = std::thread([this] { run(); });
    } catch (const std::system_error&) {
        state_ = State::refused;
    }
}

UpnpRouter::~UpnpRouter() {
    given_up_ = true;
    if (thread_.joinable()) thread_.join();
}

void UpnpRouter::run() {
    const bool found = find();
    const bool is_open = found && !given_up_ && open_way();
    state_ = is_open && read_place() ? State::open : State::refused;
    if (!is_open) return;
    for (auto again = Clock::now() + std::chrono::seconds(an_hour / 2); !given_up_; std::this_thread::sleep_for(std::chrono::milliseconds(20))) {
        if (Clock::now() < again) continue;
        open_way();
        again = Clock::now() + std::chrono::seconds(an_hour / 2);
    }
    order("DeletePortMapping", "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(port_) + "</NewExternalPort><NewProtocol>UDP</NewProtocol>");
}

bool UpnpRouter::wait_for(Socket socket, bool to_write, int milliseconds) const {
    fd_set sockets;
    FD_ZERO(&sockets);
    FD_SET(socket, &sockets);
    timeval time{};
    time.tv_sec = milliseconds / 1000;
    time.tv_usec = milliseconds % 1000 * 1000;
    return select(static_cast<int>(socket) + 1, to_write ? nullptr : &sockets, to_write ? &sockets : nullptr, nullptr, &time) > 0;
}

// Calls for routers and listens only to the one that this computer uses
bool UpnpRouter::find() {
    const Socket socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket == no_socket) return false;
    never_wait(socket);
    in_addr all{};
    all.s_addr = htonl(0xeffffffa);  // 239.255.255.250
    const sockaddr_in everybody = at(all, 1900);
    std::string location;
    constexpr int calls = 2;
    for (int call = 0; call < calls && location.empty() && !given_up_; ++call) {
        for (const char* what : {"device:InternetGatewayDevice:1", "device:InternetGatewayDevice:2"}) {
            const std::string text = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: urn:schemas-upnp-org:" + std::string(what) + "\r\n\r\n";
            ::sendto(socket, text.data(), static_cast<Size>(text.size()), 0, plain(everybody), sizeof everybody);
        }
        for (const auto end = Clock::now() + std::chrono::milliseconds(1500); location.empty() && Clock::now() < end && !given_up_;) {
            if (!wait_for(socket, false, 50)) continue;
            std::array<char, 2048> answer{};
            sockaddr_in from{};
            socklen_t size = sizeof from;
            const auto count = ::recvfrom(socket, answer.data(), static_cast<Size>(answer.size()), 0, plain(from), &size);
            if (count <= 0 || from.sin_addr.s_addr != router_.s_addr) continue;
            const std::string_view text(answer.data(), static_cast<std::size_t>(count));
            for (const char* name : {"LOCATION:", "Location:", "location:"})
                if (location.empty()) location = between(text, name, "\r\n");
        }
    }
    close_socket(socket);
    return !location.empty() && read_description(location);
}

// http://ADDRESS:PORT/PATH, and never another machine than the router
bool UpnpRouter::read_description(std::string_view location) {
    while (location.starts_with(' ')) location.remove_prefix(1);
    const std::string begin = "http://" + written(router_);
    if (!location.starts_with(begin)) return false;
    location.remove_prefix(begin.size());
    web_port_ = 80;
    if (location.starts_with(':')) {
        location.remove_prefix(1);
        const auto [end, error] = std::from_chars(location.data(), location.data() + location.size(), web_port_);
        if (error != std::errc{} || web_port_ == 0) return false;
        location.remove_prefix(static_cast<std::size_t>(end - location.data()));
    }
    const std::string page = location.empty() ? "/" : std::string(location);
    if (!is_plain(page) || page.front() != '/') return false;
    const std::string text = talk("GET " + page + " HTTP/1.1\r\nHost: " + written(router_) + ':' + std::to_string(web_port_) + "\r\nConnection: close\r\n\r\n");
    for (const char* kind : {"urn:schemas-upnp-org:service:WANIPConnection:", "urn:schemas-upnp-org:service:WANPPPConnection:"}) {
        const std::size_t place = text.find(kind);
        if (place == std::string::npos) continue;
        service_ = kind + std::string(between(text, kind, "<", place));
        std::string_view path = between(text, "<controlURL>", "</controlURL>", place);
        if (path.starts_with("http://")) {
            path.remove_prefix(7);
            const std::size_t slash = path.find('/');
            path = slash == std::string_view::npos ? std::string_view{} : path.substr(slash);
        }
        path_ = path.starts_with('/') ? std::string(path) : '/' + std::string(path);
        if (is_plain(service_) && is_plain(path_)) return true;
    }
    return false;
}

bool UpnpRouter::open_way() {
    const std::string port = std::to_string(port_);
    // Some know only ways without an end; those are taken back when the game closes
    for (const int seconds : {an_hour, 0}) {
        const std::string details = "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + port + "</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>" + port + "</NewInternalPort><NewInternalClient>" + own_address_ +
                                    "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>Dragon Ball</NewPortMappingDescription><NewLeaseDuration>" + std::to_string(seconds) + "</NewLeaseDuration>";
        if (!order("AddPortMapping", details).empty()) return true;
    }
    return false;
}

bool UpnpRouter::read_place() {
    const std::string answer = order("GetExternalIPAddress", "");
    const auto place = engine::network::read_address(between(answer, "<NewExternalIPAddress>", "</NewExternalIPAddress>"), port_);
    if (place) place_ = *place;
    return place.has_value();
}

std::string UpnpRouter::order(const std::string& name, const std::string& details) {
    const std::string body = "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + name + " xmlns:u=\"" + service_ + "\">" +
                             details + "</u:" + name + "></s:Body></s:Envelope>\r\n";
    std::string answer = talk("POST " + path_ + " HTTP/1.1\r\nHost: " + written(router_) + ':' + std::to_string(web_port_) + "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + service_ + '#' + name +
                              "\"\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
    const bool is_done = answer.starts_with("HTTP/1.1 200") || answer.starts_with("HTTP/1.0 200");
    return is_done ? answer : std::string{};
}

std::string UpnpRouter::talk(const std::string& request) {
    constexpr std::size_t longest = 128 * 1024;
    constexpr int patience = 1500;
    const Socket socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket == no_socket) return {};
    never_wait(socket);
    never_signal(socket);
    const sockaddr_in router = at(router_, web_port_);
    ::connect(socket, plain(router), sizeof router);
    std::string answer;
    sockaddr_in own{};
    socklen_t size = sizeof own;
    // The request is short and fits into what the system sends at once
    if (wait_for(socket, true, patience) && ::getsockname(socket, plain(own), &size) == 0 &&
        ::send(socket, request.data(), static_cast<Size>(request.size()), send_flags) == static_cast<decltype(::send(socket, nullptr, 0, 0))>(request.size())) {
        own_address_ = written(own.sin_addr);
        std::array<char, 4096> part{};
        while (answer.size() < longest && wait_for(socket, false, patience)) {
            const auto count = ::recv(socket, part.data(), static_cast<Size>(part.size()), 0);
            if (count <= 0) break;
            answer.append(part.data(), static_cast<std::size_t>(count));
        }
    }
    close_socket(socket);
    return answer;
}

}  // namespace platforms::sockets
