#pragma once
// Files with nothing but the C++ library, for every machine that has files.
#include "Engine/Interfaces/FileSystem.hpp"

#include <functional>
#include <vector>

namespace platforms::shared {

// Throws std::runtime_error
std::vector<std::uint8_t> read_whole(const std::filesystem::path& path);
// Whatever a machine does so that something is really on its disk, and not only on the way to it
using ToDisk = std::function<bool(const std::filesystem::path& file_or_folder)>;
// The new file beside the old one, read again and compared. It is not in its place yet: see put_in_place
bool write_beside(const std::filesystem::path& path, std::span<const std::uint8_t> bytes, const ToDisk& to_disk = {});
std::filesystem::path beside(const std::filesystem::path& path);
bool put_in_place(const std::filesystem::path& from, const std::filesystem::path& to);

class PlainFiles : public engine::Files {
public:
    bool exists(const std::filesystem::path& path) const override;
    std::unique_ptr<engine::File> open(const std::filesystem::path& path) const override;
    bool replace(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) const override;
    std::filesystem::path own_folder() const override { return "."; }
};

}  // namespace platforms::shared
