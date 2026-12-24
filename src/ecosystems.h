#pragma once
#include "ensemble.h"
namespace mc {
// The four weights are applied upstream of the existing instrument strips.
// The last values set the internal clock, wet level, feedback time and cutoff.
struct HabitatMix {float layer[4],clock,room,tail,cutoff;};
constexpr HabitatMix biome[COUNT_ECO]={
 {{1.14f,.95f,.72f,1.24f},.80f, .05f,.008f,3450},
 {{.45f,.79f,.59f,1.85f},.58f, .15f,.015f,6900},
 {{.32f,.58f,.52f,.47f}, .65f, .35f,.047f,9500},
 {{.34f,.76f,.38f,1.55f},1.06f,.04f,.002f,8200},
 {{.20f,.69f,.28f,.42f},1.16f, .16f,.018f,11500},
 {{.85f,.88f,.78f,.98f}, .79f, .02f,.002f,8500},
 {{.26f,.68f,.36f,.20f},1.35f, .20f,.016f,14200},
 {{1.04f,.59f,.18f,.61f},.27f, .19f,.018f,800}
};
struct HabitatSound {
 Ensemble ensemble;
 float padOverride=0,leadOverride=0;
 struct Partial{
  int id=0,bus=0;
  float ph=0,step=0,life=0,inc=0,w=0,pan=0,attack=0,fall=0;
 };
 Partial notes[72]{};
 Rng rng{101};
 float fs=48000,dt=1.f/48000,blendRate=0;
 float amount[COUNT_ECO]{},scale[4]{1,1,1,1},clock=1,room=0,tail=0,band=1,compensation=1;
 float interval=0,age=0,wear=0,events=0,activity=0,resp=0,tide=0,shade=0,sub=0,sub2=0,sub3=0;
 float h1[2]{},h2[2]{},wash[2]{},grit[2]{};
 Pair low[4]{},hold[4]{},blur[4]{};
 int prev=-1,waveCounter=0,key=0,mode=0;
 bool playing=false;
 void init(float rate){
  *this=HabitatSound{};fs=rate;dt=1/rate;blendRate=1-std::exp(-dt*32*5.f);
 }
 void strike(int id,int bus,float f,float seconds,float volume,float pos,float rise,float decay){
  if(f>fs*.36f||f<10)return;
  Partial* slot=&notes[0];float score=1e6f;
  for(auto& n:notes){
   if(n.w==0){slot=&n;break;}
   float v=n.w*(1-n.life);if(v<score){score=v;slot=&n;}
  }
  *slot={id,bus,0,dt*f,0,dt/seconds,volume,pos,seconds/rise,decay};
 }
 // Trigger a cloud, droplet, mineral resonance or night call on a scale degree.
 void scatter(int id,float power,float pan,int d){
  const int base=key+degree(mode,d+ensemble.chord);
  float f=hz(base+24);
  switch(id){
   case FLOOR:
    strike(id,0,hz(base+12),3.7f,.036f*power,pan*.54f,.48f,3.7f);break;
   case NIGHT:
    strike(id,2,f*2,1.65f,.050f*power,pan,.088f,4.7f);
    strike(id,2,f*2.008f,1.2f,.032f*power,pan,.16f,4.1f);
    strike(id,3,f*5.03f,.59f,.012f*power,pan,.056f,3.7f);break;
   case CAVE:
    for(int k=0;k<4;k++){
     constexpr float ratios[]={.5f,1.013f,1.367f,2.184f};
     strike(id,2,f*ratios[k],10.f-1.1f*k,(.13f-.024f*k)*power,pan*((k&1)?-.48f:.62f),.009f+.012f*k,5.6f);
    }break;
   case WATER:{
    float size=.79f+rng.next()*1.41f;
    strike(id,2,f*size,.44f,.14f*power,pan,.0028f,7.5f);
    strike(id,2,f*size*2.04f,.25f,.047f*power,pan,.004f,7.8f);break;}
   case CLOUD:{
    float length=.061f+.32f*rng.next();
    strike(id,2,f*(rng.next()<.27f?2.f:1.f)*(1+.017f*rng.bi()),length,.063f*power,pan,.02f,0);break;}
   case DECAY:
    strike(id,1,f*.5f,3.2f,.082f*power,pan,.32f,3.6f);break;
   case GLOW:
    for(int k=0;k<4;k++){
     constexpr float ratios[]={1,2.001f,3.003f,5.007f};
     strike(id,2,f*ratios[k],4.1f-.45f*k,.105f*power/(1+.53f*k),pan*((k&1)?-.7f:1),.012f+.024f*k,4.3f);
    }break;
   case DEEP:
    strike(id,1,hz(base),8,.065f*power,pan*.48f,1.85f,3.9f);break;
  }
 }
 void pulse(int i,float power){
  if(prev<0||amount[prev]<.005f)return;
  float pan=((i%5)-2)*.39f;
  scatter(prev,.48f*power,pan,(i*2)%modes[mode][0]);
 }
 void control(Model& m,bool run,float tempo,float density,float charge,int fundamental,int scaleIndex){
  int id=m.index(ECO);float size=m.p[AMOUNT];bool first=prev<0;
  if((run&&!playing)||id!=prev){
   rng.a=41777+7919*id+17*m.index(SEED);interval=.13f;age=0;events=0;
  }
  prev=id;playing=run;mode=scaleIndex;key=fundamental;
  float d=32*dt;
  padOverride+=blendRate*((m.index(VOICING)?1.f:0.f)-padOverride);
  leadOverride+=blendRate*((m.index(MELODY)?1.f:0.f)-leadOverride);
  if(run)age+=d;
  wear+=blendRate*((id==DECAY?unit(age/65):0)-wear);
  m.erosion=wear;
  activity+=blendRate*(charge-activity);
  ensemble.control(m,id,key,mode,run,tempo,density,activity,d);
  constexpr float match[COUNT_ECO]={1.02f,1.92f,.63f,1.04f,1.52f,1.46f,1.12f,.79f};
  float sum=1;
  for(int j=0;j<COUNT_ECO;j++)sum+=(match[j]-1)*ensemble.level[j];
  compensation=blend(1,sum,ensemble.mix);
  clock=1;room=tail=0;band=1;for(auto& x:scale)x=1;
  for(int i=0;i<COUNT_ECO;i++){
   float target=i==id?size:0;
   float& w=amount[i];w+=(target-w)*(first?1:blendRate);if(w<1e-6f)w=0;
   if(!w)continue;
   const auto& b=biome[i];
   // Relative trims from the eight reference renders, before voice effects.
   constexpr float trim[]={.80f,1.22f,.68f,1.49f,1.40f,.91f,1.15f,.78f};
   for(int c=0;c<4;c++)scale[c]+=(trim[i]*b.layer[c]-1)*w;
   clock+=(b.clock-1)*w;room+=b.room*w;tail+=b.tail*w;
   band-=w*std::exp(-tau*b.cutoff*dt);
  }
  if(!run||size<.0001f)return;
  interval-=d*tempo*(.69f+.74f*density+.45f*activity);
  if(interval<=0){
   constexpr float gaps[]={2.4f,2.75f,2.9f,.51f,.076f,1.82f,1.38f,5.4f};
   int n=modes[mode][0];int pitch=rng.pick(n+2);
   if(events==0)pitch=0;
   if(id==CLOUD)pitch=(pitch+int(events/12))%n+(rng.pick(3)==0?n:0);
   float level=.52f+(.44f+.19f*activity)*rng.next(),pan=rng.bi()*.91f;
   scatter(id,level,pan,pitch);
   interval=gaps[id]*(.36f+rng.next()*1.23f);events++;
  }
 }
 template<class Sin> void process(Pair* layer,float base,float windL,float windR,Sin sine){
  auto advance=[](float& p,float step){p+=step;if(p>=1)p-=1;};
  advance(resp,dt*.061f);advance(tide,dt*.119f);advance(shade,dt*.027f);
  float swell=sine(resp),wobble=sine(tide),dark=sine(shade);
  advance(sub,base*.5f*dt);advance(sub2,base*(.5014f+.0008f*dark)*dt);advance(sub3,base*.7507f*dt);
  float deep=amount[DEEP],under=amount[FLOOR];
  float bed=(.083f*under+.154f*deep)*sine(sub);
  float drone=(.031f*under+.092f*deep)*sine(sub2)+(.019f*under+.052f*deep)*sine(sub3);
  layer[0].l+=(bed+drone)*(.85f+.14f*swell);
  layer[0].r+=(bed+drone)*(.85f-.11f*dark);
  if(deep>0)scaleDeep(layer,deep,dark);
  Pair music[3]{};
  ensemble.render(music,sine,swell,wobble,dark,wear);
  float mix=ensemble.mix;
  // Replace only the common bed. The original drops, calls, cloud, resonance
  // and network-triggered accents are added afterwards, on their own strips.
  for(int i=0;i<3;i++){
   float retain=1-mix*(i==2?.91f:1.f);
   if(i==1){retain=blend(retain,.81f,padOverride);music[i].l*=1-.8f*padOverride;music[i].r*=1-.8f*padOverride;}
   if(i==2)retain=blend(retain,.94f,leadOverride);
   layer[i].l*=retain;layer[i].r*=retain;
  }
  for(int s=0;s<2;s++){
   float noise=s?windR:windL;
   h1[s]+=min(.91f,dt*(5700+3400*wobble))*(noise-h1[s]);h2[s]+=min(.6f,dt*900)*(h1[s]-h2[s]);
   wash[s]+=min(.28f,dt*522)*(h2[s]-wash[s]);grit[s]+=min(.24f,dt*182)*(wash[s]-grit[s]);
   float wave=.54f+.42f*sine(tide+.17f*s+.18f*dark);
   float rustle=(h1[s]-h2[s])*(.008f+.016f*wave*wave);
   auto& b=s?layer[3].r:layer[3].l;
   b+=amount[WATER]*((wash[s]-grit[s])*(.15f+.49f*wave)+rustle*wave)
     +amount[NIGHT]*(rustle+.032f*(h2[s]-wash[s]))
     +under*grit[s]*(.11f+.045f*swell)+deep*grit[s]*.21f;
  }
  for(auto& n:notes)if(n.w){
   float t=n.life;
   float speed=n.step;
   if(n.id==WATER){float z=1-unit(t*3.1f);speed*=1.24f-.54f*z*z+.013f*wobble;}
   if(n.id==NIGHT)speed*=1+.012f*sine(t*9)+.046f*sine(t*.74f);
   if(n.id==DECAY)speed*=1+.042f*wear*sine(t*13);
   if(n.id==CLOUD)speed*=1+.024f*(t-.5f);
   float env;
   if(n.id==CLOUD){float u=4*t*(1-t);env=u*u;}
   else{float k=1/(1+t*n.fall*.44f);env=ease(t*n.attack)*k*k*k*(1-ease((t-.75f)*4));}
   float tone=sine(n.ph)*n.w*env*amount[n.id];
   if(n.id==DECAY)tone*=1-.8f*mix;
   auto& b=layer[n.bus];float pan=n.pan*(n.id==CLOUD?1-1.29f*t:1.f);
   b.l+=tone*(1-pan);b.r+=tone*(1+pan);
   advance(n.ph,speed);n.life+=n.inc;if(n.life>=1)n.w=0;
  }
  float crush=amount[DECAY]*wear;
  bool sample=--waveCounter<=0;
  if(sample)waveCounter=1+int(fs*crush*crush*.00067f);
  float levels=float(1<<(14-int(9.49f*crush)));
  float dust=1-crush*(.31f+.46f*sine(resp*5)*sine(tide*3));
  for(int k=0;k<4;k++){
   auto& b=layer[k];auto& l=low[k];float volume=scale[k];
   if(band==1)l=b;
   else{l.l+=(b.l-l.l)*band;l.r+=(b.r-l.r)*band;}
   b={l.l*volume,l.r*volume};
   if(k<3){
    b.l+=music[k].l*mix;
    b.r+=music[k].r*mix;
   }
   if(crush>.00001f){
    if(sample)hold[k]={roundf(b.l*levels)/levels,roundf(b.r*levels)/levels};
    auto& a=blur[k];a.l+=.29f*(hold[k].l-a.l);a.r+=.29f*(hold[k].r-a.r);
    b.l=blend(b.l,a.l*dust,crush);b.r=blend(b.r,a.r*dust,crush);
   }
   b.l*=compensation;b.r*=compensation;
  }
 }
 static void scaleDeep(Pair* b,float w,float lfo){
  b[0].l*=1-w*.28f;b[0].r*=1-w*.28f;
  b[1].l*=1+w*.38f*lfo;b[1].r*=1-w*.38f*lfo;
 }
};
}
