#include "Engine/Renderer/Sprites/Animator.hpp"

#include <stdexcept>
#include <utility>

namespace engine {
namespace {

std::int8_t part(std::int32_t word, int number) { return static_cast<std::int8_t>(word >> number * 8); }

}  // namespace

void Animator::rewind(Sprite& sprite) {
    sprite.running = sprite.animation;
    sprite.position = 0;
    sprite.time = 0;
    sprite.ended = false;
}

void Animator::load_colours(Running& running) const {
    const Sprite& sprite = running.sprite;
    if (sprite.keeps_colours) return;
    palettes_.load_sprites(data_.colours(running.word(1)), (sprite.palette + running.word(2)) * 16);
}

void Animator::set_box(Running& running) {
    const Sprite& sprite = running.sprite;
    const std::int32_t kind = running.word(1);
    const std::int32_t edges = running.word(2);
    const auto number = static_cast<std::size_t>(kind & 15);
    if (number >= running.boxes.size()) return;
    SpriteBox box{kind, part(edges, 0), part(edges, 1), part(edges, 2), part(edges, 3)};
    if (box.left == box.right && box.top == box.bottom) {
        box.kind = SpriteBox::none;
    } else {
        const auto turn_round = [](std::int8_t& a, std::int8_t& b) {
            std::swap(a, b);
            a = static_cast<std::int8_t>(-a);
            b = static_cast<std::int8_t>(-b);
        };
        if (sprite.upside_down) turn_round(box.top, box.bottom);
        if (sprite.mirrored) turn_round(box.left, box.right);
    }
    running.boxes[number] = box;
}

bool Animator::run_commands(Running& running) {
    Sprite& sprite = running.sprite;
    while (true) {
        const std::int32_t word = running.word(0);
        switch (word) {
        case SpriteCommand::draw:
            if (!sprite.keeps_tiles) running.tiles.push_back({data_.drawing(sprite.running.number, running.word(1)), sprite.place});
            sprite.position += 3;
            break;
        case SpriteCommand::colours:
            load_colours(running);
            sprite.position += 3;
            break;
        case SpriteCommand::jump_back:
            ++running.jumped_back;
            sprite.position = static_cast<std::uint16_t>(sprite.position - running.word(1));
            break;
        case SpriteCommand::end: sprite.ended = true; return false;
        case SpriteCommand::box:
            set_box(running);
            sprite.position += 3;
            break;
        default:
            if (word < 0) throw std::runtime_error("unknown command in an animation");
            return true;
        }
    }
}

void Animator::show_frame(Running& running) {
    Sprite& sprite = running.sprite;
    sprite.frame = static_cast<std::uint32_t>(running.word(1));
    sprite.position += 2;
}

bool Animator::step(Sprite& sprite, std::span<SpriteBox> boxes) {
    if (sprite.running != sprite.animation) rewind(sprite);
    if (sprite.ended) return false;
    const int passed = sprite.speed * 16;
    if (sprite.time > 0) {
        sprite.time = static_cast<std::int16_t>(sprite.time - passed);
        return true;
    }
    Running running{sprite, data_.script(sprite.animation), boxes, {}, 0};
    const bool goes_on = run_commands(running);
    for (const TileCopies::Copy& tiles : running.tiles) copies_.add(tiles);
    if (!goes_on) return false;
    sprite.time = static_cast<std::int16_t>((running.word(0) << 8) + sprite.time - passed);
    show_frame(running);
    return true;
}

bool Animator::start_at(Sprite& sprite, int steps, std::span<SpriteBox> boxes) {
    rewind(sprite);
    Running running{sprite, data_.script(sprite.animation), boxes, {}, 0};
    int left = steps;
    int length = 0;  // of the frames so far
    int round = 0;   // length of the part that is repeated
    bool goes_on = true;
    while (left >= 0) {
        running.jumped_back = 0;
        goes_on = run_commands(running);
        if (running.jumped_back != 0) round = length;
        if (!goes_on) break;
        const int time = running.word(0);
        left -= time;
        sprite.time = static_cast<std::int16_t>(-(left * 256));
        if (round != 0 && left > 0)
            left %= round;
        else
            length += time;
        show_frame(running);
    }
    if (!running.tiles.empty()) copies_.add(running.tiles.back());
    return goes_on;
}

}  // namespace engine
