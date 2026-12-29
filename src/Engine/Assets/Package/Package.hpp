#pragma once
// All data of the game in one file: every entry lies there as the engine keeps it in memory. Tools/Package/ makes it.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Assets/Package/Form.hpp"

#include <functional>
#include <map>
#include <span>

namespace engine {

// Reads bytes of the file from a place on; throws std::runtime_error when they are not there
using PackageSource = std::function<void(std::size_t from, std::span<std::uint8_t> to)>;

// Bytes that lie together in the file
struct PackagePart {
    std::uint32_t from = 0;
    std::uint32_t size = 0;
    bool operator==(const PackagePart&) const = default;
};

class PackageAssets final : public Assets {
public:
    // Throws std::runtime_error when it is no package or one for another version of the program
    explicit PackageAssets(PackageSource source);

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

    // The bytes of an entry, compared with their checksum. As it is called in the package, whatever language is spoken
    std::vector<std::uint8_t> entry(const std::string& name) const;
    std::vector<std::string> names() const;
    // Where the things lie that are wanted again and again in the language that is spoken now. The sounds are read only at the start
    std::vector<PackagePart> wanted_often() const;

private:
    struct Place {
        std::uint32_t from = 0;
        std::uint32_t size = 0;
        std::uint32_t stored = 0;  // as many bytes as `size`: it lies there as it is
        std::uint32_t sum = 0;
        mutable bool checked = false;  // once is enough
    };
    // The name of what the language has of its own, if there is something
    std::string spoken(const std::string& name) const;
    template <class T>
    T unpacked(const std::string& name) const;

    PackageSource source_;
    std::map<std::string, Place> places_;
    std::vector<std::string> languages_, voices_, music_;
    std::string language_;
};

}  // namespace engine
