#pragma once
// Messages on the console, and on Windows, where a program that is started with a click has none, in a small window.
#include "Platform/Shared/Log/Console.hpp"

namespace platforms::desktop {

class ComputerMessages final : public engine::Messages {
public:
    void tell(std::string_view text) override;
    void tell_mistake(std::string_view text) override;
    void note(std::string_view line) override { console_.note(line); }

private:
    shared::Console console_;
};

}  // namespace platforms::desktop
