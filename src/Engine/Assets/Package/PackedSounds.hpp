#pragma once
// How songs, instruments and recordings lie in a package. Songs know their instruments and those their recordings; there by name.
#include "Engine/Assets/Package/Packing.hpp"

namespace engine {

template <class Map, class T>
std::string name_of(const Map& all, const T* wanted) {
    for (const auto& [name, value] : all)
        if (&value == wanted) return name;
    return {};
}

// Its recording is in one of the two
template <class Pack>
void pack_instrument(Pack& go, sound::Instrument& instrument, const sound::SoundLibrary& library, const sound::SoundLibrary& common) {
    go(instrument.kind, instrument.square, instrument.shape, instrument.key, instrument.side);
    sound::Envelope& envelope = instrument.envelope;
    go(envelope.attack, envelope.decay, envelope.sustain, envelope.release);
    std::string recording;
    if constexpr (!Pack::reads) {
        recording = name_of(library.recordings, instrument.recording);
        if (recording.empty()) recording = name_of(common.recordings, instrument.recording);
    }
    go(recording);
    if (recording.empty()) return;
    const auto own = library.recordings.find(recording);
    instrument.recording = own != library.recordings.end() ? &own->second : &common.recordings.at(recording);
}

template <class Pack>
void pack(Pack& go, sound::Recording& recording) {
    go(recording.rate, recording.loop_start, recording.samples);
}
template <class Pack>
void pack(Pack& go, sound::TrackEvent& event) {
    go(event.tick, event.kind, event.value, event.velocity, event.length);
}
template <class Pack>
void pack(Pack& go, sound::SongTrack::Loop& loop) {
    auto event = static_cast<std::uint32_t>(loop.event);
    go(event, loop.tick);
    loop.event = event;
}
template <class Pack>
void pack(Pack& go, sound::SongTrack& track) {
    go(track.events, track.end, track.loop);
}

}  // namespace engine
