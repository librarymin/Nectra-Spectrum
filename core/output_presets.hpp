#pragma once
#include <array>
#include <string_view>
namespace prism {
struct OutputPreset {
 std::string_view resolution;
 int fps, quality;
 std::string_view codec;
 bool transparent;
};
inline constexpr std::array<OutputPreset,6> outputPresets{{
 {"1280x720",30,6,"h264",false},
 {"1920x1080",30,12,"h264",false},
 {"1920x1080",60,12,"h264",false},
 {"3840x2160",60,24,"av1",false},
 {"1080x1920",60,12,"h264",false},
 {"1920x1080",60,24,"png",true}
}};
inline constexpr const OutputPreset* outputPreset(int index) {
 return index>=0&&index<static_cast<int>(outputPresets.size())?&outputPresets[index]:nullptr;
}
}
