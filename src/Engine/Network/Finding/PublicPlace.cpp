#include "Engine/Network/Finding/PublicPlace.hpp"

#include "Engine/Network/Packets/Packet.hpp"

namespace engine::network {
namespace {

constexpr std::uint16_t port_of_routers = 5351;
constexpr std::uint8_t version = 0, ask_address = 0, ask_way = 1, answers = 128;
constexpr std::uint32_t an_hour = 3600;

// Behind a second router, or one of the provider that many customers share, nobody can come through
bool is_public(const std::array<std::uint8_t, 6>& ip) {
    const bool is_at_home = ip[0] == 10 || (ip[0] == 172 && ip[1] >= 16 && ip[1] < 32) || (ip[0] == 192 && ip[1] == 168);
    const bool is_shared = ip[0] == 100 && ip[1] >= 64 && ip[1] < 128;
    const bool is_nobody = ip[0] == 0 || ip[0] == 127 || ip[0] >= 224 || (ip[0] == 169 && ip[1] == 254);
    return !is_at_home && !is_shared && !is_nobody;
}

}  // namespace

void PublicPlace::ask(NetworkPort& port, std::uint32_t seconds) const {
    if (!router_) return;
    PacketWriter address;
    address.byte(version);
    address.byte(ask_address);
    if (seconds != 0) port.send(*router_, address.bytes());
    PacketWriter way;
    way.byte(version);
    way.byte(ask_way);
    way.half(0);
    way.half(port_);
    way.half(seconds != 0 ? port_ : std::uint16_t{0});  // the same number outside, if it is free
    way.word(seconds);
    port.send(*router_, way.bytes());
}

void PublicPlace::step(NetworkPort& port, Time now) {
    if (helper_) return look_at_helper();
    if (state_ == State::none || now < next_question_) return;
    constexpr Time first_wait = 250;  // twice as long each time
    constexpr int most = 4;
    if (!router_) {
        router_ = port.router();
        if (router_) router_->port = port_of_routers;
    }
    if (state_ == State::asks && (!router_ || questions_ == most)) return ask_otherwise(port);
    ask(port, an_hour);
    next_question_ = now + (first_wait << std::min(questions_, most));
    if (questions_ < most) ++questions_;
}

bool PublicPlace::take(NetworkPort& port, const NetworkAddress& from, std::span<const std::uint8_t> packet, Time now) {
    if (!router_ || from != *router_) return false;
    PacketReader answer(packet);
    const std::uint8_t its_version = answer.byte();
    const std::uint8_t kind = answer.byte();
    const std::uint16_t result = answer.half();
    answer.word();  // since when the router runs
    if (helper_ || state_ == State::none || !answer.good() || its_version != version) return true;
    if (result != 0) {
        if (state_ == State::asks) ask_otherwise(port);
        return true;
    }
    if (kind == answers + ask_address) {
        std::array<std::uint8_t, 6> ip{};
        for (std::size_t i = 0; i < 4; ++i) ip[i] = answer.byte();
        if (!answer.good()) return true;
        if (!is_public(ip)) {
            close(port);
            return true;
        }
        address_.machine = ip;
        knows_address_ = true;
    } else if (kind == answers + ask_way) {
        const std::uint16_t inside = answer.half(), outside = answer.half();
        const std::uint32_t seconds = answer.word();
        if (!answer.good() || inside != port_ || outside == 0 || seconds == 0) return true;
        address_.port = outside;
        questions_ = 0;
        next_question_ = now + static_cast<Time>(std::min(seconds, an_hour)) * 500;  // after half of it
    }
    if (knows_address_ && address_.port != 0) state_ = State::open;
    return true;
}

void PublicPlace::ask_otherwise(NetworkPort& port) {
    ask(port, 0);  // it may have let somebody through without saying so
    helper_ = network_.ask_router(port_);
    if (!helper_) state_ = State::none;
}

void PublicPlace::look_at_helper() {
    switch (helper_->state()) {
    case RouterHelp::State::asks: return;
    case RouterHelp::State::open:
        address_ = helper_->place();
        if (is_public(address_.machine)) {
            state_ = State::open;
            return;
        }
        break;
    case RouterHelp::State::refused: break;
    }
    helper_.reset();
    state_ = State::none;
}

void PublicPlace::close(NetworkPort& port) {
    if (!helper_ && state_ != State::none) ask(port, 0);
    helper_.reset();
    state_ = State::none;
}

}  // namespace engine::network
