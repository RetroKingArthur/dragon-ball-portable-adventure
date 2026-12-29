#pragma once
// The file settings.toml, for whoever plays: what can be chosen, with comments. It fills the same options as the command line does, which has the last word.
#include "App/Settings/Options.hpp"
#include "Engine/Core/Text/Toml.hpp"

#include <filesystem>
#include <string_view>

namespace program {

class Settings {
public:
    Settings(const std::filesystem::path& folder, const engine::Files& files) : path_(folder / "settings.toml"), files_(files) {}

    // What cannot be understood is left out and told in options.doubts
    void read(Options& options) const;
    // With everything that there is and its usual values, if there is no file yet. False when it cannot be written
    bool write_first(engine::ScreenSize usual_size) const;
    // Changes this value and nothing else
    bool keep(std::string_view section, std::string_view key, const engine::Toml::Value& value) const;

private:
    engine::Toml file() const;  // throws std::runtime_error

    std::filesystem::path path_;
    const engine::Files& files_;
};

}  // namespace program
