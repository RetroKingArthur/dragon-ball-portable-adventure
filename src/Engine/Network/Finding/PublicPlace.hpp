#pragma once
// Where a host can be reached from the internet: only his router knows that, and only the router can let others through to him. It is asked in the way that
// many know (NAT-PMP, RFC 6886: two small packets), and where it does not answer to that, in the way of the machine, if it has one (Network::ask_router).
// The router forgets it by itself after an hour, so it is asked again before.
#include "Engine/Interfaces/Network.hpp"

namespace engine::network {

class PublicPlace {
public:
    using Time = std::uint64_t;  // milliseconds
    enum class State : std::uint8_t { asks, open, none };

    PublicPlace(Network& network, std::uint16_t port, Time now) : network_(network), port_(port), next_question_(now) {}

    // Once in each step, with the port of the game
    void step(NetworkPort& port, Time now);
    // Whether this was an answer of the router and nothing for the game
    bool take(NetworkPort& port, const NetworkAddress& from, std::span<const std::uint8_t> packet, Time now);
    // Nobody shall come through any more
    void close(NetworkPort& port);

    State state() const { return state_; }
    const NetworkAddress& address() const { return address_; }  // when it is open

private:
    void ask(NetworkPort& port, std::uint32_t seconds) const;
    void ask_otherwise(NetworkPort& port);
    void look_at_helper();

    Network& network_;
    std::uint16_t port_;
    State state_ = State::asks;
    NetworkAddress address_;
    bool knows_address_ = false;
    std::optional<NetworkAddress> router_;
    int questions_ = 0;    // without an answer
    Time next_question_;
    std::unique_ptr<RouterHelp> helper_;
};

}  // namespace engine::network
