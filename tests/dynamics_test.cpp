#include "prism.hpp"
#include "dynamics.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
void req(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(){try{
 using namespace prism;
 req(boundedPeak(.4f)==.4f&&boundedPeak(2)>boundedPeak(1)&&boundedPeak(100)<1,"Soft ceiling and monotonicity");
 float a=0,b=0;for(int i=0;i<30;i++)a=envelope(a,1,1.f/30,80,200);
 for(int i=0;i<60;i++)b=envelope(b,1,1.f/60,80,200);
 req(std::abs(a-b)<1e-5f,"Frame rate independent attack");
 req(envelope(0,1,.03f,10,250)>envelope(0,1,.03f,100,250),"Attack controls rise");
 req(envelope(1,0,.03f,10,20)<envelope(1,0,.03f,10,500),"Release controls fall");
 std::vector<float> pcm(sampleRate*3),silent(sampleRate*3,0);
 for(size_t i=0;i<pcm.size();i++)pcm[i]=.7f*std::sin(2*std::numbers::pi*85*i/fftSize);
 FFT fft;Analysis an;fft.analyze(pcm,24000,an);
 float f=85.f*sampleRate/fftSize;
 req(bandDb(an.db,f,1.001f,float(sampleRate)/fftSize)>-4.5f,"Coherent amplitude calibration");
 req(bandDb(an.db,f*3,1.03f,float(sampleRate)/fftSize)<-55,"Frequency separation");
 SpectrumDynamics dyn;DynamicsConfig cfg;cfg.autoGain=true;
 std::array<float,fftSize/2> quiet;quiet.fill(-100);
 auto d=dyn.update(quiet,144,true,1.f/30,cfg,-100);
 req(std::all_of(d.levels.begin(),d.levels.end(),[](float v){return v==0;}),"No silence boost");
 req(d.gainDb==0,"No AGC on silent signal");
 std::array<float,fftSize/2> loud;loud.fill(-20);
 for(int i=0;i<100;i++)d=dyn.update(loud,144,true,1.f/30,cfg,-5);
 req(d.gainDb<0&&d.gainDb>=-18,"Automatic attenuation bounded");
 cfg.autoGain=false;d=dyn.update(loud,144,true,1.f/30,cfg,-5);req(d.gainDb==0,"Manual mode");
 dyn.reset();d=dyn.update(quiet,144,true,1.f/30,cfg,-100);req(d.levels[42]==0,"Reset clears envelope");
 Settings p;p.sensitivity=220;p.headroom=0;p.graph[0].strength=1;Engine e;
 for(int i=0;i<80;i++){auto s=e.frame(p,pcm,i/30.,320,180);req(s.spectrum.size()==144&&s.peak<.9951f,"Actual engine ceiling");}
 e.reset();auto s=e.frame(p,silent,0,320,180);req(s.peak==0,"Silence after seek");
 p.enhanced=false;s=e.frame(p,pcm,1,320,180);req(s.peak>0&&s.peak<1,"Legacy mode retained");
 std::cout<<"PASS: calibrated log band, silence gate, bounded AGC, attack/release and FPS independence, reset and legacy\n";
 }catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
