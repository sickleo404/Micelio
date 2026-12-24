#include "engine.h"
#include <cassert>
namespace mc {
#include "patchio.h"
}
using namespace mc;
static void route(Model& m,int n,int source){
 auto o=m.spatial.get(n);o.source=source;o.spin=false;
 m.spatial.node[n]=o.pack();
}
static void checkState(bool visited,bool base){
 Model original,copy;original.spatial.baseSound=base;original.spatial.visited=visited;
 original.spatial.enabled=visited;copy.spatial.baseSound=!base;
 auto room=original.spatial.save();std::vector<unsigned char> data;
 assert(writeBank(original.save(),{},[&](const void* src,int n){
  auto p=static_cast<const unsigned char*>(src);data.insert(data.end(),p,p+n);return true;
 },&room));
 assert(data.size()==sizeof(Model::State)+((visited||!base)?sizeof(RoomState):0));
 int at=0;
 assert(loadBank(copy,false,[&](void* p,int n){
  if(at+n>int(data.size()))return 0;
  memcpy(p,data.data()+at,n);at+=n;return n;
 },[&]{return at==int(data.size());}));
 assert(copy.spatial.baseSound==base&&copy.spatial.visited==visited&&copy.spatial.enabled==visited);
}
int main(){
 for(bool visited:{false,true})for(bool base:{false,true})checkState(visited,base);
 for(int fs:{44100,48000,96000})for(bool pan:{false,true}){
  Model m;m.spatial.baseSound=false;m.spatial.enabled=pan;
  for(int n=0;n<N;n++)route(m,n,MANUAL);
  auto engine=std::make_unique<Engine>(m);engine->prepare(fs);
  auto peak=[&](int blocks){
   float l[256],r[256],p=0;
   while(blocks--){
    engine->process(l,r,256,true);
    for(int j=0;j<256;j++){
     assert(std::isfinite(l[j])&&std::isfinite(r[j]));
     p=max(p,max(fabsf(l[j]),fabsf(r[j])));
    }
   }
   return p;
  };
  assert(peak(fs/256)<1e-8f);
  route(m,0,BASSBUS);assert(peak(fs/512)>.0001f);
  m.remove(0);assert(!m.spatial.baseSound);
  m.spatial.baseSound=true;assert(peak(fs/512)>.0001f);
  m.spatial.baseSound=false;m.touch=60;assert(peak(fs/512)>.0001f);
 }
 puts("PASS node-only silence, live routing, base toggle, preset recall and legacy defaults");
}
