// Figures: a PNG with their drawings, and a JSON file with frames and animations. Tools/Assets/sprites.py describes them.
#include "Tools/Package/Folder/Files.hpp"
#include "Tools/Package/Folder/FolderAssets.hpp"
#include "Tools/Package/Folder/CutTiles.hpp"

#include <stdexcept>

namespace tools {

using namespace engine;
namespace {

std::array<int, 5> five_numbers(const Json& list) {
    std::array<int, 5> result{};
    for (std::size_t i = 0; i < result.size(); ++i) result[i] = list.list().at(i).whole();
    return result;
}

SpriteSheet::Drawing read_drawing(const Json& rectangles, const IndexedImage& image) {
    SpriteSheet::Drawing drawing;
    for (const Json& rectangle : rectangles.list()) {
        auto [left, top, width, height, tile] = five_numbers(rectangle);
        for (int y = 0; y < height; y += tile_side)
            for (int x = 0; x < width; x += tile_side) cut_tile(image, left + x, top + y, drawing, tile++);
    }
    return drawing;
}

FramePiece read_piece(const Json& entry) {
    const auto [x, y, width, height, tile] = five_numbers(entry);
    FramePiece piece{.x = x, .y = y, .shape = width == height ? FramePiece::Shape::square : width > height ? FramePiece::Shape::wide : FramePiece::Shape::high,
                     .tile = tile};
    while (piece.width() != width || piece.height() != height)
        if (++piece.size == 4) throw std::runtime_error("a piece of a frame cannot have the size " + std::to_string(width) + " x " + std::to_string(height));
    if (const Json::List& all = entry.list(); all.size() > 5) {
        piece.palette = all[5].whole();
        piece.mirrored = all.at(6).text().find('h') != std::string::npos;
        piece.upside_down = all.at(6).text().find('v') != std::string::npos;
    }
    return piece;
}

Frame read_frame(const Json& entry) {
    const auto number = [&](const char* name, std::size_t which) { return entry[name].list().at(which).whole(); };
    Frame frame{.width = number("size", 0), .height = number("size", 1), .middle_x = number("middle", 0), .middle_y = number("middle", 1),
                .mirrored = entry.find("mirrored") != nullptr, .upside_down = entry.find("upside_down") != nullptr, .pieces = {}};
    for (const Json& piece : entry["pieces"].list()) frame.pieces.push_back(read_piece(piece));
    return frame;
}

SpriteSheet::Script read_script(const Json& steps) {
    using Command = SpriteCommand;
    SpriteSheet::Script script;
    std::vector<std::size_t> starts;
    const auto add = [&](auto... words) { (script.push_back(static_cast<std::int32_t>(words)), ...); };
    for (const Json& step : steps.list()) {
        const Json::List& words = step.list();
        const std::string& name = words.at(0).text();
        const auto number = [&](std::size_t which) { return words.at(which).whole(); };
        starts.push_back(script.size());
        if (name == "show")
            add(number(2), words.at(1).empty() ? SpriteCommand::no_frame : number(1));
        else if (name == "draw")
            add(Command::draw, number(1), 0);
        else if (name == "colours")
            add(Command::colours, number(1), words.size() > 2 ? number(2) : 0);
        else if (name == "box")
            add(Command::box, number(1), (number(2) & 255) | (number(3) & 255) << 8 | (number(4) & 255) << 16 | (number(5) & 255) << 24);
        else if (name == "repeat")
            add(Command::jump_back, script.size() - starts.at(static_cast<std::size_t>(number(1))));
        else if (name == "end")
            add(Command::end);
        else
            throw std::runtime_error("an animation cannot \"" + name + '"');
    }
    return script;
}

}  // namespace

std::vector<std::string> FolderAssets::sheets_of_animations() const {
    std::vector<std::string> names;
    const auto take = [&](const std::filesystem::path& list) {
        const Json file = read_json(list);
        for (const auto& [number, name] : file.members()) {
            const auto place = static_cast<std::size_t>(std::stoi(number));
            if (names.size() <= place) names.resize(place + 1);
            names[place] = name.text();
        }
    };
    const std::filesystem::path list = "sprites/animations.json";
    take(folder_ / list);
    if (std::filesystem::exists(own_ / list)) take(own_ / list);  // the list of a language has only its own
    return names;
}

std::vector<std::vector<Colour>> FolderAssets::sprite_colours() const {
    std::vector<std::vector<Colour>> rows;
    const Json file = read_json(place_of("sprites/colours.json"));
    for (const Json& row : file.list()) rows.push_back(read_colours(row));
    return rows;
}

SpriteSheet FolderAssets::sprite_sheet(const std::string& name) const {
    const IndexedImage image = read_png(place_of("sprites/" + name + ".png"));
    const Json file = read_json(place_of("sprites/" + name + ".json"));
    SpriteSheet sheet;
    for (const Json& drawing : file["drawings"].list()) sheet.drawings.push_back(read_drawing(drawing, image));
    for (const Json& frame : file["frames"].list()) sheet.frames.push_back(read_frame(frame));
    for (const auto& [number, variants] : file["animations"].members())
        for (const Json& steps : variants.list()) sheet.animations[std::stoi(number)].push_back(read_script(steps));
    return sheet;
}

}  // namespace tools
