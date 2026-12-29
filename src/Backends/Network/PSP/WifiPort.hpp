#pragma once
// Through a router, with one of the connections that are saved in the settings of the PSP. Then it can reach computers too.
#include "Backends/Network/PSP/Wireless.hpp"

namespace platforms::psp {

class WifiPort final : public Wireless {
public:
    // `connection`: its number in the settings of the PSP. `port`: 0: any that is free
    WifiPort(int connection, std::uint16_t port) : connection_(connection), port_(port) {}
    ~WifiPort() override;

    const char* open(const std::atomic<bool>& given_up) override;
    bool is_connected() const override;
    void send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) override;
    void send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) override;
    std::optional<engine::NetworkPort::Received> receive(std::span<std::uint8_t> into) override;
    std::string own_address() const override;
    std::optional<engine::NetworkAddress> router() const override;

private:
    const char* open_socket();
    void find_address_for_all();

    OpenedParts parts_;
    int connection_;
    std::uint16_t port_;
    int socket_ = -1;
    engine::NetworkAddress all_;  // everybody in this network
};

}  // namespace platforms::psp
