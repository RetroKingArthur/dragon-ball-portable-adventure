#include "Game/Saving/Save.hpp"

#include <algorithm>
#include <cstring>
#include <initializer_list>

namespace game {
namespace {

// Bits of Progress::characters
constexpr std::uint32_t always = 0x1;
constexpr std::uint32_t after_first_story = 0x2;
constexpr std::uint32_t after_all_levels = 0x2000004;
constexpr std::uint32_t with_all_fighters = 0x10000;
constexpr std::uint32_t only_with_fighters = 0x7f8000;
constexpr std::uint32_t only_after_all_levels = 0x3f807ffc;

std::uint8_t count(const Unlocks& unlocks, std::initializer_list<int> numbers) {
    return static_cast<std::uint8_t>(std::ranges::count_if(numbers, [&](int number) { return Unlocks::has(unlocks.stored, number); }));
}

}  // namespace

int Unlocks::missing() {
    int number = 0;
    for (int i = 0; i < count; ++i) number += has(found, i) ? 0 : 1;
    const auto bit = static_cast<std::uint8_t>(1 << complete % 8);
    if (number != 0)
        found[complete / 8] &= static_cast<std::uint8_t>(~bit);
    else
        found[complete / 8] |= bit;
    return number;
}

bool Save::operator==(const Save& other) const { return std::memcmp(this, &other, sizeof(Save)) == 0; }

std::uint16_t Save::finished() const {
    if (progress.levels <= last_of_first_story) return 0;
    return Unlocks::has(unlocks.found, Unlocks::complete) ? 2 : 1;
}

void Save::use_unlocks_of(const Save& from) {
    progress.items = progress.items_stored;
    std::uint32_t who = progress.items | always;
    if (progress.levels > last_of_first_story) who |= after_first_story;
    if ((from.settings & 1) != 0 && from.progress.levels >= all_levels)
        who |= after_all_levels;
    else
        who &= ~only_after_all_levels;
    if (count(from.unlocks, {18, 19, 20, 21, 22, 23, 24}) == 7)
        who |= with_all_fighters;
    else
        who &= ~only_with_fighters;
    progress.characters = who;
    progress.health_ups = count(from.unlocks, {0, 1, 2, 15});
    progress.other_ups = count(from.unlocks, {6, 7, 8});
    progress.charge_ups = count(from.unlocks, {12, 13, 14});
}

namespace {
// Those from everywhere, if everything has been played
std::uint32_t with_late_ones(std::uint32_t who, const Save& save, bool sound_test) {
    return sound_test && save.progress.levels >= Save::all_levels ? who | after_all_levels : who & ~only_after_all_levels;
}
}  // namespace

void Save::find_character(int number) {
    const std::uint32_t bit = 1u << number;
    progress.items |= bit;
    progress.characters = with_late_ones(progress.characters | bit, *this, (settings & 1) != 0);
    constexpr std::array fighters{18, 19, 20, 21, 22, 23, 24};
    if (!std::ranges::all_of(fighters, [&](int one) { return Unlocks::has(unlocks.found, one); })) progress.characters &= ~only_with_fighters;
}

void Save::find_fighter() {
    constexpr std::array fighters{18, 19, 20, 21, 22, 23, 24};
    constexpr int all_but_this_one = 6;
    if (std::ranges::count_if(fighters, [&](int one) { return Unlocks::has(unlocks.found, one); }) < all_but_this_one) return;
    std::uint32_t who = progress.items | always | with_all_fighters;
    if (progress.levels > last_of_first_story) who |= after_first_story;
    progress.characters = with_late_ones(who, *this, (settings & 1) != 0);
}

void Save::forget_found() {
    unlocks.found = unlocks.stored;
    use_unlocks_of(*this);
}

void Save::keep_found() {
    unlocks.stored = unlocks.found;
    progress.items_stored = progress.items;
    progress.health_ups = count(unlocks, {0, 1, 2, 15});
    progress.other_ups = count(unlocks, {6, 7, 8});
    progress.charge_ups = count(unlocks, {12, 13, 14});
}

void Save::store(int unlock) {
    if (unlock == Unlocks::complete) unlocks.stored.fill(0xff);
    Unlocks::set(unlocks.stored, unlock);
    forget_found();
}

void Save::find(int unlock) {
    Unlocks::set(unlocks.found, unlock);
    unlocks.missing();
}

bool Save::finish_story() {
    constexpr std::uint8_t items_of_menu = 7;
    const bool is_new = (unlocks.menu & items_of_menu) == 0;
    unlocks.menu |= items_of_menu;
    if (progress.levels <= last_of_first_story) progress.levels = level = last_of_first_story + 1;
    return is_new;
}

bool Save::finish_second_story() {
    constexpr int hot_pot = 40;
    const bool is_new = !Unlocks::has(unlocks.stored, hot_pot);
    store(hot_pot);
    progress.levels = all_levels;
    level = last_of_first_story;
    return is_new;
}


void Save::limit() {
    const auto at_most = [](auto& value, int most) {
        if (value > most) value = static_cast<std::remove_reference_t<decltype(value)>>(most);
    };
    at_most(story_state, 2);
    if (language < 2 || language > 6) language = 2;
    if (difficulty > 3) difficulty = 1;
    if (map_reason > 4) map_reason = 0;
    if (settings >> 4 > 2) settings = 0;
    at_most(slot, 2);
    at_most(level, 18);
    at_most(level2, 17);
    at_most(lives, 99);
    for (std::uint8_t& result : records.first) at_most(result, Records::most_first);
    for (std::uint16_t& result : records.second) at_most(result, Records::most_second);
}

}  // namespace game
