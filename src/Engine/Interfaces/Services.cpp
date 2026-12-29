#include "Engine/Interfaces/Services.hpp"

#include <stdexcept>

namespace engine {
namespace {

Services installed;

bool complete(const Services& all) {
    return all.system != nullptr && all.files != nullptr && all.messages != nullptr && all.clock != nullptr && all.screen != nullptr && all.renderer != nullptr && all.sound != nullptr &&
           all.buttons != nullptr && all.saves != nullptr && all.saves_in != nullptr;
}

}  // namespace

void install(const Services& services) {
    if (!complete(services)) throw std::logic_error("a part of the platform is missing");
    installed = services;
}

const Services& services() {
    if (!complete(installed)) throw std::logic_error("no platform is installed");
    return installed;
}

}  // namespace engine
