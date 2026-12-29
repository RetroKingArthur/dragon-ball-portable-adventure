#pragma once
// Writes the values of the game as Engine/Assets/Package/Packing.hpp describes them.
#include "Engine/Assets/Package/Packing.hpp"

namespace tools {

using namespace engine;

class PackWriter {
public:
    static constexpr bool reads = false;
    std::vector<std::uint8_t> bytes;

    template <class... Values>
    void operator()(Values&... values) {
        (one(values), ...);
    }
    void raw(const void* from, std::size_t size) {
        const auto* const first = static_cast<const std::uint8_t*>(from);
        bytes.insert(bytes.end(), first, first + size);
    }

private:
    template <PlainNumber T>
    void one(T& value) {
        raw(&value, sizeof value);
    }
    void one(std::string& text) {
        size(text.size());
        raw(text.data(), text.size());
    }
    template <class T>
    void one(std::vector<T>& list) {
        size(list.size());
        if constexpr (PlainNumber<T>)
            raw(list.data(), list.size() * sizeof(T));
        else
            for (T& entry : list) one(entry);
    }
    template <class T>
    void one(std::optional<T>& value) {
        bool there = value.has_value();
        one(there);
        if (there) one(*value);
    }
    template <class Key, class Value>
    void one(std::map<Key, Value>& map) {
        size(map.size());
        for (auto& [key, value] : map) {
            Key copy = key;
            one(copy);
            one(value);
        }
    }
    template <class T>
    void one(T& value) {
        pack(*this, value);
    }
    void size(std::size_t count) {
        auto number = static_cast<std::uint32_t>(count);
        one(number);
    }
};

}  // namespace tools
