#pragma once
// Scene 70: Goku flies through King Piccolo. Two events in the middle of the story.
#include "Game/Scenes/StoryScript.hpp"

#include <memory>

namespace game {

// Between two texts: the blow, and Goku flies up
std::unique_ptr<SceneEvent> last_blow();
// And what it does to King Piccolo
std::unique_ptr<SceneEvent> piccolo_bursts();

}  // namespace game
