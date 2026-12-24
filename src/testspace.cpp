#include "engine.h"
#include <cassert>
namespace mc {
#include "patchio.h"
}
using namespace mc;
int main(){
 Model m;m.spatial.enabled=m.spatial.visited=true;
 assert(m.spatial.get(0).spin&&!m.spatial.get(1).spin);
 auto a=m.spatial.get(0);a.spin=false;a.phase=0x40000000;a.radius=0;
 m.spatial.node[0]=a.pack();
 auto room=m.spatial.save();assert(room.valid());
 std::vector<unsigned char> data;
 assert(writeBank(m.save(),{},[&](const void* b,int n){
  auto p=(const unsigned char*)b;data.insert(data.end(),p,p+n);return true;
 },&room));
 Model copy;
 auto read=[&](){int at=0;return loadBank(copy,false,[&](void* b,int n){
  int size=min(n,int(data.size())-at);memcpy(b,data.data()+at,size);at+=size;return size;
 },[&]{return at==int(data.size());});};
 assert(read()&&copy.spatial.node[0]==a.pack()&&copy.spatial.enabled);
 data.pop_back();assert(!read());
 for(float rate:{44100.f,48000.f,96000.f}){
  SpaceFX fx;fx.init(rate);a.radius=0;
  auto probe=[&](uint32_t phase,int radius){
   a.radius=radius;a.phase=phase;m.spatial.node[0]=a.pack();
   Pair out{};
   for(int i=0;i<rate/3;i++){
    if(i%32==0)fx.update(m,32/rate,true);
    out={1,1};fx.place(BASSBUS,out.l,out.r);float l=0,r=0;fx.reflect(l,r);
   }
   return out;
  };
  auto near=probe(0x40000000,0),far=probe(0x40000000,100),left=probe(0xc0000000,100);
  assert(near.r>near.l&&far.r<near.r*.35f&&left.l>left.r*2);
  assert(fx.room[0][0]>0);
  m.spatial.enabled=false;probe(0,0);assert(!fx.active);m.spatial.enabled=true;
 }
 puts("PASS stereo positioning, distance, reflections, bypass and spatial state");
}
