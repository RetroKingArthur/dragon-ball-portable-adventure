#include "Tools/Package/Formats/Midi.hpp"

#include "Engine/Assets/Formats/Bytes.hpp"

#include <cmath>
#include <deque>

namespace tools {

using namespace engine;
namespace {

using sound::SongTrack;
using sound::TrackEvent;
using Kind = TrackEvent::Kind;

constexpr int ticks_in_quarter = 24;
constexpr int ended_by_command = 127;  // velocity of a note off: the length of the note was not known before
constexpr int middle = 64;

std::uint32_t read_length(ByteReader& file) {
    std::uint32_t value = 0;
    while (true) {
        const std::uint8_t byte = file.byte();
        value = value << 7 | (byte & 0x7fu);
        if (byte < 0x80) return value;
    }
}

class TrackReader {
public:
    explicit TrackReader(std::span<const std::uint8_t> bytes) : file_(bytes) {}

    SongTrack read() {
        std::uint8_t status = 0;
        while (!file_.at_end()) {
            tick_ += static_cast<int>(read_length(file_));
            if (file_.peek() >= 0x80) status = file_.byte();
            if (status == 0xff) {
                if (!read_meta()) break;
            } else if (status >= 0xf0) {
                file_.take(read_length(file_));  // meant for one machine only
            } else {
                read_message(status >> 4);
            }
        }
        if (!looped_) {
            track_.end = tick_;
            track_.loop.reset();
        }
        return track_;
    }

private:
    void add(Kind kind, int value, int velocity = 0) {
        if (!looped_) track_.events.push_back({tick_, kind, value, velocity, 0});
    }

    // False at the end of the track
    bool read_meta() {
        constexpr int marker = 6, end_of_track = 0x2f, tempo = 0x51;
        constexpr double minute = 60e6;
        const int kind = file_.byte();
        const std::uint32_t size = read_length(file_);
        if (kind == end_of_track) return false;
        if (kind == tempo) {
            add(Kind::tempo, static_cast<int>(std::lround(minute / file_.high_first(3))));
        } else if (const auto text = file_.letters(size); kind == marker) {
            if (text == "loopStart") track_.loop = {track_.events.size(), tick_};
            if (text == "loopEnd" && track_.loop) {
                looped_ = true;
                track_.end = tick_;
            }
        }
        return true;
    }

    void read_message(int kind) {
        const int first = file_.byte();
        const int second = kind == 0xc || kind == 0xd ? 0 : file_.byte();
        switch (kind) {
        case 0x8: end_note(first, second); break;
        case 0x9:
            if (second == 0) {
                end_note(first, middle);
            } else if (!looped_) {
                waiting_[first].push_back(track_.events.size());
                add(Kind::note, first, second);
            }
            break;
        case 0xb: control(first, second); break;
        case 0xc: add(Kind::instrument, first); break;
        case 0xe: add(Kind::bend, second); break;
        default: break;
        }
    }

    // The first note with this key gets its length
    void end_note(int key, int velocity) {
        auto& waiting = waiting_[key];
        if (velocity == ended_by_command) add(Kind::end_note, key);
        if (waiting.empty()) return;
        TrackEvent& note = track_.events[waiting.front()];
        if (velocity != ended_by_command) note.length = tick_ - note.tick;
        waiting.pop_front();
    }

    void control(int number, int value) {
        switch (number) {
        case 1: add(Kind::swing_width, value); break;
        case 7: add(Kind::volume, value); break;
        case 10: add(Kind::side, value); break;
        case 22: add(Kind::swing_kind, value); break;
        case 23: add(Kind::priority, value); break;
        case 76: add(Kind::swing_speed, value); break;
        case 78: add(Kind::swing_delay, value); break;
        case 100: registered_ = value; break;
        case 6:
            if (registered_ == 0) add(Kind::bend_range, value);
            if (registered_ == 1) add(Kind::tune, value);
            if (registered_ == 2) add(Kind::higher, value - middle);
            break;
        default: break;
        }
    }

    ByteReader file_;
    SongTrack track_;
    int tick_ = 0;
    bool looped_ = false;  // behind the end of the loop there are only ends of notes
    int registered_ = -1;
    std::map<int, std::deque<std::size_t>> waiting_;  // notes without an end, by key
};

}  // namespace

std::vector<SongTrack> read_midi(std::span<const std::uint8_t> bytes) {
    ByteReader file(bytes);
    if (file.letters(4) != "MThd") throw std::runtime_error("not a MIDI file");
    ByteReader head(file.take(file.high_first(4)));
    head.take(2);
    const std::uint32_t count = head.high_first(2);
    if (head.high_first(2) != ticks_in_quarter) throw std::runtime_error("MIDI: a quarter note has to have 24 ticks");
    std::vector<SongTrack> tracks;
    while (tracks.size() < count) {
        const bool is_track = file.letters(4) == "MTrk";
        const auto part = file.take(file.high_first(4));
        if (is_track) tracks.push_back(TrackReader(part).read());
    }
    return tracks;
}

}  // namespace tools
