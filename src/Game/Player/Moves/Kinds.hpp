#pragma once
// The kinds of moves that are code of their own, by the name in the data. nullptr if there is none of that name there.
#include "Game/Player/Moves/PlayerMove.hpp"

namespace game {

using MakesMove = std::unique_ptr<PlayerMove> (*)(PlayerMoves& all, const MovePlan& plan);

MakesMove common_move(const std::string& kind);
MakesMove wave_move(const std::string& kind);
MakesMove fighters_move(const std::string& kind);
MakesMove soldiers_move(const std::string& kind);
MakesMove blues_move(const std::string& kind);
MakesMove machines_move(const std::string& kind);
MakesMove pilafs_move(const std::string& kind);
MakesMove demons_move(const std::string& kind);

template <class Move>
std::unique_ptr<PlayerMove> make_move(PlayerMoves& all, const MovePlan& plan) {
    return std::make_unique<Move>(all, plan);
}

struct MoveKind {
    const char* name;
    MakesMove make;
};
template <std::size_t count>
MakesMove kind_in(const MoveKind (&kinds)[count], const std::string& name) {
    for (const MoveKind& kind : kinds)
        if (name == kind.name) return kind.make;
    return nullptr;
}

}  // namespace game
