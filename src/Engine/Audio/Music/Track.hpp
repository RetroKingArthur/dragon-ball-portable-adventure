#pragma once
// One track of a song: goes through its events and plays its notes.
#include "Engine/Audio/Mixing/Voices.hpp"

#include <cstdint>
#include <optional>

namespace engine::sound {

class Track {
public:
    explicit Track(Owner owner) : owner_(owner) {}
    void start(const SongTrack& track);
    void stop(Voices& voices);
    void silence(Voices& voices) { voices.stop_all(owner_); }  // but it can go on
    bool plays() const { return plays_; }

    // One tick of the song. Returns a new tempo, or 0.
    int tick(const Song& song, Voices& voices);
    // Tells the notes about changes, after all ticks of this step
    void update(Voices& voices);
    void fade(int volume);  // 0 to 64

private:
    // The next event of this tick. False when there is none.
    bool run_event(const Song& song, Voices& voices, int& tempo);
    void end_or_loop(Voices& voices);
    void set(TrackEvent::Kind kind, int value);
    void play(const Song& song, Voices& voices, const TrackEvent& event);
    void swing();
    void rest_swing();
    void swing_changed() { (swings_ == Swing::pitch ? pitch_changed_ : loudness_changed_) = true; }
    Pitch pitch(int key) const;
    Loudness loudness(int velocity, int side) const;

    enum class Swing : std::uint8_t { pitch, volume, side };

    bool plays_ = false;
    bool fresh_ = false;  // no tick yet
    Owner owner_;
    const SongTrack* track_ = nullptr;
    std::size_t next_ = 0;  // event
    int now_ = 0;           // tick

    std::optional<int> instrument_;  // none until the song names one
    int priority_ = 0;
    int higher_ = 0;  // keys
    int volume_ = 0;
    int fade_ = 64;
    int side_ = 0;
    int bend_ = 0;
    int bend_range_ = 2;
    int tune_ = 0;

    Swing swings_ = Swing::pitch;
    int swing_width_ = 0;
    int swing_speed_ = 22;
    int swing_delay_ = 0;
    int swing_wait_ = 0;
    std::uint8_t swing_place_ = 0;
    int swing_now_ = 0;

    bool pitch_changed_ = false;
    bool loudness_changed_ = false;
};

}  // namespace engine::sound
