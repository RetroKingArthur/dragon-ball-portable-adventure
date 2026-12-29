#include "Engine/Assets/Package/Package.hpp"

#include "Engine/Assets/Package/PackedJson.hpp"
#include "Engine/Assets/Package/PackedSounds.hpp"
#include "Engine/Assets/Package/Packing.hpp"
#include "Engine/Assets/Package/Squeezed.hpp"

#include <algorithm>
#include <stdexcept>

namespace engine {
namespace {

using Library = sound::SoundLibrary;

// `common`: has the recordings that are not in this one
Library unpack_library(std::span<const std::uint8_t> bytes, const Library& common = {}) {
    Library library;
    PackReader go(bytes);
    std::uint32_t count = 0;
    for (int& tracks : library.tracks_of_players) go(tracks);
    go(library.recordings);
    go(count);
    for (std::uint32_t left = count; left != 0; --left) {
        std::string name;
        go(name);
        sound::Instruments& set = library.instruments[name];
        go(count);
        for (std::uint32_t i = 0; i < count; ++i) {
            int number = 0;
            sound::Instrument instrument;
            go(number);
            pack_instrument(go, instrument, library, common);
            set.set(number, instrument);
        }
        go(count);
        for (std::uint32_t i = 0; i < count; ++i) {
            int number = 0;
            int key = 0;
            sound::Instrument instrument;
            go(number, key);
            pack_instrument(go, instrument, library, common);
            set.set_drum(number, key, instrument);
        }
    }
    go(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::string name;
        std::string instruments;
        go(name);
        sound::Song& song = library.songs[name];
        go(song.priority, instruments, song.tracks);
        if (!instruments.empty()) song.instruments = &library.instruments.at(instruments);
    }
    go(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::string song;
        int player = 0;
        go(song, player);
        library.numbers.push_back({&library.songs.at(song), player});
    }
    return library;
}

}  // namespace

PackageAssets::PackageAssets(PackageSource source) : source_(std::move(source)) {
    std::array<std::uint8_t, package::head_size> head{};
    source_(0, head);
    ByteReader numbers(head);
    if (!std::ranges::equal(numbers.take(4), package::letters)) throw std::runtime_error("this is no package with the data of the game");
    if (numbers.low_first(4) != package::version) throw std::runtime_error("the package with the data was made for another version of the program; make it anew");
    const std::uint32_t count = numbers.low_first(4);
    const std::uint32_t size = numbers.low_first(4);
    std::vector<std::uint8_t> list(size);
    source_(package::head_size, list);
    if (package::checksum(list) != numbers.low_first(4)) throw std::runtime_error("the package with the data is damaged; copy it again");
    PackReader entries(list);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::string name;
        Place place;
        entries(name, place.from, place.size, place.stored, place.sum);
        places_.emplace_hint(places_.end(), std::move(name), place);
    }
    languages_ = unpacked<std::vector<std::string>>(package::languages_name);
    voices_ = unpacked<std::vector<std::string>>(package::voices_name);
    music_ = unpacked<std::vector<std::string>>(package::music_name);
    speak(languages_.front());
}

std::vector<std::uint8_t> PackageAssets::entry(const std::string& name) const {
    const auto found = places_.find(name);
    if (found == places_.end()) throw std::runtime_error("the package has no " + name);
    const Place& place = found->second;
    std::vector<std::uint8_t> stored(place.stored);
    source_(place.from, stored);
    if (!place.checked && package::checksum(stored) != place.sum) throw std::runtime_error("the package with the data is damaged at " + name + "; copy it again");
    place.checked = true;
    if (place.stored == place.size) return stored;
    std::vector<std::uint8_t> bytes(place.size);
    unsqueeze(stored, bytes);
    return bytes;
}

std::vector<std::string> PackageAssets::names() const {
    std::vector<std::string> result;
    for (const auto& [name, place] : places_) result.push_back(name);
    return result;
}

std::vector<PackagePart> PackageAssets::wanted_often() const {
    std::map<std::uint32_t, std::uint32_t> sizes;  // by their places
    for (const auto& [name, place] : places_)
        if (!package::is_sound(name) && (package::is_shared(name) || name.starts_with(package::own_name(language_, {})))) sizes[place.from] = place.stored;
    std::vector<PackagePart> parts;
    for (const auto& [from, size] : sizes) {
        if (!parts.empty() && parts.back().from + parts.back().size == from)
            parts.back().size += size;
        else
            parts.push_back({from, size});
    }
    return parts;
}

void PackageAssets::speak(const std::string& language) {
    if (std::ranges::find(languages_, language) == languages_.end()) throw std::runtime_error("the package does not speak " + language);
    language_ = language;
}

std::string PackageAssets::spoken(const std::string& name) const {
    std::string own = package::own_name(language_, name);
    return places_.contains(own) ? own : name;
}

template <class T>
T PackageAssets::unpacked(const std::string& name) const {
    const auto bytes = entry(spoken(name));
    PackReader reader(bytes);
    T value{};
    reader(value);
    return value;
}

Picture PackageAssets::picture(const std::string& name) const { return unpacked<Picture>("picture/" + name); }
ByteTiles PackageAssets::byte_tiles(const std::string& name) const { return unpacked<ByteTiles>("byte-tiles/" + name); }
Json PackageAssets::table(const std::string& name) const { return PackedJson::read(entry(spoken("table/" + name))); }
Json PackageAssets::texts(const std::string& book) const { return PackedJson::read(entry(spoken("texts/" + book))); }
Json PackageAssets::level(const std::string& name) const { return PackedJson::read(entry(spoken("level/" + name))); }
sound::SoundLibrary PackageAssets::sounds() const { return unpack_library(entry(package::sounds_name)); }
sound::SoundLibrary PackageAssets::sounds_of_voices(const std::string& spoken) const { return unpack_library(entry(package::voices_of(spoken))); }
sound::SoundLibrary PackageAssets::sounds_of_music(const std::string& whose, const sound::SoundLibrary& common) const {
    return unpack_library(entry(package::music_of(whose)), common);
}
std::vector<std::string> PackageAssets::sheets_of_animations() const { return unpacked<std::vector<std::string>>("sheets-of-animations"); }
SpriteSheet PackageAssets::sprite_sheet(const std::string& name) const { return unpacked<SpriteSheet>("sheet/" + name); }
std::vector<std::vector<Colour>> PackageAssets::sprite_colours() const { return unpacked<std::vector<std::vector<Colour>>>("sprite-colours"); }
std::shared_ptr<const Blocks<std::uint16_t>> PackageAssets::picture_blocks(const std::string& name) const {
    return std::make_shared<Blocks<std::uint16_t>>(unpacked<Blocks<std::uint16_t>>("picture-blocks/" + name));
}
std::shared_ptr<const Blocks<std::uint8_t>> PackageAssets::ground_blocks(const std::string& name) const {
    return std::make_shared<Blocks<std::uint8_t>>(unpacked<Blocks<std::uint8_t>>("ground-blocks/" + name));
}
std::vector<std::uint8_t> PackageAssets::level_tiles(const std::string& name, int part) const { return unpacked<std::vector<std::uint8_t>>(package::part_of(name, part)); }
TileCycle PackageAssets::moving_tiles(const std::string& name) const { return unpacked<TileCycle>("moving-tiles/" + name); }

}  // namespace engine
