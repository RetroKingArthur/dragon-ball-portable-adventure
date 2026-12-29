#pragma once
#include "Engine/Assets/Assets.hpp"

#include <cstddef>
#include <functional>
#include <map>

namespace tools {

using namespace engine;

// Puts a package together, for the tool that makes it
class PackageMaker {
public:
    // What is added from now on belongs to this language alone; `from` has to speak it
    void begin_language(const std::string& language) { language_ = language; }
    void add_lists(const Assets& from);  // the languages, the voices and the music

    void add_picture(const Assets& from, const std::string& name);
    void add_byte_tiles(const Assets& from, const std::string& name);
    void add_table(const Assets& from, const std::string& name);
    void add_texts(const Assets& from, const std::string& book);
    void add_sounds(const Assets& from);  // with all voices and all music
    void add_sprites(const Assets& from);  // the lists and every sheet they name that is not there yet
    void add_level(const Assets& from, const std::string& name);
    void add_picture_blocks(const Assets& from, const std::string& name);
    void add_ground_blocks(const Assets& from, const std::string& name);
    void add_level_tiles(const Assets& from, const std::string& name);
    void add_moving_tiles(const Assets& from, const std::string& name);
    void add(const std::string& name, std::vector<std::uint8_t> bytes);

    const std::map<std::string, std::vector<std::uint8_t>>& entries() const { return entries_; }
    // Takes half a minute; `tell` hears how many bytes of the entries are done, and of how many
    std::vector<std::uint8_t> file(const std::function<void(std::size_t, std::size_t)>& tell) const;

private:
    std::map<std::string, std::vector<std::uint8_t>> entries_;
    std::string language_;  // empty: for all
};

}  // namespace tools
