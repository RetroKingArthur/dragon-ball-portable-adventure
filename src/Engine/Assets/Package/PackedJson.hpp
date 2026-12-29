#pragma once
// JSON values as bytes: small, and read without looking at letters. Names of members are kept once.
#include "Engine/Assets/Formats/Bytes.hpp"
#include "Engine/Assets/Formats/Json.hpp"

namespace engine {

class PackedJson {
public:
    static std::vector<std::uint8_t> write(const Json& value);
    static Json read(std::span<const std::uint8_t> bytes);

private:
    enum Kind : std::uint8_t { nothing, no, yes, whole, fraction, text, list, object };

    struct Names {
        std::vector<std::string> list;
        std::size_t number_of(const std::string& name);
    };
    static void add_number(std::vector<std::uint8_t>& bytes, std::uint32_t value);
    static void add_whole(std::vector<std::uint8_t>& bytes, int value);
    static std::uint32_t take_number(ByteReader& bytes);
    static void write(const Json& value, std::vector<std::uint8_t>& bytes, Names& names);
    static Json read(ByteReader& bytes, const std::vector<std::string>& names);
};

}  // namespace engine
