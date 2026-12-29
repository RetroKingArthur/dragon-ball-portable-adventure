#pragma once
// A way through the air, opened beside the game: loading the system's parts and finding the network take seconds, and menus and music go on meanwhile.
#include "Backends/Network/PSP/Wireless.hpp"

namespace platforms::psp {

class Handheld;

class HandheldPort final : public engine::NetworkPort {
public:
    HandheldPort(Handheld& system, std::unique_ptr<Wireless> wireless);
    ~HandheldPort() override;  // waits until all is closed

    State step() override;
    std::string trouble() const override { return trouble_ != nullptr ? trouble_ : ""; }
    void send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) override;
    void send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) override;
    std::optional<Received> receive(std::span<std::uint8_t> into) override;
    std::string own_address() const override;
    std::optional<engine::NetworkAddress> router() const override { return is_open() ? wireless_->router() : std::nullopt; }
    std::optional<engine::NetworkAddress> address_of(std::string_view text, std::uint16_t usual_port) const override;

private:
    static int run(unsigned size, void* self);
    void end_thread();
    bool is_open() const { return state_ == State::open; }

    Handheld& system_;
    std::unique_ptr<Wireless> wireless_;
    int thread_ = -1;
    std::atomic<bool> given_up_ = false;
    std::atomic<bool> is_done_ = false;     // the thread has nothing more to do
    const char* answer_ = nullptr;          // of the thread; to be read when it is done
    const char* trouble_ = nullptr;
    State state_ = State::opens;
    int steps_ = 0;
};

}  // namespace platforms::psp
