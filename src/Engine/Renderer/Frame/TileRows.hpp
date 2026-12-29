#pragma once
// The eight pixels of a tile that lie in one line, read at once.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <bit>
#include <cstring>
#include <memory>

namespace renderers::quick {

inline std::uint32_t four_bytes(const std::uint8_t* from) {
    std::uint32_t word = 0;
    std::memcpy(&word, std::assume_aligned<4>(from), sizeof word);
    if constexpr (std::endian::native == std::endian::big) word = word >> 24 | (word >> 8 & 0xff00) | (word << 8 & 0xff0000) | word << 24;
    return word;
}

template <TileDepth depth>
class TileRow;

template <>
class TileRow<TileDepth::sixteen_colours> {
public:
    static constexpr std::size_t size = 4;
    static constexpr std::size_t tile_size = 32;

    TileRow(std::span<const std::uint8_t> tiles, std::size_t at) : pixels_(at + size <= tiles.size() ? four_bytes(tiles.data() + at) : 0) {}
    bool empty() const { return pixels_ == 0; }

    // put(x, pixel) for each of the eight that is not empty, x from the left of what is seen
    template <class Put>
    [[gnu::always_inline]] void for_all(bool mirrored, Put put) const {
        const std::uint32_t p = pixels_;
        const auto one = [&](int x, unsigned pixel) {
            if (pixel != 0) put(x, pixel);
        };
        if (!mirrored) {
            one(0, p & 15), one(1, p >> 4 & 15), one(2, p >> 8 & 15), one(3, p >> 12 & 15);
            one(4, p >> 16 & 15), one(5, p >> 20 & 15), one(6, p >> 24 & 15), one(7, p >> 28);
        } else {
            one(7, p & 15), one(6, p >> 4 & 15), one(5, p >> 8 & 15), one(4, p >> 12 & 15);
            one(3, p >> 16 & 15), one(2, p >> 20 & 15), one(1, p >> 24 & 15), one(0, p >> 28);
        }
    }
    template <class Put>
    void for_some(bool mirrored, int from, int to, Put put) const {
        for_each(mirrored, from, to, [&](int x, unsigned pixel) {
            if (pixel != 0) put(x, pixel);
        });
    }
    // Also those that are empty
    template <class Put>
    void for_each(bool mirrored, int from, int to, Put put) const {
        for (int x = from; x < to; ++x) put(x, static_cast<unsigned>(pixels_ >> (mirrored ? 7 - x : x) * 4 & 15));
    }

private:
    std::uint32_t pixels_;
};

template <>
class TileRow<TileDepth::all_colours> {
public:
    static constexpr std::size_t size = 8;
    static constexpr std::size_t tile_size = 64;

    TileRow(std::span<const std::uint8_t> tiles, std::size_t at) : pixels_(at + size <= tiles.size() ? tiles.data() + at : nothing) {}
    bool empty() const { return (four_bytes(pixels_) | four_bytes(pixels_ + 4)) == 0; }

    template <class Put>
    [[gnu::always_inline]] void for_all(bool mirrored, Put put) const {
        const auto half = [&](std::uint32_t p, int x0, int x1, int x2, int x3) {
            if (p == 0) return;
            if ((p & 255) != 0) put(x0, p & 255);
            if ((p >> 8 & 255) != 0) put(x1, p >> 8 & 255);
            if ((p >> 16 & 255) != 0) put(x2, p >> 16 & 255);
            if (p >> 24 != 0) put(x3, p >> 24);
        };
        const std::uint32_t left = four_bytes(pixels_);
        const std::uint32_t right = four_bytes(pixels_ + 4);
        if (!mirrored)
            half(left, 0, 1, 2, 3), half(right, 4, 5, 6, 7);
        else
            half(left, 7, 6, 5, 4), half(right, 3, 2, 1, 0);
    }
    template <class Put>
    void for_some(bool mirrored, int from, int to, Put put) const {
        for_each(mirrored, from, to, [&](int x, unsigned pixel) {
            if (pixel != 0) put(x, pixel);
        });
    }
    // Also those that are empty
    template <class Put>
    void for_each(bool mirrored, int from, int to, Put put) const {
        for (int x = from; x < to; ++x) put(x, static_cast<unsigned>(pixels_[mirrored ? 7 - x : x]));
    }

private:
    alignas(4) static constexpr std::uint8_t nothing[8]{};
    const std::uint8_t* pixels_;
};

}  // namespace renderers::quick
