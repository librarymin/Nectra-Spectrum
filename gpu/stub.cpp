#include "backend.hpp"
#include <stdexcept>
namespace prism::gpu {
struct Renderer::Impl{};
Renderer::Renderer(bool,unsigned,std::uint32_t){throw std::runtime_error("DirectX 12 is available only on Windows");}
Renderer::~Renderer()=default;
void Renderer::submit(const Scene&){throw std::runtime_error("DirectX 12 is unavailable");}
Layer Renderer::collect(){throw std::runtime_error("DirectX 12 is unavailable");}
void Renderer::collectInto(Layer&){throw std::runtime_error("DirectX 12 is unavailable");}
void Renderer::collectMapped(const std::function<void(LayerView)>&){throw std::runtime_error("DirectX 12 is unavailable");}
unsigned Renderer::pending()const{return 0;}
unsigned Renderer::capacity(int w,int h)const{return frameDepth(w,h);}
NativeFrame Renderer::renderNative(const Scene&){throw std::runtime_error("DirectX 12 is unavailable");}
Layer Renderer::render(const Scene&){throw std::runtime_error("DirectX 12 is unavailable");}
std::string Renderer::adapter()const{return "unavailable";}
Timings Renderer::timings()const{return {};}
}
