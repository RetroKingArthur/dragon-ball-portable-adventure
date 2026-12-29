#pragma once
// How the data lies in a package: the same description for writing (Tools/Package/PackWriter.hpp) and for reading, so that both always fit together. Numbers have their lowest byte first.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Assets/Formats/Bytes.hpp"

#include <bit>
#include <cstring>
#include <type_traits>

namespace engine {

static_assert(std::endian::native == std::endian::little);

template <class T>
concept PlainNumber = std::is_arithmetic_v<T> || std::is_enum_v<T>;

class PackReader {
public:
    static constexpr bool reads = true;
    explicit PackReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    template <class... Values>
    void operator()(Values&... values) {
        (one(values), ...);
    }
    void raw(void* to, std::size_t size) {
        const auto from = bytes_.take(size);
        if (size != 0) std::memcpy(to, from.data(), size);
    }
    bool at_end() const { return bytes_.at_end(); }

private:
    template <PlainNumber T>
    void one(T& value) {
        raw(&value, sizeof value);
    }
    void one(std::string& text) { text = bytes_.letters(size()); }
    template <class T>
    void one(std::vector<T>& list) {
        const std::size_t count = size();
        if constexpr (PlainNumber<T>) {
            const auto from = bytes_.take(count * sizeof(T));
            list.resize(count);
            if (count != 0) std::memcpy(list.data(), from.data(), from.size());
        } else {
            list.clear();
            list.reserve(count);
            for (std::size_t i = 0; i < count; ++i) one(list.emplace_back());
        }
    }
    template <class T>
    void one(std::optional<T>& value) {
        bool there = false;
        one(there);
        value.reset();
        if (there) one(value.emplace(T{}));  // without T{} Clang cannot make it with the library of GCC
    }
    template <class Key, class Value>
    void one(std::map<Key, Value>& map) {
        map.clear();
        for (std::size_t left = size(); left != 0; --left) {
            Key key{};
            one(key);
            one(map[key]);
        }
    }
    template <class T>
    void one(T& value) {
        pack(*this, value);
    }
    std::size_t size() { return bytes_.low_first(4); }

    ByteReader bytes_;
};

template <class Pack>
void pack(Pack& go, Picture& picture) {
    go(picture.width, picture.height, picture.tiles, picture.map, picture.colours);
}
template <class Pack>
void pack(Pack& go, ByteTiles& tiles) {
    go(tiles.tiles, tiles.colours);
}
template <class Pack>
void pack(Pack& go, TileCycle& cycle) {
    go(cycle.first, cycle.steps, cycle.pictures);
}
template <class Pack, class Cell>
void pack(Pack& go, Blocks<Cell>& blocks) {
    go(blocks.cells, blocks.stray);
}
template <class Pack>
void pack(Pack& go, FramePiece& piece) {
    go(piece.x, piece.y, piece.shape, piece.size, piece.tile, piece.palette, piece.mirrored, piece.upside_down);
}
template <class Pack>
void pack(Pack& go, Frame& frame) {
    go(frame.width, frame.height, frame.middle_x, frame.middle_y, frame.mirrored, frame.upside_down, frame.pieces);
}
template <class Pack>
void pack(Pack& go, SpriteSheet& sheet) {
    go(sheet.drawings, sheet.frames, sheet.animations);
}

}  // namespace engine
