#include "Tools/Package/PackageMaker.hpp"

#include "Engine/Assets/Package/Form.hpp"
#include "Engine/Assets/Package/PackedJson.hpp"
#include "Engine/Assets/Package/PackedSounds.hpp"
#include "Tools/Package/PackWriter.hpp"
#include "Tools/Package/Squeeze.hpp"

#include <algorithm>
#include <utility>

namespace tools {
namespace {

template <class T>
std::vector<std::uint8_t> packed(T value) {
    PackWriter writer;
    writer(value);
    return std::move(writer.bytes);
}

std::vector<std::uint8_t> pack_library(sound::SoundLibrary library_of_folder, const sound::SoundLibrary& common = {}) {
    sound::SoundLibrary& library = library_of_folder;
    PackWriter go;
    for (int& tracks : library.tracks_of_players) go(tracks);
    go(library.recordings);
    auto count = static_cast<std::uint32_t>(library.instruments.size());
    go(count);
    for (auto& [name, set] : library.instruments) {
        std::string copy = name;
        go(copy);
        count = static_cast<std::uint32_t>(set.instruments().size());
        go(count);
        for (auto [number, instrument] : set.instruments()) {
            go(number);
            pack_instrument(go, instrument, library, common);
        }
        count = static_cast<std::uint32_t>(set.drums().size());
        go(count);
        for (auto [place, instrument] : set.drums()) {
            auto [number, key] = place;
            go(number, key);
            pack_instrument(go, instrument, library, common);
        }
    }
    count = static_cast<std::uint32_t>(library.songs.size());
    go(count);
    for (auto& [name, song] : library.songs) {
        std::string copy = name;
        std::string instruments = name_of(library.instruments, song.instruments);
        go(copy, song.priority, instruments, song.tracks);
    }
    count = static_cast<std::uint32_t>(library.numbers.size());
    go(count);
    for (auto& number : library.numbers) {
        std::string song = name_of(library.songs, number.song);
        go(song, number.player);
    }
    return std::move(go.bytes);
}

}  // namespace

void PackageMaker::add(const std::string& name, std::vector<std::uint8_t> bytes) { entries_[language_.empty() ? name : package::own_name(language_, name)] = std::move(bytes); }
void PackageMaker::add_lists(const Assets& from) {
    add(package::languages_name, packed(from.languages()));
    add(package::voices_name, packed(from.voices()));
    add(package::music_name, packed(from.music()));
}
void PackageMaker::add_picture(const Assets& from, const std::string& name) { add("picture/" + name, packed(from.picture(name))); }
void PackageMaker::add_byte_tiles(const Assets& from, const std::string& name) { add("byte-tiles/" + name, packed(from.byte_tiles(name))); }
void PackageMaker::add_table(const Assets& from, const std::string& name) { add("table/" + name, PackedJson::write(from.table(name))); }
void PackageMaker::add_texts(const Assets& from, const std::string& book) { add("texts/" + book, PackedJson::write(from.texts(book))); }
void PackageMaker::add_level(const Assets& from, const std::string& name) { add("level/" + name, PackedJson::write(from.level(name))); }
void PackageMaker::add_sounds(const Assets& from) {
    const sound::SoundLibrary common = from.sounds();
    for (const std::string& whose : from.music()) add(package::music_of(whose), pack_library(from.sounds_of_music(whose, common), common));
    add(package::sounds_name, pack_library(from.sounds()));
    for (const std::string& spoken : from.voices()) add(package::voices_of(spoken), pack_library(from.sounds_of_voices(spoken)));
}
void PackageMaker::add_sprites(const Assets& from) {
    const auto sheets = from.sheets_of_animations();
    add("sheets-of-animations", packed(sheets));
    add("sprite-colours", packed(from.sprite_colours()));
    for (const std::string& name : sheets)
        if (!name.empty() && !entries_.contains("sheet/" + name)) add("sheet/" + name, packed(from.sprite_sheet(name)));
}
void PackageMaker::add_picture_blocks(const Assets& from, const std::string& name) { add("picture-blocks/" + name, packed(*from.picture_blocks(name))); }
void PackageMaker::add_ground_blocks(const Assets& from, const std::string& name) { add("ground-blocks/" + name, packed(*from.ground_blocks(name))); }
void PackageMaker::add_level_tiles(const Assets& from, const std::string& name) {
    for (int part = 0; part < Assets::tile_parts; ++part) add(package::part_of(name, part), packed(from.level_tiles(name, part)));
}
void PackageMaker::add_moving_tiles(const Assets& from, const std::string& name) { add("moving-tiles/" + name, packed(from.moving_tiles(name))); }

std::vector<std::uint8_t> PackageMaker::file(const std::function<void(std::size_t, std::size_t)>& tell) const {
    struct Stored {
        std::vector<std::uint8_t> bytes;
        std::uint32_t place = 0;
    };
    std::map<std::string, Stored> stored;
    std::uint32_t list_size = 0;
    constexpr std::uint32_t numbers_in_list = 5;  // with the length of the name
    std::size_t done = 0, all = 0;
    for (const auto& [name, bytes] : entries_) all += bytes.size();
    for (const auto& [name, bytes] : entries_) {
        auto small = squeezed(bytes);
        stored[name].bytes = small.size() < bytes.size() ? std::move(small) : bytes;
        list_size += static_cast<std::uint32_t>(name.size()) + numbers_in_list * 4;
        done += bytes.size();
        tell(done, all);
    }
    std::vector<std::string> order;
    for (const auto& [name, entry] : stored) order.push_back(name);
    std::ranges::stable_sort(order, {}, [](const std::string& name) { return package::is_sound(name) ? 2 : package::is_shared(name) ? 0 : 1; });
    auto place = static_cast<std::uint32_t>(package::head_size) + list_size;
    std::map<std::pair<std::size_t, std::vector<std::uint8_t>>, std::uint32_t> places;  // by the size and the bytes there
    std::vector<const Stored*> written;
    for (const std::string& name : order) {
        Stored& entry = stored[name];
        const auto [known, is_new] = places.try_emplace({entries_.at(name).size(), entry.bytes}, place);
        entry.place = known->second;
        if (!is_new) continue;
        written.push_back(&entry);
        place += static_cast<std::uint32_t>(entry.bytes.size());
    }
    PackWriter list;
    for (auto& [name, entry] : stored) {
        std::string copy = name;
        auto size = static_cast<std::uint32_t>(entries_.at(name).size());
        auto size_there = static_cast<std::uint32_t>(entry.bytes.size());
        std::uint32_t sum = package::checksum(entry.bytes);
        list(copy, entry.place, size, size_there, sum);
    }
    PackWriter file;
    file.raw(package::letters.data(), package::letters.size());
    std::uint32_t number = package::version;
    auto count = static_cast<std::uint32_t>(entries_.size());
    std::uint32_t sum = package::checksum(list.bytes);
    file(number, count, list_size, sum);
    file.raw(list.bytes.data(), list.bytes.size());
    for (const Stored* const entry : written) file.raw(entry->bytes.data(), entry->bytes.size());
    return std::move(file.bytes);
}

}  // namespace tools
