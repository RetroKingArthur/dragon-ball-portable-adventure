#pragma once
// One of the two ways in which the PSP uses its wireless network.
#include "Backends/Network/PSP/OpenedParts.hpp"
#include "Engine/Interfaces/Network.hpp"

#include <atomic>

namespace platforms::psp {

// It closes everything that it has opened when it goes
class Wireless {
public:
    Wireless() = default;
    Wireless(const Wireless&) = delete;
    Wireless& operator=(const Wireless&) = delete;
    virtual ~Wireless() = default;

    // Takes seconds and runs in a thread of its own; ends soon after `given_up`. Why it did not work; nullptr: it did
    virtual const char* open(const std::atomic<bool>& given_up) = 0;

    // All of these only after that
    virtual bool is_connected() const = 0;
    virtual void send(const engine::NetworkAddress& to, std::span<const std::uint8_t> bytes) = 0;
    virtual void send_to_all(std::uint16_t port, std::span<const std::uint8_t> bytes) = 0;
    virtual std::optional<engine::NetworkPort::Received> receive(std::span<std::uint8_t> into) = 0;
    virtual std::string own_address() const { return {}; }
    virtual std::optional<engine::NetworkAddress> router() const { return std::nullopt; }
};

void wait_a_tenth();

// Asks again and again, ten times a second. False: not in time, or given up
template <typename Question>
bool wait_until(Question is_so, int tenths, const std::atomic<bool>& given_up) {
    for (int i = 0; i < tenths && !given_up; ++i) {
        if (is_so()) return true;
        wait_a_tenth();
    }
    return false;
}

// What both ways begin with
bool open_network_parts(OpenedParts& parts);

}  // namespace platforms::psp
