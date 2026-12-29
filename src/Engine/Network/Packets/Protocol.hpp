#pragma once
// What two machines say to each other. Whoever changes something here, or how a fight is calculated, raises `version`.
#include "Engine/Network/Match/StateChecks.hpp"
#include "Engine/Network/Match/Turns.hpp"
#include "Engine/Network/Packets/Packet.hpp"

#include <optional>

namespace engine::network {

constexpr std::uint8_t version = 2;

enum class Kind : std::uint8_t { search = 1, here, join, accept, refuse, session, bye };
enum class Refusal : std::uint8_t { other_version = 1, full };
enum class Farewell : std::uint8_t { leaves = 1, not_in_step };

// The beginning of every packet. It stays the same in all versions, and so does all of `refuse`
struct Header {
    std::uint8_t version = network::version;
    Kind kind = Kind::search;
    std::uint32_t guest_number = 0;  // chosen by whoever asks; all answers have it
};
void write(PacketWriter& to, const Header& header);
std::optional<Header> read_header(PacketReader& from);  // nothing: it is not for this game

// Whoever asks sends at least as much as he gets, so that nobody can use the answers to flood somebody else
constexpr std::size_t size_of_question = 32;

PacketWriter search_packet(std::uint32_t guest_number);
PacketWriter here_packet(std::uint32_t guest_number, std::string_view name);
PacketWriter join_packet(std::uint32_t guest_number, std::string_view name);
PacketWriter accept_packet(std::uint32_t guest_number, std::uint32_t host_number, std::string_view name);
PacketWriter refuse_packet(std::uint32_t guest_number, Refusal why);
PacketWriter bye_packet(std::uint32_t guest_number, std::uint32_t host_number, Farewell why);

struct Match {
    std::uint32_t seed = 0;               // of the random numbers
    std::array<std::uint16_t, 2> offers{};  // what each player brings with him, host first; only the game knows what it means
};

// Goes to the other one again and again, with everything that he may not have yet
struct News {
    std::uint32_t host_number = 0;
    std::uint32_t number = 0;    // of this packet
    std::uint32_t sent = 0;      // milliseconds of the sender's clock
    std::uint32_t last_sent = 0;  // the same of the last packet from the other side
    std::uint16_t since_then = 0;  // milliseconds from its arrival to this packet
    std::uint16_t round = 0;     // the match that runs, or the last one
    bool plays = false;
    bool ready = false;
    std::uint16_t offer = 0;
    Match match;                 // of this round, from the host
    std::int8_t store = 0;       // see Rhythm
    std::uint32_t next_wanted = 0;
    StateCheck check;
    std::uint32_t first_turn = 0;
    std::uint8_t turn_count = 0;
    std::array<Turns::Buttons, Turns::most_on_the_way> turns{};
    std::span<const Turns::Buttons> all_turns() const { return std::span(turns).first(turn_count); }
};
PacketWriter news_packet(std::uint32_t guest_number, const News& news);
std::optional<News> read_news(PacketReader& from);

}  // namespace engine::network
