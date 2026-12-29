#pragma once
// The saved games as a file in a folder, for every machine that has files:
//     saved.dat          the present ones
//     saved.dat.bak      those from before the last saving
//     saved.dat.new      being written, or finished and about to take its place
//     saved.dat.aside    (then -2, -3 ...) could not be read, for whoever wants to look at them
#include "Engine/Interfaces/SaveStorage.hpp"

#include <filesystem>
#include <utility>

namespace platforms::shared {

class SaveFolder : public engine::SaveStorage {
public:
    explicit SaveFolder(std::filesystem::path folder) : folder_(std::move(folder)) {}
    std::vector<std::uint8_t> load() override;
    std::vector<std::uint8_t> load_older() override;
    bool put_aside(bool older_too) override;
    engine::SaveState save(std::span<const std::uint8_t> bytes, const engine::SaveLook& look) override;

protected:
    const std::filesystem::path& folder() const { return folder_; }

private:
    // For a machine that knows how: from now on a file, or the names in a folder, outlast a power cut
    virtual bool bring_to_disk(const std::filesystem::path&) const { return true; }
    bool put_aside(const std::filesystem::path& path) const;
    std::filesystem::path file(const char* end = "") const { return folder_ / (std::string("saved.dat") + end); }

    std::filesystem::path folder_;
};

}  // namespace platforms::shared
