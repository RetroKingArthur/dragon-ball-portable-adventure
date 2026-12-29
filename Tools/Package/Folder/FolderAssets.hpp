#pragma once
// The data as the converter writes it: PNG, WAV, MIDI and JSON files in a folder.
#include "Engine/Assets/Assets.hpp"

#include <filesystem>

namespace tools {

using namespace engine;

class FolderAssets final : public Assets {
public:
    // Throws std::runtime_error, with what to do, when the folder is missing or does not fit to this program
    explicit FolderAssets(std::filesystem::path folder);

    std::vector<std::string> languages() const override { return languages_; }
    void speak(const std::string& language) override;
    std::vector<std::string> voices() const override { return voices_; }
    std::vector<std::string> music() const override { return music_; }
    Picture picture(const std::string& name) const override;
    ByteTiles byte_tiles(const std::string& name) const override;
    Json table(const std::string& name) const override;
    Json texts(const std::string& book) const override;
    sound::SoundLibrary sounds() const override;
    sound::SoundLibrary sounds_of_voices(const std::string& spoken) const override;
    sound::SoundLibrary sounds_of_music(const std::string& whose, const sound::SoundLibrary& common) const override;
    std::vector<std::string> sheets_of_animations() const override;
    SpriteSheet sprite_sheet(const std::string& name) const override;
    std::vector<std::vector<Colour>> sprite_colours() const override;
    Json level(const std::string& name) const override;
    std::shared_ptr<const Blocks<std::uint16_t>> picture_blocks(const std::string& name) const override;
    std::shared_ptr<const Blocks<std::uint8_t>> ground_blocks(const std::string& name) const override;
    std::vector<std::uint8_t> level_tiles(const std::string& name, int part) const override;
    TileCycle moving_tiles(const std::string& name) const override;

    static constexpr int version = 40;  // of the converter, Tools/Assets/convert.py

private:
    // The place in the folder: that of the language, if it has something of its own there. `file`: with its ending
    std::filesystem::path place_of(const std::filesystem::path& file) const;

    std::filesystem::path folder_;
    std::vector<std::string> languages_, voices_, music_;
    std::filesystem::path own_;  // of the language
};

}  // namespace tools
