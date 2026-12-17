#pragma once
#include <string>
#include <vector>
#include <string_view>
namespace prism::encoding {
enum class Codec { H264, HEVC, AV1, ProRes, PNG };
enum class Mode { Auto, Cpu, Nvenc };
enum class Container { MP4, MKV, MOV, Sequence };
struct Plan {
 std::string encoder;
 bool hardware=false;
 std::vector<std::string> args;
};
Codec codec(std::string_view);
Mode mode(std::string_view);
Container container(std::string_view);
std::string extension(Container);
std::string codecLabel(Codec);
bool alphaCapable(Codec);
bool depthSelectable(Codec);
Container effectiveContainer(Codec,Container);
// Ordered candidates; explicit NVENC never silently changes to CPU or another codec.
std::vector<Plan> candidates(Codec,Mode,int quality);
// Shared by preflight, final encoder, and the command-line testing harness.
std::vector<std::string> outputArgs(Codec,Container,const Plan&,int depth=8,bool transparent=false);
}
