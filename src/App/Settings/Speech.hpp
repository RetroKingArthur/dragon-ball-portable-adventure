#pragma once
// Which of the languages in the data is written, and whose voices and music are heard. All of it is kept in the settings; what the data does not have gives way to something that is there.
#include "App/Settings/KeptButtons.hpp"
#include "Engine/Assets/Assets.hpp"

#include <string>
#include <vector>

namespace program {

class Speech {
public:
    // `of_system`: the languages that its owner reads, the best one first
    Speech(engine::Assets& assets, const Options& options, const std::vector<std::string>& of_system, KeepSetting keep_setting);

    const std::string& language() const { return language_; }
    bool has_languages() const { return languages_.size() > 1; }
    void change_language(int by);
    // The assets speak the new one from now on. False: it is still the same
    bool take_language();

    const std::string& voices() const { return voices_; }
    bool has_voices() const { return all_voices_.size() > 1; }
    void change_voices(int by);
    engine::sound::SoundLibrary sounds_of_voices() const { return assets_.sounds_of_voices(voices_); }

    const std::string& music() const { return music_; }
    bool has_music() const { return all_music_.size() > 1; }
    void change_music(int by);
    engine::sound::SoundLibrary sounds_of_music(const engine::sound::SoundLibrary& common) const { return assets_.sounds_of_music(music_, common); }

    void keep();  // for the next start

private:
    engine::Assets& assets_;
    const KeepSetting keep_setting_;
    const std::vector<std::string> languages_, all_voices_, all_music_;
    std::string language_, wanted_language_, kept_language_;
    std::string voices_, kept_voices_;
    std::string music_, kept_music_;
};

}  // namespace program
