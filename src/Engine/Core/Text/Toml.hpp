#pragma once
// The part of TOML that settings need: sections, text, whole numbers, true and false, comments. A value can be changed and everything else stays as it was written.
#include <cstdint>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace engine {

class Toml {
public:
    using Value = std::variant<std::string, std::int64_t, bool>;
    struct Entry {
        int line = 0;  // from 1
        std::string section;
        std::string key;
        Value value;
    };
    struct Mistake {
        int line = 0;
        std::string what;
    };

    explicit Toml(std::string text);

    // In the order of the file. A line that is not understood is no entry but a mistake, and so is a key that comes again
    const std::vector<Entry>& entries() const { return entries_; }
    const std::vector<Mistake>& mistakes() const { return mistakes_; }
    const std::string& text() const { return text_; }

    // Puts it in the place of the old value, or at the end of its section. `line_end` is for a file without any line
    void set(std::string_view section, std::string_view key, const Value& value, std::string_view line_end);

    static std::string written(const Value& value);

private:
    // Where the value of an entry stands in the text
    struct Place {
        std::size_t begin = 0;
        std::size_t end = 0;
    };
    void read();

    std::string text_;
    std::vector<Entry> entries_;
    std::vector<Place> places_;
    std::vector<Mistake> mistakes_;
};

}  // namespace engine
