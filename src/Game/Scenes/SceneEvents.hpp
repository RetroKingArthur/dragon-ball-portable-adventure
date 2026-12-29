#pragma once
// What happens in single scenes besides reading. See SceneEvent.
#include "Game/Scenes/StoryScript.hpp"

namespace game {

// All but the text turns white, then the screen flashes red. The rest of the text and the next one are read without pictures.
std::unique_ptr<SceneEvent> red_flashes();

// Three flashes of light, and Flying Nimbus comes. It leaves again when the sixth picture in turn comes.
std::unique_ptr<SceneEvent> nimbus_comes();

// Two seconds without a text
std::unique_ptr<SceneEvent> quiet_moment();

// Lightning in the dark, then the next picture on the first background comes out of white and slides down
std::unique_ptr<SceneEvent> shenron_comes();

// Something falls from the sky, see FallingWish
std::unique_ptr<SceneEvent> wish_falls();

// The first background flashes a few times before a white one
std::unique_ptr<SceneEvent> crystal_ball();

// The figures in front of the pictures melt away
std::unique_ptr<SceneEvent> figures_melt(StoryScene& scene);

// Beside the reading: the third background looks to one side and comes back, in parts 4 and 5
std::unique_ptr<SceneEvent> look_around();

// Beside the reading: from part 4 on the first background goes to its other half
std::unique_ptr<SceneEvent> go_across();

// The cave shakes until everything is white and then black, where one text is read. Beside the reading and this: the shaking and the stones that fall.
std::unique_ptr<SceneEvent> cave_collapses();
std::unique_ptr<SceneEvent> shaking_ground();

// Beside the reading: from part 5 on something blows up far away, never twice in the same way
std::unique_ptr<SceneEvent> distant_blasts();

// Beside the reading: somebody knocks until the shot is heard
std::unique_ptr<SceneEvent> knocking();

// The picture in turn is shaken; one text is read after it
std::unique_ptr<SceneEvent> picture_shakes();

// Everything goes black, where three texts are read, then white
std::unique_ptr<SceneEvent> words_in_the_dark();

// The same with four: how the old Piccolo gets his youth back
std::unique_ptr<SceneEvent> piccolo_is_young_again();

}  // namespace game
