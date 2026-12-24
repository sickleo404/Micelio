#include "engine.h"
#include <cassert>
using namespace mc;
int main(){
 for(float fs:{44100.f,48000.f,96000.f}){
  Model m;m.spatial.enabled=true;
  SpaceFX dsp;dsp.init(fs);
  auto set=[&](int i,unsigned phase,int radius,int bus){
   auto o=m.spatial.get(i);o.source=bus;o.phase=phase;o.radius=radius;
   o.spin=false;m.spatial.node[i]=o.pack();
  };
  auto probe=[&](){
   float a=0,b=0;
   for(int j=0;j<int(fs*.25f);j++){
    if(!(j%32))dsp.update(m,32/fs,true);
    a=b=1;dsp.place(ARP,a,b);
   }
   return Pair{a,b};
  };
  set(0,0,0,ARP);auto centre=probe();
  set(0,0x40000000,0,ARP);auto right=probe();
  set(0,0xc0000000,0,ARP);auto left=probe();
  assert(fabsf(centre.l-1)<.001f&&fabsf(centre.r-1)<.001f);
  assert(left.l>1.41f&&left.r<.001f&&right.r>1.41f&&right.l<.001f);
  assert(fabsf(left.l*left.l-centre.l*centre.l-centre.r*centre.r)<.001f);
  set(1,0x40000000,100,ARP);set(2,0x40000000,100,ARP);
  auto three=probe();assert(three.l>three.r*1.8f);
  // Check the final output after master processing, not just the pan coefficients.
  set(0,0xc0000000,0,MANUAL);set(4,0,0,DRONE);
  auto engine=std::make_unique<Engine>(m);engine->prepare(fs);
  auto measure=[&](){
   float l[256],r[256];double a=0,b=0;m.touch=60;
   for(int k=0;k<fs/512;k++){
    engine->process(l,r,256,false);
    if(k>fs/1500)for(int j=0;j<256;j++){a+=l[j]*l[j];b+=r[j]*r[j];}
   }
   assert(a+b>0);return 10*log10((a+1.e-14)/(b+1.e-14));
  };
  double l=measure();set(0,0x40000000,0,MANUAL);double r=measure();
  printf("%.0f Hz: L/R %.1f dB then %.1f dB\n",fs,l,r);fflush(stdout);
  assert(l>12&&r< -12);
 }
}
