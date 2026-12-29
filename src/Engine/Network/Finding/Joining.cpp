#include "Engine/Network/Finding/Joining.hpp"

#include "Engine/Network/Finding/PlayerName.hpp"

namespace engine::network {

bool Joining::ask(NetworkPort& port, Time now) {
    constexpr Time between = 250;
    constexpr Time longest = 8000;
    if (now > since_ + longest) return false;
    if (now < next_question_) return true;
    next_question_ = now + between;
    port.send(host_, join_packet(number_, name_).bytes());
    return true;
}

std::optional<Session::Other> Joining::read_accept(PacketReader& rest) const {
    const std::uint32_t host_number = rest.word();
    const std::string name = clean_name(rest.text(longest_name));
    if (!rest.good()) return std::nullopt;
    return Session::Other{.address = host_, .name = name, .guest_number = number_, .host_number = host_number};
}

}  // namespace engine::network
