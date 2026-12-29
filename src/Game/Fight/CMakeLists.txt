target_sources(game PRIVATE
    Fight.cpp
    FightData.cpp
    FightPauseMenu.cpp
    FightRun.cpp
    FightSetup.cpp
    LeaveQuestion.cpp
    SeriesEnd.cpp
    StoryGoals.cpp)
add_subdirectory(Display)
add_subdirectory(Fighters)
add_subdirectory(GreatAttacks)
add_subdirectory(Pilots)
add_subdirectory(Rules)
