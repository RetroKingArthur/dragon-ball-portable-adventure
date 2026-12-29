#pragma once
// The second way to ask a router: UPnP, which more of them know, with web pages instead of small packets. It takes a second or two, so a thread does it.
#include "Backends/Network/Sockets/SystemSockets.hpp"
#include "Engine/Interfaces/Network.hpp"

#include <atomic>
#include <string>
#include <thread>

namespace platforms::sockets {

class UpnpRouter final : public engine::RouterHelp {
public:
    UpnpRouter(in_addr router, std::uint16_t port);
    ~UpnpRouter() override;  // takes the way back, which can take a moment

    State state() const override { return state_; }
    engine::NetworkAddress place() const override { return place_; }

private:
    void run();
    bool find();
    bool read_description(std::string_view location);
    bool open_way();
    bool read_place();
    // One order to the router; its answer, empty when it did not do it
    std::string order(const std::string& name, const std::string& details);
    // Sends it and takes everything until the router closes. Empty: no answer in time
    std::string talk(const std::string& request);
    bool wait_for(Socket socket, bool to_write, int milliseconds) const;

    SocketsInUse in_use_;
    in_addr router_;
    std::uint16_t port_;            // of the game
    std::uint16_t web_port_ = 0;    // of the router
    std::string path_, service_;    // where it takes orders, and as what
    std::string own_address_;       // that it sees
    engine::NetworkAddress place_;  // written before `state_`
    std::atomic<State> state_ = State::asks;
    std::atomic<bool> given_up_ = false;
    std::thread thread_;
};

}  // namespace platforms::sockets
