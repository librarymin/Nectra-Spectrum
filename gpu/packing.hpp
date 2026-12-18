#pragma once
#include "prism.hpp"
#include <cstddef>
#include <span>
#include <type_traits>
#include <vector>
namespace prism::gpu {
// Exact IA layout shared with HLSL: float2, float2, float4, float4.
// No compiler-dependent enum size or implicit GPU-side padding.
struct Instance {
 float fromX,fromY,toX,toY;
 float radius,width,glow,kind;
 float red,green,blue,alpha;
};
static_assert(std::is_standard_layout_v<Instance>);
static_assert(sizeof(Instance)==48);
static_assert(offsetof(Instance,fromX)==0&&offsetof(Instance,toX)==8&&offsetof(Instance,radius)==16&&offsetof(Instance,red)==32);
struct Layer {
 int width=0,height=0;
 // RGBA8 premultiplied, top-down, tightly packed.
 std::vector<unsigned char> rgba;
};
// Borrowed, read-only RGBA8 premultiplied surface. Row pitch may include padding.
struct LayerView {
 int width=0,height=0;
 std::size_t stride=0;
 std::span<const unsigned char> bytes{};
 bool valid()const;
};
LayerView view(const Layer&);
void copyLayer(LayerView,Layer&);
std::vector<Instance> pack(const Scene&);
float coverage(const Instance&,float x,float y);
float cinematicCoverage(const Instance&,float x,float y);
Layer referenceLayer(const Scene&,unsigned workers=0);
// Convert premultiplied renderer pixels to unassociated/straight RGBA for interchange.
std::vector<unsigned char> straightRgba(const Layer&);
}
