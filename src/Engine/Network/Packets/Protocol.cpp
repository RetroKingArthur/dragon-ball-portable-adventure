#include "Engine/Network/Packets/Protocol.hpp"

#include "Engine/Network/Finding/PlayerName.hpp"

namespace engine::network {
namespace {

constexpr std::uint32_t mark = 0x44424141;  // DBAA

constexpr std::uint8_t plays_bit = 1;
constexpr std::uint8_t ready_bit = 2;

PacketWriter begin(Kind kind, std::uint32_t guest_number) {
    PacketWriter packet;
    write(packet, {.kind = kind, .guest_number = guest_number});
    return packet;
}

}  // namespace

void write(PacketWriter& to, const Header& header) {
    to.word(mark);
    to.byte(header.version);
    to.byte(static_cast<std::uint8_t>(header.kind));
    to.word(header.guest_number);
}

std::optional<Header> read_header(PacketReader& from) {
    const bool is_ours = from.word() == mark;
    Header header;
    header.version = from.byte();
    const std::uint8_t kind = from.byte();
    header.guest_number = from.word();
    if (!is_ours || !from.good() || kind < static_cast<std::uint8_t>(Kind::search) || kind > static_cast<std::uint8_t>(Kind::bye)) return std::nullopt;
    header.kind = static_cast<Kind>(kind);
    return header;
}

PacketWriter search_packet(std::uint32_t guest_number) {
    PacketWriter packet = begin(Kind::search, guest_number);
    packet.fill_to(size_of_question);
    return packet;
}

PacketWriter here_packet(std::uint32_t guest_number, std::string_view name) {
    PacketWriter packet = begin(Kind::here, guest_number);
    packet.text(name, longest_name);
    return packet;
}

PacketWriter join_packet(std::uint32_t guest_number, std::string_view name) {
    PacketWriter packet = begin(Kind::join, guest_number);
    packet.text(name, longest_name);
    packet.fill_to(size_of_question);
    return packet;
}

PacketWriter accept_packet(std::uint32_t guest_number, std::uint32_t host_number, std::string_view name) {
    PacketWriter packet = begin(Kind::accept, guest_number);
    packet.word(host_number);
    packet.text(name, longest_name);
    return packet;
}

PacketWriter refuse_packet(std::uint32_t guest_number, Refusal why) {
    PacketWriter packet = begin(Kind::refuse, guest_number);
    packet.byte(static_cast<std::uint8_t>(why));
    return packet;
}

PacketWriter bye_packet(std::uint32_t guest_number, std::uint32_t host_number, Farewell why) {
    PacketWriter packet = begin(Kind::bye, guest_number);
    packet.word(host_number);
    packet.byte(static_cast<std::uint8_t>(why));
    return packet;
}

PacketWriter news_packet(std::uint32_t guest_number, const News& news) {
    PacketWriter packet = begin(Kind::session, guest_number);
    packet.word(news.host_number);
    packet.word(news.number);
    packet.word(news.sent);
    packet.word(news.last_sent);
    packet.half(news.since_then);
    packet.half(news.round);
    packet.byte(static_cast<std::uint8_t>((news.plays ? plays_bit : 0) | (news.ready ? ready_bit : 0)));
    packet.half(news.offer);
    packet.word(news.match.seed);
    for (const std::uint16_t offer : news.match.offers) packet.half(offer);
    packet.byte(static_cast<std::uint8_t>(news.store));
    packet.word(news.next_wanted);
    packet.word(news.check.step);
    packet.word(news.check.sum);
    packet.word(news.first_turn);
    packet.byte(news.turn_count);
    for (const Turns::Buttons turn : news.all_turns()) packet.half(turn);
    return packet;
}

std::optional<News> read_news(PacketReader& from) {
    News news;
    news.host_number = from.word();
    news.number = from.word();
    news.sent = from.word();
    news.last_sent = from.word();
    news.since_then = from.half();
    news.round = from.half();
    const std::uint8_t flags = from.byte();
    news.plays = (flags & plays_bit) != 0;
    news.ready = (flags & ready_bit) != 0;
    news.offer = from.half();
    news.match.seed = from.word();
    for (std::uint16_t& offer : news.match.offers) offer = from.half();
    news.store = static_cast<std::int8_t>(from.byte());
    news.next_wanted = from.word();
    news.check.step = from.word();
    news.check.sum = from.word();
    news.first_turn = from.word();
    news.turn_count = from.byte();
    if (news.turn_count > news.turns.size()) return std::nullopt;
    for (std::size_t i = 0; i < news.turn_count; ++i) news.turns[i] = from.half();
    return from.good() ? std::optional(news) : std::nullopt;
}

}  // namespace engine::network
