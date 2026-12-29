#pragma once
// Looks for open games on the same network, or beside this machine without one.
#include "Engine/Network/Match/Session.hpp"

#include <vector>

namespace engine::network {

class GameSearch {
public:
    using Time = Session::Time;
    struct Found {
        NetworkAddress address;
        std::string name;
        bool other_version = false;
        Time last_heard = 0;
    };

    explicit GameSearch(std::uint32_t number) : number_(number) {}

    void ask(NetworkPort& port, std::uint16_t usual_port, Time now);
    void take_answer(const NetworkAddress& from, const Header& header, PacketReader& rest, Time now);
    // In the order in which they were found
    const std::vector<Found>& found() const { return found_; }

private:
    std::uint32_t number_;  // of the questions; answers to others do not count
    Time next_question_ = 0;
    std::vector<Found> found_;
};

}  // namespace engine::network
