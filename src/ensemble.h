#pragma once
#include "effects.h"
namespace mc {
// Interval contours are written as pentatonic steps relative to the tonic.
// Project each step into the chosen scale, preserving octave and direction.
struct Ensemble {
 enum Instrument { BOW, WOOD, HEART, FLUTE, GONG, STONE, CURRENT, MARIMBA,
                   SEEDPOD, HAZE, REED, TAPE, GLASS, CHIME, SUB, CALL };
 struct Note {
  float phase=0,aux=0,step=0,ratio=1,age=0,inc=0,rise=0,decay=0,gain=0,pan=0,from=0;
  int env=0,bus=0,voice=0;
  float fade=1;
 };
 Note poly[36]{};
 int chord=0,octave=0;
 float lengthScale=1,rest=0,padAttack=1,padTail=1;
 Rng bassChance{28};int skipSeed=-1;
 float level[COUNT_ECO]{},mix=0,wait=0,clockRate=1,prior=0,drift=0,activity=0,dt=0;
 int env=-1,tonic=0,scale=0,bar=0,seed=-1;
 bool running=false;
 Rng rng{348};
 int pitch(int d)const{
  int oct=(d+40)/5-8,step=d-oct*5;
  int n=modes[scale][0],k=(step*n+2)/5;
  return tonic+12*oct+degree(scale,k+chord);
 }
 void play(Instrument instrument,int bus,int offset,float duration,float attack,float decay,
           float amp,float pan,float startBend=0,float ratio=1.f){
  float hz0=hz(pitch(offset)+(bus==ROOTS?octave:0));
  if(bus==ROOTS){
   if(rest>0&&bar>1&&bassChance.next()<rest*.82f)return;
   duration*=lengthScale;attack*=min(1.f,lengthScale);
  }else if(bus==FOG){attack*=padAttack;duration*=padTail;}
  if(bus==ROOTS)while(hz0<27)hz0*=2;
  while(hz0*dt>.065f)hz0*=.5f;
  Note* slot=nullptr;
  for(auto& note:poly)if(note.gain==0){slot=&note;break;}
  if(!slot)return;
  duration=max(.065f,duration);
  *slot={0,0,hz0*dt,ratio,0,dt/duration,duration/max(.003f,min(attack,duration*.38f)),decay,
         amp*(1+.047f*rng.bi()),pan,startBend,env,bus,instrument};
 }
 // Schedule one phrase event. Times are musical seconds at the nominal tempo.
 void event(){
  const int k=bar++%8;
  float pace=1/clockRate,a=rng.bi(),b=.88f+.22f*activity;
  float pan=a*.65f;
  auto bass=[&](Instrument v,int step,float duration,float attack,float damp,float volume,float bend=0.f,float ratio=1.002f){
   play(v,ROOTS,step,duration*pace,attack*pace,damp,volume*b,0,bend,ratio);
  };
  auto pad=[&](Instrument v,int step,float duration,float attack,float damp,float volume,float pos,float bend=0.f,float ratio=1.003f){
   play(v,FOG,step,duration*pace,attack*pace,damp,volume,pos,bend,ratio);
  };
  switch(env){
   case FLOOR:{
    // Sustained, overlapping bowed bass. A wooden reply comes from the opposite side.
    constexpr int line[]={0,1,-2,0,2,1,-1,0};
    constexpr float lengths[]={3.8f,2.4f,3.8f,2.6f,3.2f,2.7f,2.2f,4.7f};
    int note=line[k];wait=lengths[k];
    bass(BOW,note,wait+1.6f,.53f,.36f,.188f,-.015f);
    pad(BOW,note+8,wait+2.7f,1.34f,.78f,.073f,pan,.009f,1.005f);
    pad(WOOD,note+10,2.26f,.025f,5.5f,.075f,-pan,0,1.006f);
    break;}
   case NIGHT:{
    // Paired heart beats punctuated by breath and long silences.
    constexpr int notes[]={-2,-2,-1,-2,-2,-3,-1,-1};
    bool second=k%2;wait=second?2.36f+1.28f*rng.next():.51f+.096f*rng.bi();
    bass(HEART,notes[k],second?1.52f:1.04f,.058f,4.7f,second?.225f:.336f,second?.18f:.34f);
    if(!second)pad(FLUTE,12+(k==4?3:k==6?1:0),3.6f,.52f,1.9f,.108f,pan,-.056f);
    break;}
   case CAVE:{
    constexpr int line[]={-3,0,-3,2,-1,-3,0,-2};
    const int d=line[k];wait=k%2?4.7f:3.72f;
    bass(GONG,d,10.6f,.024f,3.16f,.184f,.023f,1.412f);
    pad(STONE,d+5,7.3f,.16f,3.3f,.081f,pan,.014f,2.707f);
    if(k%2==0)pad(STONE,d+11,5.7f,.17f,4.f,.031f,-pan,0,1.608f);
    break;}
   case WATER:{
    constexpr int line[]={-1,2,3,2,1,-1,0,2};
    constexpr float lengths[]={1.63f,1.21f,1.66f,1.34f,1.73f,1.16f,1.21f,1.64f};
    int d=line[k];wait=lengths[k];float current=hz(pitch(d));
    float glide=prior?std::clamp(prior/current-1.f,-.43f,.57f):-.18f;prior=current;
    bass(CURRENT,d,wait*1.72f,.28f,.8f,.14f,glide);
    pad(MARIMBA,10+line[(k+3)%8],2.42f,.017f,4.5f,.084f,pan,.06f,3.97f);
    if(!(k%3))pad(CURRENT,d+8,4.2f,.85f,.67f,.06f,-pan,-.077f);
    break;}
   case CLOUD:{
    // No continuous pedal. Short muted notes appear between high stereo grains.
    constexpr int line[]={6,7,4,6,9,4,8,7};
    int d=line[k];wait=.38f+.81f*rng.next()+(k==5?.84f:0);
    bass(SEEDPOD,d,.99f,.035f,5.2f,.183f,.038f,2.007f);
    if(k%2==0)pad(HAZE,d+9,3.74f,1.28f,.62f,.065f,pan,0,1.011f);
    pad(HAZE,d+5,1.34f,.34f,.77f,.044f,-pan,.019f,.992f);
    break;}
   case DECAY:{
    constexpr int line[]={-4,-4,-1,-2,-4,-3,-1,-4};
    constexpr float lengths[]={2.48f,.65f,1.74f,2.6f,1.21f,.54f,2.16f,3.6f};
    int d=line[k];wait=lengths[k];
    bass(REED,d,wait+.68f,.19f,.86f,.195f,k%2?.13f:-.09f,.985f);
    pad(TAPE,d+10,wait+1.47f,.49f,1.36f,.098f,pan,-.11f,1.023f);
    if(k==0||k==4)pad(TAPE,d+13,3.62f,.55f,1.5f,.054f,-pan,.064f,.989f);
    break;}
   case GLOW:{
    constexpr int basses[]={3,2,0,2};
    constexpr int melody[]={10,13,16,14,12,15,18,16};
    constexpr float lengths[]={.52f,.51f,.79f,.69f,.5f,.49f,.65f,1.63f};
    wait=lengths[k];
    if(k%2==0)bass(GLASS,basses[k/2],2.38f,.044f,2.62f,.135f,0,2.003f);
    pad(CHIME,melody[k],3.05f,.023f,3.64f,.072f,k%2?.58f:-.58f,0,2.998f);
    break;}
   case DEEP:{
    constexpr int line[]={-5,-7,-5,-4,-5,-5,-6,-5};
    wait=10.4f+3.1f*rng.next();
    bass(SUB,line[k],wait+3.4f,1.26f,.18f,.233f,-.029f,1.008f);
    pad(CALL,(k%2?2:0),9.38f,2.44f,.74f,.088f,pan,.19f,.993f);
    break;}
  }
  wait*=1+drift*.12f*rng.bi();
 }
 void control(Model& m,int id,int key,int mode,bool run,float speed,float density,float charge,float d){
  bool first=env<0;int s=m.index(SEED);
  octave=12*(m.index(BASSOCT)-1);
  lengthScale=std::exp2(4*(m.p[BASSLEN]-.5f));rest=m.p[BASSSPARSE];
  padAttack=std::exp2(4*(m.p[PADATT]-.5f));padTail=std::exp2(3*(m.p[PADREL]-.5f));
  if(skipSeed!=s||(!running&&run)){skipSeed=s;bassChance.a=13127+s;}
  if(first||env!=id||tonic!=key||scale!=mode||seed!=s||(run&&!running)){
   wait=0;bar=0;prior=0;seed=s;rng.a=345931u+9367u*id+127u*s;
   if(env==id)for(auto& n:poly)if(n.gain)n.fade=min(n.fade,.99999f);
  }
  float k=first?1.f:min(1.f,6.8f*d);
  float q=m.p[IDENTITY]*ease(m.p[AMOUNT]/.90f);
  mix+=(q-mix)*k;if(mix<.000002f)mix=0;
  for(int j=0;j<COUNT_ECO;j++){
   level[j]+=((j==id?1.f:0.f)-level[j])*k;
   if(level[j]<.000002f)level[j]=0;
  }
  env=id;tonic=key;scale=mode;running=run;dt=d/32;drift=m.p[DRIFT];activity=charge;
  if(!run)return;
  clockRate=std::clamp(speed*(.74f+.54f*density+.13f*charge),.52f,1.93f);
  wait-=d*clockRate;
  if(wait<=0)event();
 }
 template<class Sin> void render(Pair* parts,Sin sin1,float slow,float wave,float shade,float wear){
  for(auto& n:poly)if(n.gain){
   float t=n.age,p=n.phase,u=n.aux;
   if(level[n.env]==0){n.gain=0;continue;}
   float bend=n.from,down=1-unit(t*3.f),rate=1+bend*down*down;
   float x=sin1(p),y=sin1(u),s=0.f;
   float z=1/(1+t*n.decay*.57f);
   float envGain=ease(t*n.rise)*(1-ease((t-.69f)/.31f))*z*z*z;
   switch(n.voice){
    case BOW:
     rate+=.0023f*sin1(4.5f*t+.3f*wave);
     s=.76f*x+.24f*y+(.18f+.07f*wave)*sin1(2*p)+.18f*sin1(3*u)+.084f*sin1(4*p)+.053f*sin1(5*u);
     break;
    case WOOD:s=x+.44f*down*sin1(2*p)+.26f*down*down*sin1(3*u);break;
    case HEART:
     rate=1+bend*down*down*down*down;
     s=1.3f*x+.42f*down*sin1(p*2)+.16f*down*sin1(p*3);break;
    case FLUTE:
     rate+=.0048f*sin1(15*t)+.010f*wave;
     s=(.7f*x+.27f*y+.16f*sin1(2*p)+.064f*sin1(3*u))*(.87f+.13f*sin1(t*14.3f));break;
    case GONG:
     s=x+.42f*sin1(2*p)+(.36f+.22f*down)*y+.22f*z*sin1(3*u)+.16f*z*sin1(p*5);break;
    case STONE:s=sin1(p+.084f*z*y)+.35f*y+.15f*z*sin1(2*u);break;
    case CURRENT:
     rate=1+bend*(1-ease(t*2.88f))+.012f*sin1(1.7f*t+.1f*slow);
     s=sin1(p+(.055f+.031f*wave)*sin1(p*2))+.28f*sin1(2*p+.08f*wave);break;
    case MARIMBA:s=x+.52f*down*y+.23f*z*sin1(p*2);break;
    case SEEDPOD:
     s=sin1(p+.065f*down*y)+.34f*z*y+.12f*z*sin1(3*p);break;
    case HAZE:
     rate+=.008f*sin1(4*t)+.007f*slow;
     s=(.62f*x+.52f*y+.27f*sin1(3*p))*(.70f+.30f*sin1(t*8));break;
    case REED:case TAPE:{
     float shake=sin1(t*5.2f)+.28f*sin1(t*19);
     rate+=shake*(.012f+.032f*wear)+.011f*shade-.11f*ease((t-.61f)*3.f);
     s=(.68f*x+.39f*y+.36f*sin1(2*p)+.28f*sin1(3*p)+.16f*sin1(4*u)+.18f*sin1(5*p))*(.82f+.15f*shake);
     break;}
    case GLASS:s=x+.48f*y+.30f*z*sin1(3*p)+.14f*z*sin1(5*p);break;
    case CHIME:s=sin1(p+.088f*z*y)+.39f*y+.22f*z*sin1(2*p);break;
    case SUB:
     rate+=.005f*shade;
     s=.85f*x+.19f*y+.32f*sin1(2*p)+.16f*sin1(3*p);break;
    case CALL:
     rate=1+.22f*sin1(t*.91f)+.09f*slow;
     s=(.64f*x+.32f*y+.39f*sin1(2*p)+.11f*sin1(4*p))*(.88f+.12f*wave);break;
   }
   if(n.fade<1){n.fade-=dt*3.f;if(n.fade<=0){n.gain=0;continue;}}
   float a=s*n.gain*envGain*level[n.env]*n.fade;
   auto& b=parts[n.bus];b.l+=a*(1-n.pan);b.r+=a*(1+n.pan);
   n.phase+=n.step*rate;n.aux+=n.step*rate*n.ratio;
   n.phase-=floorf(n.phase);n.aux-=floorf(n.aux);
   n.age+=n.inc;if(n.age>=1)n.gain=0;
  }
 }
};
}
