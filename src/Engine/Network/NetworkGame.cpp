#include "Engine/Network/NetworkGame.hpp"

namespace engine::network {

void NetworkGame::open(NetworkWay way, bool as_host, int connection) {
    leave();
    request_ = {.way = way, .is_host = as_host, .port = usual_port_, .connection = connection};
    port_ = network_.open(request_);
    state_ = State::opens;
}

void NetworkGame::begin() {
    alone_since_ = now_;
    if (request_.is_host) {
        open_game_.emplace(network_, name_);
        if (request_.way == NetworkWay::address) public_place_.emplace(network_, usual_port_, now_);
        state_ = State::waits;
    } else {
        search_.emplace(network_.random_number());
        state_ = State::searches;
    }
}

// Whoever has told somebody an address waits longer. While games are in the list, or an address is entered, nothing ends
NetworkGame::Time NetworkGame::patience() const {
    constexpr Time minute = 60 * 1000;
    const bool by_address = request_.way == NetworkWay::address;
    if (state_ == State::waits) return (by_address ? 10 : 3) * minute;
    return state_ == State::searches && !by_address && search_->found().empty() ? minute / 2 : 0;
}

std::optional<int> NetworkGame::seconds_left() const {
    const Time end = alone_since_ + patience();
    if (patience() == 0) return std::nullopt;
    return end <= now_ ? 0 : static_cast<int>((end - now_ + 999) / 1000);
}

void NetworkGame::join(std::size_t found) {
    if (search_ && found < search_->found().size()) join(NetworkAddress(search_->found()[found].address));
}

void NetworkGame::join(const NetworkAddress& address) {
    if (state_ != State::searches) return;
    joining_.emplace(address, network_.random_number(), name_, now_);
    state_ = State::joins;
}

void NetworkGame::leave() {
    if (session_ && port_) session_->say_goodbye(*port_, Farewell::leaves);
    forget_all();
    state_ = State::closed;
    ending_ = Ending::none;
    trouble_.clear();
}

void NetworkGame::forget_all() {
    session_.reset();
    joining_.reset();
    search_.reset();
    open_game_.reset();
    if (public_place_ && port_) public_place_->close(*port_);
    public_place_.reset();
    port_.reset();
}

void NetworkGame::end(Ending why) {
    const bool other_knows = why == Ending::other_has_left;
    if (session_ && port_ && !other_knows) session_->say_goodbye(*port_, why == Ending::not_in_step ? Farewell::not_in_step : Farewell::leaves);
    forget_all();
    state_ = State::ended;
    ending_ = why;
}

const std::vector<GameSearch::Found>& NetworkGame::found() const {
    static const std::vector<GameSearch::Found> none;
    return search_ ? search_->found() : none;
}

void NetworkGame::step(Time now) {
    now_ = now;
    if (!port_) return;
    const NetworkPort::State port = port_->step();
    if (port == NetworkPort::State::failed) {
        trouble_ = port_->trouble();
        return end(Ending::no_network);
    }
    if (port == NetworkPort::State::opens) return;
    if (state_ == State::opens) begin();
    receive_all();
    if (public_place_) public_place_->step(*port_, now);
    if (state_ == State::searches && request_.way != NetworkWay::address) search_->ask(*port_, usual_port_, now);
    if (seconds_left() == 0) return end(Ending::nobody);
    if (patience() == 0) alone_since_ = now;
    if (state_ == State::joins && !joining_->ask(*port_, now)) return end(Ending::no_answer);
    if (state_ != State::together) return;
    switch (session_->trouble(now)) {
    case Session::Trouble::silent: return end(Ending::silent);
    case Session::Trouble::not_in_step: return end(Ending::not_in_step);
    case Session::Trouble::none: break;
    }
}

void NetworkGame::send() {
    if (state_ == State::together) session_->send_news(*port_, now_);
}

void NetworkGame::receive_all() {
    constexpr int most = 32;  // in one step: nobody can keep the game from going on
    std::array<std::uint8_t, largest_packet> bytes{};
    for (int i = 0; i < most && port_; ++i) {
        const auto came = port_->receive(bytes);
        if (!came) return;
        if (came->size > bytes.size()) continue;
        if (public_place_ && public_place_->take(*port_, came->from, std::span(bytes).first(came->size), now_)) continue;
        receive(came->from, PacketReader(std::span(bytes).first(came->size)));
    }
}

void NetworkGame::receive(const NetworkAddress& from, PacketReader packet) {
    const auto header = read_header(packet);
    if (!header) return;
    if (state_ == State::together)
        receive_in_session(from, *header, packet);
    else if (request_.is_host)
        receive_as_host(from, *header, packet);
    else
        receive_as_guest(from, *header, packet);
}

void NetworkGame::receive_as_host(const NetworkAddress& from, const Header& header, PacketReader& rest) {
    if (header.kind == Kind::search) return open_game_->answer_search(*port_, from, header, rest.size());
    if (header.version != version) {
        if (header.kind == Kind::join) refuse(*port_, from, header, rest.size(), Refusal::other_version);
        return;
    }
    if (header.kind == Kind::join) return open_game_->answer_join(*port_, from, header, rest, now_);
    if (header.kind != Kind::session) return;
    const auto news = read_news(rest);
    if (!news) return;
    if (auto guest = open_game_->guest_with(from, header.guest_number, news->host_number, now_)) {
        begin_session(true, *std::move(guest));
        session_->receive(*news, now_);
    }
}

void NetworkGame::receive_as_guest(const NetworkAddress& from, const Header& header, PacketReader& rest) {
    if (header.kind == Kind::here) return search_->take_answer(from, header, rest, now_);
    if (state_ != State::joins || !joining_->is_answer(from, header)) return;
    if (header.kind == Kind::refuse) {
        const std::uint8_t why = rest.byte();
        end(why == static_cast<std::uint8_t>(Refusal::other_version) ? Ending::other_version : Ending::full);
    } else if (header.kind == Kind::accept && header.version == version) {
        if (auto host = joining_->read_accept(rest)) begin_session(false, *std::move(host));
    }
}

void NetworkGame::receive_in_session(const NetworkAddress& from, const Header& header, PacketReader& rest) {
    const Session::Other& other = session_->other();
    const bool is_from_other = from == other.address && header.guest_number == other.guest_number;
    if (header.kind == Kind::join && request_.is_host && !is_from_other) return refuse(*port_, from, header, rest.size(), header.version == version ? Refusal::full : Refusal::other_version);
    if (!is_from_other || header.version != version) return;
    if (header.kind == Kind::bye) {
        const bool is_right = rest.word() == other.host_number;
        const std::uint8_t why = rest.byte();
        if (is_right && rest.good()) end(why == static_cast<std::uint8_t>(Farewell::not_in_step) ? Ending::not_in_step : Ending::other_has_left);
        return;
    }
    if (header.kind != Kind::session) return;
    if (const auto news = read_news(rest); news && news->host_number == other.host_number) session_->receive(*news, now_);
}

void NetworkGame::begin_session(bool is_host, Session::Other other) {
    session_.emplace(is_host, std::move(other), network_.random_number(), now_);
    open_game_.reset();
    search_.reset();
    joining_.reset();
    state_ = State::together;
}

}  // namespace engine::network
