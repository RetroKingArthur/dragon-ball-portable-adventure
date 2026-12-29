// Makes one package from the converted data: the file that the game reads on every machine. Tools/Setup calls it.
//
//     package [--steps] ASSETS OUT      --steps: a line "step DONE ALL" now and then, for a program that shows how far it is
//     package --song ASSETS NUMBER SECONDS OUT.wav      the beginning of a song, for the menu of the PSP
//     package --version                 "package FORM CONVERTER": the form of the file, and the version of the converter that it can read
//
// Afterwards every entry is read from the package and compared with the folder. The package is made from your copy of the game: it never goes into git.
#include "Tools/Package/Folder/FolderAssets.hpp"
#include "Engine/Assets/Package/Form.hpp"
#include "Engine/Assets/Package/Package.hpp"
#include "Tools/Package/MenuMusic.hpp"
#include "Tools/Package/PackageMaker.hpp"

#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

using namespace tools;
namespace fs = std::filesystem;

// The names of all files with this ending in a folder and those below it, without the ending
std::set<std::string> names_in(const fs::path& folder, const std::string& ending) {
    std::set<std::string> names;
    if (!fs::exists(folder)) return names;  // a language need not have everything
    for (const auto& file : fs::recursive_directory_iterator(folder))
        if (const std::string name = fs::relative(file.path(), folder).generic_string(); name.ends_with(ending)) names.insert(name.substr(0, name.size() - ending.size()));
    return names;
}

// What is seen and read: all languages can have something of their own there
void add_spoken(PackageMaker& package, const Assets& assets, const fs::path& folder) {
    const auto layouts = names_in(folder / "pictures", ".json");
    for (const std::string& name : names_in(folder / "pictures", ".png")) {
        if (name.ends_with(".unused")) continue;
        if (layouts.contains(name))
            package.add_picture(assets, name);
        else
            package.add_byte_tiles(assets, name);
    }
    for (const std::string& name : names_in(folder / "tables", ".json")) package.add_table(assets, name);
    for (const std::string& name : names_in(folder / "texts", ".json")) package.add_texts(assets, name);
    package.add_sprites(assets);
}

void add_all(PackageMaker& package, Assets& assets, const fs::path& folder) {
    package.add_lists(assets);
    add_spoken(package, assets, folder);
    package.add_sounds(assets);
    for (const std::string& name : names_in(folder / "levels", ".json")) {
        if (name.starts_with("blocks/ground"))
            package.add_ground_blocks(assets, name.substr(7));
        else if (name.starts_with("blocks/"))
            package.add_picture_blocks(assets, name.substr(7));
        else if (name.starts_with("moving/"))
            package.add_moving_tiles(assets, name.substr(7));
        else
            package.add_level(assets, name);
    }
    for (const std::string& name : names_in(folder / "levels/tiles", ".1.png")) package.add_level_tiles(assets, name);
    for (const std::string& language : assets.languages()) {
        const fs::path own = folder / "languages" / language;
        if (!fs::exists(own)) continue;  // what all share is in this one
        assets.speak(language);
        package.begin_language(language);
        add_spoken(package, assets, own);
    }
}

void tell_step(std::size_t done, std::size_t all) {
    std::printf("step %zu %zu\n", done, all);
    std::fflush(stdout);
}

void write(const fs::path& out, const std::vector<std::uint8_t>& bytes) {
    std::ofstream file(out, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file.flush()) throw std::runtime_error("cannot write " + out.string());
}

int make(const fs::path& folder, const fs::path& out, bool steps) {
    FolderAssets assets(folder);
    PackageMaker package;
    add_all(package, assets, folder);
    const auto bytes = package.file([steps](std::size_t done, std::size_t all) {
        if (steps) tell_step(done, all);
    });

    // The way back: what is read from the package makes the same package again
    PackageAssets again([&](std::size_t from, std::span<std::uint8_t> to) {
        if (from + to.size() > bytes.size()) throw std::runtime_error("the package is too short");
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(from), to.size(), to.begin());
    });
    PackageMaker second;
    add_all(second, again, folder);
    if (second.entries() != package.entries()) throw std::runtime_error("the package does not give back what is in the folder");

    write(out, bytes);
    std::printf("%s: %zu entries, %zu bytes, all read again and compared\n", out.string().c_str(), package.entries().size(), bytes.size());
    return 0;
}

}  // namespace

int main(int count, char** arguments) {
    const std::vector<std::string_view> words(arguments + 1, arguments + count);
    if (words.size() == 1 && words[0] == "--version") {
        std::printf("package %u %d\n", static_cast<unsigned>(engine::package::version), FolderAssets::version);
        return 0;
    }
    const bool song = words.size() == 5 && words[0] == "--song";
    const bool steps = words.size() == 3 && words[0] == "--steps";
    if (words.size() != 2 && !steps && !song) {
        std::fputs("usage: package [--steps] ASSETS OUT\n       package --song ASSETS NUMBER SECONDS OUT.wav\n       package --version\n", stderr);
        return 2;
    }
    try {
        if (song) {
            write(arguments[5], wav_of_song(FolderAssets(arguments[2]), std::stoi(arguments[3]), std::stoi(arguments[4])));
            return 0;
        }
        return make(arguments[count - 2], arguments[count - 1], steps);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
