#include "Engine/Assets/Package/Squeezed.hpp"

#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace engine {
namespace {

using namespace squeezed_form;

[[noreturn]] void fail() { throw std::runtime_error("squeezed data is damaged"); }

}  // namespace

void unsqueeze(std::span<const std::uint8_t> from, std::span<std::uint8_t> to) {
    const std::uint8_t* in = from.data();
    const std::uint8_t* const in_end = in + from.size();
    std::uint8_t* out = to.data();
    std::uint8_t* const out_end = out + to.size();
    const auto count = [&](std::size_t begun) {
        if (begun != in_token) return begun;
        for (std::uint8_t more = in_byte; more == in_byte;) {
            if (in == in_end) fail();
            more = *in++;
            begun += more;
        }
        return begun;
    };
    while (out != out_end) {
        if (in == in_end) fail();
        const std::uint8_t token = *in++;
        const std::size_t plain = count(token >> 4);
        if (plain > static_cast<std::size_t>(in_end - in) || plain > static_cast<std::size_t>(out_end - out)) fail();
        if (plain != 0) std::memcpy(out, in, plain);
        in += plain;
        out += plain;
        if (out == out_end) break;
        if (in_end - in < 2) fail();
        const std::size_t back = in[0] | static_cast<std::size_t>(in[1]) << 8;
        in += 2;
        const std::size_t size = count(token & 15u) + shortest;
        if (back == 0 || back > static_cast<std::size_t>(out - to.data()) || size > static_cast<std::size_t>(out_end - out)) fail();
        const std::uint8_t* const before = out - back;
        if (back >= size)
            std::memcpy(out, before, size);
        else
            for (std::size_t i = 0; i < size; ++i) out[i] = before[i];  // it repeats what it is just writing
        out += size;
    }
    if (in != in_end) fail();
}

}  // namespace engine
