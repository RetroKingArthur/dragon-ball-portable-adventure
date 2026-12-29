#pragma once
// The guest while he asks one host for a place.
#include "Engine/Network/Match/Session.hpp"

namespace engine::network {

class Joining {
public:
    using Time = Session::Time;

    Joining(NetworkAddress host, std::uint32_t number, std::string name, Time now) : host_(host), number_(number), name_(std::move(name)), since_(now) {}

    // False when there was no answer for too long
    bool ask(NetworkPort& port, Time now);
    bool is_answer(const NetworkAddress& from, const Header& header) const { return from == host_ && header.guest_number == number_; }
    // The host, from his answer
    std::optional<Session::Other> read_accept(PacketReader& rest) const;

private:
    NetworkAddress host_;
    std::uint32_t number_;
    std::string name_;
    Time since_;
    Time next_question_ = 0;
};

}  // namespace engine::network
