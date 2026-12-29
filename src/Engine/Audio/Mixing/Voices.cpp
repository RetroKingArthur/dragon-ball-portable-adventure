#include "Engine/Audio/Mixing/Voices.hpp"

#include <algorithm>
#include <cmath>

namespace engine::sound {
namespace {

constexpr double steps_per_second = 16777216.0 / 280896.0;
constexpr double one_pitch_rate = 264 * steps_per_second;  // samples of a recording in a second at its own pitch

// Loudness 255 of a recording is three quarters of the loudest that is possible, as loud as the original in the emulator
constexpr int recording_volume = (3 << (volume_bits - 2)) / 255;
constexpr int square_volume = (3 << (volume_bits - 2)) / 15 / 4;  // for each level; a quarter of a recording

constexpr int sustain_pause = 7;

double keys(Pitch pitch) { return pitch.key + pitch.fine / 256.0; }

}  // namespace

void Voice::start(const Note& note, std::uint32_t age) {
    note_ = note;
    phase_ = Phase::begin;
    ends_ = false;
    level_ = 0;
    age_ = age;
    right_ = 0;
    left_ = 0;
}

void Voice::end() {
    if (phase_ == Phase::begin)
        ends_ = true;
    else if (phase_ != Phase::silent)
        phase_ = Phase::release;
}

void Voice::tick() {
    if (note_.length != 0 && --note_.length == 0) end();
}

void RecordingVoice::step() {
    const Envelope& envelope = note_.instrument.envelope;
    switch (phase_) {
    case Phase::silent: return;
    case Phase::begin:
        if (ends_) {
            phase_ = Phase::silent;
            return;
        }
        place_ = 0;
        length_ = 0;
        phase_ = Phase::attack;
        [[fallthrough]];
    case Phase::attack:
        level_ += envelope.attack;
        if (level_ >= 255) {
            level_ = 255;
            phase_ = Phase::decay;
        }
        break;
    case Phase::decay:
        level_ = level_ * envelope.decay >> 8;
        if (level_ <= envelope.sustain) {
            level_ = envelope.sustain;
            phase_ = level_ == 0 ? Phase::silent : Phase::sustain;
        }
        break;
    case Phase::sustain: break;
    case Phase::release:
        level_ = level_ * envelope.release >> 8;
        if (level_ == 0) phase_ = Phase::silent;
        break;
    }
}

// How many samples of the recording one step takes, in 1 / 2^32
std::uint64_t RecordingVoice::length_of_step() {
    const int pitch = note_.pitch.key * 256 + note_.pitch.fine;
    if (length_ != 0 && pitch == length_pitch_) return length_;
    const Recording& recording = *note_.instrument.recording;
    const double rate = note_.instrument.kind == Instrument::Kind::recording_at_one_pitch ? one_pitch_rate : recording.rate * std::exp2((keys(note_.pitch) - 60) / 12);
    length_pitch_ = pitch;
    length_ = static_cast<std::uint64_t>(rate / steps_per_second * whole);
    return length_;
}

void RecordingVoice::take(MixRequest& request) {
    if (!sounds() || phase_ == Phase::begin) return;
    const Recording& recording = *note_.instrument.recording;
    const auto size = static_cast<std::uint32_t>(recording.samples.size());
    const std::uint32_t loop_start = std::min(recording.loop_start.value_or(size), size);
    const std::uint64_t length = length_of_step();
    if (request.pairs != 0) {
        RecordingPart& part = request.recordings[request.recording_count++];
        part = {.samples = recording.samples.data(), .size = size, .loop_start = loop_start, .place = place_, .pace = length / request.pairs};
        part.right = {right_, (level_ * note_.loudness.right >> 8) * recording_volume};
        part.left = {left_, (level_ * note_.loudness.left >> 8) * recording_volume};
        right_ = part.right.after(request.pairs);
        left_ = part.left.after(request.pairs);
    }
    place_ += length;
    const auto at = static_cast<std::uint32_t>(place_ >> 32);
    if (at < size) return;
    if (loop_start < size)
        place_ = static_cast<std::uint64_t>(loop_start + (at - loop_start) % (size - loop_start)) << 32 | static_cast<std::uint32_t>(place_);
    else
        phase_ = Phase::silent;
}

int SquareVoice::goal() const { return std::min((note_.loudness.right + note_.loudness.left) >> 4, 15); }

int SquareVoice::sustained() const { return (goal() * note_.instrument.envelope.sustain + 15) >> 4; }

void SquareVoice::enter(Phase phase) {
    const Envelope& envelope = note_.instrument.envelope;
    phase_ = phase;
    if (phase == Phase::attack) {
        level_ = 0;
        counter_ = envelope.attack;
        if (counter_ == 0) enter(Phase::decay);
    } else if (phase == Phase::decay) {
        level_ = goal();
        counter_ = envelope.decay;
        if (counter_ == 0) enter(Phase::sustain);
    } else if (phase == Phase::sustain) {
        level_ = sustained();
        counter_ = sustain_pause;
        if (envelope.sustain == 0) phase_ = Phase::silent;
    } else if (phase == Phase::release) {
        counter_ = envelope.release;
        if (counter_ == 0) phase_ = Phase::silent;
    }
}

// The level goes one up or down each time the counter has run down
void SquareVoice::count() {
    if (counter_ == 0) {
        const Envelope& envelope = note_.instrument.envelope;
        switch (phase_) {
        case Phase::attack:
            counter_ = envelope.attack;
            if (++level_ >= goal()) enter(Phase::decay);
            break;
        case Phase::decay:
            counter_ = envelope.decay;
            if (--level_ <= sustained()) enter(Phase::sustain);
            break;
        case Phase::sustain:
            level_ = sustained();  // a new loudness is heard only now
            counter_ = sustain_pause;
            break;
        case Phase::release:
            counter_ = envelope.release;
            if (--level_ <= 0) phase_ = Phase::silent;
            break;
        default: break;
        }
    }
    --counter_;
}

void SquareVoice::step(bool twice) {
    if (phase_ == Phase::silent) return;
    if (phase_ == Phase::begin) {
        if (ends_) {
            phase_ = Phase::silent;
            return;
        }
        enter(Phase::attack);
        --counter_;
    } else if (phase_ == Phase::release && !releases_) {
        releases_ = true;
        enter(Phase::release);
        --counter_;
    } else {
        count();
    }
    if (phase_ != Phase::release) releases_ = false;
    if (twice) count();
}

// How many waves one step has
float SquareVoice::waves_of_step() {
    const int pitch = note_.pitch.key * 256 + note_.pitch.fine;
    if (waves_ != 0 && pitch == waves_pitch_) return waves_;
    const double wanted = 440 * std::exp2((keys(note_.pitch) - 69) / 12);
    const double frequency = 131072 / std::clamp(std::round(131072 / wanted), 1.0, 2048.0);
    waves_pitch_ = pitch;
    waves_ = static_cast<float>(frequency / steps_per_second);
    return waves_;
}

void SquareVoice::take(MixRequest& request) {
    if (!sounds() || phase_ == Phase::begin || request.pairs == 0) return;
    constexpr float parts[]{0.125F, 0.25F, 0.5F, 0.75F};
    const int both = std::max(note_.loudness.right, note_.loudness.left);
    // Only right, only left or in the middle
    const int volume = level_ * square_volume;
    SquarePart& part = request.squares[request.square_count++];
    part = {.place = place_, .pace = std::min(waves_of_step() / static_cast<float>(request.pairs), 0.49F), .high = parts[note_.instrument.shape]};
    part.right = {right_, note_.loudness.right <= both / 2 && note_.loudness.right != both ? 0 : volume};
    part.left = {left_, note_.loudness.left <= both / 2 && note_.loudness.left != both ? 0 : volume};
    right_ = part.right.after(request.pairs);
    left_ = part.left.after(request.pairs);
    place_ = place_after(part, request.pairs);
}

Voice* Voices::place_for(const Note& note) {
    if (note.instrument.kind == Instrument::Kind::silent) return nullptr;
    if (note.instrument.kind == Instrument::Kind::square) {
        Voice& voice = squares_[static_cast<std::size_t>(note.instrument.square)];
        if (!voice.sounds() || voice.ending()) return &voice;
        const Note& old = voice.note();
        const bool more_important = old.priority > note.priority || (old.priority == note.priority && old.owner < note.owner);
        return more_important ? nullptr : &voice;
    }
    // A free one, else the least important of those that end already, else the least important one that is not above the new note
    Voice* found = nullptr;
    int priority = note.priority;
    Owner owner = note.owner;
    for (Voice& voice : recordings_) {
        if (!voice.sounds()) return &voice;
        const bool first_ending = voice.ending() && (found == nullptr || !found->ending());
        if (!first_ending) {
            if (found != nullptr && found->ending() && !voice.ending()) continue;
            const Note& old = voice.note();
            if (old.priority > priority || (old.priority == priority && old.owner < owner)) continue;
        }
        found = &voice;
        priority = voice.note().priority;
        owner = voice.note().owner;
    }
    return found;
}

void Voices::start(const Note& note) {
    if (Voice* voice = place_for(note); voice != nullptr) voice->start(note, ++started_);
}

void Voices::step() {
    // The level of the squares moves 64 times a second: once more in every fifteenth step
    extra_ = extra_ == 0 ? 14 : extra_ - 1;
    for (SquareVoice& voice : squares_) voice.step(extra_ == 0);
    for (RecordingVoice& voice : recordings_) voice.step();
}

MixRequest Voices::take(std::size_t pairs) {
    MixRequest request{.pairs = static_cast<std::uint32_t>(pairs)};
    for (SquareVoice& voice : squares_) voice.take(request);
    for (RecordingVoice& voice : recordings_) voice.take(request);
    return request;
}

void Voices::stop(const Recording& recording) {
    for (Voice& voice : recordings_)
        if (voice.note().instrument.recording == &recording) voice.stop();
}

void Voices::stop_all(Owner owner) {
    for_each(owner, [](Voice& voice) { voice.stop(); });
}

void Voices::end_all(Owner owner) {
    for_each(owner, [](Voice& voice) {
        voice.end();
        voice.belong_to_nobody();
    });
}

void Voices::end_one(Owner owner, int key) {
    Voice* youngest = nullptr;
    for_each(owner, [&](Voice& voice) {
        if (!voice.ending() && voice.note().played_key == key && (youngest == nullptr || voice.age() > youngest->age())) youngest = &voice;
    });
    if (youngest != nullptr) youngest->end();
}

void Voices::tick(Owner owner) {
    for_each(owner, [](Voice& voice) { voice.tick(); });
}

}  // namespace engine::sound
