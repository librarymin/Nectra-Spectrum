#pragma once
#include "backend.hpp"
#include "direct_plan.hpp"
#include <memory>
#include <vector>
namespace prism::gpu {
// Optional Windows Video Codec SDK backend. Encodes one texture at a time;
// output bytes are the compressed elementary stream, not raw RGBA.
struct DirectTimings {double renderMs=0,encodeMs=0;std::uint64_t bytes=0;};
class DirectEncoder {
 struct Impl;
 std::unique_ptr<Impl> impl;
public:
 explicit DirectEncoder(const encoding::DirectRequest&);
 ~DirectEncoder();
 DirectEncoder(const DirectEncoder&)=delete;
 DirectEncoder& operator=(const DirectEncoder&)=delete;
 std::vector<unsigned char> encode(const Scene&);
 void finish();
 std::string adapter()const;
 DirectTimings timings()const;
 static bool compiled();
};
}
