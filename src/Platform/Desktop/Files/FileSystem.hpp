#pragma once
// Files of the computer.
#include "Platform/Shared/Files/FileSystem.hpp"

#include <filesystem>

namespace platforms::desktop {

class ComputerFiles final : public shared::PlainFiles {
public:
    // The place the system has for this program
    std::filesystem::path own_folder() const override;
    std::filesystem::path program_folder() const override;
};

}  // namespace platforms::desktop
