#include "prism.hpp"
#include "design.hpp"
#include "motion.hpp"
#include "timeline.hpp"
#include "beat_sync.hpp"
#include <iomanip>
#include "bloom.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
int main(int argc,char**argv){
 try{
  if(argc<7){std::cerr<<"Usage: prism-cli input.f32 output.rgb width height fps style[0..9] [start-seconds] [duration-seconds] [--layered-demo] [--automation-demo] [--beat-sync=0..1] [--beat-every=1..16] [--beat-strength=1..100] [--beat-report=report.json] [--threads=1..6] [--legacy-fft] [--transparent] [--legacy] [--stress] [--preset=0..17] [--motion=0..4] [--cinematic] [--optics=0..3] [--response=0..3] [--transient=0..100]\nPCM: little-endian mono float32 48000 Hz. Output: raw RGB24 or straight RGBA8 (--transparent).\n";return 2;}
  std::ifstream in(argv[1],std::ios::binary|std::ios::ate);if(!in)throw std::runtime_error("Cannot open PCM");auto bytes=in.tellg();if(bytes<=0||bytes%4!=0||bytes>static_cast<std::streamoff>(700000000))throw std::runtime_error("Invalid PCM size");std::vector<float> pcm(static_cast<size_t>(bytes)/4);in.seekg(0);in.read(reinterpret_cast<char*>(pcm.data()),static_cast<std::streamsize>(bytes));if(!in)throw std::runtime_error("PCM read failed");
  int w=std::stoi(argv[3]),h=std::stoi(argv[4]),fps=std::stoi(argv[5]),style=std::stoi(argv[6]);if(w<2||h<2||w>4096||h>4096||fps<1||fps>60||style<0||style>9)throw std::runtime_error("Invalid render options");
  double length=pcm.size()/double(prism::sampleRate),start=argc>7?std::stod(argv[7]):0,duration=argc>8?std::stod(argv[8]):length-start;if(!std::isfinite(start)||!std::isfinite(duration)||start<0||duration<=0||start>=length)throw std::runtime_error("Invalid clip");duration=std::min(length-start,duration);
  std::ofstream file;std::ostream*out=&std::cout;if(std::string(argv[2])!="-"){file.open(argv[2],std::ios::binary);if(!file)throw std::runtime_error("Cannot open output");out=&file;}
#ifdef _WIN32
  else _setmode(_fileno(stdout),_O_BINARY);
#endif
  prism::Settings p;p.style=static_cast<prism::Style>(style);prism::Timeline timeline;
  bool layered=false,transparent=false,automation=false,sharedFFT=true;unsigned threads=0;int beatMode=-1,beatEvery=1;float beatStrength=65;std::string beatReport;for(int j=9;j<argc;j++){std::string flag=argv[j];if(flag=="--cinematic")p.renderQuality=1;else if(flag.rfind("--optics=",0)==0){if(!prism::applyOpticsPreset(p,std::stoi(flag.substr(9))))throw std::runtime_error("Invalid optics preset");}else if(flag.rfind("--response=",0)==0){p.responseProfile=std::stoi(flag.substr(11));if(p.responseProfile<0||p.responseProfile>3)throw std::runtime_error("Invalid response profile");}else if(flag.rfind("--transient=",0)==0){p.transientAmount=std::stof(flag.substr(12));if(!std::isfinite(p.transientAmount)||p.transientAmount<0||p.transientAmount>100)throw std::runtime_error("Invalid transient amount");}else if(flag=="--layered-demo")layered=true;else if(flag=="--automation-demo")automation=true;else if(flag.rfind("--beat-sync=",0)==0){beatMode=std::stoi(flag.substr(12));if(beatMode<0||beatMode>1)throw std::runtime_error("Invalid beat source");}else if(flag.rfind("--beat-every=",0)==0)beatEvery=std::stoi(flag.substr(13));else if(flag.rfind("--beat-strength=",0)==0)beatStrength=std::stof(flag.substr(16));else if(flag.rfind("--beat-report=",0)==0)beatReport=flag.substr(14);else if(flag=="--legacy-fft")sharedFFT=false;else if(flag.rfind("--threads=",0)==0){int n=std::stoi(flag.substr(10));if(n<1||n>6)throw std::runtime_error("Invalid thread count");threads=unsigned(n);}else if(flag=="--transparent")transparent=true;else if(flag=="--legacy")p.enhanced=false;else if(flag=="--stress"){p.sensitivity=220;p.headroom=0;p.graph[0].strength=1;}else if(flag.rfind("--preset=",0)==0){if(!prism::applyDesignPreset(p,std::stoi(flag.substr(9))))throw std::runtime_error("Invalid preset");}else if(flag.rfind("--motion=",0)==0){if(!prism::applyMotionPreset(p,std::stoi(flag.substr(9))))throw std::runtime_error("Invalid motion preset");}else throw std::runtime_error("Unknown option");}
  if(layered){
   int j=timeline.append();auto& l=timeline.layers[j];l.setBase(prism::Property::Scale,135);l.setBase(prism::Property::Opacity,70);
   l.setKey(prism::Property::Rotation,start,0,prism::Interpolation::Smooth);
   l.setKey(prism::Property::Rotation,start+duration,90,prism::Interpolation::Linear);
   l.setKey(prism::Property::Scale,start,120,prism::Interpolation::Smooth);
   l.setKey(prism::Property::Scale,start+duration,155,prism::Interpolation::Smooth);
  }
  if(automation){
   using P=prism::Property;using I=prism::Interpolation;auto& l=timeline.layers.front();
   auto key=[&](P p,double fraction,float value,I interp=I::Smooth){l.setKey(p,start+duration*fraction,value,interp);};
   key(P::Hue,0,0);key(P::Hue,.25,65,I::EaseIn);key(P::Hue,.50,170,I::EaseOut);key(P::Hue,.75,270);key(P::Hue,1,360);
   key(P::Scale,0,80,I::EaseOut);key(P::Scale,.25,100);key(P::Scale,.65,115);key(P::Scale,1,90);
   key(P::Rotation,0,0);key(P::Rotation,.5,65);key(P::Rotation,1,180);
   key(P::MotionPreset,0,0);key(P::MotionPreset,.25,2);key(P::MotionPreset,.5,3);key(P::MotionPreset,.75,4);
   key(P::Echo,0,0);key(P::Echo,.5,20);key(P::Echo,1,-25);
   key(P::Glitch,0,0);key(P::Glitch,.75,0);key(P::Glitch,1,-45);
  }
  if(beatMode>=0||!beatReport.empty()){
   auto analysis=prism::analyzeBeats(pcm);
   std::cerr<<"Beat analysis: "<<analysis.bpm<<" BPM, confidence "<<analysis.confidence<<", "<<analysis.onsets.size()<<" onsets, "<<analysis.grid.size()<<" grid markers\n";
   if(beatMode>=0){
    prism::BeatOptions opts{static_cast<prism::BeatSource>(beatMode),prism::BeatProfile::Combined,start,start+duration,fps,beatEvery,beatStrength};
    auto result=prism::generateBeatKeys(timeline.layers.front(),analysis,opts);
    if(result.status!=prism::BeatStatus::Ok)throw std::runtime_error("Beat generation failed (range, marker availability, occupied track or key capacity)");
    std::cerr<<"Generated "<<result.pulses<<" pulses, "<<result.keys<<" keys\n";
   }
   if(!beatReport.empty()){
    std::ofstream report(beatReport);if(!report)throw std::runtime_error("Cannot write beat report");
    report<<std::setprecision(10)<<"{\"bpm\":"<<analysis.bpm<<",\"confidence\":"<<analysis.confidence<<",\"duration\":"<<analysis.duration;
    auto markers=[&](const char* name,const std::vector<prism::BeatMarker>& v){report<<",\""<<name<<"\":[";bool first=true;for(auto m:v){if(!first)report<<',';first=false;report<<"{\"time\":"<<m.time<<",\"strength\":"<<m.strength<<"}";}report<<']';};
    markers("onsets",analysis.onsets);markers("grid",analysis.grid);
    report<<",\"keys\":[";bool first=true;for(int j=0;j<prism::propertyCount;j++)for(auto k:timeline.layers.front().tracks[j]){if(!first)report<<',';first=false;report<<"{\"property\":"<<j<<",\"time\":"<<k.time<<",\"value\":"<<k.value<<",\"interpolation\":"<<int(k.interpolation)<<"}";}report<<"]}\n";
    if(!report)throw std::runtime_error("Beat report write failed");
   }
  }
  prism::LayeredEngine engine(0,sharedFFT);int frames=static_cast<int>(std::ceil(duration*fps));for(int i=0;i<frames;i++){auto scene=engine.frame(p,timeline,pcm,start+i/double(fps),w,h);auto alpha=prism::gpu::applyBloom(prism::gpu::referenceLayer(scene,threads),scene.bloom,threads);if(transparent){auto rgba=prism::gpu::straightRgba(alpha);out->write(reinterpret_cast<char*>(rgba.data()),static_cast<std::streamsize>(rgba.size()));if(!*out)throw std::runtime_error("Write failed");continue;}scene.objects.clear();auto pixels=prism::rasterize(scene);
   for(size_t j=0,k=0;j<pixels.size();j+=3,k+=4){unsigned inv=255-alpha.rgba[k+3];for(int c=0;c<3;c++)pixels[j+c]=static_cast<uint8_t>(std::min(255u,unsigned(alpha.rgba[k+c])+(unsigned(pixels[j+c])*inv+127)/255));}out->write(reinterpret_cast<char*>(pixels.data()),static_cast<std::streamsize>(pixels.size()));if(!*out)throw std::runtime_error("Write failed");if(i%fps==0)std::cerr<<i<<"/"<<frames<<" frames\n";}
  std::cerr<<"Rendered "<<frames<<" frames; shared FFT transforms "<<engine.analysisStats().transforms<<"\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
