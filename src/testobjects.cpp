#include "engine.h"
#include <cassert>
using namespace mc;
int main(){
 Model m;m.spatial.enabled=true;
 ObjectMix mix;
 float data[N][512]{},l[512]{},r[512]{};
 for(int i=0;i<3;i++){
  auto o=m.spatial.get(i);o.phase=i*0x40000000u;o.radius=0;o.source=ARP;o.spin=false;
  m.spatial.node[i]=o.pack();mix.buffers[i]=data[i];
 }
 mix.configure(m,48000);
 assert(mix.copies[ARP]==3&&mix.x[1]>.99f&&mix.z[0]<-.99f&&mix.z[2]>.99f);
 for(int j=0;j<12000;j++){
  float dry=mix.split(ARP,.6f);if(j>11000)assert(dry>.999f);
  assert(mix.split(DRONE,.5f)==0);
  float a=0,b=0;mix.finish(0,1,1,1,0,1,1,a,b);
  assert(std::isfinite(a)&&std::isfinite(b)&&b>=a);
 }
 for(int i=0;i<3;i++)assert(data[i][0]>.18f&&data[i][0]<.20f);
 mix.buffers[1]=nullptr;mix.buffers[2]=nullptr;mix.configure(m,48000);
 assert(mix.copies[ARP]==1);
 for(int j=0;j<12000;j++){
  mix.split(ARP,.6f);float a=0,b=0;mix.finish(0,1,1,1,0,1,1,a,b);
 }
 assert(data[0][0]>.45f);
 mix.buffers[0]=nullptr;mix.configure(m,48000);assert(mix.split(ARP,1)==0);
 // Feed a manual test event through the same engine path used by the endpoint.
 Engine engine(m);engine.prepare(48000);
 auto o=m.spatial.get(0);o.source=MANUAL;m.spatial.node[0]=o.pack();
 mix.buffers[0]=data[0];mix.bedL=data[1];mix.bedR=data[2];
 mix.configure(m,48000);m.touch=60;float peak=0;
 for(int k=0;k<40;k++){
  engine.process(l,r,512,false,1,&mix);
  for(int j=0;j<512;j++){
   assert(std::isfinite(data[0][j])&&fabsf(l[j])<=1&&fabsf(r[j])<=1);
   peak=max(peak,fabsf(data[0][j]));
  }
 }
 assert(peak>.0001f);
 puts("PASS independent mapped objects, bed, resource limits and fold-down");
}
