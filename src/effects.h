#pragma once
#include "model.h"
#include <memory>
namespace mc {
struct Pair {float l=0,r=0;};
// Independent loop per strip, captured before the insert and the mixer. No
// allocation in the renderer. The last 40 ms overlap the next first 40 ms.
struct StripLoop {
 struct Frame{int16_t l,r;};
 std::unique_ptr<Frame[]> frames;
 int length=0,cursor=0,seam=0,stride=0,sub=0,desired=0,epoch=-1;
 float hz=0,wet=0,step=0;
 Pair sum{};
 bool looping=false;
 void init(float fs){
  stride=max(1,int(ceilf(fs/48000)));hz=fs/stride;seam=int(hz*.04f);
  frames.reset(new Frame[int(38*hz)+8]);step=1/(.035f*fs);
  wet=0;length=cursor=sub=desired=0;epoch=-1;looping=false;sum={};
 }
 void arm(int n){
  length=n;cursor=sub=0;looping=false;wet=0;sum={};
 }
 void control(Model& m,int c,bool run){
  int requested=run&&m.index(ch(c,LOOP_AUDIO))&&m.index(ch(c,POWER))?
    int(.5f+hz*mappedSeconds(ch(c,CYCLE),m.p[ch(c,CYCLE)])):0;
  if(epoch!=m.revision){epoch=m.revision;if(length)desired=-1;}
  if(desired==-1&&wet<=0)arm(0);
  if(desired!=-1||wet<=0)desired=requested;
  if((!looping||wet<=0)&&desired>=0&&desired!=length)arm(desired);
  m.loopState[c]=!length?0:looping?2:1;
 }
 Pair at(int i)const{
  auto get=[this](int j){return Pair{frames[j].l/16384.f,frames[j].r/16384.f};};
  if(i>=length+seam)i-=length;
  auto b=get(i);
  if(i>=length){
   auto a=get(i-length);float w=ease((i-length)/float(seam));
   b={blend(b.l,a.l,w),blend(b.r,a.r,w)};
  }
  return b;
 }
 Pair process(Pair live){
  if(!length)return live;
  if(!looping){
   sum.l+=live.l;sum.r+=live.r;
   if(++sub==stride){
    auto pcm=[&](float v){return int16_t(lrintf(std::clamp(16384*v/stride,-32767.f,32767.f)));};
    frames[cursor++]={pcm(sum.l),pcm(sum.r)};sub=0;sum={};
    if(cursor>=length+seam){cursor=seam;looping=true;}
   }
   return live;
  }
  wet=unit(wet+(desired==length?step:-step));
  auto a=at(cursor);
  if(stride>1){
   auto b=at(cursor+1);float w=sub/float(stride);a={blend(a.l,b.l,w),blend(a.r,b.r,w)};
  }
  if(++sub==stride){sub=0;if(++cursor==length+seam)cursor=seam;}
  if(wet>=1.f)return a;
  return {blend(live.l,a.l,wet),blend(live.r,a.r,wet)};
 }
};
struct Texture {
 struct Slice {int age=0,duration=0,pos=0;float level=0;};
 Slice grains[8]{};std::vector<Pair> history;int head=0,next=0;Rng rng;
 float fs=0,mix=0,hi=0,slew=0,energy=0,release=0;Pair smooth{};
 float shape(float x,float& low,const float* c,float levels){
  low+=hi*(x-low);
  float bright=x+c[CRISP]*(2.8f*(x-low)+.45f*x);
  bright/=1.f+std::abs(bright)*c[CRISP]*1.65f;
  float noise=(rng.next()-rng.next())*c[DITHER]*unit(energy*600);
  return std::round(bright*levels+noise)/levels;
 }
 void init(float rate,int bus){
  fs=rate;history.assign(int(rate*.92f)+64,Pair{});
  head=next=0;mix=energy=0;smooth={};rng.a=369017u+bus*37319u;
  for(auto& g:grains)g={};
  hi=1-std::exp(-tau*2300/rate);slew=1-std::exp(-95/rate);release=1-14/rate;
 }
 Pair process(Pair dry,const float* c){
  history[head]=dry;int write=head;
  if(++head==int(history.size()))head=0;
  float target=c[ENABLED]>.5f?c[BLEND]:0.f;
  mix+=slew*(target-mix);
  if(target==0&&mix<.00001f){
   if(mix!=0){for(auto& g:grains)g={};smooth={};energy=mix=0;next=0;}
   return dry;
  }
  if(--next<=0){
   int len=int(grainMs(c[LENGTH])*.001f*fs);
   float overlap=.54f+3.32f*c[DENSITY];next=max(1,int(len/overlap));
   int lag=int((.004f+rng.next()*.665f*c[SCATTER])*fs);
   int pos=write-lag;if(pos<0)pos+=int(history.size());
   for(auto& g:grains)if(!g.duration){g={0,len,pos,min(1.48f,1.94f/overlap)};break;}
  }
  Pair cloud;
  for(auto& g:grains)if(g.duration){
   float t=float(g.age)/g.duration,w=4*t*(1-t);w=w*w*g.level;
   auto& f=history[g.pos];cloud.l+=w*f.l;cloud.r+=w*f.r;
   if(++g.pos==int(history.size()))g.pos=0;
   if(++g.age>=g.duration)g.duration=0;
  }
  float l=blend(dry.l,cloud.l,c[GRAINS]),r=blend(dry.r,cloud.r,c[GRAINS]);
  energy=max(energy*release,max(std::abs(l),std::abs(r)));
  if(energy<1.e-12f){energy=0;smooth={};}
  float levels=float(1u<<(5+step(c[BITS],10)));
  l=shape(l,smooth.l,c,levels);r=shape(r,smooth.r,c,levels);
  return {blend(dry.l,l,mix),blend(dry.r,r,mix)};
 }
};
struct EchoTap {
 std::vector<float> memory;
 int at=0,from=0,to=0,length=0,remaining=0,request=0;
 void init(float rate,float seconds){
  memory.assign(int(1.65f*rate)+2,0);at=remaining=0;
  from=to=request=int(rate*seconds);length=max(1,int(rate*.085f));
 }
 float read(){
  if(!remaining&&std::abs(request-to)>1){from=to;to=std::clamp(request,1,int(memory.size())-1);remaining=length;}
  auto tap=[&](int n){int i=at-n;return memory[i<0?i+int(memory.size()):i];};
  if(!remaining)return tap(to);
  return blend(tap(to),tap(from),ease(float(remaining--)/length));
 }
 void put(float v){memory[at]=v;if(++at==int(memory.size()))at=0;}
};
struct Line {
 std::vector<float> z;int i=0,tap=0;float smooth=0,frac=0;
 void init(int size){z.assign(size,0);i=tap=0;smooth=frac=0;}
 void delay(float samples){tap=int(samples);frac=samples-tap;}
 float diffuse(){
  int n=int(z.size()),j=i+tap;if(j>=n)j-=n;
  return blend(z[j],z[j+1==n?0:j+1],frac);
 }
 void put(float v){z[i]=v;if(++i==(int)z.size())i=0;}
};
}
