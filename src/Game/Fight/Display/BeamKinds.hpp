#pragma once
// How the beams of a fight look while they grow: read from tables/fights/beams.json.
#include "Engine/Assets/Assets.hpp"

#include <array>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace game {

// The map of a background that can be turned: numbers of tiles, row by row
struct BeamMap {
    static constexpr int side = 32;
    std::array<std::uint8_t, side * side> cells{};
    // Columns beside the map are left out
    void add(int column, int row, int tile) {
        if (column >= 0 && column < side) cells[static_cast<std::size_t>(row * side + column)] |= static_cast<std::uint8_t>(tile);
    }
};

// Columns of tiles side by side, some of them repeated until the beam is long enough
class BeamPattern {
public:
    explicit BeamPattern(const engine::Json& about);
    void draw(BeamMap& map, int length) const;

private:
    using Column = std::vector<int>;
    struct Part {
        std::optional<int> at;
        bool at_end = false;
        std::optional<int> longer_than;
        struct Repeat {
            int first = 0;
            int less = 0;
        };
        std::optional<Repeat> repeat;
        std::vector<Column> columns;
    };
    int row_ = 0;
    std::vector<Part> parts_;
};

struct BeamPhase {
    // It ends at a time of the fighter's own, or at one that is the same for all, or never
    std::optional<int> column;
    int add = 0;
    int times = 1;
    bool endless = false;

    struct Look {
        const BeamPattern* pattern = nullptr;
        const engine::ByteTiles* picture = nullptr;
    };
    std::vector<Look> looks;
    int every = 1;
    bool turns_by_age = false;
    int longer = 0;
    bool doubled = false;
    std::optional<int> fixed_length;
    std::optional<int> centre;
    std::optional<int> shake;
};

struct BeamKind {
    std::optional<int> level;
    bool goes_blank = false;
    int centre = 0;
    const engine::ByteTiles* colours_of = nullptr;
    std::vector<BeamPhase> phases;
};

struct BeamTimes {
    int start = 0;
    int steady = 0;
    int end = 0;
};

class BeamKinds {
public:
    explicit BeamKinds(const engine::Assets& assets);
    // `level`: how long the energy was gathered, 0 to 3
    const BeamTimes& times(int level, int character) const { return times_.at(static_cast<std::size_t>(level)).at(static_cast<std::size_t>(character)); }
    int most_time(int kind) const { return most_times_.at(kind); }
    const BeamKind& kind(int number) const { return kinds_.at(number); }
    const engine::ByteTiles& light() const { return pictures_.at("21-1"); }

private:
    BeamPhase read_phase(const engine::Json& about) const;

    std::vector<std::vector<BeamTimes>> times_;
    std::map<int, int> most_times_;
    std::map<std::string, BeamPattern, std::less<>> patterns_;
    std::map<std::string, engine::ByteTiles, std::less<>> pictures_;
    std::map<int, BeamKind> kinds_;
};

}  // namespace game
