#pragma once
#include <string_view>
#include <array>
namespace prism {
struct Settings;struct Color;struct Scene;
inline constexpr std::array<std::string_view,18> designPresets{
 "Aurora","Powder Sky","Ember","Violet","Ink","Sunset",
 "Glacier","Sakura","Deep Ocean","Jade","Champagne","Crimson",
 "Neon Circuit","Moonlight","Electric Lime","Rose Gold","Daybreak","Lavender Mist"
};
bool applyDesignPreset(Settings&,int index);
inline constexpr std::array<std::string_view,4> opticsPresets{"Off","Prism","Nebula","Glass"};
bool applyOpticsPreset(Settings&,int index);
Color designColor(const Settings&,float angle,float frequency,float level);
float barThickness(float original,float pitch,float widthPercent,float gapPercent);
Color animatedBackground(const Scene&,float x,float y);
}
