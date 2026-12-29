#include "Game/Levels/LevelMap.hpp"

#include <algorithm>
#include <cstdio>

namespace game {
namespace {

constexpr int shape_side = 8;  // pixels

std::string file_of(const char* form, int number) {
    std::array<char, 16> name{};
    std::snprintf(name.data(), name.size(), form, number);
    return name.data();
}

std::vector<std::uint16_t> read_fields(const engine::Json& list) {
    std::vector<std::uint16_t> fields;
    for (const engine::Json& field : list.list()) fields.push_back(static_cast<std::uint16_t>(field.whole()));
    return fields;
}

PictureMap read_layer(const engine::Assets& assets, const engine::Json& file, const char* fields, const char* blocks) {
    if (file[blocks].empty()) return {};
    return {file["width"].whole(), file["height"].whole(), read_fields(file[fields]), assets.picture_blocks(file[blocks].text())};
}

LayerLook read_look(const engine::Assets& assets, const engine::Json& file, int colours) {
    LayerLook look{.tiles = file["tiles"].text(), .moving_tiles = {}, .colours = {}, .colour_cycles = {}};
    for (const engine::Json& name : file["moving"].list()) look.moving_tiles.push_back(name.empty() ? engine::TileCycle{} : assets.moving_tiles(name.text()));
    const engine::Json& set = file["colours"].list().at(static_cast<std::size_t>(colours));
    look.colours = engine::read_colours(set["colours"]);
    for (const engine::Json& one : set["cycles"].list()) {
        engine::ColourCycle cycle{.first = one["first"].whole(), .steps = {}, .colours = {}};
        for (const engine::Json& steps : one["steps"].list()) cycle.steps.push_back(steps.whole());
        for (const engine::Json& row : one["colours"].list()) cycle.colours.push_back(engine::read_colours(row));
        look.colour_cycles.push_back(std::move(cycle));
    }
    return look;
}

ThingPlace read_thing(const engine::Json& file) {
    ThingPlace thing{.id = file["id"].whole(), .kind = file["kind"].whole(), .list = file["list"].whole(), .variant = file["variant"].whole(),
                     .level = file["level"].whole(), .colour = file["colour"].whole(), .x = file["x"].whole(), .y = file["y"].whole(),
                     .start_x = file["start_x"].whole(), .area = {}, .flags = static_cast<std::uint32_t>(file["flags"].whole()), .extra = {}, .find = {}};
    const auto& area = file["area"].list();
    thing.area = {area.at(0).whole(), area.at(1).whole(), area.at(2).whole(), area.at(3).whole()};
    std::ranges::transform(file["extra"].list(), thing.extra.begin(), [](const engine::Json& byte) { return static_cast<std::uint8_t>(byte.whole()); });
    if (const engine::Json* find = file.find("find"); find != nullptr) thing.find = find->whole();
    return thing;
}

}  // namespace

LevelMap::LevelMap(const engine::Assets& assets, int number) : number_(number) {
    const engine::Json levels = assets.level("levels");
    const engine::Json& level = levels.list().at(static_cast<std::size_t>(number));
    const engine::Json map = assets.level(file_of("maps/%03d", level["map"].whole()));
    const engine::Json back = assets.level(file_of("backs/%02d", level["back"].whole()));
    switches_ = static_cast<std::uint32_t>(map["flags"].whole() | back["flags"].whole());
    layers_ = {read_layer(assets, map, "front", "front_blocks"), read_layer(assets, map, "middle", "middle_blocks"), read_layer(assets, back, "fields", "blocks")};
    ground_ = {map["width"].whole(), map["height"].whole(), read_fields(map["ground"]), assets.ground_blocks(map["ground_blocks"].text())};
    first_middle_ = middle();
    first_ground_ = ground_;
    for (const engine::Json& change : map["changes"].list()) {
        const auto& numbers = change.list();
        changes_.push_back({numbers.at(0).whole(), numbers.at(1).whole(), numbers.at(2).whole(), numbers.at(3).whole()});
    }
    for (const engine::Json& thing : map["things"].list()) things_.push_back(read_thing(thing));
    near_ = read_look(assets, map, level["map_colours"].whole());
    far_ = read_look(assets, back, level["back_colours"].whole());
    back_speed_x_ = map["back_speed"].list().at(0).whole();
    back_speed_y_ = map["back_speed"].list().at(1).whole();

    const engine::Json shapes = assets.level("shapes");
    for (const engine::Json& one : shapes.list()) {
        Shape shape{.kind = one["kind"].whole()};
        for (std::size_t line = 0; line < shape.solid.size(); ++line) {
            const std::string& pixels = one["solid"].list().at(line).text();
            for (std::size_t x = 0; x < pixels.size(); ++x)
                if (pixels[x] == '#') shape.solid[line] = static_cast<std::uint8_t>(shape.solid[line] | 1 << x);
        }
        shapes_.push_back(shape);
    }
}

GroundPoint LevelMap::ground_at(int x, int y) const {
    if (shapes_.empty()) return {};
    constexpr int only_solid = 0xf0;
    // Left of the level and above it there is no ground
    const Shape& shape = shapes_[x < 0 || y < 0 ? 0 : ground_.cell(x / shape_side, y / shape_side)];
    const bool solid = (shape.solid[static_cast<std::size_t>(y & (shape_side - 1))] >> (x & (shape_side - 1)) & 1) != 0;
    return {solid ? shape.kind : shape.kind & ~only_solid, solid};
}

void LevelMap::change_block(int x, int y, int state) {
    if (state == 0) {
        middle().set_block(x, y, first_middle_.block(x, y));
        ground_.set_block(x, y, first_ground_.block(x, y));
        return;
    }
    Change found{};  // an empty block when there are fewer for this place
    for (const Change& change : changes_)
        if (change.x == x && change.y == y && --state == 0) {
            found = change;
            break;
        }
    middle().set_block(x, y, found.block);
    ground_.set_block(x, y, found.ground);
}

}  // namespace game
