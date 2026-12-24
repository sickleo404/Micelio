#pragma once
#include "effects.h"
namespace mc {
// A single rotating scale is shared by the old voices, ecosystem and sequencers.
struct Harmony {
 int key=36,scale=0,offset=0,bar=0;
 double elapsed=0;
 int pitch(int d)const{return key+degree(scale,d+offset);}
 void tick(int root,int mode,int pattern,float tension,float seconds,float dt){
  key=root;scale=mode;
  if(!pattern){bar=offset=0;elapsed=0;return;}
  if((elapsed+=dt)>=seconds){elapsed=0;bar=(bar+1)%8;}
  constexpr int seq[3][8]={{0,3,-2,2,0,1,-1,3},{0,-1,-2,-3,0,-1,-3,-2},{0,2,0,3,1,2,-1,0}};
  int d=seq[pattern-1][bar];if(bar%2&&tension>.68f)d+=1;
  offset=int(std::round(d*modes[scale][0]/5.f));
 }
};
inline bool euclid(int pos,int pulses,int n){
 return n>0&&pulses>0&&(pos*min(n,pulses))%n<pulses;
}
struct Clocked {
 struct Hit{
  int bus=0,kind=0;float amp=0,pan=0,pos=0,step=0,age=0,inc=0,rise=0;
 };
 enum {PICKED,BRONZE,THUMP,STICK,SHH,CHIRP,DRIP,EMBER,POP};
 Hit sounds[56]{};
 Rng note,arpRng,bellRng,kit,weather,tape,fxrng,audioRng;
 double arp=0,beat=0,bells=0,events=0;
 int astep=0,dstep=0,melstep=0,last=0,motif[8]{},cycle=0;
 float dt=0,root=0,wow=0,mote=0,det=0,dcut=0,detuned=0,dphase=0,qphase=0;
 float wind[2]{},brown[2]{},slow[2]{},grain[2]{},gust=0,ripple=0,droneLP[2]{};
 Pair dust{};
 float env=0,eventInc=0,fxphase=0,eventStep=0;
 int type=0,cursor=0,reverse=0;
 std::vector<Pair> history;
 void init(float rate){
  *this=Clocked{};dt=1/rate;history.resize(size_t(rate*12.2f)+1);
 }
 void restart(int seed){
  uint32_t v=uint32_t(seed+1)*31861u;
  note.a=v+3;arpRng.a=v+19;bellRng.a=v+23;kit.a=v+5;weather.a=v+7;tape.a=v+11;fxrng.a=v+13;audioRng.a=v+17;
  arp=.01;beat=.03;bells=.42;events=.72;astep=dstep=melstep=last=cycle=0;
  for(auto& d:motif)d=0;
 }
 int melodyStep(int extent,float tension){
  int i=melstep;
  if(!cycle||note.next()<.14f+.19f*tension){
   int leap=1+int(note.next()<tension*.54f);
   motif[i]=std::clamp(last+(note.next()<.5f?-leap:leap),0,extent-1);
  }
  int target=std::clamp(motif[i],0,extent-1);
  int v=std::clamp(target,last-2,last+2);last=std::clamp(v,0,extent-1);
  melstep=(i+1)%8;if(!melstep)cycle++;
  return last;
 }
 void add(int b,int kind,float frequency,float amp,float length,float pos,float attack=.005f){
  if(amp<.00001f)return;
  while(frequency*dt>.093f)frequency*=.5f;
  for(auto& n:sounds)if(n.amp<=0){n={b,kind,amp,pos,0,frequency*dt,0,dt/length,length/attack};break;}
 }
 void control(const Model& m,const float* v,const Harmony& h,float tempo,float rate,bool on,float d){
  if(!on)return;

  auto active=[&](int i){return m.index(ch(i,POWER))!=0;};
  float speed=std::clamp(tempo,.18f,4.f),density=.43f+1.23f*rate;
  float bpm=40.f+140*v[BPM];
  float base=hz(h.pitch(0));
  if(!root)root=base;
  root+=(base-root)*min(1.f,d*4.8f);detuned=root*dt*std::exp2(v[DETUNE]*19/1200);
  dcut=1-std::exp(-tau*dt*(78+6800*v[DRONEFILTER]*v[DRONEFILTER]));
  if(active(ARP)){
   arp-=d*speed;
   if(arp<=0){
    int len=1+m.index(SEQLEN),n=modes[h.scale][0],idx=astep%len;
    int hits=step(v[ARPFILL],len);
    if(euclid(idx,hits,len)&&arpRng.next()<v[ARPCHANCE]){
     int p=idx;switch(m.index(PATTERN)){case 1:p=len-1-idx;break;case 2:p=len-1-abs(2*idx-len+1);break;case 3:p=arpRng.pick(len);break;}
     int degreeIndex=(p*(n>=5?2:1))%(n+3);
     add(ARP,PICKED,hz(h.pitch(degreeIndex)+12),.132f*(.67f+.33f*arpRng.next()),1.27f,.45f*arpRng.bi(),.014f);
    }
    astep=(idx+1)%len;
    arp+=max(.046f,30.f/bpm*std::exp2(2.f-m.index(ARPRATE))/density);
   }
  }else{arp=.01;astep=0;}
  if(active(BELL)){
   bells-=d*speed*density;
   if(bells<=0){
    int a=bellRng.pick(modes[h.scale][0]+2);
    add(BELL,BRONZE,hz(h.pitch(a)+24),.108f,mappedSeconds(RING,v[RING]),bellRng.bi()*v[STEREO],.008f);
    bells=(.38f+13.5f*v[RARITY]*v[RARITY])*(.55f+bellRng.next());
   }
  }else bells=.32;
  if(active(DRUMS)){
   beat-=d*speed;
   if(beat<=0){
    int k=dstep%16;
    float fill=unit(v[BEATS]*density);
    auto play=[&](int voice,int pulses,int rotation,float f,float amp,float duration,float pan){
     if(euclid((k+rotation)%16,pulses,16)&&kit.next()<v[CHANCE])
      add(DRUMS,voice,f,amp*(.90f+.10f*(k%4==0)+v[HUMAN]*.21f*kit.bi()),duration,pan,.004f);
    };
    play(THUMP,step(fill,7),0,std::clamp(base*.77f,38.f,86.f),.24f*v[KICK],.54f,0);
    play(STICK,step(fill,6),12,412,.124f*v[RIM],.16f,.19f);
    play(SHH,step(fill,16),2,6100,.056f*v[SHAKER],.13f,-.41f*kit.bi());
    float division=15/bpm;
    beat+=division*(1+(k%2?-1:1)*.55f*v[SWING]+kit.bi()*.15f*v[HUMAN]);
    dstep=(k+1)%16;
   }
  }else {beat=.01;dstep=0;}
  if(active(NATUREBUS)){
   float freq=.18f+2.6f*v[NATFREQ];
   if(v[BIRDS]>.001f&&weather.next()<d*freq*.6f)
    add(NATUREBUS,CHIRP,hz(h.pitch(weather.pick(5))+48),.063f*v[BIRDS],.24f+.55f*weather.next(),weather.bi()*.8f,.052f);
   if(v[RAIN]>.001f&&weather.next()<d*freq*29)
    add(NATUREBUS,DRIP,820+2580*weather.next(),.029f*v[RAIN],.041f+.068f*weather.next(),weather.bi(),.002f);
   if(v[FIRE]>.001f&&weather.next()<d*freq*9)
    add(NATUREBUS,EMBER,280+1010*weather.next(),.10f*v[FIRE],.032f+.13f*weather.next(),weather.bi(),.002f);
  }
  if(active(TEXTURE)&&v[VINYL]>.001f&&tape.next()<d*(1+7*v[VINYL]))
    add(TEXTURE,POP,1460+2450*tape.next(),.092f*v[VINYL],.010f+tape.next()*.023f,tape.bi(),.0012f);
  if(active(EVENTBUS)){
   events-=d;
   if(events<=0&&eventInc==0){
    if(fxrng.next()<v[EVENTPROB]){
     type=m.index(EVENTTYPE);if(!type)type=1+fxrng.pick(3);
     env=0;eventInc=dt/mappedSeconds(SWELLTIME,v[SWELLTIME]);fxphase=0;
     eventStep=hz(h.pitch(fxrng.pick(3))+12)*dt;
     reverse=cursor?cursor-1:int(history.size())-1;events=mappedSeconds(GAP,v[GAP]);
    }else events=1;
   }
  }else events=.52;
 }
 template<class Sin> void render(Pair* layer,const float* v,const bool* enabled,Sin sine){
  auto advance=[](float& p,float d){p+=d;p-=floorf(p);};
  if(enabled[DRONE]){
   advance(dphase,root*dt);advance(det,detuned);advance(qphase,root*1.5f*dt);
   float f=sine(dphase)*.093f+v[FIFTH]*.091f*sine(qphase);
   float h=.066f*sine(det)+.033f*sine(2*det)+.019f*sine(3*dphase);
   for(int i=0;i<2;i++){
    auto& z=droneLP[i];z+=dcut*(f+h*(i?.84f:1.16f)-z);
    (i?layer[DRONE].r:layer[DRONE].l)+=z;
   }
  }
  advance(wow,dt*(49.7f+.38f*sine(gust*3)+.19f*sine(ripple*35)));
  if(enabled[TEXTURE]){
   advance(mote,dt*root*(4.f+.025f*sine(gust)));
   float sparkle=.055f*sine(mote)+.036f*sine(3*mote);
   dust={sparkle+.036f*sine(5*mote),sparkle+.036f*sine(4*mote)};
  }
  float white=audioRng.bi(),side=audioRng.bi();
  advance(gust,(.017f+.12f*v[NATFREQ])*dt);advance(ripple,(.054f+.26f*v[NATFREQ])*dt);
  float air=.5f+.5f*sine(gust),wave=.5f+.5f*sine(ripple+.16f*sine(gust));
  for(int i=0;i<2;i++){
   float w=i?side:white;
   wind[i]+=min(.8f,dt*(1050+2080*air))*(w-wind[i]);brown[i]+=min(.65f,dt*450)*(wind[i]-brown[i]);
   slow[i]+=min(.46f,dt*146)*(brown[i]-slow[i]);grain[i]+=min(.9f,dt*12830)*(w-grain[i]);
   if(enabled[NATUREBUS]){
    float breeze=(wind[i]-brown[i])*(.052f+.19f*air)+.19f*slow[i];
    float surf=(wind[i]*.12f+.34f*brown[i])*(.21f+.89f*wave);
    float hiss=(w-grain[i])*.019f*v[RAIN]+wind[i]*v[FIRE]*(.075f+.027f*air);
    (i?layer[NATUREBUS].r:layer[NATUREBUS].l)+=breeze*v[WIND]+surf*v[SEA]+hiss;
   }
   if(enabled[TEXTURE]){
    float floor=v[NOISELV]*(.018f*w+.16f*brown[i]);
    float hiss=v[TAPENOISE]*(.033f*grain[i]+.016f*sine(wow)+.006f*sine(2*wow))*(.8f+.17f*air);
    (i?layer[TEXTURE].r:layer[TEXTURE].l)+=floor+hiss+.007f*v[VINYL]*(w-grain[i]);
   }
  }
  for(auto& q:sounds)if(q.amp){
   float t=q.age,p=q.pos,k=1-t,osc=sine(p),amp=ease(t*q.rise)*k*k,signal=0,bend=1;
   switch(q.kind){
    case PICKED:signal=osc+.41f*k*sine(2*p)+.14f*sine(3*p);amp*=k;break;
    case BRONZE:signal=sine(p+.093f*k*sine(3*p))+.43f*k*sine(2*p)+.16f*k*sine(5*p);break;
    case THUMP:bend=1+2.3f*(t<.2f?(1-5*t)*(1-5*t)*(1-5*t):0);signal=osc+.17f*k*sine(2*p);amp*=k;break;
    case STICK:signal=.68f*osc+.42f*sine(3*p)+.28f*white;amp*=k*k;break;
    case SHH:signal=white-grain[0];break;
    case CHIRP:bend=.78f+.36f*sine(t*.86f)+.12f*sine(t*4);amp*=.65f+.35f*sine(t*4);signal=osc+.19f*sine(2*p);break;
    case DRIP:bend=.83f+t;signal=.7f*osc+.33f*side;break;
    case EMBER:signal=white*.66f+.56f*osc;amp*=k*k;break;
    case POP:signal=osc+.63f*white;amp*=k;break;
   }
   advance(q.pos,q.step*bend);
   float a=amp*q.amp*signal;layer[q.bus].l+=a*(1-q.pan);layer[q.bus].r+=a*(1+q.pan);
   q.age+=q.inc;if(q.age>=1)q.amp=0;
  }
  if(eventInc>0){
   float w=ease(env*1.4f)*(1-ease((env-.83f)/.17f));
   if(type==3){
    auto f=history[reverse];layer[EVENTBUS]={f.l*w,f.r*w};if(--reverse<0)reverse=int(history.size())-1;
   }else{
    advance(fxphase,eventStep*(type==2?(.5f+3.5f*env*env):1.f));
    float a=w*(.112f*sine(fxphase)+.057f*sine(2*fxphase));
    layer[EVENTBUS]={a+.16f*wind[0]*w,a+.16f*wind[1]*w};
   }
   env+=eventInc;if(env>=1)eventInc=0;
  }
 }
 void capture(Pair source){history[cursor]=source;if(++cursor==int(history.size()))cursor=0;}
};
}
