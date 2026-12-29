#include "Engine/Network/Finding/OpenGame.hpp"

#include "Engine/Network/Finding/PlayerName.hpp"

#include <algorithm>

namespace engine::network {

void refuse(NetworkPort& port, const NetworkAddress& to, const Header& header, std::size_t size, Refusal why) {
    if (size >= size_of_question) port.send(to, refuse_packet(header.guest_number, why).bytes());
}

// Also to one with another version: he sees the game in his list, and that it does not fit
void OpenGame::answer_search(NetworkPort& port, const NetworkAddress& from, const Header& header, std::size_t size) const {
    if (size >= size_of_question) port.send(from, here_packet(header.guest_number, name_).bytes());
}

void OpenGame::answer_join(NetworkPort& port, const NetworkAddress& from, const Header& header, PacketReader& rest, Time now) {
    constexpr Time kept = 5000;
    if (rest.size() < size_of_question) return;
    const std::string name = clean_name(rest.text(longest_name));
    // He asks again until the answer reaches him: then it is the same one
    auto place = std::ranges::find_if(asked_, [&](const Asked& one) { return one.until > now && one.guest.address == from && one.guest.guest_number == header.guest_number; });
    if (place == asked_.end()) {
        place = std::ranges::find_if(asked_, [&](const Asked& one) { return one.until <= now; });
        if (place == asked_.end()) return;
        place->guest = {.address = from, .name = name, .guest_number = header.guest_number, .host_number = network_.random_number()};
    }
    place->until = now + kept;
    port.send(from, accept_packet(header.guest_number, place->guest.host_number, name_).bytes());
}

std::optional<Session::Other> OpenGame::guest_with(const NetworkAddress& from, std::uint32_t guest_number, std::uint32_t host_number, Time now) const {
    for (const Asked& one : asked_)
        if (one.until > now && one.guest.address == from && one.guest.guest_number == guest_number && one.guest.host_number == host_number) return one.guest;
    return std::nullopt;
}

}  // namespace engine::network
