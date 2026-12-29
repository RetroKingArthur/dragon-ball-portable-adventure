#include "Platform/Shared/Saving/SaveFolder.hpp"

#include "Platform/Shared/Files/FileSystem.hpp"

#include <stdexcept>
#include <string>

namespace platforms::shared {

std::vector<std::uint8_t> SaveFolder::load() {
    std::error_code error;
    if (std::filesystem::exists(file(), error)) return read_whole(file());
    if (error) throw std::runtime_error("cannot read " + file().string());
    // The machine was switched off between the last two steps of save(): then the new one is complete. Or the present one was put aside, and nothing saved since
    for (const std::filesystem::path& other : {beside(file()), file(".bak")})
        if (std::filesystem::exists(file(".bak"), error) && std::filesystem::exists(other, error)) return read_whole(other);
    return {};
}

std::vector<std::uint8_t> SaveFolder::load_older() {
    try {
        return read_whole(file(".bak"));
    } catch (const std::runtime_error&) {
        return {};
    }
}

bool SaveFolder::put_aside(const std::filesystem::path& path) const {
    std::error_code error;
    if (!std::filesystem::exists(path, error)) return !error;
    std::filesystem::path there = file(".aside");
    for (int number = 2; std::filesystem::exists(there, error); ++number) there = file((".aside-" + std::to_string(number)).c_str());
    std::filesystem::rename(path, there, error);
    return !error;
}

bool SaveFolder::put_aside(bool older_too) {
    std::error_code error;
    const bool is_there = std::filesystem::exists(file(), error);
    return put_aside(is_there ? file() : beside(file())) && (!older_too || put_aside(file(".bak")));
}

engine::SaveState SaveFolder::save(std::span<const std::uint8_t> bytes, const engine::SaveLook&) {
    std::error_code error;
    std::filesystem::create_directories(folder_, error);
    const auto to_disk = [this](const std::filesystem::path& path) { return bring_to_disk(path); };
    if (!write_beside(file(), bytes, to_disk)) return engine::SaveState::failed;
    if (std::filesystem::exists(file(), error) && !put_in_place(file(), file(".bak"))) return engine::SaveState::failed;
    if (!put_in_place(beside(file()), file())) return engine::SaveState::failed;
    return bring_to_disk(folder_) ? engine::SaveState::done : engine::SaveState::failed;
}

}  // namespace platforms::shared
