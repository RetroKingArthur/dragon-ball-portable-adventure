#include "Engine/Network/Match/Quality.hpp"

#include "Engine/Network/Match/Turns.hpp"

#include <algorithm>
#include <cmath>

namespace engine::network {

void RoundTrip::add(int milliseconds) {
    constexpr int longest = 5000;
    if (milliseconds < 0 || milliseconds > longest) return;
    const auto now = static_cast<float>(milliseconds);
    if (!is_known_) {
        usual_ = now;
        differs_ = now / 4;
        is_known_ = true;
        return;
    }
    constexpr float slowly = 0.05F;
    differs_ += (std::abs(now - usual_) - differs_) * slowly;
    usual_ += (now - usual_) * slowly;
}

int RoundTrip::steps_of_delay() const {
    constexpr float step = 1000.0F / 60;
    constexpr int least = 2;
    const float one_way = usual_ / 2 + 2 * differs_;
    return std::clamp(1 + static_cast<int>(std::ceil(one_way / step)), least, Turns::most_delay);
}

void Rhythm::add(int store) {
    constexpr float slowly = 1.0F / 16;
    own_ += (static_cast<float>(store) - own_) * slowly;
    ++steps_;
    ++went_on_;
}

std::int8_t Rhythm::own_store() const { return static_cast<std::int8_t>(std::clamp(own_ * 8, 0.0F, 127.0F)); }

int Rhythm::change_of_delay(int now, int measured) {
    constexpr float enough = 1.5F;
    constexpr float plenty = 4;
    constexpr int soon = 4;
    constexpr int later = 60;
    constexpr int much_later = 240;
    constexpr int calm = 1200;  // so long nothing was missing: only then shorter
    const float store = (own_ + other_) / 2;
    ++since_longer_;
    if (store < enough && steps_ >= (now < measured ? soon : later)) {
        steps_ = since_longer_ = 0;
        return 1;
    }
    if (store > plenty && now > measured && steps_ >= much_later && since_longer_ >= calm) {
        steps_ = 0;
        return -1;
    }
    return 0;
}

bool Rhythm::wants_to_wait() {
    constexpr float much = 2;
    constexpr int between = 40;
    if (went_on_ < between || ahead() < much) return false;
    went_on_ = 0;
    return true;
}

}  // namespace engine::network
