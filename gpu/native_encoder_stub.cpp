#include "native_encoder.hpp"
#include <stdexcept>
namespace prism::gpu {
struct DirectEncoder::Impl{};
DirectEncoder::DirectEncoder(const encoding::DirectRequest&){throw std::runtime_error("Native NVENC SDK backend not built");}
DirectEncoder::~DirectEncoder()=default;
std::vector<unsigned char> DirectEncoder::encode(const Scene&){throw std::runtime_error("Native NVENC unavailable");}
void DirectEncoder::finish(){throw std::runtime_error("Native NVENC unavailable");}
std::string DirectEncoder::adapter()const{return "unavailable";}
DirectTimings DirectEncoder::timings()const{return {};}
bool DirectEncoder::compiled(){return false;}
}
