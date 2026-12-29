#pragma once
// The host while he waits: answers those who look for games, and gives a place to whoever asks for one.
#include "Engine/Network/Match/Session.hpp"

namespace engine::network {

class OpenGame {
public:
    using Time = Session::Time;

    OpenGame(Network& network, std::string name) : network_(network), name_(std::move(name)) {}

    void answer_search(NetworkPort& port, const NetworkAddress& from, const Header& header, std::size_t size) const;
    void answer_join(NetworkPort& port, const NetworkAddress& from, const Header& header, PacketReader& rest, Time now);
    // The guest who has shown with his first packet of a session that the answer has reached him: a wrong sender gets no answer and cannot do that
    std::optional<Session::Other> guest_with(const NetworkAddress& from, std::uint32_t guest_number, std::uint32_t host_number, Time now) const;

private:
    struct Asked {
        Session::Other guest;
        Time until = 0;  // his place is kept
    };

    Network& network_;
    std::string name_;
    std::array<Asked, 4> asked_{};
};

// For whoever asks while nobody else can come, or has another version
void refuse(NetworkPort& port, const NetworkAddress& to, const Header& header, std::size_t size, Refusal why);

}  // namespace engine::network
