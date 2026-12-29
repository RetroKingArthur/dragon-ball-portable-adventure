#pragma once
// Two players who have found each other, from there to the end of the connection: who is ready, one match after the other, and whether the other one is still there.
#include "Engine/Interfaces/Network.hpp"
#include "Engine/Network/Match/Quality.hpp"
#include "Engine/Network/Packets/Protocol.hpp"

#include <utility>

namespace engine::network {

class Session {
public:
    // Milliseconds since some moment
    using Time = std::uint64_t;
    enum class Trouble : std::uint8_t { none, silent, not_in_step };
    struct Other {
        NetworkAddress address;
        std::string name;
        std::uint32_t guest_number = 0;  // both together: only these two know them
        std::uint32_t host_number = 0;
    };

    // `random`: nobody can guess it
    Session(bool is_host, Other other, std::uint32_t random, Time now) : is_host_(is_host), other_(std::move(other)), random_(random), last_heard_(now) {}

    bool is_host() const { return is_host_; }
    const Other& other() const { return other_; }
    int way_and_back() const { return round_trip_.milliseconds(); }

    // Before a match
    void offer(std::uint16_t what) { offer_ = what; }
    void set_ready(bool ready) { ready_ = ready; }
    bool is_ready() const { return ready_; }
    bool other_is_ready() const { return other_ready_; }

    // Begins on both sides when both are ready
    const Match* match() const { return plays_ ? &match_ : nullptr; }
    // One step of it with what is held here now, see Turns
    std::optional<Turns::Both> take_turn(Turns::Buttons held);
    void add_check(StateCheck check) { checks_.add_own(check); }
    float ahead() const { return plays_ ? rhythm_.ahead() : 0; }
    // After the same step on both sides
    void end_match();

    // A packet with the right numbers from the right address
    void receive(const News& news, Time now);
    Trouble trouble(Time now) const;
    void send_news(NetworkPort& port, Time now);
    void say_goodbye(NetworkPort& port, Farewell why) const;

private:
    void begin_match(const Match& match);
    bool has_news_for(Time now) const;

    bool is_host_;
    Other other_;
    std::uint32_t random_;

    std::uint32_t sent_packets_ = 0;
    std::uint32_t last_number_ = 0;  // of the other's packets
    std::uint32_t last_stamp_ = 0;
    Time stamp_came_ = 0;
    Time last_heard_;
    Time last_sent_ = 0;
    RoundTrip round_trip_;

    bool ready_ = false;
    bool other_ready_ = false;
    std::uint16_t offer_ = 0;
    std::uint16_t other_offer_ = 0;

    std::uint16_t round_ = 0;
    bool plays_ = false;
    Match match_;
    Turns turns_{1};
    Rhythm rhythm_;
    StateChecks checks_;
};

}  // namespace engine::network
