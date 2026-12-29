#pragma once
// The way to another machine: small packets of bytes, which may get lost, come twice or in another order. What is in them is the business of
// Engine/Network. Addresses are text for the player and a few bytes without a meaning for everybody else.
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace engine {

enum class NetworkWay : std::uint8_t {
    ad_hoc,        // from machine to machine, without anything between them
    same_network,  // everybody at the same router; they find each other
    address,       // any machine whose address is known
};

struct NetworkAddress {
    std::array<std::uint8_t, 6> machine{};
    std::uint16_t port = 0;
    bool operator==(const NetworkAddress&) const = default;
};

struct NetworkRequest {
    NetworkWay way = NetworkWay::same_network;
    bool is_host = false;      // others know the number of the port only of him
    std::uint16_t port = 0;
    int connection = 0;        // of Network::connections()
};

// Open from its making to its end. Nothing here waits: every call comes back at once.
class NetworkPort {
public:
    enum class State : std::uint8_t { opens, open, failed };
    struct Received {
        std::size_t size = 0;
        NetworkAddress from;
    };

    NetworkPort() = default;
    NetworkPort(const NetworkPort&) = delete;
    NetworkPort& operator=(const NetworkPort&) = delete;
    virtual ~NetworkPort() = default;

    // Once in each step, while it opens and later: a connection can also break
    virtual State step() = 0;
    // Why it has failed, for the player: capitals, at most 25 letters
    virtual std::string trouble() const = 0;

    // What cannot be sent is lost like any other packet
    virtual void send(const NetworkAddress& to, std::span<const std::uint8_t> bytes) = 0;
    // To everybody who can be reached without an address, at the port with this number
    virtual void send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) = 0;
    // The next packet, cut off where `into` ends
    virtual std::optional<Received> receive(std::span<std::uint8_t> into) = 0;

    // What the other player has to enter. Empty: not known, or there is none
    virtual std::string own_address() const { return {}; }
    // Through which the internet is reached, without a number of a port. Nothing: there is none, or nobody knows
    virtual std::optional<NetworkAddress> router() const { return std::nullopt; }
    virtual std::optional<NetworkAddress> address_of(std::string_view /*text*/, std::uint16_t /*usual_port*/) const { return std::nullopt; }
};

// Somebody who speaks with the router, so that it lets others through to a port here. At its end that is over
class RouterHelp {
public:
    enum class State : std::uint8_t { asks, open, refused };
    RouterHelp() = default;
    RouterHelp(const RouterHelp&) = delete;
    RouterHelp& operator=(const RouterHelp&) = delete;
    virtual ~RouterHelp() = default;
    virtual State state() const = 0;
    virtual NetworkAddress place() const = 0;  // in the internet, when it is open
};

class Network {
public:
    virtual ~Network() = default;
    virtual bool has(NetworkWay way) const = 0;
    // Where the player has to choose how the machine gets into a network: the names of what it knows. Empty: it is in one, or there is nothing to choose
    virtual std::vector<std::string> connections() const { return {}; }
    virtual std::unique_ptr<NetworkPort> open(const NetworkRequest& request) = 0;
    // For routers that do not understand Engine/Network/Finding/PublicPlace. nullptr: this machine knows no other way
    virtual std::unique_ptr<RouterHelp> ask_router(std::uint16_t /*port*/) { return nullptr; }
    // The name that the player has given himself on this machine for others to see. Never one that he has not meant for them; empty: there is none
    virtual std::string player_name() const { return {}; }
    // One that nobody can guess
    virtual std::uint32_t random_number() = 0;
};

}  // namespace engine
