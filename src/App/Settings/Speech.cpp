#include "App/Settings/Speech.hpp"

#include <algorithm>
#include <utility>

namespace program {
namespace {

using Names = std::vector<std::string>;

bool has(const Names& all, const std::string& name) { return std::ranges::find(all, name) != all.end(); }

std::string next_of(const Names& all, const std::string& now, int by) {
    const auto place = std::ranges::find(all, now) - all.begin();
    const auto count = static_cast<std::ptrdiff_t>(all.size());
    return all[static_cast<std::size_t>((place + by + count) % count)];
}

const std::string& first_of(const Names& all, const std::string& kept) { return has(all, kept) ? kept : all.front(); }

std::string first_language(const Names& all, const std::string& kept, const Names& of_system) {
    if (has(all, kept)) return kept;
    const auto known = std::ranges::find_if(of_system, [&](const std::string& language) { return has(all, language); });
    return known == of_system.end() ? all.front() : *known;
}

}  // namespace

Speech::Speech(engine::Assets& assets, const Options& options, const std::vector<std::string>& of_system, KeepSetting keep_setting)
    : assets_(assets), keep_setting_(std::move(keep_setting)), languages_(assets.languages()), all_voices_(assets.voices()), all_music_(assets.music()),
      language_(first_language(languages_, options.language, of_system)), wanted_language_(language_), kept_language_(language_),
      voices_(first_of(all_voices_, options.voices)), kept_voices_(voices_), music_(first_of(all_music_, options.music)), kept_music_(music_) {
    assets_.speak(language_);
}

void Speech::change_language(int by) { wanted_language_ = next_of(languages_, wanted_language_, by); }

bool Speech::take_language() {
    if (language_ == wanted_language_) return false;
    language_ = wanted_language_;
    assets_.speak(language_);
    return true;
}

void Speech::change_voices(int by) { voices_ = next_of(all_voices_, voices_, by); }
void Speech::change_music(int by) { music_ = next_of(all_music_, music_, by); }

void Speech::keep() {
    if (language_ != std::exchange(kept_language_, language_)) keep_setting_("speech", "language", language_);
    if (voices_ != std::exchange(kept_voices_, voices_)) keep_setting_("speech", "voices", voices_);
    if (music_ != std::exchange(kept_music_, music_)) keep_setting_("speech", "music", music_);
}

}  // namespace program
