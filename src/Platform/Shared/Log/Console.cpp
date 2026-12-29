#include "Platform/Shared/Log/Console.hpp"

#include <cstdio>

namespace platforms::shared {
namespace {

void write(std::FILE* to, std::string_view text) {
    std::fwrite(text.data(), 1, text.size(), to);
    std::fputc('\n', to);
    std::fflush(to);
}

}  // namespace

void Console::tell(std::string_view text) { write(stdout, text); }
void Console::tell_mistake(std::string_view text) { write(stderr, text); }
void Console::note(std::string_view line) { write(stdout, line); }

}  // namespace platforms::shared
