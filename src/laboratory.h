#pragma once
#include "spectral.h"

namespace mc {
inline Pair lerpPair(Pair a,Pair b,float t){return {blend(a.l,b.l,t),blend(a.r,b.r,t)};}
inline Pair mulPair(Pair x,float t){return {x.l*t,x.r*t};}
inline void accumulate(Pair& a,Pair b,float f){a.l+=b.l*f;a.r+=b.r*f;}
struct LabBuffer {
 std::vector<Pair> data;
 int write=0,valid=0;
 void init(float fs,float seconds){data.resize(size_t(fs*seconds)+64);clear();}
 void clear(){write=valid=0;}
 void put(Pair x){
  data[write]=x;int size=int(data.size());
  if(++write==size)write=0;if(valid<size)valid++;
 }
 Pair sample(int back)const{
  if(back>=valid||back<0)return {};
  int i=write-1-back;if(i<0)i+=int(data.size());
  return data[i];
 }
 Pair tap(float back)const{int i=int(back);return lerpPair(sample(i),sample(i+1),back-i);}
};
struct Ice {
 // An open capture follows the last 640 ms. Once triggered its write
 // head stops. Four overlapping windows read the immutable audio.
 struct Grain{int age=0,len=0;float from=0,rate=1;};
 Grain grains[4]{};
 LabBuffer tape;Rng rng;
 int recent=0,heard=0;
 bool held=false,retake=false;
 void reset(){tape.clear();recent=heard=0;held=retake=false;}
 void feed(Pair x,float fs){
  tape.put(x);
  if(max(fabsf(x.l),fabsf(x.r))>1.e-5f){recent=int(.15f*fs);if(!heard)heard=1;}
  if(heard)heard++;
  if(recent>0)recent--;
  if(!recent)heard=0;
 }
 bool ready(float fs)const{return recent&&heard>=int(.12f*fs)&&tape.valid>=int(.27f*fs);}
 void place(Grain& g,float fs,const float* p,float age){
  g.len=int(labUnits(FREEZE,p[L_A])*.001f*fs);
  g.age=int(g.len*age);g.rate=1+.026f*p[L_C]*rng.bi();
  float room=min(float(tape.valid-3),fs*.64f)-g.len*g.rate;
  g.from=g.len*g.rate+max(0.f,room)*p[L_B]*rng.next();
 }
 Pair read(float fs,const float* p){
  if(!held){held=true;for(int j=0;j<4;j++)place(grains[j],fs,p,j*.25f);}
  Pair out{};float sum=0;
  for(auto& g:grains){
   if(g.age>=g.len)place(g,fs,p,0);
   float t=float(g.age)/g.len,w=4*t*(1-t);w*=w;
   accumulate(out,tape.tap(g.from-g.age*g.rate),w);sum+=w;g.age++;
  }
  return mulPair(out,1.22f/max(sum,1.f));
 }
};
struct TapeLoss {
 Pair low{},memory{};
 float age=0,cut=1,loss=0,drop=0,next=0,depth=0,drive=0;
 Rng rng;
 void update(float fs,const float* p){
  age=min(1.f,age+32/(fs*labUnits(OXIDE,p[L_A])));
  loss=p[L_B]*(.055f+.945f*ease(age));
  cut=1-std::exp(-tau*(320+16400*(1-loss)*(1-loss))/fs);
  drive=1+6*loss;
  if((next-=32/fs)<=0){depth=rng.next()<.14f+loss*.4f?rng.next():0;next=.035f+.36f*rng.next();}
  drop+=min(1.f,1800/fs)*(depth*loss*p[L_C]*.9f-drop);
 }
 Pair process(Pair x,float fs){
  low=lerpPair(low,x,cut);memory=lerpPair(memory,low,min(.85f,1620/fs));
  auto tape=[&](float v,float bass){
   float z=drive*(v+loss*.24f*bass);
   return (1-drop)*z/((1+4*loss)*std::sqrt(1+z*z));
  };
  return {tape(low.l,memory.l),tape(low.r,memory.r)};
 }
};
struct Wobble {
 LabBuffer tape;
 float wow=0,flutter=0,drift=0,rate=0;
 void reset(){tape.clear();wow=flutter=drift=0;}
 template<class Sin> Pair process(Pair x,float fs,const float* p,Sin sine){
  auto advance=[&](float& a,float hz){a+=hz/fs;if(a>=1)a-=1;};
  advance(drift,.083f);advance(wow,rate*(1+.07f*sine(drift)));advance(flutter,6.1f+.82f*sine(wow));
  tape.put(x);
  float slow=.0056f*p[L_B]*sine(wow+.052f*sine(drift));
  float fast=.00055f*p[L_C]*(sine(flutter)+.19f*sine(2*flutter));
  return tape.tap(fs*(.009f+slow+fast));
 }
};
struct Backwards {
 // Two overlapping heads read backwards from successive anchor points.
 // A complete read fits in the buffer even as the write head advances.
 struct Head {int age=0,size=0;};
 Head heads[2]{};
 LabBuffer tape;Pair lp{};float damping=1;
 void reset(){tape.clear();heads[0]=heads[1]={};lp={};}
 Pair process(Pair x,float fs,const float* p){
  int period=int(fs*.001f*labUnits(REVERSE,p[L_A]));
  if(!heads[0].size){heads[0]={0,period};heads[1]={period/2,period};}
  Pair echo{};float total=0;
  for(auto& h:heads){
   if(h.age>=h.size){h.age=0;h.size=period;}
   float t=float(h.age)/h.size,w=4*t*(1-t);w*=w;
   accumulate(echo,tape.sample(2*h.age+1),w);total+=w;h.age++;
  }
  echo=mulPair(echo,1/max(1.f,total));lp=lerpPair(lp,echo,damping);
  float fb=.78f*p[L_B];
  tape.put({x.l+lp.r*fb,x.r+lp.l*fb});
  return lp;
 }
};
struct Modal {
 // Six damped modes per side. The material changes the frequency ratios,
 // high-frequency losses and decay of each resonance.
 struct Mode{Pair u{},v{};float a=0,b=0,drive=0;};
 Mode modes[6]{};
 float freqs[6]{},damping=0;
 void update(float fs,const float* p,int kind){
  constexpr float ratios[4][6]={{1,1.48f,2.18f,2.93f,4.24f,5.60f},
   {1,1.17f,1.62f,2.38f,3.54f,5.18f},{1,2.02f,3.12f,4.23f,6.45f,8.85f},
   {1,1.41f,2.73f,3.76f,5.81f,8.24f}};
  constexpr float time[]={.21f,.54f,1.48f,2.25f};
  float coef=min(1.f,1650/fs);
  float seconds=time[kind]*(.15f+1.85f*p[L_B]);
  damping=damping?blend(damping,seconds,coef):seconds;
  for(int i=0;i<6;i++){
   auto& m=modes[i];float f=labUnits(RESONATOR,p[L_A])*ratios[kind][i];
   freqs[i]=freqs[i]?blend(freqs[i],f,coef):f;
   float w=tau*min(.46f,freqs[i]/fs);
   float r=std::exp(-6.91f*(1+i*(kind==0?.58f:.21f))/(fs*damping));
   m.a=r*cosf(w);m.b=r*sinf(w);
   m.drive=min(7.f*(1-r),.25f*std::sqrt(1-r))/(1+.42f*i)*unit((.46f-freqs[i]/fs)*25);
  }
 }
 Pair process(Pair input){
  Pair out{};
  for(auto& m:modes){
   Pair u=m.u;
   m.u={m.a*u.l-m.b*m.v.l+input.l*m.drive,m.a*u.r-m.b*m.v.r+input.r*m.drive};
   m.v={m.b*u.l+m.a*m.v.l,m.b*u.r+m.a*m.v.r};
   accumulate(out,m.u,1);
  }
  return out;
 }
};
struct Fragment {
 struct Head {int bank=0;float from=0,length=0,speed=1,pos=0;};
 LabBuffer tape[2];Rng rng;
 Head current,next;
 int live=0,captured=0,lastSound=0;
 bool overlap=false;
 float seam=0;
 void reset(){tape[0].clear();tape[1].clear();current=next={};live=captured=lastSound=0;overlap=false;}
 Pair play(Head& h){
  Pair y=tape[h.bank].tap(max(0.f,h.from-h.pos));
  h.pos+=h.speed;return y;
 }
 Pair process(Pair input,float fs,const float* p){
  float want=.001f*fs*labUnits(MICRO,p[L_A]);
  if(max(fabsf(input.l),fabsf(input.r))>1.e-5f){
   lastSound=0;if(!captured)captured=1;
  }
  if(captured){captured=min(captured+1,int(fs));lastSound=min(lastSound+1,int(fs));}
  tape[live].put(input);
  if(!current.length){
   if(tape[live].valid<want+3||captured<want*.64f||lastSound>=want)return input;
   current={live,want,want,1,0};live^=1;seam=min(.013f*fs,.21f*want);
  }
  if(!overlap&&current.pos>=current.length-seam){
   int id=current.bank;
   if(tape[live].valid>want+3&&lastSound<want&&(rng.next()<.55f*p[L_C]||want>tape[id].valid))id=live;
   float cap=tape[id].valid-2.f;
   float len=std::clamp(want*(1+.18f*rng.bi()*p[L_B]),.022f*fs,cap);
   next={id,len+max(0.f,cap-len-.016f*fs)*rng.next()*p[L_B],len,1+.19f*rng.bi()*p[L_B],0};
   overlap=true;
  }
  auto out=play(current);
  if(overlap){
   // Compensate for writes to the new bank during the crossfade.
   if(next.bank==live&&next.pos>0)next.from+=1;
   auto b=play(next);
   out=lerpPair(out,b,ease(1-(current.length-current.pos)/seam));
   if(current.pos>=current.length){
    if(next.bank==live){live=current.bank;tape[live].clear();}
    current=next;seam=min(.013f*fs,.18f*current.length);overlap=false;
   }
  }
  return out;
 }
};

// Each voice owns all histories. The inactive path only buffers the next
// possible freeze. No vector growth, locks or heap allocations during render.
struct Laboratory {
 struct Gate {float gain=0,target=0;bool live=false;};
 Gate gates[LAB_COUNT]{};
 Ice ice;TapeLoss tape;Wobble wow;SpectralMist mist;Backwards reverse;
 Modal modal;Fragment micro;
 int voice=0,rank=0,want=0;
 unsigned generation=0,take=0;
 float fs=0,ramp=0,through=1;
 bool work=false;
 LabOrder order=decodeOrder(0);
 void init(float rate,int c,Model& m){
  voice=c;fs=rate;ramp=1-std::exp(-130/fs);
  ice.tape.init(fs,.66f);wow.tape.init(fs,.022f);reverse.tape.init(fs,1.79f);
  for(auto& t:micro.tape)t.init(fs,.68f);
  ice.rng.a=19100+voice;micro.rng.a=21100+voice;
  rank=want=m.index(chain(c));order=decodeOrder(rank);
  generation=m.labReload;take=m.recapture[c];m.frozen[c]=0;
 }
 void start(int e){
  switch(e){
   case OXIDE:tape={};tape.rng.a=38100+voice;break;
   case WOW:wow.reset();break;
   case BLUR:mist.reset(voice);break;
   case REVERSE:reverse.reset();break;
   case RESONATOR:modal={};break;
   case MICRO:micro.reset();break;
  }
 }
 void control(Model& m,const float* v,bool audible){
  want=m.index(chain(voice));
  if(take!=m.recapture[voice]){take=m.recapture[voice];ice.retake=true;}
  bool reload=generation!=m.labReload;
  if((reload||want!=rank)&&(!work||!audible||through<=0)){
   rank=want;order=decodeOrder(rank);
   if(reload){
    for(auto& g:gates)g={};
    ice.reset();generation=m.labReload;reload=false;
   }
  }
  work=false;
  for(int e=0;e<LAB_COUNT;e++){
   int id=lab(voice,e);auto& g=gates[e];const float* p=v+id;
   bool on=m.index(id)&&audible;
   if(!audible)g={};
   if(e==FREEZE&&ice.retake&&(!g.live||g.gain==0))ice.reset();
   g.target=on&&!(e==FREEZE&&ice.retake)?p[L_MIX]:0;
   if(g.target==0&&g.gain<.00001f){
    g.gain=0;g.live=false;
    if(e==FREEZE&&ice.held)ice.reset();
   }
   if(!g.live&&g.target>0){g.live=true;start(e);}
   if(!g.live)continue;
   work=true;
   if(e==OXIDE)tape.update(fs,p);
   if(e==WOW)wow.rate=labUnits(e,p[L_A]);
   if(e==REVERSE)reverse.damping=1-std::exp(-tau*(650+14600*(1-p[L_C])*(1-p[L_C]))/fs);
   if(e==RESONATOR)modal.update(fs,p,m.index(id+L_C));
  }
  if(!audible)ice.reset();
  int state=gates[FREEZE].live?(ice.held?2:1):0;
  if(state!=m.frozen[voice])m.frozen[voice]=state;
  changing=reload||want!=rank;
 }
 bool changing=false;
 template<class Sin> Pair process(Pair dry,const float* v,const SpectrumPlan& plan,Sin sine){
  if(!work){ice.feed(dry,fs);through=1;return dry;}
  Pair x=dry;
  for(int e:order){
   auto& g=gates[e];
   if(e==FREEZE&&!ice.held){
    ice.feed(x,fs);
    if(!g.live||!ice.ready(fs))continue;
   }
   if(!g.live)continue;
   const float* p=v+lab(voice,e);Pair wet{};
   switch(e){
    case FREEZE:wet=ice.read(fs,p);break;
    case OXIDE:wet=tape.process(x,fs);break;
    case WOW:wet=wow.process(x,fs,p,sine);break;
    case BLUR:wet=mist.process(x,plan,fs,p,sine);break;
    case REVERSE:wet=reverse.process(x,fs,p);break;
    case RESONATOR:wet=modal.process(x);break;
    case MICRO:wet=micro.process(x,fs,p);if(!micro.current.length)continue;break;
   }
   g.gain+=ramp*(g.target-g.gain);
   x=lerpPair(x,wet,g.gain);
  }
  // Fade through the dry path before committing a new processing order.
  through=unit(through+(changing?-1.f:1.f)*70/fs);
  return through>=1?x:lerpPair(dry,x,ease(through));
 }
};
}
