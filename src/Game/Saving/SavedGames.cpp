#include "Game/Saving/SavedGames.hpp"

#include <algorithm>
#include <cstring>

namespace game {
namespace {

// The bytes are used in blocks of eight. Everything is there twice, the second time in the second half.
constexpr int block_size = 8;
constexpr int second_half = 32;
constexpr int settings_block = 1;
constexpr int first_slot = 3;
constexpr int slot_blocks = 8;
constexpr int mark_block = 27;

constexpr std::uint8_t has_sound_test = 1;  // of the settings
constexpr std::uint8_t not_written = 0xff;   // in the settings of the first slot

constexpr int block_of(int slot) { return first_slot + slot * slot_blocks; }

}  // namespace

// A saved game as it is written
struct SavedGames::Packed {
    std::uint16_t story_state;
    std::uint8_t settings;
    std::uint8_t slot;
    std::uint8_t level;
    std::uint8_t level2;
    std::uint8_t lives;
    std::uint8_t difficulty;
    std::uint8_t language;
    std::uint8_t unused_9[3];
    std::int32_t unknown_c;
    std::uint32_t play_time;
    std::uint16_t write_count;
    std::uint8_t unused_16[2];
    std::uint32_t mark;
    std::uint8_t levels;
    std::uint8_t unused_1d;
    std::int16_t longest_charge;
    std::uint32_t items;
    std::uint8_t menu;
    Unlocks::Bits unlocks;
    std::uint8_t fight;
    std::uint8_t unused_2d[3];
    Records records;
    std::uint32_t sum;

    std::uint32_t right_sum() const {
        std::array<std::uint32_t, 16> words;
        static_assert(sizeof words == sizeof(Packed));
        std::memcpy(words.data(), this, sizeof words);
        std::uint32_t all = 0;
        for (std::size_t i = 0; i < 15; ++i) all += words[i];
        return all;
    }
};

void SavedGames::finish_use(bool changed) {
    sound_.start_again();
    used_(changed);
}

void SavedGames::write_block(int block, const void* data, std::size_t size) {
    std::memcpy(bytes_.data() + block * block_size, data, size);
}

bool SavedGames::open() {
    std::uint32_t mark;
    std::memcpy(&mark, bytes_.data() + mark_block * block_size, sizeof mark);
    if (mark == Save::mark_value) {
        finish_use(false);
        return false;
    }
    std::ranges::fill(bytes_, std::uint8_t{0});
    for (const int half : {0, second_half}) write_block(half + mark_block, &Save::mark_value, sizeof Save::mark_value);
    for (int slot = slots - 1; slot >= 0; --slot) {
        new_game(slot);
        write();
    }
    return true;
}

void SavedGames::new_game(int slot) {
    clear(slot);
    const std::uint8_t count = written_.write_count;
    written_ = now_;
    written_.write_count = count;
}

void SavedGames::clear(int slot) {
    const std::uint8_t count = now_.write_count;
    now_ = {};
    now_.write_count = count;
    now_.slot = static_cast<std::uint8_t>(slot);
    now_.difficulty = 1;
    now_.language = 2;
    now_.mark = Save::mark_value;
    story_states_[static_cast<std::size_t>(slot)] = 0;
}

SavedGames::Packed SavedGames::pack() {
    written_ = now_;
    ++written_.write_count;
    Packed to{
        .story_state = now_.finished(),
        .settings = now_.settings,
        .slot = now_.slot,
        .level = now_.level,
        .level2 = now_.level2,
        .lives = now_.lives,
        .difficulty = now_.difficulty,
        .language = now_.language,
        .unknown_c = now_.unknown_c,
        .play_time = now_.play_time,
        .write_count = written_.write_count,
        .mark = Save::mark_value,
        .levels = now_.progress.levels,
        .longest_charge = now_.progress.longest_charge,
        .items = now_.progress.items_stored,
        .menu = now_.unlocks.menu,
        .unlocks = now_.unlocks.stored,
        .fight = now_.fight.unknown_1,
        .records = now_.records,
    };
    to.sum = to.right_sum();
    return to;
}

void SavedGames::unpack(const Packed& from, Save& to) const {
    to.story_state = from.story_state;
    const std::uint8_t settings = settings_[from.slot];
    to.settings = settings != 0 ? settings : from.settings;
    to.slot = from.slot;
    to.level = from.level;
    to.level2 = from.level2;
    to.lives = std::max<std::uint8_t>(from.lives, 2);
    to.difficulty = from.difficulty;
    to.language = from.language;
    to.unknown_c = from.unknown_c;
    to.play_time = from.play_time;
    to.mark = from.mark;
    to.unlocks.menu = from.menu;
    to.unlocks.stored = from.unlocks;
    to.progress.levels = from.levels;
    to.progress.longest_charge = from.levels == 0 ? 0x100 : from.longest_charge;
    to.progress.items_stored = from.items;
    to.fight.unknown_1 = from.fight;
    to.records = from.records;
}

bool SavedGames::read() {
    const int slot = now_.slot;
    now_ = {};
    Packed packed;
    const auto read_half = [&](int half) {
        std::memcpy(&packed, bytes_.data() + (half + block_of(slot)) * block_size, sizeof packed);
        return packed.sum == packed.right_sum();
    };
    // The original reads too far for the second copy of the last slot, and takes that for an error
    const bool usable = (read_half(0) || (read_half(second_half) && slot != slots - 1)) && packed.mark == Save::mark_value;
    if (!usable) packed = {.language = 2, .mark = Save::mark_value};  // also of the first slot, whichever it was

    // What was read last is compared with what is to be written. The original sets it up before the rest is there, so without anything found.
    written_ = {};
    unpack(packed, written_);
    written_.use_unlocks_of(now_);
    unpack(packed, now_);
    now_.limit();
    now_.forget_found();
    now_.story_state = now_.finished();
    finish_use(false);
    return usable;
}

void SavedGames::write() {
    now_.story_state = std::max(now_.finished(), best_story_state());
    now_.settings = static_cast<std::uint8_t>((now_.settings & 15) | (now_.slot & 3) << 4);
    if (now_ == written_) return;
    write_settings();
    now_.keep_found();
    now_.limit();
    const Packed packed = pack();
    const int block = block_of(now_.slot);
    write_block(block, &packed, sizeof packed);
    // The second copy is followed by zeros, over what belongs to the next slots: a mistake of the original
    std::array<std::uint8_t, 28 * block_size> with_zeros{};
    std::memcpy(with_zeros.data(), &packed, sizeof packed);
    const int length = std::min(block + slot_blocks, second_half - block);
    write_block(second_half + block, with_zeros.data(), static_cast<std::size_t>(length * block_size));
    finish_use(true);
}

void SavedGames::read_first() {
    for (int slot = 0; slot < slots; ++slot) {
        now_.slot = static_cast<std::uint8_t>(slot);
        if (read()) return;
    }
    now_.language = 2;
}

void SavedGames::read_settings() {
    const auto* block = bytes_.data() + settings_block * block_size;
    std::memcpy(&now_.story_state, block, 2);
    now_.settings = block[2];
    written_.story_state = now_.story_state;
    written_.settings = now_.settings;
    finish_use(false);
}

void SavedGames::write_settings() {
    written_.story_state = now_.story_state;
    written_.settings = now_.settings;
    std::array<std::uint8_t, block_size> block{};
    std::memcpy(block.data(), &now_.story_state, 2);
    block[2] = now_.settings;
    write_block(settings_block, block.data(), block_size);
    write_block(second_half, block.data(), block_size);  // not where one would expect the second copy
    finish_use(true);
}

void SavedGames::find_sound_test() {
    if ((now_.settings & has_sound_test) != 0) return;
    now_.settings |= has_sound_test;
    settings_[0] = not_written;
}

void SavedGames::write_progress() {
    const int level = now_.level + now_.level2;
    if (level > now_.progress.levels) now_.progress.levels = static_cast<std::uint8_t>(level);
    if (settings_[0] == not_written) {
        settings_.fill(has_sound_test);
        const std::uint16_t own = now_.story_state;
        now_.story_state = best_story_state();
        write_settings();
        now_.story_state = own;
    }
    write();
    forget_place();
}

void SavedGames::forget_place() {
    places_.forget(now_.slot);
    note_chosen();
}

void SavedGames::note_chosen() {
    if (now_.progress.levels == 0 && place() == nullptr) places_.note_chosen(now_.slot, 0, now_.difficulty);
}

std::optional<std::uint8_t> SavedGames::chosen_difficulty() const {
    const StoryPlace* const chosen = places_.find_chosen(now_.slot, now_.progress.levels);
    return chosen == nullptr ? std::nullopt : std::optional(chosen->chosen_difficulty);
}

std::optional<SavedGames::Written> SavedGames::written(int slot) const {
    Packed packed;
    std::memcpy(&packed, bytes_.data() + block_of(slot) * block_size, sizeof packed);
    if (packed.sum != packed.right_sum() || packed.mark != Save::mark_value) return std::nullopt;
    const StoryPlace* const place = places_.find(slot, packed.levels);
    if (packed.levels == 0 && place == nullptr && places_.find_chosen(slot, 0) == nullptr) return std::nullopt;
    return Written{.levels = packed.levels, .play_time = place != nullptr ? place->play_time : packed.play_time, .is_in_level = place != nullptr};
}

void SavedGames::note_story_state() {
    now_.story_state = now_.finished();
    story_states_[now_.slot] = now_.story_state;
}

std::uint16_t SavedGames::best_story_state() const { return std::ranges::max(story_states_); }

}  // namespace game
