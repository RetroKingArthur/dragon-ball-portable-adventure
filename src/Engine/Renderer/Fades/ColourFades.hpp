#pragma once
// Fades of single palettes: up to four at the same time change a copy of all colours, which is shown instead of them.
#include "Engine/Renderer/Colours/Palettes.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <span>

namespace engine {

struct ColourFade {
    // `darker_letters` leaves the colour behind everything as it is. `redder`: red gets brighter, the others darker.
    enum class Kind : std::int8_t { darker_letters, brighter, darker, redder };
    enum Flag : std::uint8_t {
        over = 1,
        copies = 2,  // the colours are copied for it
        only_moves = 4,
        stays = 8,  // when it has arrived
        arrived = 0x40,
        in_pause = 0x80,  // goes on while the game is stopped
    };
    static constexpr int full = 32;

    Kind kind;
    std::int8_t level;  // so much is added to or taken from each part of a colour
    std::int8_t target;
    std::uint8_t unknown_3[3];
    std::uint8_t priority;
    std::uint8_t flags;
    std::uint16_t sprite_palettes;  // one bit each
    std::uint16_t background_palettes;
    std::int16_t speed;     // in 1/256 for each step
    std::int16_t position;  // the level in 1/256

    bool has(Flag flag) const { return (flags & flag) != 0; }
    void change(std::span<Colour, 256> palettes, std::uint16_t which, bool with_backdrop) const;
    void move();
};
static_assert(sizeof(ColourFade) == 0x10);

class ColourFades {
public:
    static constexpr std::size_t count = 4;
    static constexpr int none = -1;
    using Order = std::array<int, count>;
    // First those of the background, then those of the sprites
    using Colours = std::array<Colour, 512>;

    // `start` is called when the first fade begins: from then on somebody has to call step, until everything is over
    explicit ColourFades(std::function<void()> start) : start_(std::move(start)) {}

    enum class Way : bool { from_white, to_white };
    // It can still be changed before the next step
    ColourFade& begin(int number, Way way);

    struct Result {
        bool over = false;
        bool copied = false;   // the colours that are to be shown are new
        bool changed = false;  // and not the usual ones
    };
    Result step(std::span<const Colour, 512> colours, bool paused);
    void stop() { running_ = false; }

    // The numbers of those that run, the one that is applied first in front
    const Order& order() const { return order_; }
    std::array<ColourFade, count>& fades() { return fades_; }
    // What the fades have made of the colours
    Colours& shown() { return shown_; }

private:
    void insert(int fade, std::size_t at);
    void remove(std::size_t at);
    bool copy(std::span<const Colour, 512> colours);

    std::array<ColourFade, count> fades_{};
    Colours shown_{};
    std::function<void()> start_;
    Order order_{none, none, none, none};
    bool running_ = false;
};

}  // namespace engine
