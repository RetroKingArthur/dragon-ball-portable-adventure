#pragma once
// What the program has to say, on a machine without a text window.
#include "Engine/Interfaces/Messages.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace platforms::psp {

// The log is a file beside the program. A thread writes it while the game waits for the screen: the memory stick takes longer than a picture.
// A mistake is written on the screen as well, until a button is pressed.
// The logs of the two times before are kept beside it as log-1.txt and log-2.txt.
class Notes final : public engine::Messages {
public:
    explicit Notes(const std::filesystem::path& folder);
    void tell(std::string_view text) override;
    void tell_mistake(std::string_view text) override;
    void note(std::string_view line) override;
    void write_rest();  // now; also before the program ends

private:
    static int run(unsigned size, void* self);
    static void keep_older(const std::filesystem::path& folder);

    std::string file_;
    std::string waiting_;
    int lock_ = -1;     // for waiting_
    int writes_ = -1;   // for the file
    int thread_ = -1;
};

}  // namespace platforms::psp
