#include "prism.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <cassert>
#include <numbers>
int main(){
 using namespace prism;FFT fft;Analysis a;std::vector<float> pcm(48000);
 for(size_t i=0;i<pcm.size();i++)pcm[i]=.7f*std::sin(2*std::numbers::pi*85*i/fftSize);
 fft.analyze(pcm,24000,a);auto it=std::max_element(a.db.begin(),a.db.end());assert(it-a.db.begin()==85);
 assert(softPeak(.4f)==.4f);assert(softPeak(1.7f)>softPeak(1.2f));assert(softPeak(4)<1.15f);
 a.signals[1]=.8f;assert(std::abs(routeValue({Source::Bass,.5f},a)-.4f)<1e-6f);assert(routeValue({Source::None,1},a)==0);
 Settings p;Engine e;for(int i=0;i<10;i++){p.style=static_cast<Style>(i);e.reset();Scene scene;for(int j=0;j<10;j++)scene=e.frame(p,pcm,j/30.,640,360);assert(!scene.objects.empty());assert(scene.peak>=0&&scene.peak<1);auto rgb=rasterize(scene);assert(rgb.size()==640*360*3);assert(std::adjacent_find(rgb.begin(),rgb.end(),std::not_equal_to<>())!=rgb.end());for(auto& prim:scene.objects){assert(std::isfinite(prim.from.x));assert(std::isfinite(prim.from.y));}}
 e.reset();p.style=Style::Bars;for(auto&g:p.graph)g={Source::None,0};auto scene=e.frame(p,pcm,.5,640,360);assert(scene.peak==0);
 // highly amplified signal still never hits hard max
 p.graph[0]={Source::Full,1};p.sensitivity=220;p.headroom=0;for(int i=0;i<30;i++){scene=e.frame(p,pcm,i/30.,640,360);assert(scene.peak<1);}
 std::cout<<"PASS: FFT bin, soft knee, node routing, 10 render modes, RGB raster, extreme gain\n";
}
