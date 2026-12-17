#pragma once
#include "prism.hpp"
#include <array>
#include <string_view>
namespace prism {
inline constexpr std::array<std::string_view,5> motionPresets{"Off","Drift","Orbit","Impact","Glitch"};
bool applyMotionPreset(Settings&,int index);
}
