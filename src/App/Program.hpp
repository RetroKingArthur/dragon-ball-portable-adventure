#pragma once
// The program on every machine: reads its options, opens the data of the game and keeps the game going, all through Platform/Interfaces/Services.hpp.
namespace program {

// Call engine::install() before. Returns what main() has to return.
int run(int count, char** arguments);

}  // namespace program
