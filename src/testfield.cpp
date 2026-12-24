#include "engine.h"
#include <cassert>
namespace mc {
#include "patchio.h"
}
using namespace mc;
int main(){
 static_assert(V35==782);
 Model m;
 for(int bits:{8,16,24,32})for(int channels:{1,2})for(int format:{1,3}){
  if(format==3&&bits!=32)continue;
  unsigned stride=channels*bits/8;
  std::vector<unsigned char> data(44+stride*64);
  auto put=[&](size_t k,unsigned v,int n=4){for(int i=0;i<n;i++)data[k+i]=v>>(8*i);};
  memcpy(data.data(),"RIFF",4);memcpy(data.data()+8,"WAVEfmt ",8);memcpy(data.data()+36,"data",4);
  put(4,data.size()-8);put(16,16);put(20,format,2);put(22,channels,2);put(24,48000);put(28,48000*stride);
  put(32,stride,2);put(34,bits,2);put(40,data.size()-44);
  if(bits==8)std::fill(data.begin()+44,data.end(),128);
  put(44,format==3?0x3f000000:bits==8?192:1u<<(bits-2),bits/8);
  auto clip=decodeWave(data);assert(clip&&clip->frames[0][0]==.5f&&clip->frames[0][1]==(channels==1?.5f:0));
  data.pop_back();assert(!decodeWave(data));m.publish(clip);
 }
 for(int i=0;i<3;i++){m.assign(i,TREAD+i);assert(m.target(i)==TREAD+i);}
 m.p[FIELD_ON]=1;m.p[TUNE_DIV]=14.f/48;
 Tuning tuning;tuning.set(m.p);assert(tuning.divisions==19&&tuning.frequency(69)==440&&fabs(tuning.pitch(70)-70)>.01);
 std::vector<unsigned char> buffer;
 assert(writeBank(m.save(),m.clip(),[&](const void* src,int n){auto p=(const unsigned char*)src;buffer.insert(buffer.end(),p,p+n);return true;}));
 Model b;
 auto load=[&](){int at=0;return loadBank(b,false,[&](void* p,int n){int got=min(n,int(buffer.size())-at);memcpy(p,buffer.data()+at,got);at+=got;return got;},[&](){return at==int(buffer.size());});};
 assert(load()&&b.clip()&&b.clip()->original==m.clip()->original&&b.target(2)==TDIRECTION);
 buffer.clear();auto room=m.spatial.save();room.flags=RoomState::Visited;room.enabled=1;
 assert(writeBank(m.save(),m.clip(),[&](const void* src,int n){auto p=(const unsigned char*)src;buffer.insert(buffer.end(),p,p+n);return true;},&room));
 assert(load()&&b.spatial.enabled&&b.clip()->original==m.clip()->original);
 buffer.pop_back();assert(!load()&&b.clip());
 auto st=m.save();auto ptr=(char*)&st;st.tag=0x3843494d;
 memmove(ptr+8+4*V35,ptr+8+4*NP,sizeof st-8-4*NP);
 Model old;assert(old.restore(st,sizeof(st)-4*(NP-V35))&&!old.index(FIELD_ON)&&old.index(TUNE_DIV)==7);
 for(int rate:{44100,48000,96000}){
  Network net;net.topology(m,.02f,true);Mixer mix;mix.init(m,rate);float v[NP]{};
  mix.update(m,net,v,.1f,true);
  assert(fabs(v[FIELD_POS]-net.x[TREAD])<1e-5&&fabs(v[FIELD_GRAIN]-net.x[TGRAINSIZE])<1e-5&&fabs(v[FIELD_REV]-net.x[TDIRECTION])<1e-5);
  FieldPlayer player;player.sync(m);v[FIELD_POS]=0;v[FIELD_REV]=1;v[FIELD_PITCH]=.5f;v[FIELD_ON]=v[FIELD_VOL]=1;
  player.start(v,rate,1,1);assert(player.grains[0].increment<0);
  float peak=0;for(int i=0;i<rate;i++){Pair a{};player.process(a,m,v,rate,false);assert(std::isfinite(a.l));peak=max(peak,fabsf(a.l));}
  assert(peak>0&&peak<1);
 }
 puts("PASS WAV formats, bounds, stereo, embedded recall, 3.5 migration, tuning, six node axes and impulse response");
}
