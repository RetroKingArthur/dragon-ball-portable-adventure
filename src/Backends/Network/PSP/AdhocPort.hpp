#pragma once
// From one PSP to another, with nothing between them. All who play this game are in one group; there they find each other as in any network.
#include "Backends/Network/PSP/Wireless.hpp"

namespace platforms::psp {

class AdhocPort final : public Wireless {
public:
    explicit AdhocPort(std::uint16_t port) : port_(port) {}
    ~AdhocPort() override;

    const char* open(const std::atomic<bool>& given_up) override;
    bool is_connected() const override;
    void send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) override;
    void send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) override;
    std::optional<engine::NetworkPort::Received> receive(std::span<std::uint8_t> into) override;

private:
    OpenedParts parts_;
    std::uint16_t port_;
    int socket_ = -1;
};

}  // namespace platforms::psp
