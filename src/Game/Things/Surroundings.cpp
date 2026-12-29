#include "Game/Things/Surroundings.hpp"

namespace game {

bool Surroundings::is_inside(Body::Pair place, const Area& space) {
    const auto length = [](int value) { return static_cast<std::uint16_t>(value); };
    return Span{place.x >> 8, 1}.touches({space.left, length(space.right - space.left)}) && Span{place.y >> 8, 1}.touches({space.top, length(space.bottom - space.top)});
}

bool Surroundings::is_near(Body::Pair place) {
    constexpr int margin = 8;
    if (level().place_mask >= 0) return true;
    const Area space = window();
    return is_inside(place, {space.left - margin, space.top - margin, space.right + margin, space.bottom + margin});
}

void Surroundings::play_music(int song) {
    constexpr int music = 0;
    if (song == 0)
        tools().sound.stop_player(music);
    else if (!level().mode.no_music)
        tools().sound.start_or_continue(song);
}

void Surroundings::play(int sound) {
    engine::sound::SoundMachine& machine = tools().sound;
    if (!level().mode.no_effects || machine.is_music(sound)) machine.start_effect(sound);
}

}  // namespace game
