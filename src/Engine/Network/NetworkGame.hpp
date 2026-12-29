#pragma once
// The whole way of two players to each other: open a game or find one, join, play, leave. The port is only open in between.
#include "Engine/Network/Finding/GameSearch.hpp"
#include "Engine/Network/Finding/Joining.hpp"
#include "Engine/Network/Finding/OpenGame.hpp"
#include "Engine/Network/Finding/PublicPlace.hpp"

#include <memory>

namespace engine::network {

class NetworkGame {
public:
    using Time = Session::Time;
    enum class State : std::uint8_t {
        closed,
        opens,
        waits,     // a host for his guest
        searches,  // a guest, for games or for an address
        joins,
        together,
        ended,     // see ending(); until leave()
    };
    enum class Ending : std::uint8_t { none, other_has_left, silent, not_in_step, no_answer, other_version, full, nobody, no_network };

    // `port`: of a host, the same for everybody
    NetworkGame(Network& network, std::string name, std::uint16_t port) : network_(network), name_(std::move(name)), usual_port_(port) {}
    ~NetworkGame() { leave(); }
    NetworkGame(const NetworkGame&) = delete;
    NetworkGame& operator=(const NetworkGame&) = delete;

    void open(NetworkWay way, bool as_host, int connection);
    void join(std::size_t found);
    void join(const NetworkAddress& address);
    void leave();
    // Once in each step of the program, whatever else happens: what has come, before the game moves, and after it what it has to say. So its buttons lose no time
    void step(Time now);
    void send();

    State state() const { return state_; }
    Ending ending() const { return ending_; }
    const std::string& trouble() const { return trouble_; }  // of the network, for the player
    const std::string& name() const { return name_; }
    std::string own_address() const { return port_ ? port_->own_address() : std::string{}; }
    // Of a host whose address others enter: how they reach him from the internet. nullptr: nobody asks for that
    const PublicPlace* public_place() const { return public_place_ ? &*public_place_ : nullptr; }
    std::optional<NetworkAddress> address_of(std::string_view text) const { return port_ ? port_->address_of(text, usual_port_) : std::nullopt; }
    const std::vector<GameSearch::Found>& found() const;
    // Until waiting for somebody or looking for a game ends by itself; nothing while it does not
    std::optional<int> seconds_left() const;
    Session* session() { return session_ ? &*session_ : nullptr; }  // while together
    const Session* session() const { return session_ ? &*session_ : nullptr; }

private:
    void end(Ending why);
    void forget_all();
    void begin();
    Time patience() const;  // 0: endless
    void receive_all();
    void receive(const NetworkAddress& from, PacketReader packet);
    void receive_as_host(const NetworkAddress& from, const Header& header, PacketReader& rest);
    void receive_as_guest(const NetworkAddress& from, const Header& header, PacketReader& rest);
    void receive_in_session(const NetworkAddress& from, const Header& header, PacketReader& rest);
    void begin_session(bool is_host, Session::Other other);

    Network& network_;
    std::string name_;
    std::uint16_t usual_port_;
    NetworkRequest request_;
    std::unique_ptr<NetworkPort> port_;
    State state_ = State::closed;
    Ending ending_ = Ending::none;
    std::string trouble_;
    Time now_ = 0;
    Time alone_since_ = 0;
    std::optional<OpenGame> open_game_;
    std::optional<PublicPlace> public_place_;  // until the port closes
    std::optional<GameSearch> search_;
    std::optional<Joining> joining_;
    std::optional<Session> session_;
};

}  // namespace engine::network
