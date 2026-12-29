#pragma once
// Some talks end the level, and a scene follows.
#include "Game/Talks/TalkScript.hpp"
#include "Game/Things/Surroundings.hpp"

namespace game {

void leave_after_talk(Surroundings& around, const TalkScript& script);

}  // namespace game
