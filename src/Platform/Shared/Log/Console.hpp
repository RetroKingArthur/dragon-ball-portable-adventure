#pragma once
// Messages on the console, for every machine that has one.
#include "Engine/Interfaces/Messages.hpp"

namespace platforms::shared {

class Console final : public engine::Messages {
public:
    void tell(std::string_view text) override;
    void tell_mistake(std::string_view text) override;
    void note(std::string_view line) override;
};

}  // namespace platforms::shared
