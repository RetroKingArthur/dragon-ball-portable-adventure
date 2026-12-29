#pragma once
// Files on the memory stick.
#include "Engine/Interfaces/FileSystem.hpp"

#include <filesystem>
#include <memory>

namespace platforms::psp {

class GuScreen;

class MemoryStick final : public engine::Files {
public:
    // The folder of the program, from the path that the system starts it with
    MemoryStick(const char* program, GuScreen& display);
    bool exists(const std::filesystem::path& path) const override;
    std::unique_ptr<engine::File> open(const std::filesystem::path& path) const override;
    bool replace(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) const override;
    std::string_view line_end() const override { return "\r\n"; }  // whoever changes the file does so on a computer, perhaps with Windows
    std::filesystem::path own_folder() const override { return folder_; }

private:
    std::filesystem::path folder_;
    GuScreen& display_;
};

}  // namespace platforms::psp
