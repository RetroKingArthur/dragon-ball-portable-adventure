#pragma once
// Reads numbers out of a file, one after the other. Behind the end it throws.
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string_view>

namespace engine {

class ByteReader {
public:
    explicit ByteReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    bool at_end() const { return at_ == bytes_.size(); }
    std::uint8_t peek() const { return look(1)[0]; }
    std::uint8_t byte() { return take(1)[0]; }
    std::uint32_t low_first(int size) {
        std::uint32_t value = 0;
        for (int i = 0; i < size; ++i) value |= static_cast<std::uint32_t>(byte()) << 8 * i;
        return value;
    }
    std::uint32_t high_first(int size) {
        std::uint32_t value = 0;
        for (int i = 0; i < size; ++i) value = value << 8 | byte();
        return value;
    }
    std::span<const std::uint8_t> take(std::size_t size) {
        const auto result = look(size);
        at_ += size;
        return result;
    }
    std::string_view letters(std::size_t size) {
        const auto bytes = take(size);
        return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
    }

private:
    std::span<const std::uint8_t> look(std::size_t size) const {
        if (size > bytes_.size() - at_) throw std::runtime_error("the file is too short");
        return bytes_.subspan(at_, size);
    }

    std::span<const std::uint8_t> bytes_;
    std::size_t at_ = 0;
};

}  // namespace engine
