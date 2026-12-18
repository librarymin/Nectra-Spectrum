#include "output_presets.hpp"
#include "encoding.hpp"
#include <iostream>
#include <string>
int main(){
 using namespace prism;
 using namespace prism::encoding;
 if(outputPreset(-1)||outputPreset(6)||outputPresets.size()!=6)return 1;
 for(int i=0;i<6;++i){
  auto p=outputPreset(i);if(!p)return 2;
  if(p->fps!=30&&p->fps!=60)return 3;
  if(p->quality!=6&&p->quality!=12&&p->quality!=24)return 4;
  if(p->transparent!=alphaCapable(codec(std::string(p->codec))))return 5;
 }
 auto p=outputPreset(3);if(p->resolution!="3840x2160"||p->fps!=60||p->quality!=24||p->codec!="av1")return 6;
 p=outputPreset(4);if(p->resolution!="1080x1920"||p->fps!=60)return 7;
 p=outputPreset(5);if(p->resolution!="1920x1080"||p->codec!="png"||!p->transparent)return 8;
 std::cout<<"Six output presets validated\n";
}
