#pragma once
// Files that are only read, and where this machine keeps them.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string_view>

namespace engine {

// A file that is read piece by piece
class File {
public:
    virtual ~File() = default;
    virtual std::size_t size() const = 0;
    // Throws std::runtime_error when the bytes are not there
    virtual void read(std::size_t from, std::span<std::uint8_t> to) = 0;
};

class Files {
public:
    virtual ~Files() = default;
    virtual bool exists(const std::filesystem::path& path) const = 0;
    // Throws std::runtime_error
    virtual std::unique_ptr<File> open(const std::filesystem::path& path) const = 0;
    // Puts a small file in the place of the one with this name, or leaves that as it is: never half of it. False when that was not possible.
    virtual bool replace(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) const = 0;
    // Of a new text file; those that are there keep theirs
    virtual std::string_view line_end() const { return "\n"; }
    // The folder for the data of the game, settings and recordings
    virtual std::filesystem::path own_folder() const = 0;
    // Where the program itself lies
    virtual std::filesystem::path program_folder() const { return own_folder(); }
};

}  // namespace engine
