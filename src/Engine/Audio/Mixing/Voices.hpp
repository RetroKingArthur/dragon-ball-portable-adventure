#pragma once
// The notes that sound now.
#include "Engine/Audio/Mixing/Mixing.hpp"
#include "Engine/Audio/Music/Song.hpp"

#include <array>
#include <cstdint>
#include <span>

namespace engine::sound {

// Which track a note belongs to. A later track is a larger number.
using Owner = int;
constexpr Owner nobody = -1;  // its track has ended, and the note only fades

struct Pitch {
    int key = 0;
    int fine = 0;  // 1/256 of a key
};

struct Loudness {
    int right = 0;  // 0 to 255
    int left = 0;
};

struct Note {
    Owner owner = 0;
    int priority = 0;
    int played_key = 0;  // the one that ends the note
    int velocity = 0;
    int length = 0;  // in ticks of the song, 0: until it is ended
    Instrument instrument;
    Pitch pitch;
    Loudness loudness;
};

class Voice {
public:
    enum class Phase : std::uint8_t { silent, begin, attack, decay, sustain, release };

    bool sounds() const { return phase_ != Phase::silent; }
    bool ending() const { return phase_ == Phase::release; }
    const Note& note() const { return note_; }
    int level() const { return level_; }
    std::uint32_t age() const { return age_; }

    void start(const Note& note, std::uint32_t age);
    void stop() { phase_ = Phase::silent; }
    void end();
    void tick();  // the length of the note, in the time of the song
    void belong_to_nobody() { note_.owner = nobody; }
    void change(Loudness loudness) { note_.loudness = loudness; }
    void change(Pitch pitch) { note_.pitch = pitch; }

protected:
    Note note_;
    Phase phase_ = Phase::silent;
    bool ends_ = false;  // ended before it began
    int level_ = 0;
    std::uint32_t age_ = 0;
    int right_ = 0;  // what the last sample is multiplied with
    int left_ = 0;
};

// Plays a recording
class RecordingVoice : public Voice {
public:
    void step();  // the loudness for the next 1/60 second
    void take(MixRequest& request);  // writes down what is to be heard, and goes on by a step

private:
    static constexpr double whole = 4294967296.0;
    std::uint64_t length_of_step();

    std::uint64_t place_ = 0;  // in the recording, in 1 / 2^32
    std::uint64_t length_ = 0;  // of a step at length_pitch_, 0: not known yet
    int length_pitch_ = 0;
};

// Makes a square wave
class SquareVoice : public Voice {
public:
    void step(bool twice);
    void take(MixRequest& request);

private:
    int goal() const;
    int sustained() const;
    void enter(Phase phase);
    void count();
    int counter_ = 0;
    bool releases_ = false;
    float waves_of_step();
    float place_ = 0;  // in the wave, 0 to 1
    float waves_ = 0;  // of a step at waves_pitch_, 0: not known yet
    int waves_pitch_ = 0;
};

class Voices {
public:
    // May take the place of a less important note, or not play the new one
    void start(const Note& note);
    void step();
    // The 1/60 second that the last step has prepared, whatever number of samples (pairs of left and right) that is to be
    MixRequest take(std::size_t pairs);

    void stop(const Recording& recording);  // whoever plays it
    void stop_all(Owner owner);
    // The youngest note of the owner with this key
    void end_one(Owner owner, int key);
    void end_all(Owner owner);  // and lets them go: what the track plays next does not touch them
    void tick(Owner owner);
    template <class Function>
    void for_each(Owner owner, Function function) {
        for (Voice& voice : recordings_)
            if (voice.sounds() && voice.note().owner == owner) function(voice);
        for (Voice& voice : squares_)
            if (voice.sounds() && voice.note().owner == owner) function(voice);
    }

private:
    Voice* place_for(const Note& note);
    std::array<RecordingVoice, most_recordings> recordings_;
    std::array<SquareVoice, most_squares> squares_;
    std::uint32_t started_ = 0;
    int extra_ = 0;
};

}  // namespace engine::sound
