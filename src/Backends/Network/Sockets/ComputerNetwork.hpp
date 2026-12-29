#pragma once
// The network of a computer, whose system has brought it into one already.
#include "Backends/Network/Sockets/SystemSockets.hpp"
#include "Engine/Interfaces/Network.hpp"

namespace platforms::sockets {

class ComputerNetwork final : public engine::Network {
public:
    bool has(engine::NetworkWay way) const override { return way != engine::NetworkWay::ad_hoc; }
    std::unique_ptr<engine::NetworkPort> open(const engine::NetworkRequest& request) override;
    std::uint32_t random_number() override;
    std::unique_ptr<engine::RouterHelp> ask_router(std::uint16_t port) override;
};

class UdpPort final : public engine::NetworkPort {
public:
    // `port`: 0: any that is free
    explicit UdpPort(std::uint16_t port);
    ~UdpPort() override;

    State step() override { return socket_ == no_socket ? State::failed : State::open; }
    std::string trouble() const override { return trouble_; }
    void send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) override;
    void send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) override;
    std::optional<Received> receive(std::span<std::uint8_t> into) override;
    std::string own_address() const override;
    std::optional<engine::NetworkAddress> router() const override;
    std::optional<engine::NetworkAddress> address_of(std::string_view text, std::uint16_t usual_port) const override;

private:
    void open(std::uint16_t port);
    void fail(const char* why);
    void send(const sockaddr_in& to, std::span<const std::uint8_t> bytes) const;

    SocketsInUse in_use_;
    Socket socket_ = no_socket;
    std::string trouble_;
};

}  // namespace platforms::sockets
