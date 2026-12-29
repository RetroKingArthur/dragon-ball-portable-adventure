#include "Engine/Network/Finding/GameSearch.hpp"

#include "Engine/Network/Finding/PlayerName.hpp"

#include <algorithm>

namespace engine::network {

void GameSearch::ask(NetworkPort& port, std::uint16_t usual_port, Time now) {
    constexpr Time between = 700;
    constexpr Time forgotten = 4000;
    std::erase_if(found_, [&](const Found& one) { return now > one.last_heard + forgotten; });
    if (now < next_question_) return;
    next_question_ = now + between;
    port.send_to_all(usual_port, search_packet(number_).bytes());
}

void GameSearch::take_answer(const NetworkAddress& from, const Header& header, PacketReader& rest, Time now) {
    constexpr std::size_t most = 6;  // so many has the page room for
    if (header.guest_number != number_) return;
    const bool other_version = header.version != version;
    const std::string name = other_version ? "" : clean_name(rest.text(longest_name));
    if (!rest.good()) return;
    auto known = std::ranges::find(found_, from, &Found::address);
    if (known == found_.end()) {
        if (found_.size() == most) return;
        known = found_.insert(found_.end(), Found{.address = from});
    }
    known->name = name;
    known->other_version = other_version;
    known->last_heard = now;
}

}  // namespace engine::network
