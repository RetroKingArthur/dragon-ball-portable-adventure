#include "App/Network/LinkedPlay.hpp"

#include "Engine/Network/Finding/AddressText.hpp"
#include "Engine/Network/Finding/PlayerName.hpp"

#include <algorithm>

namespace program {
namespace {

using Way = game::NetworkPlay::Way;
using engine::network::NetworkGame;

engine::NetworkWay way_of(Way way) {
    switch (way) {
    case Way::ad_hoc: return engine::NetworkWay::ad_hoc;
    case Way::same_network: return engine::NetworkWay::same_network;
    case Way::address: return engine::NetworkWay::address;
    }
    return {};
}

std::string name_of_player(const engine::Services& machine, const Options& options) {
    return engine::network::clean_name(options.player_name.empty() && machine.network != nullptr ? machine.network->player_name() : options.player_name);
}

// What the player brings with him, as one number for the other machine
constexpr std::uint16_t stages_bit = 0x100;
std::uint16_t pack(const game::UnlockedInFights& unlocked) { return static_cast<std::uint16_t>(unlocked.fighters | (unlocked.stages ? stages_bit : 0)); }
game::UnlockedInFights unpack(std::uint16_t offer) {
    return {.fighters = static_cast<std::uint8_t>(offer | game::UnlockedInFights::from_the_start), .stages = (offer & stages_bit) != 0};
}

}  // namespace

LinkedPlay::LinkedPlay(const engine::Services& machine, const Options& options, Keep keep)
    : machine_(machine), keep_(std::move(keep)), port_(static_cast<std::uint16_t>(options.port)), last_address_(options.last_address), connection_(options.connection) {
    if (machine.network != nullptr) game_.emplace(*machine.network, name_of_player(machine, options), port_);
}

void LinkedPlay::step() {
    if (!game_) return;
    game_->step(machine_.clock->microseconds() / 1000);
    note_changes();
}

void LinkedPlay::send() {
    if (game_) game_->send();
}

// No names and no addresses: whoever reads the log does not need them
void LinkedPlay::note_changes() {
    static constexpr std::array names{"closed", "opens", "waits for a player", "searches", "joins", "together", "ended"};
    static constexpr std::array endings{"", "the other one has left", "silence", "not in the same step", "no answer", "other version", "full", "nobody came", "no network"};
    const State now = state();
    if (now == noted_) return;
    noted_ = now;
    std::string line = std::string("network: ") + names[static_cast<std::size_t>(now)];
    if (now == State::ended) line += std::string(", ") + endings[static_cast<std::size_t>(ending())] + ' ' + game_->trouble();
    machine_.messages->note(line);
}

double LinkedPlay::pace() const {
    constexpr double by_step = 0.01;
    constexpr double most = 0.02;
    const auto* const session = game_ ? game_->session() : nullptr;
    return session == nullptr ? 1 : 1 - std::clamp(static_cast<double>(session->ahead()) * by_step, -most, most);
}

bool LinkedPlay::has(Way way) const { return machine_.network != nullptr && machine_.network->has(way_of(way)); }

std::vector<std::string> LinkedPlay::connections() const {
    constexpr std::size_t longest = 20;  // of a line in the menu
    std::vector<std::string> names;
    if (machine_.network != nullptr) names = machine_.network->connections();
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto before = names.begin() + static_cast<std::ptrdiff_t>(i);
        const std::string number = ' ' + std::to_string(i + 1);
        names[i] = engine::network::clean_text(names[i], longest);
        if (names[i].empty())
            names[i] = "CONNECTION" + number;
        else if (std::find(names.begin(), before, names[i]) != before)  // the choice is kept by its name
            names[i] = names[i].substr(0, longest - number.size()) + number;
    }
    return names;
}

std::optional<std::size_t> LinkedPlay::kept_connection() const {
    const std::vector<std::string> names = connections();
    const auto found = std::ranges::find(names, connection_);
    if (connection_.empty() || found == names.end()) return std::nullopt;
    return static_cast<std::size_t>(found - names.begin());
}

void LinkedPlay::use_connection(std::size_t number) {
    const std::vector<std::string> names = connections();
    if (number >= names.size() || names[number] == connection_) return;
    connection_ = names[number];
    keep_("connection", connection_);
}

bool LinkedPlay::knows_connection() const { return kept_connection().has_value() || connections().size() < 2; }

void LinkedPlay::open(Way way, bool as_host) {
    if (game_) game_->open(way_of(way), as_host, static_cast<int>(kept_connection().value_or(0)));
}

void LinkedPlay::open_game(Way way) { open(way, true); }

void LinkedPlay::search_games(Way way) { open(way, false); }

std::vector<LinkedPlay::FoundGame> LinkedPlay::found_games() const {
    std::vector<FoundGame> games;
    if (game_)
        for (const auto& one : game_->found()) games.push_back({one.name, one.other_version});
    return games;
}

void LinkedPlay::join(std::size_t found) {
    if (game_) game_->join(found);
}

std::string LinkedPlay::own_address() const { return game_ ? game_->own_address() : std::string{}; }

LinkedPlay::PublicAddress LinkedPlay::public_address() const {
    using engine::network::PublicPlace;
    const PublicPlace* const place = game_ ? game_->public_place() : nullptr;
    if (place == nullptr || place->state() == PublicPlace::State::none) return {};
    if (place->state() == PublicPlace::State::asks) return {.state = PublicAddress::State::asked, .address = {}, .port = {}};
    return {.state = PublicAddress::State::open, .address = engine::network::write_address(place->address()), .port = std::to_string(place->address().port)};
}

bool LinkedPlay::join(std::string_view text) {
    const auto address = game_ ? game_->address_of(text) : std::nullopt;
    if (!address) return false;
    if (last_address_ != text) {
        last_address_ = text;
        keep_("address", last_address_);
    }
    game_->join(*address);
    return true;
}

void LinkedPlay::leave() {
    if (game_) game_->leave();
}

LinkedPlay::State LinkedPlay::state() const {
    if (!game_) return State::closed;
    switch (game_->state()) {
    case NetworkGame::State::closed: return State::closed;
    case NetworkGame::State::opens: return State::opens;
    case NetworkGame::State::waits: return State::waits;
    case NetworkGame::State::searches: return State::searches;
    case NetworkGame::State::joins: return State::joins;
    case NetworkGame::State::together: return State::together;
    case NetworkGame::State::ended: return State::ended;
    }
    return State::closed;
}

LinkedPlay::Ending LinkedPlay::ending() const {
    if (!game_) return Ending::none;
    switch (game_->ending()) {
    case NetworkGame::Ending::none: return Ending::none;
    case NetworkGame::Ending::other_has_left: return Ending::other_has_left;
    case NetworkGame::Ending::silent: return Ending::silent;
    case NetworkGame::Ending::not_in_step: return Ending::not_in_step;
    case NetworkGame::Ending::no_answer: return Ending::no_answer;
    case NetworkGame::Ending::other_version: return Ending::other_version;
    case NetworkGame::Ending::full: return Ending::full;
    case NetworkGame::Ending::nobody: return Ending::nobody;
    case NetworkGame::Ending::no_network: return Ending::no_network;
    }
    return Ending::none;
}

std::string LinkedPlay::trouble() const { return game_ ? game_->trouble() : std::string{}; }

LinkedPlay::Lobby LinkedPlay::lobby() const {
    const auto* const session = game_ ? game_->session() : nullptr;
    if (session == nullptr) return {};
    return {.own = {game_->name(), session->is_ready()}, .other = {session->other().name, session->other_is_ready()}, .way_and_back = session->way_and_back()};
}

void LinkedPlay::set_ready(bool ready, const game::UnlockedInFights& unlocked) {
    auto* const session = game_ ? game_->session() : nullptr;
    if (session == nullptr) return;
    session->offer(pack(unlocked));
    session->set_ready(ready);
}

std::optional<LinkedPlay::Match> LinkedPlay::match() const {
    const auto* const session = game_ ? game_->session() : nullptr;
    const auto* const match = session == nullptr ? nullptr : session->match();
    if (match == nullptr) return std::nullopt;
    return Match{.own_side = session->is_host() ? 0 : 1, .seed = match->seed, .unlocked = {unpack(match->offers[0]), unpack(match->offers[1])}};
}

std::optional<std::array<LinkedPlay::Buttons, 2>> LinkedPlay::take_turn(Buttons held) {
    auto* const session = game_ ? game_->session() : nullptr;
    const auto both = session == nullptr ? std::nullopt : session->take_turn(held);
    if (!both) return std::nullopt;
    if (session->is_host()) return std::array{both->own, both->other};
    return std::array{both->other, both->own};
}

void LinkedPlay::check(std::uint32_t step, std::uint32_t sum) {
    if (auto* const session = game_ ? game_->session() : nullptr; session != nullptr) session->add_check({step, sum});
}

void LinkedPlay::end_match() {
    if (auto* const session = game_ ? game_->session() : nullptr; session != nullptr) session->end_match();
}

}  // namespace program
