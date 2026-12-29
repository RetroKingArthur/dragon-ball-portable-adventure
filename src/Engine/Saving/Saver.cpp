#include "Engine/Saving/Saver.hpp"

#include <stdexcept>
#include <string>

namespace engine {

void Saver::use_folder(const std::filesystem::path& folder) {
    other_place_ = machine_.saves_in(folder);
    saves_ = other_place_.get();
}

std::vector<std::uint8_t> Saver::load() {
    std::string mistake = "The saved games are damaged or of another version.";
    try {
        std::vector<std::uint8_t> bytes = saves_->load();
        if (bytes.empty() || are_good_(bytes)) return bytes;
    } catch (const SavesInUse&) {
        throw;
    } catch (const std::runtime_error& error) {
        mistake = error.what();
    }
    std::vector<std::uint8_t> older = saves_->load_older();
    if (!are_good_(older)) older.clear();
    if (!saves_->put_aside(older.empty())) throw std::runtime_error(mistake + "\nThey were left as they are. Take them away to begin anew.");
    news_ = older.empty() ? "THE SAVED GAMES CANNOT BE READ:\nTHEY ARE PUT ASIDE, ALL IS NEW" : "THE SAVED GAMES WERE DAMAGED:\nTHOSE FROM BEFORE ARE USED";
    machine_.messages->note(mistake + " They are put aside; " + (older.empty() ? "there are no older ones" : "those from before the last saving are used"));
    return older;
}

void Saver::step(std::span<const std::uint8_t> saved, const SaveLook& look, bool& changed, int number, std::string_view place) {
    if (!changed || (wait_ != 0 && --wait_ != 0)) return;
    const std::string when = "step " + std::to_string(number) + ": ";
    const bool is_told = failed_ % told_each == 0;
    if (++calls_ == 1 && is_told) machine_.messages->note(when + "saving begins" + (place.empty() ? "" : "; in the story: ") + std::string(place));
    const SaveState result = saves_->save(saved, look);
    if (result == SaveState::goes_on) {
        if (calls_ == too_long) machine_.messages->note(when + "saving still goes on");
        return;
    }
    changed = result == SaveState::failed;
    saved_now_ = !changed;
    if (!changed)
        machine_.messages->note(when + "saved, after " + std::to_string(calls_) + " calls" + (failing() ? " and " + std::to_string(failed_) + " failures" : ""));
    else if (is_told)
        machine_.messages->note(when + "the game could not be saved, it is tried again every second");
    calls_ = 0;
    failed_ = changed ? failed_ + 1 : 0;
    if (changed) wait_ = pause;
}

void Saver::finish(std::span<const std::uint8_t> saved, const SaveLook& look, bool& changed, int number) {
    constexpr int longest = 900, most_failures = 2;
    const int failed_before = failed_;
    for (int i = 0; changed && i < longest; ++i) {
        wait_ = 0;
        step(saved, look, changed, number);
        if (failed_ >= failed_before + most_failures) break;
        if (changed) machine_.clock->wait_for_step(60);
    }
    if (changed) machine_.messages->note("the last saved game is lost");
}

}  // namespace engine
