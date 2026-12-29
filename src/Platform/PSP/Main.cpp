// The program for the PSP.
#include "Backends/Audio/PSPMediaEngine/Loudspeaker.hpp"
#include "Backends/Input/PSPCtrl/Pad.hpp"
#include "Backends/Network/PSP/HandheldNetwork.hpp"
#include "Backends/Renderer/PSPGU/GuRenderer.hpp"
#include "Backends/Renderer/PSPGU/GuScreen.hpp"
#include "Backends/Renderer/Software/QuickRenderer.hpp"
#include "Engine/Renderer/Chip/ChipOrSoftware.hpp"
#include "Platform/PSP/Files/FileSystem.hpp"
#include "Platform/PSP/Log/Log.hpp"
#include "Platform/PSP/System/Platform.hpp"
#include "Platform/PSP/Saving/SavedList.hpp"
#include "Platform/Shared/Saving/SaveFolder.hpp"
#include "Platform/PSP/System/Time.hpp"
#include "Engine/Interfaces/Services.hpp"
#include "App/Program.hpp"

#include <pspkernel.h>

PSP_MODULE_INFO("DragonBall", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(256);
PSP_HEAP_SIZE_KB(-1536);  // everything but this is ours; threads, the system's own windows and its parts for the network need some

int main(int count, char** arguments) {
    using namespace platforms::psp;
    static GuScreen display;
    static Loudspeaker loudspeaker;
    static Handheld system(display, loudspeaker);
    static GuRenderer chip(display);
    static renderers::QuickRenderer quick(Handheld::quick_memory());
    static renderers::ChipOrSoftware usual(chip, quick);
    static MemoryStick files(count > 0 ? arguments[0] : "", display);
    static Notes messages(files.own_folder());
    static ScreenClock clock;
    static Pad pad;
    static SavedList saves(display, count > 0 ? arguments[0] : "");
    static HandheldNetwork network(system);
    engine::install({.system = &system, .files = &files, .messages = &messages, .clock = &clock, .screen = &display, .renderer = &usual, .sound = &loudspeaker, .buttons = &pad, .saves = &saves, .network = &network, .saves_in = [](const auto& folder) { return std::make_unique<platforms::shared::SaveFolder>(folder); }});
    program::run(count, arguments);
    loudspeaker.fall_asleep();
    messages.write_rest();
    sceKernelExitGame();
    return 0;
}
