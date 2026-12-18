#include "export_duration.hpp"
#include <limits>
#include <iostream>
int main(){
 using prism::exporting::frameCount;
 if(frameCount(0,1.005,60)!=61||frameCount(0,.101,60)!=7||frameCount(0,.101,30)!=4)return 1;
 if(frameCount(.1,1.1,60)!=60||frameCount(2000.1,2001.1,30)!=30||frameCount(0,1./60,60)!=1)return 2;
 if(frameCount(0,0,60)||frameCount(2,1,60)||frameCount(-1,1,60)||frameCount(0,1,25)||frameCount(0,std::numeric_limits<double>::infinity(),60)||frameCount(0,1e50,60))return 3;
 if(frameCount(0,1.0001,60)!=61||frameCount(0,.9999,60)!=60)return 4;
 std::cout<<"Half-open export frame count verified\n";
}
