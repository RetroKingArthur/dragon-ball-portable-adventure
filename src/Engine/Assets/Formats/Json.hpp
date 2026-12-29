#pragma once
// Reads JSON files.
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace engine {

class Json {
public:
    using List = std::vector<Json>;
    using Members = std::vector<std::pair<std::string, Json>>;  // in the order of the file

    // Throws std::runtime_error with the line when it is not JSON
    static Json parse(std::string_view text);

    // These throw when the value is something else, or when there is no such member
    double number() const;
    int whole() const;
    bool yes() const;
    // Not from a temporary: what they return lies in it
    const std::string& text() const&;
    const List& list() const&;
    const Members& members() const&;
    const Json& operator[](std::string_view name) const&;
    void text() const&& = delete;
    void list() const&& = delete;
    void members() const&& = delete;
    int operator[](std::string_view name) const&& = delete;

    const Json* find(std::string_view name) const;  // nullptr if there is none
    bool is_text() const { return std::holds_alternative<std::string>(value_); }
    bool is_number() const { return std::holds_alternative<double>(value_) || std::holds_alternative<int>(value_); }
    bool empty() const { return std::holds_alternative<std::monostate>(value_); }  // null

private:
    friend class JsonReader;
    friend class PackedJson;
    // The package gives whole numbers as they are: small machines are slow with `double`
    std::variant<std::monostate, bool, int, double, std::string, List, Members> value_;
};

}  // namespace engine
