#pragma once
// The data of the game, converted from the user's ROM by Tools/Assets/convert.py. The game asks for things by their names and gets
// them from the package; the tool that makes it (Tools/Package/) reads them from the folder with open formats.
#include "Engine/Assets/Formats/Json.hpp"
#include "Engine/Renderer/Pictures/BlockMap.hpp"
#include "Engine/Renderer/Sprites/Cycles.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Engine/Renderer/Sprites/SpriteSheet.hpp"
#include "Engine/Audio/Music/Song.hpp"

#include <memory>
#include <string>
#include <vector>

namespace engine {

// Tiles with a byte for each pixel
struct ByteTiles {
    std::vector<std::uint8_t> tiles;
    std::vector<Colour> colours;
};

// "#rrggbb" for each
std::vector<Colour> read_colours(const Json& list);

class Assets {
public:
    virtual ~Assets() = default;

    // Codes of two letters. Everything is there for the first one, the others have something of their own and share the rest
    virtual std::vector<std::string> languages() const = 0;
    virtual void speak(const std::string& language) = 0;  // from now on everything comes in this one
    // Who can be heard, "english" for example. That does not depend on the language of the rest
    virtual std::vector<std::string> voices() const = 0;
    // Whose music there is, "usa" for example. The table "music/usa" says where the game plays it
    virtual std::vector<std::string> music() const = 0;

    virtual Picture picture(const std::string& name) const = 0;
    virtual ByteTiles byte_tiles(const std::string& name) const = 0;  // of a picture with tiles side by side
    virtual Json table(const std::string& name) const = 0;
    virtual Json texts(const std::string& book) const = 0;
    virtual sound::SoundLibrary sounds() const = 0;  // the songs of the voices and of the music that can be chosen are empty in it
    virtual sound::SoundLibrary sounds_of_voices(const std::string& spoken) const = 0;  // only those, to be put into the other one
    // The same. Its instruments also play recordings of `common`, which has to come from sounds() and to stay as long as this
    virtual sound::SoundLibrary sounds_of_music(const std::string& whose, const sound::SoundLibrary& common) const = 0;

    // Of each animation by its number, the name of the sheet that has it
    virtual std::vector<std::string> sheets_of_animations() const = 0;
    virtual SpriteSheet sprite_sheet(const std::string& name) const = 0;
    virtual std::vector<std::vector<Colour>> sprite_colours() const = 0;  // rows of 16

    // The maps of the levels and what they are made of; `name` as these files name each other. The tiles come in three parts.
    virtual Json level(const std::string& name) const = 0;
    virtual std::shared_ptr<const Blocks<std::uint16_t>> picture_blocks(const std::string& name) const = 0;
    virtual std::shared_ptr<const Blocks<std::uint8_t>> ground_blocks(const std::string& name) const = 0;
    static constexpr int tile_parts = 3;
    virtual std::vector<std::uint8_t> level_tiles(const std::string& name, int part) const = 0;
    virtual TileCycle moving_tiles(const std::string& name) const = 0;
};

}  // namespace engine
