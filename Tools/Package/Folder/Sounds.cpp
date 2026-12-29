// Songs from MIDI files, recordings from WAV files, instruments and lists from JSON files
#include "Tools/Package/Folder/Files.hpp"
#include "Tools/Package/Folder/FolderAssets.hpp"
#include "Tools/Package/Formats/Midi.hpp"
#include "Tools/Package/Formats/Wav.hpp"

namespace tools {

using namespace engine;
namespace {

using namespace sound;

class SoundReader {
public:
    // `common`: has the recordings that are not in this folder
    explicit SoundReader(std::filesystem::path folder, const SoundLibrary* common = nullptr) : folder_(std::move(folder)), common_(common), table_(read_json(folder_ / "songs.json")) {}

    SoundLibrary read() {
        std::size_t player = 0;
        if (const Json* const tracks = table_.find("tracks_of_players"); tracks != nullptr)
            for (const Json& count : tracks->list()) library_.tracks_of_players.at(player++) = count.whole();
        for (const auto& [name, song] : table_["songs"].members()) {
            Song& made = library_.songs[name];
            made.priority = song["priority"].whole();
            made.tracks = read_midi(read_file(folder_ / "songs" / (name + ".mid")));
            if (!song["instruments"].empty()) made.instruments = &instruments(song["instruments"].text());
        }
        // The songs of the voices and of the music are in other folders: here they stay empty
        if (const Json* const numbers = table_.find("numbers"); numbers != nullptr)
            for (const Json& number : numbers->list()) library_.numbers.push_back({&library_.songs[number["song"].text()], number["player"].whole()});
        return std::move(library_);
    }

private:
    const Instruments& instruments(const std::string& name) {
        const auto [place, is_new] = library_.instruments.try_emplace(name);
        if (!is_new) return place->second;
        const Json file = read_json(folder_ / "instruments" / (name + ".json"));
        for (const auto& [number, entry] : file.members()) {
            if (const Json* drums = entry.find("drums"); drums != nullptr)
                for (const auto& [key, drum] : drums->members()) place->second.set_drum(std::stoi(number), std::stoi(key), instrument(drum));
            else
                place->second.set(std::stoi(number), instrument(entry));
        }
        return place->second;
    }

    Instrument instrument(const Json& entry) {
        Instrument result;
        const Json& envelope = entry["envelope"];
        const auto part = [&](const char* name) { return static_cast<std::uint8_t>(envelope[name].whole()); };
        result.envelope = {part("attack"), part("decay"), part("sustain"), part("release")};
        if (const Json* square = entry.find("square"); square != nullptr) {
            result.kind = Instrument::Kind::square;
            result.square = square->whole() - 1;
            result.shape = static_cast<std::uint32_t>(entry["shape"].whole());
        } else {
            result.kind = entry.find("one_pitch") != nullptr ? Instrument::Kind::recording_at_one_pitch : Instrument::Kind::recording;
            result.recording = &recording(entry["recording"].text());
        }
        if (const Json* key = entry.find("key"); key != nullptr) result.key = key->whole();
        if (const Json* side = entry.find("side"); side != nullptr) result.side = side->whole();
        return result;
    }

    const Recording& recording(const std::string& name) {
        const std::filesystem::path file = folder_ / "recordings" / (name + ".wav");
        // First its own: the other music has recordings with the same names, and can be among the common ones now
        if (common_ != nullptr && !std::filesystem::exists(file)) return common_->recordings.at(name);
        const auto [place, is_new] = library_.recordings.try_emplace(name);
        if (!is_new) return place->second;
        place->second = read_wav(read_file(file));
        if (const Json* rate = table_["exact_rates"].find(name); rate != nullptr) place->second.rate = rate->number();
        return place->second;
    }

    std::filesystem::path folder_;
    const SoundLibrary* common_;
    Json table_;
    SoundLibrary library_;
};

}  // namespace

SoundLibrary FolderAssets::sounds() const { return SoundReader(folder_ / "sounds").read(); }
SoundLibrary FolderAssets::sounds_of_voices(const std::string& spoken) const { return SoundReader(folder_ / "voices" / spoken).read(); }
SoundLibrary FolderAssets::sounds_of_music(const std::string& whose, const SoundLibrary& common) const { return SoundReader(folder_ / "music" / whose, &common).read(); }

}  // namespace tools
