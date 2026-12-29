#pragma once
// The file with the data of the game. A machine with enough memory takes in all that is wanted while playing: then nothing has to be fetched in the middle of a level.
#include "Engine/Assets/Package/Package.hpp"
#include "Engine/Interfaces/FileSystem.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace engine {

class PackageFile {
public:
    explicit PackageFile(std::unique_ptr<File> file) : file_(std::move(file)) {}

    // These parts and no others, if there is memory enough for the game besides. True when they are kept. The first call says how much is free before the game begins
    bool keep(std::span<const PackagePart> parts, std::size_t free_memory);
    void read(std::size_t from, std::span<std::uint8_t> to);

private:
    static constexpr std::size_t for_the_game = 13u << 20;  // with its sounds it was seen to need less than 9 on the PSP

    struct Kept {
        PackagePart part;
        std::vector<std::uint8_t> bytes;
    };

    std::unique_ptr<File> file_;
    std::vector<Kept> kept_;
    std::size_t room_ = 0;
};

}  // namespace engine
