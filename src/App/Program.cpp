#include "App/Program.hpp"

#include "Game/Game.hpp"
#include "Engine/Renderer/Display/ShownPicture.hpp"
#include "Engine/Assets/Package/Package.hpp"
#include "Engine/Interfaces/Services.hpp"
#include "App/Settings/Options.hpp"
#include "App/Settings/PlayerControls.hpp"
#include "Engine/Core/Timing/Pace.hpp"
#include "App/Network/LinkedPlay.hpp"
#include "Engine/Assets/Package/PackageFile.hpp"
#include "Game/Saving/SaveFile.hpp"
#include "Game/Texts/OwnWords.hpp"
#include "Engine/Saving/Saver.hpp"
#include "App/Settings/Settings.hpp"
#include "App/Settings/Speech.hpp"
#include "Engine/Audio/SoundFeed.hpp"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace program {
namespace {

constexpr const char* title = "Dragon Ball: Advanced Adventure";

class Program final : private game::PlayerChoices {
public:
    explicit Program(const Options& options) : options_(options), sound_(*machine_.sound) {
        if (!controls_.take_kept()) machine_.messages->note("settings.toml: the buttons do not fit together, or one is not known; the usual ones are used");
    }

    void play() {
        open_assets();  // before the screen: without it nothing can start
        machine_.system->start();
        if (const std::string about = machine_.system->about(); !about.empty()) machine_.messages->note(about);
        for (const std::string& doubt : options_.doubts) machine_.messages->note(doubt);
        if (!settings_.write_first(machine_.screen->usual_size())) machine_.messages->note("settings.toml cannot be written");
        speech_.emplace(*assets_, options_, machine_.system->languages(), [this](std::string_view section, std::string_view key, const engine::Toml::Value& value) { keep_setting(section, key, value); });
        words_.speak(speech_->language());
        machine_.screen->open(title);
        if (options_.full_screen) machine_.screen->set_full(true);
        if (!machine_.screen->has_size(size_)) size_ = engine::ScreenSize::full;  // the settings can be from another machine
        machine_.screen->set_size(size_);
        machine_.screen->set_borders(borders_);
        machine_.screen->set_filter(filter_);
        machine_.screen->set_text(words_.plain("LOADING"));
        machine_.screen->show(*black_);
        machine_.screen->set_text("");
        keep_package();
        open_game();
        machine_.sound->open();  // after everything that it plays is in the memory
        while (!wants_to_quit_ && machine_.system->goes_on()) {
            if (machine_.buttons->asks_for_other_size()) change_picture_size(1);
            constexpr int looked_at = 120;  // steps; whoever tries them all wants only the last one
            if (size_changed_at_ && game_->steps() - *size_changed_at_ > looked_at && !game_->is_played()) keep_size();
            if (machine_.buttons->was_lost()) game_->ask_for_pause();
            step(machine_.buttons->held().bits());
            machine_.clock->wait_for_step(engine::steps_per_second * linked_.pace());
        }
        linked_.leave();
        keep_size();
        speech_->keep();
        keep_device();
        keep_look_of_window();
        if (game_->saved_changed()) saver_.finish(game::pack_saves(game_->saved(), game_->places()), look_of_saves(), game_->saved_changed(), game_->steps());
        machine_.messages->note("ended after step " + std::to_string(game_->steps()));
    }

private:
    void open_assets() {
        if (!machine_.files->exists(options_.assets))
            throw std::runtime_error("The data of the game is missing: " + options_.assets.string() + "\nMake dragonball.data from your own ROM with the setup of the game.");
        package_ = std::make_unique<engine::PackageFile>(machine_.files->open(options_.assets));
        auto assets = std::make_unique<engine::PackageAssets>([this](std::size_t from, std::span<std::uint8_t> to) { read_package(from, to); });
        package_assets_ = assets.get();
        assets_ = std::move(assets);
    }

    void keep_package() {
        const std::size_t free = machine_.system->free_memory();
        if (!package_ || free == 0) return;  // such a machine keeps the files that it reads by itself
        const std::uint64_t begun = machine_.clock->microseconds();
        const std::vector<engine::PackagePart> parts = package_assets_->wanted_often();
        const bool kept = package_->keep(parts, free);
        std::size_t size = 0;
        for (const engine::PackagePart& part : parts) size += part.size;
        const auto took = static_cast<unsigned>((machine_.clock->microseconds() - begun) / 1000);
        machine_.messages->note(kept ? "the data is in the memory: " + std::to_string(size / 1024) + " KB, read in " + std::to_string(took) + " ms" : "the data stays on the memory card");
    }

    void read_package(std::size_t from, std::span<std::uint8_t> to) {
        pace_.loads();
        package_->read(from, to);
    }

    void open_game() {
        if (options_.other_folder) saver_.use_folder(options_.folder);
        game_ = std::make_unique<game::Game>(*assets_);
        game_->speak(speech_->language());
        engine::sound::SoundLibrary first_voices = speech_->sounds_of_voices();
        engine::sound::SoundLibrary first_music = speech_->sounds_of_music(game_->sounds());
        game_->exchange_voices(first_voices);
        game_->exchange_music(speech_->music(), first_music);
        game::unpack_saves(saver_.load(), game_->saved(), game_->places());
        if (!saver_.news().empty()) news_until_ = 600;
        show_text();
        game_->show_buttons(signs());
        game_->offer_choices(*this);
        game_->offer_network(linked_);
        game_->start();
    }

    void step(std::uint16_t held) {
        if (speech_->take_language()) {
            keep_package();
            words_.speak(speech_->language());
            game_->speak(speech_->language());
            show_text();
        }
        for (std::optional<FormerSounds>* const former : {&former_voices_, &former_music_})
            if (*former && (*former)->until <= game_->steps()) former->reset();
        game_->show_buttons(signs());  // of what is used in this step
        const std::uint64_t begun = machine_.clock->microseconds();
        linked_.step();
        game_->move(held);
        linked_.send();
        if (std::exchange(waits_, game_->waits_for_other()) != game_->waits_for_other()) show_text();
        const bool seen = left_out_ == most_left_out || !machine_.clock->is_late();
        const renderers::Pixels* drawn = nullptr;
        if (seen)
            drawn = draw();
        else
            leave_out(game_->picture());
        left_out_ = seen ? 0 : left_out_ + 1;
        game_->prepare_picture();
        sound_.take_step(game_->sound());
        if (drawn != nullptr) machine_.screen->show(*drawn);
        if (seen) black_.reset();
        if (game_->steps() == news_until_) show_text();
        const bool failed_before = saver_.failing();
        if (game_->saved_changed()) saver_.step(game::pack_saves(game_->saved(), game_->places()), look_of_saves(), game_->saved_changed(), game_->steps(), game_->about_place());
        if (saver_.failing() != failed_before) show_text();
        show_saving();
        auto worked = static_cast<std::uint32_t>(machine_.clock->microseconds() - begun);
        if (machine_.system->has_slept()) worked = 0;
        pace_.end_step(worked, saver_.is_writing());
    }

    // Null when it is shown already: a graphics chip gets its work at once, so that it draws while the game goes on
    const renderers::Pixels* draw() {
        engine::ShownPicture& picture = game_->picture();
        const renderers::Pixels* const drawn = renderer_.draw(picture);
        if (drawn == nullptr) machine_.screen->show_drawn();
        return drawn;
    }

    engine::SaveLook look_of_saves() const { return {.title = title, .text = game_->about_saved()}; }

    // Long enough to be seen when it takes no time at all
    void show_saving() {
        constexpr int at_least = 45;
        if (saver_.take_saved()) sign_until_ = game_->steps() + at_least;
        if (saver_.is_writing()) sign_until_ = std::max(sign_until_, game_->steps() + 1);
        machine_.screen->show_saving(game_->steps() < sign_until_);
    }

    // What the player should know, over the picture
    void show_text() {
        if (saver_.failing())
            machine_.screen->set_text(words_.plain("NOT SAVED: IS THERE STILL ROOM?\nTRYING AGAIN"));
        else if (waits_)
            machine_.screen->set_text(words_.plain("WAITING FOR THE OTHER PLAYER") + '\n' + controls_.buttons_of(engine::Action::pause) + ": " + words_.plain("LEAVE"));
        else
            machine_.screen->set_text(game_ && game_->steps() < news_until_ ? words_.plain(saver_.news()) : "");
    }

    // --- What the options of the game change

    std::string language() const override { return speech_->language(); }
    bool has_languages() const override { return speech_->has_languages(); }
    void change_language(int by) override { speech_->change_language(by); }
    std::string voices() const override { return speech_->voices() == "japanese" ? "JAPANESE" : "ENGLISH"; }
    bool has_voices() const override { return speech_->has_voices(); }
    void change_voices(int by) override {
        const std::string former = speech_->voices();
        speech_->change_voices(by);
        // Who changes his mind at once gets them back without another copy in the memory
        if (!former_voices_ || former_voices_->name != speech_->voices()) former_voices_.emplace(FormerSounds{.sounds = speech_->sounds_of_voices()});
        game_->exchange_voices(former_voices_->sounds);
        keep_a_moment(*former_voices_, former);
    }
    std::string music() const override { return speech_->music() == "japan" ? "JAPAN" : "USA"; }
    bool has_music() const override { return speech_->has_music(); }
    void change_music(int by) override {
        const std::string former = speech_->music();
        speech_->change_music(by);
        if (!former_music_ || former_music_->name != speech_->music()) former_music_.emplace(FormerSounds{.sounds = speech_->sounds_of_music(game_->sounds())});
        game_->exchange_music(speech_->music(), former_music_->sounds);
        keep_a_moment(*former_music_, former);
    }
    void keep_language() override { speech_->keep(); }

    std::optional<bool> full_screen() const override { return machine_.screen->has_window() ? std::optional(machine_.screen->is_full()) : std::nullopt; }
    void change_full_screen() override { machine_.screen->set_full(!machine_.screen->is_full()); }

    std::string picture_size() const override {
        switch (size_) {
        case engine::ScreenSize::sharp: return "PIXEL 1:1";
        case engine::ScreenSize::full: return "ORIGINAL";
        case engine::ScreenSize::stretched: return "STRETCHED";
        case engine::ScreenSize::crisp: return "CRISP";
        }
        return {};
    }

    void change_picture_size(int by) override {
        constexpr int sizes = 4;
        do size_ = static_cast<engine::ScreenSize>((static_cast<int>(size_) + by + sizes) % sizes);
        while (!machine_.screen->has_size(size_));
        machine_.screen->set_size(size_);
        size_changed_at_ = game_->steps();
    }

    std::string borders() const override {
        if (size_ == engine::ScreenSize::stretched || !full_screen().value_or(true)) return {};
        return borders_ == engine::Borders::black ? "BLACK" : "GLOW";
    }

    void change_borders() override {
        borders_ = borders_ == engine::Borders::black ? engine::Borders::glow : engine::Borders::black;
        machine_.screen->set_borders(borders_);
        size_changed_at_ = game_->steps();
    }

    std::string picture_filter() const override {
        if (!machine_.screen->has_filters()) return {};
        switch (filter_) {
        case engine::PictureFilter::none: return "OFF";
        case engine::PictureFilter::grid: return "LCD";
        }
        return {};
    }

    void change_picture_filter(int by) override {
        constexpr int filters = static_cast<int>(engine::picture_filter_names.size());
        filter_ = static_cast<engine::PictureFilter>((static_cast<int>(filter_) + by + filters) % filters);
        machine_.screen->set_filter(filter_);
        keep_setting("picture", "filter", std::string(engine::name_of(filter_)));
    }

    // Elsewhere the machine has its own way to leave
    std::string version() const override { return PROGRAM_VERSION; }
    bool can_quit() const override { return machine_.screen->has_window(); }
    void quit() override { wants_to_quit_ = true; }

    Devices devices() const override { return controls_.devices(); }
    void change_device(int by) override { controls_.change_device(by); }
    void keep_device() override { controls_.keep_device(); }
    engine::ButtonSign sign_of(engine::Action action) const override { return machine_.buttons->sign_of(action); }

    game::ButtonSigns signs() const {
        using engine::Action;
        return {.menu = {sign_of(Action::confirm), sign_of(Action::back)}, .text = {sign_of(Action::jump), sign_of(Action::attack), sign_of(Action::guard), sign_of(Action::charge)}};
    }

    bool has_buttons_to_choose() const override { return controls_.has_buttons_to_choose(); }
    std::string buttons_of(engine::Action action) const override { return controls_.buttons_of(action); }
    void begin_to_wait() override { controls_.begin_to_wait(); }
    bool take_button_for(engine::Action action) override { return controls_.take_button_for(action); }
    void take_usual_buttons() override { controls_.take_usual_buttons(); }
    void keep_buttons() override { controls_.keep_buttons(); }

    // For the next start: how the player has changed the window or the size
    void keep_look_of_window() {
        const bool full = machine_.screen->is_full();
        if (full != std::exchange(is_full_, full)) keep_setting("picture", "full_screen", full);
    }

    void keep_size() {
        if (!size_changed_at_) return;
        size_changed_at_.reset();
        keep_setting("picture", "size", std::string(engine::name_of(size_)));
        if (borders_ != std::exchange(kept_borders_, borders_)) keep_setting("picture", "borders", std::string(engine::name_of(borders_)));
    }

    void keep_setting(std::string_view section, std::string_view key, const engine::Toml::Value& value) {
        const bool kept = settings_.keep(section, key, value);
        machine_.messages->note((kept ? "kept in settings.toml: " : "settings.toml cannot be written: ") + std::string(key) + " = " + engine::Toml::written(value));
    }

    // The log does not say which
    void keep_address(std::string_view key, const engine::Toml::Value& value) {
        if (!settings_.keep("network", key, value)) machine_.messages->note("settings.toml cannot be written: " + std::string(key));
    }

    // Two steps of three without a picture still look like a movement
    static constexpr int most_left_out = 2;

    const Options& options_;
    const engine::Services& machine_ = engine::services();
    const Settings settings_{options_.settings_folder, *machine_.files};
    std::unique_ptr<engine::PackageFile> package_;
    std::unique_ptr<engine::Assets> assets_;
    const engine::PackageAssets* package_assets_ = nullptr;  // the same
    std::optional<Speech> speech_;
    game::OwnWords words_;
    struct FormerSounds {
        std::string name;
        int until = 0;  // step
        engine::sound::SoundLibrary sounds;
    };
    void keep_a_moment(FormerSounds& sounds, const std::string& name) {
        // Nobody can still have to mix something of them after that
        constexpr int long_enough = 20;
        sounds.name = name;
        sounds.until = game_->steps() + long_enough;
    }
    std::optional<FormerSounds> former_voices_, former_music_;  // after a change a moment ago
    std::unique_ptr<game::Game> game_;
    engine::Renderer& renderer_ = *machine_.renderer;
    std::unique_ptr<const renderers::Pixels> black_ = std::make_unique<renderers::Pixels>();  // until the first picture
    engine::SoundFeed sound_;
    engine::Pace pace_{*machine_.system, options_.clock};
    engine::Saver saver_{machine_, game::are_saves};
    engine::ScreenSize size_ = options_.size.value_or(machine_.screen->usual_size());
    PlayerControls controls_{*machine_.buttons, options_, [this](std::string_view section, std::string_view key, const engine::Toml::Value& value) { keep_setting(section, key, value); }};
    LinkedPlay linked_{machine_, options_, [this](std::string_view key, const engine::Toml::Value& value) { keep_address(key, value); }};
    engine::PictureFilter filter_ = options_.filter;
    engine::Borders borders_ = options_.borders, kept_borders_ = borders_;
    bool wants_to_quit_ = false;
    std::optional<int> size_changed_at_;  // the step; until it is kept
    bool is_full_ = options_.full_screen;
    int news_until_ = 0;  // steps
    int sign_until_ = 0;
    int left_out_ = 0;
    bool waits_ = false;  // for the other player of a match
};

}  // namespace

int run(int count, char** arguments) {
    engine::Messages& messages = *engine::services().messages;
    try {
        const Options options = read_options(count, arguments, *engine::services().files);
        if (options.help)
            messages.tell(usage);
        else
            Program(options).play();
        return 0;
    } catch (const WrongOption& error) {
        messages.tell_mistake(std::string(error.what()) + '\n' + usage);
        return 2;
    } catch (const std::exception& error) {
        messages.tell_mistake(error.what());
        return 1;
    }
}

}  // namespace program
