#pragma once
#include "packing.hpp"
#include "frame_slots.hpp"
#include <memory>
#include <functional>
#include <string>
#include <cstdint>
namespace prism::gpu {
// Borrowed D3D12 handles are valid until next render/resize or destruction.
// The caller MUST finish consuming the texture before reusing the renderer.
struct NativeFrame {void* device=nullptr;void* texture=nullptr;void* fence=nullptr;std::uint64_t fenceValue=0;};
struct Timings { double wallMs=0,gpuMs=-1; };
// Offscreen renderer. Each instance is owned and used by one thread.
// Construction/render can throw; caller may fall back to CPU.
class Renderer {
 struct Impl;
 std::unique_ptr<Impl> impl;
public:
 explicit Renderer(bool warp=false,unsigned maxFrames=3,std::uint32_t vendor=0);
 ~Renderer();
 Renderer(const Renderer&)=delete;
 Renderer& operator=(const Renderer&)=delete;
 // submit/collect are ordered; only collect waits for the oldest frame.
 // Resize requires draining the FIFO; sync render requires no pending frames.
 void submit(const Scene&);
 Layer collect();
 // Reuse caller-owned host storage when dimensions are unchanged.
 void collectInto(Layer&);
 // Fence-complete borrowed pixels, valid ONLY during the synchronous callback.
 // Callback must not re-enter the renderer or retain the view.
 void collectMapped(const std::function<void(LayerView)>&);
 unsigned pending()const;
 unsigned capacity(int width,int height)const;
 Layer render(const Scene&);
 NativeFrame renderNative(const Scene&);
 std::string adapter()const;
 Timings timings()const;
};
}
