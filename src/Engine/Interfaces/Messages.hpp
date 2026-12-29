#pragma once
// What the program has to say, to the person who plays and to those who look for a mistake.
#include <string_view>

namespace engine {

class Messages {
public:
    virtual ~Messages() = default;
    // For the person: an answer, or what went wrong and what to do. On a machine without a text window it has to be shown some other way.
    virtual void tell(std::string_view text) = 0;
    virtual void tell_mistake(std::string_view text) = 0;
    // For whoever looks for a mistake: a line in a log
    virtual void note(std::string_view line) = 0;
};

}  // namespace engine
