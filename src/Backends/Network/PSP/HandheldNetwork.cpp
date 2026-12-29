#include "Backends/Network/PSP/HandheldNetwork.hpp"

#include "Backends/Network/PSP/AdhocPort.hpp"
#include "Backends/Network/PSP/HandheldPort.hpp"
#include "Backends/Network/PSP/WifiPort.hpp"

#include <pspkernel.h>
#include <psprtc.h>
#include <psputility.h>
#include <psputility_netparam.h>

#include <algorithm>

namespace platforms::psp {
namespace {

// The system counts them from 1 to 10; where one was deleted a number is missing
std::vector<int> saved_connections() {
    constexpr int last = 10;
    std::vector<int> numbers;
    for (int number = 1; number <= last; ++number)
        if (sceUtilityCheckNetParam(number) == 0) numbers.push_back(number);
    return numbers;
}

}  // namespace

std::vector<std::string> HandheldNetwork::connections() const {
    std::vector<std::string> names;
    for (const int number : saved_connections()) {
        netData data{};
        const bool is_known = sceUtilityGetNetParam(number, PSP_NETPARAM_NAME, &data) >= 0;
        data.asString[sizeof data.asString - 1] = 0;
        names.emplace_back(is_known ? data.asString : "");
    }
    return names;
}

std::unique_ptr<engine::NetworkPort> HandheldNetwork::open(const engine::NetworkRequest& request) {
    std::unique_ptr<Wireless> wireless;
    if (request.way == engine::NetworkWay::ad_hoc) {
        // Two machines have two addresses here, so a guest can use the same port
        wireless = std::make_unique<AdhocPort>(request.port);
    } else {
        const std::vector<int> saved = saved_connections();
        const auto chosen = static_cast<std::size_t>(std::max(request.connection, 0));
        wireless = std::make_unique<WifiPort>(chosen < saved.size() ? saved[chosen] : 0, request.is_host ? request.port : std::uint16_t{0});
    }
    return std::make_unique<HandheldPort>(system_, std::move(wireless));
}

std::string HandheldNetwork::player_name() const {
    std::array<char, 128> name{};
    if (sceUtilityGetSystemParamString(PSP_SYSTEMPARAM_ID_STRING_NICKNAME, name.data(), name.size() - 1) != 0) return {};
    return name.data();
}

// The PSP gives a program no true chance. The two clocks to the microsecond, at the moments when somebody pressed a button, come close
std::uint32_t HandheldNetwork::random_number() {
    u64 date = 0;
    sceRtcGetCurrentTick(&date);
    mixed_ += static_cast<std::uint64_t>(sceKernelGetSystemTimeWide()) * 0x9e3779b97f4a7c15u ^ date;
    mixed_ = (mixed_ ^ mixed_ >> 30) * 0xbf58476d1ce4e5b9u;
    mixed_ = (mixed_ ^ mixed_ >> 27) * 0x94d049bb133111ebu;
    mixed_ ^= mixed_ >> 31;
    return static_cast<std::uint32_t>(mixed_ >> 32);
}

}  // namespace platforms::psp
