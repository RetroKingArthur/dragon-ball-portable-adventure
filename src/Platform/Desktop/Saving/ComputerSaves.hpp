#pragma once
// The saved games of the computer: a file that is really on the disk before it counts, and only one program at a time.
#include "Platform/Shared/Saving/SaveFolder.hpp"

namespace platforms::desktop {

class ComputerSaves final : public shared::SaveFolder {
public:
    using SaveFolder::SaveFolder;
    ~ComputerSaves() override;
    ComputerSaves(const ComputerSaves&) = delete;
    ComputerSaves& operator=(const ComputerSaves&) = delete;

    // From here to the end of this object the folder belongs to this program. Throws SavesInUse when another one has it
    std::vector<std::uint8_t> load() override;

private:
    bool bring_to_disk(const std::filesystem::path& path) const override;

    int lock_ = -1;
};

}  // namespace platforms::desktop
