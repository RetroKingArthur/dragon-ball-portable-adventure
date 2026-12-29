#include "Tools/Package/Squeeze.hpp"

#include "Engine/Assets/Package/Squeezed.hpp"

#include <algorithm>
#include <cstring>

namespace tools {
namespace {

using namespace engine::squeezed_form;
constexpr std::size_t farthest = 0xffff;
constexpr std::size_t long_enough = 1024;  // nobody looks for anything longer

struct Match {
    std::size_t size = 0;
    std::size_t back = 0;
};

// Finds what was there before, through a chain of all places with the same four bytes, more or less
class Finder {
public:
    explicit Finder(std::span<const std::uint8_t> bytes) : bytes_(bytes), last_(1u << hash_bits, nowhere), before_(bytes.size(), nowhere) {}

    Match longest(std::size_t at) const {
        Match best;
        if (at + shortest > bytes_.size()) return best;
        int tries = 256;
        for (std::size_t place = last_[hash(at)]; place != nowhere && at - place <= farthest && --tries != 0; place = before_[place]) {
            std::size_t size = 0;
            while (size < long_enough && at + size < bytes_.size() && bytes_[place + size] == bytes_[at + size]) ++size;
            if (size > best.size) best = {size, at - place};
            if (size == long_enough) break;
        }
        return best;
    }
    void add(std::size_t at) {
        if (at + shortest > bytes_.size()) return;
        std::size_t& last = last_[hash(at)];
        before_[at] = last;
        last = at;
    }

private:
    static constexpr unsigned hash_bits = 16;
    static constexpr std::size_t nowhere = ~std::size_t{0};

    std::size_t hash(std::size_t at) const {
        std::uint32_t four = 0;
        std::memcpy(&four, &bytes_[at], sizeof four);
        return four * 2654435761u >> (32 - hash_bits);
    }

    std::span<const std::uint8_t> bytes_;
    std::vector<std::size_t> last_;
    std::vector<std::size_t> before_;
};

// How many bytes a count needs behind the token
std::size_t more_bytes(std::size_t count) { return count < in_token ? 0 : (count - in_token) / in_byte + 1; }

// For every place the best way on from there: a repetition of this size, or 0 for a byte as it is. Worked out from the end.
std::vector<Match> best_ways(std::span<const std::uint8_t> bytes) {
    std::vector<Match> ways(bytes.size());
    Finder finder(bytes);
    for (std::size_t at = 0; at < bytes.size(); ++at) {
        ways[at] = finder.longest(at);
        finder.add(at);
    }
    std::vector<std::size_t> cost(bytes.size() + 1, 0);
    for (std::size_t at = bytes.size(); at-- != 0;) {
        cost[at] = cost[at + 1] + 1;
        std::size_t chosen = 0;
        constexpr std::size_t tried = 64;  // shorter ones than the longest; beyond that it hardly matters
        const std::size_t longest = ways[at].size;
        for (std::size_t size = longest; size >= shortest; size = size > tried ? tried : size - 1) {
            const std::size_t whole = 3 + more_bytes(size - shortest) + cost[at + size];
            if (whole < cost[at]) {
                cost[at] = whole;
                chosen = size;
            }
        }
        ways[at].size = chosen;
    }
    return ways;
}

void write_more(std::vector<std::uint8_t>& out, std::size_t count) {
    if (count < in_token) return;
    for (count -= in_token; count >= in_byte; count -= in_byte) out.push_back(in_byte);
    out.push_back(static_cast<std::uint8_t>(count));
}

}  // namespace

std::vector<std::uint8_t> squeezed(std::span<const std::uint8_t> bytes) {
    const std::vector<Match> ways = best_ways(bytes);
    std::vector<std::uint8_t> out;
    for (std::size_t at = 0; at < bytes.size();) {
        const std::size_t begun = at;
        while (at < bytes.size() && ways[at].size == 0) ++at;
        const std::size_t plain = at - begun;
        const Match match = at < bytes.size() ? ways[at] : Match{};
        const std::size_t repeated = match.size == 0 ? 0 : match.size - shortest;
        out.push_back(static_cast<std::uint8_t>(std::min(plain, in_token) << 4 | std::min(repeated, in_token)));
        write_more(out, plain);
        out.insert(out.end(), bytes.begin() + static_cast<std::ptrdiff_t>(begun), bytes.begin() + static_cast<std::ptrdiff_t>(at));
        if (match.size == 0) break;
        out.push_back(static_cast<std::uint8_t>(match.back));
        out.push_back(static_cast<std::uint8_t>(match.back >> 8));
        write_more(out, repeated);
        at += match.size;
    }
    return out;
}

}  // namespace tools
