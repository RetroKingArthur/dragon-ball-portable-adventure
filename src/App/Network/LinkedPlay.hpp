#pragma once
// The player on the other machine, for the game: Engine/Network with the names, numbers and texts of the program.
#include "App/Settings/Options.hpp"
#include "Engine/Core/Text/Toml.hpp"
#include "Engine/Interfaces/Services.hpp"
#include "Engine/Network/NetworkGame.hpp"
#include "Game/Network/NetworkPlay.hpp"

#include <functional>

namespace program {

class LinkedPlay final : public game::NetworkPlay {
public:
    using Keep = std::function<void(std::string_view key, const engine::Toml::Value& value)>;

    // `keep`: for the settings, section [network]
    LinkedPlay(const engine::Services& machine, const Options& options, Keep keep);

    // Once in each step of the program
    void step();
    void send();  // after the game has moved
    // How fast this machine should go so that it stays beside the other one; 1: as always
    double pace() const;

    bool has(Way way) const override;
    std::vector<std::string> connections() const override;
    void use_connection(std::size_t number) override;
    bool knows_connection() const override;
    void open_game(Way way) override;
    void search_games(Way way) override;
    std::vector<FoundGame> found_games() const override;
    void join(std::size_t found) override;
    std::optional<int> seconds_left() const override { return game_ ? game_->seconds_left() : std::nullopt; }
    std::string own_address() const override;
    std::string own_port() const override { return std::to_string(port_); }
    PublicAddress public_address() const override;
    std::string last_address() const override { return last_address_; }
    bool join(std::string_view address) override;
    std::string typed() override { return machine_.buttons->typed(); }
    void leave() override;
    State state() const override;
    Ending ending() const override;
    std::string trouble() const override;
    Lobby lobby() const override;
    void set_ready(bool ready, const game::UnlockedInFights& unlocked) override;
    std::optional<Match> match() const override;
    std::optional<std::array<Buttons, 2>> take_turn(Buttons held) override;
    void check(std::uint32_t step, std::uint32_t sum) override;
    void end_match() override;

private:
    void note_changes();
    // Its number among connections(); nothing: none was chosen, or it is gone
    std::optional<std::size_t> kept_connection() const;
    void open(Way way, bool as_host);

    const engine::Services& machine_;
    Keep keep_;
    std::uint16_t port_;
    std::string last_address_;
    std::string connection_;  // its name: the numbers change when one is deleted
    std::optional<engine::network::NetworkGame> game_;  // where there is a network
    State noted_ = State::closed;
};

}  // namespace program
