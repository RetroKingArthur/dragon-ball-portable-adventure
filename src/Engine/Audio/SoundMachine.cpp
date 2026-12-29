#include "Engine/Audio/SoundMachine.hpp"

#include <algorithm>
#include <utility>

namespace engine::sound {
namespace {

constexpr int ticks_at = 150;  // a tempo of 150 is one tick for each step
constexpr int full_fade = 256;

}  // namespace

void SongPlayer::prepare(int tracks, Owner first_owner) {
    *this = SongPlayer{};
    for (int i = 0; i < tracks; ++i) tracks_.emplace_back(first_owner + i);
}

void SongPlayer::start(const Song& song, Voices& voices) {
    song_ = &song;
    playing_ = true;
    tracks_on_ = 0;
    tempo_ = ticks_at;
    pace_ = 256;
    time_ = 0;
    ticks_ = 0;
    fade_steps_ = 0;
    for (std::size_t i = 0; i < tracks_.size(); ++i) {
        tracks_[i].stop(voices);
        if (i < song.tracks.size()) tracks_[i].start(song.tracks[i]);
    }
}

void SongPlayer::stop(Voices& voices) {
    playing_ = false;
    for (Track& track : tracks_) track.silence(voices);
}

void SongPlayer::forget(Voices& voices) {
    stop(voices);
    song_ = nullptr;
    tracks_on_ = 0;
}

void SongPlayer::fade_out(int steps) {
    fade_steps_ = steps;
    fade_wait_ = steps;
    fade_left_ = full_fade;
}

void SongPlayer::fade(Voices& voices) {
    if (fade_steps_ == 0 || --fade_wait_ != 0) return;
    fade_wait_ = fade_steps_;
    fade_left_ -= full_fade / 16;
    if (fade_left_ <= 0) {
        for (Track& track : tracks_) track.stop(voices);
        playing_ = false;
        tracks_on_ = 0;
        fade_steps_ = 0;
        return;
    }
    for (Track& track : tracks_)
        if (track.plays()) track.fade(fade_left_ / 4);
}

void SongPlayer::step(Voices& voices) {
    if (!playing_) return;
    fade(voices);
    if (!playing_) return;
    time_ += tempo_ * pace_ >> 8;
    while (time_ >= ticks_at) {
        tracks_on_ = 0;
        for (std::size_t i = 0; i < tracks_.size(); ++i) {
            if (!tracks_[i].plays()) continue;
            tracks_on_ |= 1U << i;
            if (const int tempo = tracks_[i].tick(*song_, voices); tempo != 0) tempo_ = tempo;
        }
        if (tracks_on_ == 0) {
            playing_ = false;
            return;
        }
        ++ticks_;
        time_ -= ticks_at;
    }
    for (Track& track : tracks_) track.update(voices);
}

void SoundMachine::open(const SoundLibrary& library) {
    library_ = &library;
    start_again();
}

void SoundMachine::exchange(SoundLibrary& library, SoundLibrary& others) {
    for (SongPlayer& player : players_)
        for (const auto& [name, song] : others.songs)
            if (player.song() == &library.songs.at(name)) player.forget(voices_);
    library.exchange(others);
    for (const auto& [name, recording] : others.recordings) voices_.stop(recording);
}

void SoundMachine::start_again() {
    voices_ = Voices{};
    Owner owner = 0;
    for (std::size_t i = 0; i < players_.size(); ++i) {
        players_[i].prepare(library_->tracks_of_players[i], owner);
        owner += library_->tracks_of_players[i];
    }
}

SoundMachine::Entry SoundMachine::entry(int song) {
    const SoundLibrary::Number& number = library_->numbers.at(static_cast<std::size_t>(song));
    return {*number.song, player(number.player)};
}

void SoundMachine::start(int song) {
    const Entry found = entry(song);
    found.player.start(found.song, voices_);
}

void SoundMachine::start_or_change(int song) {
    const Entry found = entry(song);
    if (found.player.song() != &found.song || found.player.tracks() == 0 || !found.player.playing()) found.player.start(found.song, voices_);
}

void SoundMachine::start_or_continue(int song) {
    const Entry found = entry(song);
    if (found.player.song() != &found.song || found.player.tracks() == 0)
        found.player.start(found.song, voices_);
    else
        found.player.go_on();
}

void SoundMachine::start_effect(int song, bool or_equal) {
    const Entry found = entry(song);
    const int now = found.player.priority();
    if (!found.player.playing() || now < found.song.priority || (now == found.song.priority && !or_equal)) found.player.start(found.song, voices_);
}

void SoundMachine::stop(int song) {
    const Entry found = entry(song);
    if (found.player.song() == &found.song) found.player.stop(voices_);
}

void SoundMachine::fade_out(int steps) {
    for (SongPlayer& player : players_) player.fade_out(steps);
}

void SoundMachine::stop_all() {
    for (SongPlayer& player : players_) player.stop(voices_);
}

void SoundMachine::step() {
    if (ready_) take(0);  // nobody wanted to hear the last one, the time goes on all the same
    for (SongPlayer& player : players_) player.step(voices_);
    voices_.step();
    ready_ = true;
}

MixRequest SoundMachine::take(std::size_t pairs) {
    const bool ready = std::exchange(ready_, false);
    return ready ? voices_.take(pairs) : MixRequest{.pairs = static_cast<std::uint32_t>(pairs)};
}

void SoundMachine::add_to(std::span<int> samples) { sound::add_to(samples, take(samples.size() / 2)); }

}  // namespace engine::sound
