#pragma once
// Starts and ends SDL, and hands on what the system tells the program.
#include "Backends/Input/SDL/Controls.hpp"
#include "Backends/Renderer/SDL/Window.hpp"
#include "Engine/Interfaces/Platform.hpp"

namespace platforms::desktop {

class Desktop final : public engine::System {
public:
    Desktop(sdl::Window& window, sdl::Controls& controls) : window_(window), controls_(controls) {}
    void start() override;
    bool goes_on() override;
    std::vector<std::string> languages() const override;

private:
    sdl::Window& window_;
    sdl::Controls& controls_;
};

// Ends SDL. Has to be made before everything that uses it, so that it goes last.
struct SdlEnd {
    SdlEnd() = default;
    ~SdlEnd();
    SdlEnd(const SdlEnd&) = delete;
    SdlEnd& operator=(const SdlEnd&) = delete;
};

}  // namespace platforms::desktop
