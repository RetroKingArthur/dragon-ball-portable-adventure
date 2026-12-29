// The program for the computer: its window, keyboard, gamepad and loudspeaker.
#include "Backends/Audio/SDL/Speaker.hpp"
#include "Backends/Input/SDL/Controls.hpp"
#include "Backends/Network/Sockets/ComputerNetwork.hpp"
#include "Backends/Renderer/SDL/Window.hpp"
#include "Backends/Renderer/Software/QuickRenderer.hpp"
#include "Platform/Desktop/Files/FileSystem.hpp"
#include "Platform/Desktop/Log/ComputerMessages.hpp"
#include "Platform/Desktop/Saving/ComputerSaves.hpp"
#include "Platform/Desktop/System/Platform.hpp"
#include "Platform/Desktop/System/Time.hpp"
#include "Engine/Interfaces/Services.hpp"
#include "App/Program.hpp"

int main(int count, char** arguments) {
    using namespace platforms::desktop;
    using namespace platforms::sdl;
    const SdlEnd end;
    Window window;
    Controls controls;
    Speaker speaker;
    SystemClock clock;
    ComputerFiles files;
    Desktop desktop(window, controls);
    renderers::QuickRenderer renderer;
    ComputerSaves saves(files.own_folder());
    platforms::sockets::ComputerNetwork network;
    ComputerMessages messages;
    engine::install({.system = &desktop, .files = &files, .messages = &messages, .clock = &clock, .screen = &window, .renderer = &renderer, .sound = &speaker, .buttons = &controls, .saves = &saves, .network = &network, .saves_in = [](const auto& folder) { return std::make_unique<ComputerSaves>(folder); }});
    return program::run(count, arguments);
}
