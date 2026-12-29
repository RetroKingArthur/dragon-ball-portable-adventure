#include "Engine/Network/Match/Session.hpp"

#include <algorithm>

namespace engine::network {

void Session::begin_match(const Match& match) {
    ++round_;
    plays_ = true;
    ready_ = other_ready_ = false;
    match_ = match;
    turns_ = Turns(round_trip_.steps_of_delay());
    rhythm_ = {};
    checks_ = {};
}

// The turns stay: the other one may still need the last ones
void Session::end_match() { plays_ = false; }

std::optional<Turns::Both> Session::take_turn(Turns::Buttons held) {
    rhythm_.add(turns_.store());
    const int change = rhythm_.change_of_delay(turns_.delay(), round_trip_.steps_of_delay());
    if (change > 0) turns_.lengthen_delay();
    if (change < 0) turns_.shorten_delay();
    if (rhythm_.wants_to_wait()) {
        turns_.notice(held);
        return std::nullopt;
    }
    return turns_.take(held);
}

void Session::receive(const News& news, Time now) {
    last_heard_ = std::max(last_heard_, now);
    // Whatever only goes forward may also come from an old packet
    if (news.round == round_) {
        turns_.receive(news.first_turn, news.all_turns());
        turns_.has_arrived(news.next_wanted);
        checks_.add_other(news.check);
    }
    if (news.number <= last_number_) return;
    last_number_ = news.number;
    last_stamp_ = news.sent;
    stamp_came_ = now;
    if (news.last_sent != 0) round_trip_.add(static_cast<int>(static_cast<std::uint32_t>(now) - news.last_sent - news.since_then));
    rhythm_.take_other_store(news.store);
    other_ready_ = news.ready && !news.plays && news.round == round_;
    other_offer_ = news.offer;
    if (plays_) return;
    if (is_host_) {
        if (!ready_ || !other_ready_) return;
        constexpr std::uint32_t far_away = 0x9e3779b9;
        random_ += far_away;
        begin_match({.seed = random_, .offers = {offer_, other_offer_}});
    } else if (news.plays && news.round == static_cast<std::uint16_t>(round_ + 1)) {
        begin_match(news.match);
        turns_.receive(news.first_turn, news.all_turns());
    }
}

Session::Trouble Session::trouble(Time now) const {
    constexpr Time longest_silence = 8000;
    if (checks_.differ()) return Trouble::not_in_step;
    return now > last_heard_ + longest_silence ? Trouble::silent : Trouble::none;
}

// In each step while somebody waits for buttons, otherwise now and then
bool Session::has_news_for(Time now) const {
    constexpr Time now_and_then = 100;
    return plays_ || turns_.count_on_the_way() != 0 || now >= last_sent_ + now_and_then;
}

void Session::send_news(NetworkPort& port, Time now) {
    if (!has_news_for(now)) return;
    last_sent_ = now;
    News news{.host_number = other_.host_number,
              .number = ++sent_packets_,
              .sent = static_cast<std::uint32_t>(now),
              .last_sent = last_stamp_,
              .since_then = static_cast<std::uint16_t>(std::min<Time>(now - std::min(now, stamp_came_), 0xffff)),
              .round = round_,
              .plays = plays_,
              .ready = ready_,
              .offer = offer_,
              .match = is_host_ ? match_ : Match{},
              .store = rhythm_.own_store(),
              .next_wanted = turns_.next_wanted(),
              .check = checks_.last_own(),
              .first_turn = turns_.first_on_the_way(),
              .turn_count = static_cast<std::uint8_t>(turns_.count_on_the_way())};
    for (std::uint32_t i = 0; i < news.turn_count; ++i) news.turns[i] = turns_.made(news.first_turn + i);
    port.send(other_.address, news_packet(other_.guest_number, news).bytes());
}

void Session::say_goodbye(NetworkPort& port, Farewell why) const {
    constexpr int often_enough = 3;  // one of them will arrive; if not, the silence says it
    const PacketWriter packet = bye_packet(other_.guest_number, other_.host_number, why);
    for (int i = 0; i < often_enough; ++i) port.send(other_.address, packet.bytes());
}

}  // namespace engine::network
