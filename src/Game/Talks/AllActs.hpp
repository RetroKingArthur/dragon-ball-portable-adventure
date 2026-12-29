#pragma once
// The talks, in the order of the story.
#include "Game/Talks/TalkActs.hpp"

namespace game::talks {

using MakeActs = std::unique_ptr<TalkActs> (*)(const TalkActs::Stage&);

template <class Acts>
std::unique_ptr<TalkActs> make(const TalkActs::Stage& stage) { return std::make_unique<Acts>(stage); }

// First journeys
std::unique_ptr<TalkActs> bear_thief(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> yamcha(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> oolong(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> kamehameha_lesson(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> pilaf(const TalkActs::Stage& stage);
// With Roshi and against the Red Ribbon Army
std::unique_ptr<TalkActs> stone_of_krillin(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> stubborn_guy(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> white(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> mayor(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> blue(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> climb(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> end_of_climb(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> way_to_the_army(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> pilafs_machines(const TalkActs::Stage& stage);
// Against King Piccolo
std::unique_ptr<TalkActs> tambourine(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> end_of_tambourine(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> king_piccolo(const TalkActs::Stage& stage);
// Nobody says anything
std::unique_ptr<TalkActs> fall(const TalkActs::Stage& stage);
std::unique_ptr<TalkActs> waiting(const TalkActs::Stage& stage);

}  // namespace game::talks
