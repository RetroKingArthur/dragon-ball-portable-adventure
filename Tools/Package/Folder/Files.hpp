#pragma once
// Whole files, for the loaders in this folder. An error names the file.
#include "Engine/Assets/Formats/Json.hpp"

#include <filesystem>
#include <vector>

namespace tools {

using namespace engine;

std::vector<std::uint8_t> read_file(const std::filesystem::path& file);
Json read_json(const std::filesystem::path& file);

}  // namespace tools
