#include "Engine/Audio/Music/Song.hpp"

#include <utility>

namespace engine::sound {
namespace {

// What moves from one map to the other stays where it is in the memory, for those who point to it
template <class Map>
void exchange_entries(Map& one, Map& other) {
    Map before;
    for (const auto& [name, value] : other)
        if (auto known = one.extract(name)) before.insert(std::move(known));
    one.merge(other);
    other = std::move(before);
}

}  // namespace

void SoundLibrary::exchange(SoundLibrary& others) {
    exchange_entries(recordings, others.recordings);
    exchange_entries(instruments, others.instruments);
    for (auto& [name, song] : others.songs) std::swap(songs.at(name), song);  // the numbers point to them
}

}  // namespace engine::sound
