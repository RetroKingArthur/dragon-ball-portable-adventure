#pragma once
// The game that is played now, what is known of the three saved ones, and the bytes in which they are kept.
#include "Game/Saving/SavedGames.hpp"

#include <functional>
#include <optional>

namespace game {

using SavedBytes = std::array<std::uint8_t, 512>;

struct KnownSaves {
    Save now{};
    std::array<std::uint8_t, SavedGames::slots> settings{};
    std::array<std::uint16_t, SavedGames::slots> story_states{};
};

class SaveSpace {
public:
    // `used`: see SavedGames
    SaveSpace(engine::sound::SoundMachine& sound, std::function<void(bool changed)> used, std::function<void()> place_changed)
        : sound_(sound), used_(std::move(used)), places_(std::move(place_changed)) {
        forget();
    }

    // For the start of the program: nothing is known of what was written before
    void forget() {
        games_.emplace(SavedGames::State{known_.now, known_.settings, known_.story_states, places_}, bytes_, sound_, used_);
        known_ = {};
    }
    SavedGames& games() { return *games_; }
    KnownSaves& known() { return known_; }
    SavedBytes& bytes() { return bytes_; }
    StoryPlaces& places() { return places_; }

private:
    engine::sound::SoundMachine& sound_;
    std::function<void(bool changed)> used_;
    SavedBytes bytes_{};
    StoryPlaces places_;
    KnownSaves known_;
    std::optional<SavedGames> games_;
};

}  // namespace game
