#pragma once
// Songs, instruments and recordings, and the library that has all of them.
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace engine::sound {

struct Recording {
    double rate = 0;  // samples a second at middle C (key 60)
    std::optional<std::uint32_t> loop_start;  // it goes on there after its end
    std::vector<std::int8_t> samples;
};

// How the loudness of a note goes on, once for each step (1/60 second)
struct Envelope {
    std::uint8_t attack = 0;
    std::uint8_t decay = 0;
    std::uint8_t sustain = 0;
    std::uint8_t release = 0;
};

struct Instrument {
    enum class Kind : std::uint8_t { silent, recording, recording_at_one_pitch, square };
    Kind kind = Kind::silent;
    int square = 0;         // which of the two square waves: only one note can sound on each
    std::uint32_t shape = 0;  // of the square wave: 0 to 3
    const Recording* recording = nullptr;
    Envelope envelope;
    int key = 0;   // at which it sounds
    int side = 0;  // more to the right or left than the track, -128 to 126
};

// The instruments of a song by their number. A set of drums has another one for each key, at its own pitch.
class Instruments {
public:
    void set(int number, const Instrument& instrument) { instruments_[number] = instrument; }
    void set_drum(int number, int key, const Instrument& instrument) { drums_[{number, key}] = instrument; }
    Instrument get(int number, int key) const {
        if (const auto drum = drums_.find({number, key}); drum != drums_.end()) return drum->second;
        const auto found = instruments_.find(number);
        if (found == instruments_.end()) return {};
        Instrument result = found->second;
        result.key = key;
        return result;
    }
    const std::map<int, Instrument>& instruments() const { return instruments_; }
    const std::map<std::pair<int, int>, Instrument>& drums() const { return drums_; }

private:
    std::map<int, Instrument> instruments_;
    std::map<std::pair<int, int>, Instrument> drums_;
};

struct TrackEvent {
    enum class Kind : std::uint8_t {
        note,      // key, velocity, length in ticks (0: until it is ended)
        end_note,  // key
        // All others have a value
        priority,
        tempo,  // quarter notes in a minute
        higher,  // keys
        instrument,
        volume,
        side,  // 0 to 127, 64 is the middle
        bend,  // the same
        bend_range,  // keys
        tune,  // 0 to 127, 64 is the middle, a whole key to each side
        swing_speed,
        swing_delay,
        swing_width,
        swing_kind,  // pitch, volume, side
    };
    int tick = 0;
    Kind kind = Kind::note;
    int value = 0;
    int velocity = 0;
    int length = 0;
};

struct SongTrack {
    struct Loop {
        std::size_t event = 0;
        int tick = 0;
    };
    std::vector<TrackEvent> events;
    int end = 0;  // tick
    std::optional<Loop> loop;  // where it goes on after its end
};

struct Song {
    int priority = 0;
    const Instruments* instruments = nullptr;
    std::vector<SongTrack> tracks;
};

// The songs refer to instruments and those to recordings, all of them stay here
struct SoundLibrary {
    struct Number {
        const Song* song = nullptr;
        int player = 0;
    };
    std::array<int, 4> tracks_of_players{};
    std::map<std::string, Recording> recordings;
    std::map<std::string, Instruments> instruments;
    std::map<std::string, Song> songs;
    std::vector<Number> numbers;  // the game calls songs by number

    // Songs that are there already get another content, together with their instruments and recordings. `others` has what was there before: it has to stay for as long
    // as something of it can still be heard
    void exchange(SoundLibrary& others);

    SoundLibrary() = default;
    SoundLibrary(const SoundLibrary&) = delete;
    SoundLibrary& operator=(const SoundLibrary&) = delete;
    SoundLibrary(SoundLibrary&&) = default;
    SoundLibrary& operator=(SoundLibrary&&) = default;
};

}  // namespace engine::sound
