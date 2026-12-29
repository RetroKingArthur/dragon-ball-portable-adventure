#pragma once
// The network of the PSP. Nothing of it is in the memory until a way is opened, nor after it is closed.
#include "Engine/Interfaces/Network.hpp"

namespace platforms::psp {

class Handheld;

class HandheldNetwork final : public engine::Network {
public:
    explicit HandheldNetwork(Handheld& system) : system_(system) {}

    bool has(engine::NetworkWay) const override { return true; }
    std::vector<std::string> connections() const override;  // of the PSP's settings
    std::unique_ptr<engine::NetworkPort> open(const engine::NetworkRequest& request) override;
    std::string player_name() const override;
    std::uint32_t random_number() override;

private:
    Handheld& system_;
    std::uint64_t mixed_ = 0;
};

}  // namespace platforms::psp
