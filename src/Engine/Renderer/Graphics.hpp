#pragma once
// Everything that makes the picture: what a step draws is prepared here, and goes to the screen together when the step is over.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Colours/PreparedPalettes.hpp"
#include "Engine/Renderer/Display/LaterWork.hpp"
#include "Engine/Renderer/Display/PreparedDisplay.hpp"
#include "Engine/Renderer/Display/ScreenSetup.hpp"
#include "Engine/Renderer/Display/ShownPicture.hpp"
#include "Engine/Renderer/Display/WaitingMaps.hpp"
#include "Engine/Renderer/Sprites/Animator.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"
#include "Engine/Renderer/Sprites/SpriteList.hpp"
#include "Engine/Renderer/Sprites/TileCopies.hpp"
#include "Engine/Renderer/Sprites/TileSpace.hpp"

namespace engine {

class Graphics {
public:
    explicit Graphics(const Assets& assets) : sprite_data_(assets) {}

    // Everything is empty, for the start of the game
    void reset();

    Display& display() { return display_; }
    PreparedDisplay& prepared_display() { return display_; }
    Palettes& palettes() { return palettes_; }
    Animator& animator() { return animator_; }
    SpriteList& sprites() { return sprites_; }
    SpriteData& sprite_data() { return sprite_data_; }
    TileSpace& tiles() { return tiles_; }
    // What the step that runs now has prepared so far
    PreparedPicture& prepared() { return prepared_; }
    LaterWork& later() { return later_; }
    // What is on the screen
    ShownPicture& shown() { return shown_; }

    // The end of a step. First the line effect that the step before has prepared begins, then everything else goes to the screen
    void begin_lines();
    void show_step(SpriteList::Pause pause);
    // Instead of all this when nothing has moved: what is shown can be drawn again
    void repeat_lines() { shown_.repeat_lines(); }
    void show_colours();
    // Nothing is prepared for the next one yet
    void begin_step();
    void forget_waiting_maps() { maps_.forget(); }
    void forget_waiting_tiles();

private:
    void clear_map_areas();
    void copy_waiting_tiles();

    SpriteData sprite_data_;
    PreparedPicture prepared_;
    ShownPicture shown_;
    LaterWork later_;
    WaitingMaps maps_;
    TileCopies copies_;
    TileSpace tiles_;
    PreparedPalettes palettes_{prepared_, shown_};
    PreparedDisplay display_{prepared_, shown_, palettes_, maps_, copies_, later_};
    Animator animator_{sprite_data_, copies_, palettes_};
    SpriteList sprites_{sprite_data_};
};

}  // namespace engine
