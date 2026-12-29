#pragma once
// Plays the songs and sounds of the game: four players, each for one song at a time, share the voices.
#include "Engine/Audio/Music/Track.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace engine::sound {

class SongPlayer {
public:
    void prepare(int tracks, Owner first_owner);

    void start(const Song& song, Voices& voices);
    void stop(Voices& voices);
    void forget(Voices& voices);  // and as if there had never been a song
    void go_on() { playing_ = true; }
    void fade_out(int steps);  // so many steps for each sixteenth of the loudness
    void set_pace(int pace) { pace_ = pace; }  // 256 is normal

    void step(Voices& voices);

    const Song* song() const { return song_; }  // the last one, nullptr if there was none
    int priority() const { return song_ == nullptr ? 0 : song_->priority; }
    bool playing() const { return playing_; }
    // One bit for each track that has not ended
    std::uint32_t tracks() const { return tracks_on_; }
    int ticks() const { return ticks_; }  // since the start
    int time() const { return time_; }    // since the last tick, a tick is 150

private:
    void fade(Voices& voices);

    std::vector<Track> tracks_;
    const Song* song_ = nullptr;
    bool playing_ = false;
    std::uint32_t tracks_on_ = 0;
    int tempo_ = 150;
    int pace_ = 256;
    int time_ = 0;
    int ticks_ = 0;
    int fade_steps_ = 0;
    int fade_wait_ = 0;
    int fade_left_ = 0;
};

class SoundMachine {
public:
    void open(const SoundLibrary& library);  // it has to stay

    // Other content for some of its songs. Whoever of them is heard stops at once
    void exchange(SoundLibrary& library, SoundLibrary& others);

    void start_again();  // everything ends and is as after open

    void start(int song);
    void start_or_change(int song);    // nothing happens if it plays already
    void start_or_continue(int song);  // the same, but a song that was stopped goes on
    // Only if nothing more important plays in its place; `or_equal`: what is as important keeps its place too
    void start_effect(int song, bool or_equal = false);
    bool is_music(int song) { return &entry(song).player == &players_.front(); }
    // Whether the player of this song plays something
    bool busy(int song) { return entry(song).player.playing(); }
    void stop(int song);
    void stop_all();
    void fade_out(int steps);  // everything, so many steps for each sixteenth of the loudness

    SongPlayer& player(int number) { return players_[static_cast<std::size_t>(number)]; }
    void stop_player(int number) { player(number).stop(voices_); }

    // Everything for the next 1/60 second. Then take says what is to be heard in it, in however many samples (pairs of left and right), and add_to mixes it at once.
    void step();
    MixRequest take(std::size_t pairs);
    void add_to(std::span<int> samples);

    const Voices& voices() const { return voices_; }
    Voices& voices() { return voices_; }

private:
    struct Entry {
        const Song& song;
        SongPlayer& player;
    };
    Entry entry(int song);

    const SoundLibrary* library_ = nullptr;
    std::array<SongPlayer, 4> players_;
    Voices voices_;
    bool ready_ = false;
};

}  // namespace engine::sound
