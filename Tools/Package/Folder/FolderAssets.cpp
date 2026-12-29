#include "Tools/Package/Folder/FolderAssets.hpp"

#include "Tools/Package/Folder/Files.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace tools {

using namespace engine;
namespace {

std::runtime_error needs_converting(const std::filesystem::path& folder, const std::string& what) {
    return std::runtime_error("The data of the game " + what + " (" + folder.string() + ").\nMake it from your own ROM with\n    python3 Tools/Assets/convert.py");
}

}  // namespace

std::vector<std::uint8_t> read_file(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + file.string());
    return {std::istreambuf_iterator<char>(in), {}};
}

Json read_json(const std::filesystem::path& file) {
    const auto bytes = read_file(file);
    try {
        return Json::parse({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
    } catch (const std::exception& error) {
        throw std::runtime_error(file.string() + ": " + error.what());
    }
}

FolderAssets::FolderAssets(std::filesystem::path folder) : folder_(std::move(folder)) {
    if (!std::filesystem::exists(folder_ / "about.json")) throw needs_converting(folder_, "is missing");
    const Json about = read_json(folder_ / "about.json");
    if (about["version"].whole() != version) throw needs_converting(folder_, "was made by another version of the converter");
    for (const Json& language : about["languages"].list()) languages_.push_back(language.text());
    for (const Json& spoken : about["voices"].list()) voices_.push_back(spoken.text());
    for (const Json& whose : about["music"].list()) music_.push_back(whose.text());
    speak(languages_.at(0));
}

void FolderAssets::speak(const std::string& language) { own_ = folder_ / "languages" / language; }

std::filesystem::path FolderAssets::place_of(const std::filesystem::path& file) const {
    std::filesystem::path own = own_ / file;
    return std::filesystem::exists(own) ? own : folder_ / file;
}

Json FolderAssets::table(const std::string& name) const { return read_json(place_of("tables/" + name + ".json")); }

Json FolderAssets::texts(const std::string& book) const { return read_json(place_of("texts/" + book + ".json")); }

}  // namespace tools
