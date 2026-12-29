#include "Engine/Audio/Music/Track.hpp"

#include <algorithm>

namespace engine::sound {
namespace {

constexpr int middle = 64;

}  // namespace

void Track::start(const SongTrack& track) {
    *this = Track(owner_);
    plays_ = true;
    fresh_ = true;
    track_ = &track;
}

void Track::stop(Voices& voices) {
    voices.stop_all(owner_);
    plays_ = false;
}

void Track::fade(int volume) {
    if (fresh_) return;  // the first tick begins with the full loudness, as in the original
    fade_ = volume;
    loudness_changed_ = true;
}

int Track::tick(const Song& song, Voices& voices) {
    fresh_ = false;
    voices.tick(owner_);
    int tempo = 0;
    while (plays_) {
        if (run_event(song, voices, tempo)) continue;
        if (now_ != track_->end) break;
        end_or_loop(voices);
    }
    if (!plays_) return tempo;
    ++now_;
    swing();
    return tempo;
}

bool Track::run_event(const Song& song, Voices& voices, int& tempo) {
    if (next_ == track_->events.size() || track_->events[next_].tick != now_) return false;
    const TrackEvent& event = track_->events[next_++];
    switch (event.kind) {
    case TrackEvent::Kind::note: play(song, voices, event); break;
    case TrackEvent::Kind::end_note: voices.end_one(owner_, event.value); break;
    case TrackEvent::Kind::tempo: tempo = event.value; break;
    default: set(event.kind, event.value); break;
    }
    return true;
}

void Track::end_or_loop(Voices& voices) {
    if (track_->loop) {
        next_ = track_->loop->event;
        now_ = track_->loop->tick;
    } else {
        voices.end_all(owner_);
        plays_ = false;
    }
}

void Track::set(TrackEvent::Kind kind, int value) {
    switch (kind) {
    case TrackEvent::Kind::priority: priority_ = value; break;
    case TrackEvent::Kind::higher:
        higher_ = value;
        pitch_changed_ = true;
        break;
    case TrackEvent::Kind::instrument: instrument_ = value; break;
    case TrackEvent::Kind::volume:
        volume_ = value;
        loudness_changed_ = true;
        break;
    case TrackEvent::Kind::side:
        side_ = value - middle;
        loudness_changed_ = true;
        break;
    case TrackEvent::Kind::bend:
        bend_ = value - middle;
        pitch_changed_ = true;
        break;
    case TrackEvent::Kind::bend_range:
        bend_range_ = value;
        pitch_changed_ = true;
        break;
    case TrackEvent::Kind::tune:
        tune_ = value - middle;
        pitch_changed_ = true;
        break;
    case TrackEvent::Kind::swing_speed:
        swing_speed_ = value;
        if (value == 0) rest_swing();
        break;
    case TrackEvent::Kind::swing_delay: swing_delay_ = value; break;
    case TrackEvent::Kind::swing_width:
        swing_width_ = value;
        if (value == 0) rest_swing();
        break;
    case TrackEvent::Kind::swing_kind:
        if (swings_ != static_cast<Swing>(value)) {
            swings_ = static_cast<Swing>(value);
            loudness_changed_ = true;
            pitch_changed_ = true;
        }
        break;
    default: break;
    }
}

void Track::play(const Song& song, Voices& voices, const TrackEvent& event) {
    swing_wait_ = swing_delay_;
    if (swing_delay_ != 0) rest_swing();

    Note note;
    note.owner = owner_;
    note.priority = std::min(song.priority + priority_, 255);
    note.played_key = event.value;
    note.velocity = event.velocity;
    note.length = event.length;
    // Without an instrument it takes the first square wave, from whoever has it, and is not heard
    note.instrument.kind = Instrument::Kind::square;
    note.instrument.key = event.value;
    if (instrument_ && song.instruments != nullptr) note.instrument = song.instruments->get(*instrument_, event.value);
    note.pitch = pitch(note.instrument.key);
    note.loudness = loudness(event.velocity, note.instrument.side);
    voices.start(note);
    // As in the original: notes that sound already miss a change that came right before this note
    pitch_changed_ = false;
    loudness_changed_ = false;
}

void Track::rest_swing() {
    swing_place_ = 0;
    swing_now_ = 0;
    swing_changed();
}

// The tone goes up and down (or its loudness, or its side)
void Track::swing() {
    if (swing_speed_ == 0 || swing_width_ == 0) return;
    if (swing_wait_ != 0) {
        --swing_wait_;
        return;
    }
    swing_place_ = static_cast<std::uint8_t>(swing_place_ + swing_speed_);
    // From 0 up to 64, down to -64 and back
    const int height = static_cast<std::int8_t>(swing_place_ - middle) < 0 ? static_cast<std::int8_t>(swing_place_) : 128 - swing_place_;
    const int now = static_cast<std::int8_t>(swing_width_ * height >> 6);
    if (now == swing_now_) return;
    swing_now_ = now;
    swing_changed();
}

Pitch Track::pitch(int key) const {
    int fine = (tune_ + bend_ * bend_range_) * 4 + higher_ * 256;
    if (swings_ == Swing::pitch) fine += swing_now_ * 16;
    return {std::max(key + (fine >> 8), 0), fine & 255};
}

Loudness Track::loudness(int velocity, int side) const {
    int volume = volume_ * fade_ >> 5;
    int to_right = side_ * 2;
    if (swings_ == Swing::volume) volume = volume * (swing_now_ + 128) >> 7;
    if (swings_ == Swing::side) to_right += swing_now_;
    to_right = std::clamp(to_right, -128, 127);
    const int right = (to_right + 128) * volume >> 8;
    const int left = (127 - to_right) * volume >> 8;
    return {std::min(velocity * (128 + side) * right >> 14, 255), std::min(velocity * (127 - side) * left >> 14, 255)};
}

void Track::update(Voices& voices) {
    if (!plays_ || (!pitch_changed_ && !loudness_changed_)) return;
    voices.for_each(owner_, [this](Voice& voice) {
        const Note& note = voice.note();
        if (loudness_changed_) voice.change(loudness(note.velocity, note.instrument.side));
        if (pitch_changed_) voice.change(pitch(note.instrument.key));
    });
    pitch_changed_ = false;
    loudness_changed_ = false;
}

}  // namespace engine::sound
