#pragma once
// The bytes of one packet, the highest byte of a number first on every machine.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace engine::network {

constexpr std::size_t largest_packet = 256;

class PacketWriter {
public:
    void byte(std::uint8_t value) {
        if (size_ == bytes_.size()) throw std::length_error("a packet for the network is too long");
        bytes_[size_++] = value;
    }
    void half(std::uint16_t value) {
        byte(static_cast<std::uint8_t>(value >> 8));
        byte(static_cast<std::uint8_t>(value));
    }
    void word(std::uint32_t value) {
        half(static_cast<std::uint16_t>(value >> 16));
        half(static_cast<std::uint16_t>(value));
    }
    // Always so many bytes
    void text(std::string_view text, std::size_t size) {
        for (std::size_t i = 0; i < size; ++i) byte(i < text.size() ? static_cast<std::uint8_t>(text[i]) : std::uint8_t{0});
    }
    void fill_to(std::size_t size) {
        while (size_ < size) byte(0);
    }
    std::span<const std::uint8_t> bytes() const { return std::span(bytes_).first(size_); }

private:
    std::array<std::uint8_t, largest_packet> bytes_{};
    std::size_t size_ = 0;
};

// Nobody knows who has sent it: whatever is missing reads as 0, and good() tells of it at the end
class PacketReader {
public:
    explicit PacketReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    std::uint8_t byte() {
        if (place_ == bytes_.size()) {
            good_ = false;
            return 0;
        }
        return bytes_[place_++];
    }
    std::uint16_t half() {
        const std::uint8_t high = byte();
        return static_cast<std::uint16_t>(high << 8 | byte());
    }
    std::uint32_t word() {
        const std::uint32_t high = half();
        return high << 16 | half();
    }
    std::string text(std::size_t size) {
        std::string text;
        bool ended = false;
        for (std::size_t i = 0; i < size; ++i) {
            const char letter = static_cast<char>(byte());
            ended |= letter == '\0';
            if (!ended) text += letter;
        }
        return text;
    }
    bool good() const { return good_; }
    std::size_t size() const { return bytes_.size(); }  // of all

private:
    std::span<const std::uint8_t> bytes_;
    std::size_t place_ = 0;
    bool good_ = true;
};

}  // namespace engine::network
