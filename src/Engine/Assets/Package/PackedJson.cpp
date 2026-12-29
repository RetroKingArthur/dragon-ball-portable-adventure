#include "Engine/Assets/Package/PackedJson.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace engine {

std::size_t PackedJson::Names::number_of(const std::string& name) {
    const auto found = std::find(list.begin(), list.end(), name);
    const auto number = static_cast<std::size_t>(found - list.begin());
    if (found == list.end()) list.push_back(name);
    return number;
}

// Seven bits in each byte, the lowest first; the highest bit says that more follow
void PackedJson::add_number(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    for (; value >= 0x80; value >>= 7) bytes.push_back(static_cast<std::uint8_t>(value | 0x80));
    bytes.push_back(static_cast<std::uint8_t>(value));
}

// Small also when negative
void PackedJson::add_whole(std::vector<std::uint8_t>& bytes, int value) { add_number(bytes, static_cast<std::uint32_t>(value) << 1 ^ static_cast<std::uint32_t>(value >> 31)); }

std::uint32_t PackedJson::take_number(ByteReader& bytes) {
    std::uint32_t value = 0;
    for (int shift = 0; shift < 35; shift += 7) {
        const std::uint8_t byte = bytes.byte();
        value |= (byte & 0x7fu) << shift;
        if ((byte & 0x80) == 0) return value;
    }
    throw std::runtime_error("a number in the package is too long");
}

void PackedJson::write(const Json& value, std::vector<std::uint8_t>& bytes, Names& names) {
    const auto letters = [&](const std::string& from) {
        add_number(bytes, static_cast<std::uint32_t>(from.size()));
        bytes.insert(bytes.end(), from.begin(), from.end());
    };
    if (value.empty()) {
        bytes.push_back(nothing);
    } else if (const bool* truth = std::get_if<bool>(&value.value_); truth != nullptr) {
        bytes.push_back(*truth ? yes : no);
    } else if (const int* small = std::get_if<int>(&value.value_); small != nullptr) {
        bytes.push_back(whole);
        add_whole(bytes, *small);
    } else if (const double* number = std::get_if<double>(&value.value_); number != nullptr) {
        constexpr double most = 1 << 30;
        if (*number == std::floor(*number) && std::abs(*number) < most && !(*number == 0 && std::signbit(*number))) {
            bytes.push_back(whole);
            add_whole(bytes, static_cast<int>(*number));
        } else {
            bytes.push_back(fraction);
            const auto* const from = reinterpret_cast<const std::uint8_t*>(number);
            bytes.insert(bytes.end(), from, from + sizeof *number);
        }
    } else if (value.is_text()) {
        bytes.push_back(text);
        letters(value.text());
    } else if (const Json::List* all = std::get_if<Json::List>(&value.value_); all != nullptr) {
        bytes.push_back(list);
        add_number(bytes, static_cast<std::uint32_t>(all->size()));
        for (const Json& entry : *all) write(entry, bytes, names);
    } else {
        bytes.push_back(object);
        add_number(bytes, static_cast<std::uint32_t>(value.members().size()));
        for (const auto& [name, member] : value.members()) {
            add_number(bytes, static_cast<std::uint32_t>(names.number_of(name)));
            write(member, bytes, names);
        }
    }
}

std::vector<std::uint8_t> PackedJson::write(const Json& value) {
    Names names;
    std::vector<std::uint8_t> content;
    write(value, content, names);
    std::vector<std::uint8_t> bytes;
    add_number(bytes, static_cast<std::uint32_t>(names.list.size()));
    for (const std::string& name : names.list) {
        add_number(bytes, static_cast<std::uint32_t>(name.size()));
        bytes.insert(bytes.end(), name.begin(), name.end());
    }
    bytes.insert(bytes.end(), content.begin(), content.end());
    return bytes;
}

Json PackedJson::read(ByteReader& bytes, const std::vector<std::string>& names) {
    Json result;
    switch (bytes.byte()) {
    case nothing: break;
    case no: result.value_ = false; break;
    case yes: result.value_ = true; break;
    case whole: {
        const std::uint32_t value = take_number(bytes);
        result.value_ = static_cast<int>(value >> 1 ^ (0 - (value & 1)));
        break;
    }
    case fraction: {
        double value = 0;
        std::memcpy(&value, bytes.take(sizeof value).data(), sizeof value);
        result.value_ = value;
        break;
    }
    case text: result.value_ = std::string(bytes.letters(take_number(bytes))); break;
    case list: {
        Json::List all(take_number(bytes));
        for (Json& entry : all) entry = read(bytes, names);
        result.value_ = std::move(all);
        break;
    }
    case object: {
        Json::Members all(take_number(bytes));
        for (auto& [name, member] : all) {
            name = names.at(take_number(bytes));
            member = read(bytes, names);
        }
        result.value_ = std::move(all);
        break;
    }
    default: throw std::runtime_error("a value in the package that nobody knows");
    }
    return result;
}

Json PackedJson::read(std::span<const std::uint8_t> from) {
    ByteReader bytes(from);
    std::vector<std::string> names(take_number(bytes));
    for (std::string& name : names) name = bytes.letters(take_number(bytes));
    return read(bytes, names);
}

}  // namespace engine
