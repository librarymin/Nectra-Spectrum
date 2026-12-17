#pragma once
#include "packing.hpp"
namespace prism::gpu {
// CPU reference for the same three-pass, premultiplied alpha bloom contract.
// Returns the input unchanged when disabled/zero strength.
Layer applyBloom(Layer base,const Bloom& settings,unsigned workers=0);
}
