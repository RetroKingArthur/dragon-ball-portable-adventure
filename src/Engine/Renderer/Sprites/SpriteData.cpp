#include "Engine/Renderer/Sprites/SpriteData.hpp"

#include "Engine/Assets/Assets.hpp"

#include <stdexcept>

namespace engine {

SpriteData::SpriteData(const Assets& assets) : assets_(assets) { load_again(); }

void SpriteData::load_again() {
    colours_ = assets_.sprite_colours();
    std::vector<std::string> sheets = assets_.sheets_of_animations();
    animations_.resize(sheets.size());
    for (std::size_t i = 0; i < sheets.size(); ++i)
        if (animations_[i].sheet != sheets[i]) animations_[i] = {std::move(sheets[i]), {}};
}

const SpriteSheet::Script& SpriteData::script(AnimationName animation) const {
    return sheet(animation.number).animations.at(animation.number).at(animation.variant);
}

SpriteData::Look SpriteData::first_look(AnimationName animation) const {
    constexpr std::size_t size_of_command = 3;
    const SpriteSheet::Script& words = script(animation);
    Look look;
    for (std::size_t i = 0; i + 1 < words.size(); i += size_of_command) {
        if (words[i] >= 0) {
            look.frame = static_cast<std::uint32_t>(words[i + 1]);
            return look;
        }
        if (words[i] == SpriteCommand::draw) look.drawing = words[i + 1];
    }
    throw std::runtime_error("an animation shows nothing at its start");
}

std::span<std::uint8_t> SpriteData::drawing_to_change(int animation, int number) { return sheet(animation).drawings.at(static_cast<std::size_t>(number)); }

SpriteSheet& SpriteData::sheet(int animation) const {
    Entry& entry = animations_.at(static_cast<std::size_t>(animation));
    if (!entry.loaded) {
        const auto loaded = std::make_shared<SpriteSheet>(assets_.sprite_sheet(entry.sheet));
        for (Entry& other : animations_)
            if (other.sheet == entry.sheet) other.loaded = loaded;
    }
    return *entry.loaded;
}

}  // namespace engine
