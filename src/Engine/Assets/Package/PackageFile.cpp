#include "Engine/Assets/Package/PackageFile.hpp"

#include <algorithm>
#include <stdexcept>

namespace engine {

bool PackageFile::keep(std::span<const PackagePart> parts, std::size_t free_memory) {
    if (room_ == 0) room_ = free_memory;
    std::size_t size = 0;
    for (const PackagePart& part : parts) {
        size += part.size;
        if (part.from + std::size_t{part.size} > file_->size()) throw std::runtime_error("the package with the data ends too early; copy it again");
    }
    const bool fits = room_ >= size + for_the_game;
    std::erase_if(kept_, [&](const Kept& kept) { return !fits || std::ranges::find(parts, kept.part) == parts.end(); });
    if (!fits) return false;
    for (const PackagePart& part : parts) {
        if (std::ranges::find(kept_, part, &Kept::part) != kept_.end()) continue;
        Kept& kept = kept_.emplace_back(part, std::vector<std::uint8_t>(part.size));
        file_->read(part.from, kept.bytes);
    }
    return true;
}

void PackageFile::read(std::size_t from, std::span<std::uint8_t> to) {
    for (const auto& [part, bytes] : kept_) {
        if (from < part.from || from - part.from > bytes.size() || to.size() > bytes.size() - (from - part.from)) continue;
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(from - part.from), to.size(), to.begin());
        return;
    }
    file_->read(from, to);
}

}  // namespace engine
