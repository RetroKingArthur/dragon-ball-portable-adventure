#pragma once
// Another player on another machine: what the game knows of him, and of the ways to him. This one has no ways; the program brings one that has.
#include "Engine/Input/Buttons.hpp"
#include "Game/Versus/UnlockedInFights.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace game {

class NetworkPlay {
public:
    enum class Way : std::uint8_t { ad_hoc, same_network, address };
    enum class State : std::uint8_t { closed, opens, waits, searches, joins, together, ended };
    enum class Ending : std::uint8_t { none, other_has_left, silent, not_in_step, no_answer, other_version, full, nobody, no_network };
    using Buttons = engine::Buttons::Bits;

    struct FoundGame {
        std::string name;
        bool other_version = false;
        bool operator==(const FoundGame&) const = default;
    };
    // The two in the lobby. Texts are in capitals and short enough for the menus
    struct Lobby {
        struct Player {
            std::string name;
            bool ready = false;
            bool operator==(const Player&) const = default;
        };
        Player own;
        Player other;
        int way_and_back = 0;  // of a packet, in milliseconds
        bool operator==(const Lobby&) const = default;
    };
    // Begins when both are ready. The player who has opened the game is the first one, on the left
    struct Match {
        int own_side = 0;
        std::uint32_t seed = 0;
        std::array<UnlockedInFights, 2> unlocked;
    };

    virtual ~NetworkPlay() = default;

    virtual bool has(Way) const { return false; }
    // To choose from before the way is open, where the machine knows several networks. The choice is kept, also for the next start
    virtual std::vector<std::string> connections() const { return {}; }
    virtual void use_connection(std::size_t /*number*/) {}
    // False: there are several, and none of them was chosen yet, or it is gone
    virtual bool knows_connection() const { return true; }
    virtual void open_game(Way) {}
    virtual void search_games(Way) {}
    virtual std::vector<FoundGame> found_games() const { return {}; }
    virtual void join(std::size_t /*found*/) {}
    // Until waiting for a player or looking for a game ends by itself; nothing while it does not
    virtual std::optional<int> seconds_left() const { return std::nullopt; }
    // For the other player to enter, while a game is open
    virtual std::string own_address() const { return {}; }
    virtual std::string own_port() const { return {}; }
    // The same for a player who is not in the same network: the router is asked for it, and to let him through
    struct PublicAddress {
        enum class State : std::uint8_t { unknown, asked, open };
        State state = State::unknown;
        std::string address, port;
        bool operator==(const PublicAddress&) const = default;
    };
    virtual PublicAddress public_address() const { return {}; }
    virtual std::string last_address() const { return {}; }  // that was entered here, also before the last start
    // False: this is no address
    virtual bool join(std::string_view /*address*/) { return false; }
    // Typed on a keyboard since the last call, see InputDevice::typed()
    virtual std::string typed() { return {}; }
    // Closes everything, whatever goes on. The other one hears of it
    virtual void leave() {}

    virtual State state() const { return State::closed; }
    virtual Ending ending() const { return Ending::none; }
    virtual std::string trouble() const { return {}; }  // of the network

    virtual Lobby lobby() const { return {}; }
    virtual void set_ready(bool, const UnlockedInFights&) {}
    virtual std::optional<Match> match() const { return std::nullopt; }

    // One step of the match: what is held here now goes on its way, and what counts in this step comes back, first the first player's.
    // Nothing: the other's buttons are not here yet, and the step cannot be made
    virtual std::optional<std::array<Buttons, 2>> take_turn(Buttons) { return std::nullopt; }
    // A number for the whole state of the game after this step, now and then
    virtual void check(std::uint32_t /*step*/, std::uint32_t /*sum*/) {}
    // Both do that after the same step
    virtual void end_match() {}
};

}  // namespace game
