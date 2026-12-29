#pragma once
// The three saved games and where they are kept: 512 bytes, laid out as on the cartridge.
#include "Engine/Audio/SoundMachine.hpp"
#include "Game/Saving/Save.hpp"
#include "Game/Saving/StoryPlace.hpp"

#include <functional>
#include <optional>
#include <span>

namespace game {

class SavedGames {
public:
    static constexpr int slots = 3;
    using Bytes = std::span<std::uint8_t, 512>;

    // What the game uses while it runs
    struct State {
        Save& now;
        std::array<std::uint8_t, slots>& settings;      // of each slot
        std::array<std::uint16_t, slots>& story_states;  // of each slot
        StoryPlaces& places;
    };

    // `used` is called whenever the bytes were read or written. While that goes on, the original cannot play sound: everything that sounds ends.
    SavedGames(State state, Bytes bytes, engine::sound::SoundMachine& sound, std::function<void(bool changed)> used)
        : now_(state.now), settings_(state.settings), story_states_(state.story_states), places_(state.places), bytes_(bytes), sound_(sound), used_(std::move(used)) {}

    // At the start of the program. Bytes that are not from this game are replaced by three new games. Then the answer is true.
    bool open();

    void new_game(int slot);  // what the program uses from now on; writes nothing
    void clear(int slot);     // the same, but write() still knows what was written last

    bool read();   // the slot now().slot; false if there was nothing usable, then a new game takes its place
    void write();  // to the slot now().slot, with everything that was found
    void read_first();
    void read_settings();
    void write_settings();
    // After a level of the story: how far it is counts, and what was found
    void write_progress();

    // Where the player was in the story when the program ended, in the slot now().slot; nullptr: nothing is known
    const StoryPlace* place() const { return places_.find(now_.slot, now_.progress.levels); }
    void forget_place();
    // The original knows a saved game only after its first level. Here it is one as soon as it was begun in the menu
    void note_chosen();
    std::optional<std::uint8_t> chosen_difficulty() const;  // of the slot now().slot, as long as it is nothing but begun
    void forget_everything_noted() { places_.forget(now_.slot); }  // the slot is empty again

    // What a slot has, as it was written last
    struct Written {
        int levels = 0;  // Progress::levels
        std::uint32_t play_time = 0;
        bool is_in_level = false;
    };
    std::optional<Written> written(int slot) const;  // none: nobody has played there

    // It can be used from now on; all slots get it when the progress is written next
    void find_sound_test();

    Save& now() { return now_; }
    // What is remembered of each slot while the program runs: the slot now().slot takes its settings from there ...
    void add_slot_settings() { now_.settings |= settings_[now_.slot]; }
    void forget_slot_settings() { settings_[now_.slot] = 0; }
    // ... and tells how far its story is
    void note_story_state();
    // The best story_state of all slots
    std::uint16_t best_story_state() const;

private:
    struct Packed;

    void unpack(const Packed& from, Save& to) const;
    Packed pack();
    void write_block(int block, const void* data, std::size_t size);
    void finish_use(bool changed);

    Save& now_;
    std::array<std::uint8_t, slots>& settings_;
    std::array<std::uint16_t, slots>& story_states_;
    StoryPlaces& places_;
    Bytes bytes_;
    engine::sound::SoundMachine& sound_;
    std::function<void(bool)> used_;
    Save written_{};  // now_ as it was written or read last
};

}  // namespace game
