#include "Game/Fight/Display/BeamKinds.hpp"

namespace game {
namespace {

using engine::Json;

std::optional<int> number(const Json& about, std::string_view name) {
    const Json* const value = about.find(name);
    return value == nullptr ? std::nullopt : std::make_optional(value->whole());
}

}  // namespace

BeamPattern::BeamPattern(const Json& about) : row_(about["row"].whole()) {
    for (const Json& one : about["parts"].list()) {
        Part part{.longer_than = number(one, "longer_than")};
        if (const Json* const at = one.find("at"); at != nullptr) {
            part.at_end = at->is_text();
            if (!part.at_end) part.at = at->whole();
        }
        if (one.find("first") != nullptr) part.repeat = Part::Repeat{one["first"].whole(), one["less"].whole()};
        for (const Json& column : one["columns"].list()) {
            Column& tiles = part.columns.emplace_back();
            for (const Json& tile : column.list()) tiles.push_back(tile.whole());
        }
        parts_.push_back(std::move(part));
    }
}

void BeamPattern::draw(BeamMap& map, int length) const {
    int x = 0;
    const auto put = [&](const Column& column) {
        int row = row_;
        for (const int tile : column) map.add(x, row++, tile);
        ++x;
    };
    for (const Part& part : parts_) {
        if (part.at_end) x = length;
        if (part.at) x = *part.at;
        if (part.longer_than && length <= *part.longer_than) continue;
        if (part.repeat) {
            for (int i = part.repeat->first; i < length - part.repeat->less; ++i) put(part.columns[static_cast<std::size_t>(i) % part.columns.size()]);
        } else {
            for (const Column& column : part.columns) put(column);
        }
    }
}

BeamPhase BeamKinds::read_phase(const Json& about) const {
    BeamPhase phase{.every = about["every"].whole(),
                    .turns_by_age = about.find("by_frame") != nullptr,
                    .longer = number(about, "add").value_or(0),
                    .doubled = about.find("doubled") != nullptr,
                    .fixed_length = number(about, "length"),
                    .centre = number(about, "centre"),
                    .shake = number(about, "shake")};
    const Json& end = about["end"];
    if (end.empty()) {
        phase.endless = true;
    } else if (end.is_number()) {
        phase.add = end.whole();
    } else {
        phase.column = end["column"].whole();
        phase.add = end["add"].whole();
        phase.times = end["times"].whole();
    }
    for (const Json& look : about["looks"].list())
        phase.looks.push_back({&patterns_.at(look.list().at(0).text()), &pictures_.at(look.list().at(1).text())});
    return phase;
}

BeamKinds::BeamKinds(const engine::Assets& assets) {
    const Json table = assets.table("fights/beams");
    for (const Json& level : table["times"].list()) {
        std::vector<BeamTimes>& row = times_.emplace_back();
        for (const Json& times : level.list()) row.push_back({times.list().at(0).whole(), times.list().at(1).whole(), times.list().at(2).whole()});
    }
    for (const auto& [kind, time] : table["most_times"].members()) most_times_[std::stoi(kind)] = time.whole();
    for (const auto& [name, about] : table["patterns"].members()) patterns_.emplace(name, about);
    const auto load = [&](const std::string& name) { pictures_.try_emplace(name, assets.byte_tiles("fights/beams/" + name)); };
    load("21-1");
    for (const auto& [name, about] : table["kinds"].members()) {
        BeamKind& kind = kinds_[std::stoi(name)];
        kind.level = number(about, "level");
        kind.goes_blank = about["goes_blank"].yes();
        kind.centre = about["centre"].whole();
        for (const Json& phase : about["phases"].list()) {
            for (const Json& look : phase["looks"].list()) load(look.list().at(1).text());
            kind.phases.push_back(read_phase(phase));
        }
        if (const Json* const other = about.find("colours_of"); other != nullptr) {
            load(other->text());
            kind.colours_of = &pictures_.at(other->text());
        }
    }
}

}  // namespace game
