#pragma once
#include "generator.h"
#include "living.h"
namespace mc {
struct Mixer {
 struct Track{
  float l=0,r=0,send=1,walk[3]{},cycle=0,walkTime=0,cut=1;
  Pair lp{};Rng rng;
  float left=0,right=0,dl=0,dr=0;
 };
 StripLoop loops[CHANNELS];
 Track tracks[CHANNELS]{};
 bool audible[CHANNELS]{};
 float controls[NP]{},master[NP]{};
 float phase=0,fs=0,dt=0,fade=1,lpT=0;
 int seed=-1;
 Pair lp{};
 std::vector<Pair> chorus,shimmer;
 int cp=0,sp=0;
 float chorusPhase=0,shimPhase=0,shimCut=0,compEnv=0,limited=1,comp=1;
 Pair pitched{};
 void init(Model& m,float sampleRate){
  fs=sampleRate;dt=1/fs;phase=0;seed=-1;lp={};pitched={};compEnv=0;limited=comp=1;
  chorus.assign(int(fs*.07f)+4,{});shimmer.assign(int(fs*.19f)+4,{});
  sp=cp=0;chorusPhase=shimPhase=0;
  for(int c=0;c<CHANNELS;c++){loops[c].init(fs);m.loopState[c]=0;}
  prime(m);
 }
 void prime(Model& m){
  bool solo=false;
  for(int c=0;c<CHANNELS;c++)solo|=m.index(ch(c,SOLO))&&m.index(ch(c,POWER));
  for(int c=0;c<CHANNELS;c++){
   auto& b=tracks[c];b={};
   audible[c]=m.index(ch(c,POWER))&&!m.index(ch(c,MUTED))&&(!solo||m.index(ch(c,SOLO)));
   shelf[c]={};
   b.left=b.right=b.l=b.r=audible[c]?1:0;b.send=m.p[ch(c,ROUTE)];
  }
  for(int i=0;i<NP;i++)controls[i]=master[i]=m.p[i];
 }
 // Map the graph at control rate. Keep panel parameters intact for instant recall.
 void update(Model& m,Network& net,float* v,float d,bool playing){
  bool network=m.index(NETWORK);
  for(int i=0;i<NP;i++)controls[i]=m.p[i];
  for(int t=0;t<DEST;t++)if(network&&net.weight[t]>0){
   float x=net.x[t],y=unit(1-net.y[t]+net.push[t]*.16f);
   auto pair=[&](int a,int b){controls[a]=x;controls[b]=y;};
   switch(t){
    case TREAD:pair(FIELD_POS,FIELD_SPEED);break;
    case TGRAINSIZE:pair(FIELD_GRAIN,FIELD_PITCH);break;
    case TDIRECTION:pair(FIELD_REV,FIELD_ODDS);break;
    case TSHIM:pair(SHIMTONE,SHIM);break;case TCHORUS:pair(CHRATE,CHORUS);break;
    case TFILTER:pair(CUTOFF,FILTERMIX);break;case TTAPE:pair(DRIVE,TAPEMIX);break;
    case TCOMP:pair(THRESH,RATIO);break;case TLIMIT:pair(CEILING,RECOVER);break;
    case TDENSE:pair(RATE,CHANCE);controls[ARPCHANCE]=y;break;
    case TBRIGHT:pair(CUTOFF,BRIGHT);controls[FILTERMIX]=.65f;break;
    case TMOVE:pair(LFOSEC,MOVEMENT);break;
    case TTENSE:pair(TENSION,DRIFT);break;
   }
  }
  // Filter nodes carry their own channel, even if the user later opens another strip.
  float weights[3+LAB_COUNT][CHANNELS]{};
  if(network)for(int j=0;j<N;j++)if(net.active[j]){
   int t=m.target(j);if(t>=TREAD)continue;if((t<TGRAIN||t>TCRISP)&&t<TFREEZE)continue;
   int c=m.index(fBus(j));auto q=net.motion.pos[j];float x=q.x/dx,y=unit(1-q.y/dy+net.cells[j].fire*.16f);
   int f=t>=TFREEZE?lab(c,t-TFREEZE):fx(c,0);
   float power=.25f+.75f*m.p[slot(j,ENERGY)],&sum=weights[t>=TFREEZE?3+t-TFREEZE:t-TGRAIN][c];sum+=power;
   auto gather=[&](int id,float amount){controls[f+id]=blend(controls[f+id],amount,power/sum);};
   if(t>=TFREEZE){gather(L_A,x);gather(L_MIX,y);continue;}
   gather(t==TGRAIN?LENGTH:t==TDITHER?BITS:BLEND,x);
   gather(t==TGRAIN?GRAINS:t==TDITHER?DITHER:CRISP,y);
  }
  for(int i=0;i<NP;i++){
   if(i<=GAIN||fxParam(i)||i>=MIX){
    float coeff=i<=GAIN?8.f:fxParam(i)?28.f:19.f;
    v[i]+=(controls[i]-v[i])*min(1.f,d*coeff);
   }
  }
  if(m.index(SEED)!=seed){
   seed=m.index(SEED);phase=0;
   for(int c=0;c<CHANNELS;c++){
    auto& t=tracks[c];t.rng.a=351827*(c+1)+seed;t.walkTime=0;t.cycle=0;
    for(float& w:t.walk)w=0;
   }
  }
  bool solo=false;for(int c=0;c<CHANNELS;c++)solo|=m.index(ch(c,SOLO))&&m.index(ch(c,POWER));
  if(playing){phase+=d/mappedSeconds(LFOSEC,v[LFOSEC]);phase-=floorf(phase);}
  fade=min(1.f,d*4.6f/mappedSeconds(FADE,v[FADE]));
  for(int c=0;c<CHANNELS;c++){
   auto& t=tracks[c];int node=nodeFor(c);loops[c].control(m,c,playing);
   bool exists=network&&net.weight[node]>0;
   bool enabled=m.index(ch(c,POWER))&&!m.index(ch(c,MUTED))&&(!solo||m.index(ch(c,SOLO)));
   if(playing){
    t.cycle+=d/mappedSeconds(ch(c,CYCLE),v[ch(c,CYCLE)]);t.cycle-=floorf(t.cycle);
    if((t.walkTime-=d)<=0){
     t.walkTime=.53f+1.6f*t.rng.next();
     for(float& w:t.walk)w=std::clamp(.91f*w+.38f*t.rng.bi(),-1.f,1.f);
    }
   }
   float a=tau*(phase+.137f*c),walk=v[WALK],motion=v[MOVEMENT]*v[ch(c,MOD)];
   float mod=motion*(.55f*sinf(a)+walk*t.walk[0]);
   float pan=v[ch(c,CPAN)]*2-1+motion*(.47f*cosf(a)+walk*t.walk[1]);
   float g=enabled?unit(1-.27f*motion+.34f*mod):0;
   float arc=ease(unit(.5f-.63f*cosf(tau*t.cycle)));
   g*=blend(1,arc,v[ch(c,PULSATE)]);
   if(c>=4&&exists){
    g*=min(1.55f,1.38f*(1-net.y[node])+.33f*net.push[node]);
    pan+=2*net.x[node]-1;
   }
   auto smooth=[&](float& a,float b){a+=(b-a)*fade;if(fabsf(b-a)<1.e-6f)a=b;};
   pan=std::clamp(pan,-1.f,1.f);
   smooth(t.l,g*(1-max(0.f,pan)));smooth(t.r,g*(1+min(0.f,pan)));
   float brightness=v[BRIGHT]-.5f;
   float modCut=unit(.53f+.34f*sinf(a+.82f)+.23f*walk*t.walk[2]);
   float dark=unit(motion*modCut+max(0.f,-2*brightness));
   smooth(t.cut,dark>0?1-dark*std::exp(-tau*dt*(130+8400*(1-dark)*(1-dark))):1.f);
   smooth(t.send,v[ch(c,ROUTE)]);
   t.dl=(t.l-t.left)/32;t.dr=(t.r-t.right)/32;
   audible[c]=enabled||t.l>0||t.r>0||t.left>0||t.right>0;
   if(t.l==0&&t.left<1e-6f)t.left=t.dl=0;
   if(t.r==0&&t.right<1e-6f)t.right=t.dr=0;
  }

  lpT=1-std::exp(-tau*dt*(55+17200*v[CUTOFF]*v[CUTOFF]));
  shimCut=1-std::exp(-tau*dt*(640+8700*v[SHIMTONE]));
  master[THRESH]=std::pow(10.f,(-42.f+36.f*v[THRESH])*.05f);
  master[CEILING]=std::pow(10.f,(-12.f+11.7f*v[CEILING])*.05f);
  master[RECOVER]=1-std::exp(-dt/(.028f+.6f*v[RECOVER]));
 }
 Pair strip(int c,Pair b,float bright){
  auto& t=tracks[c];
  if(t.cut<1){
   t.lp.l+=t.cut*(b.l-t.lp.l);t.lp.r+=t.cut*(b.r-t.lp.r);b=t.lp;
  }else t.lp=b;
  float lift=max(0.f,(bright-.5f)*2);
  if(lift>0){
   // A gentle high shelf for the bright half of the macro.
   float k=min(.97f,dt*11700);
   auto& z=shelf[c];z.l+=k*(b.l-z.l);z.r+=k*(b.r-z.r);
   b.l+=(b.l-z.l)*lift*1.6f;b.r+=(b.r-z.r)*lift*1.6f;
  }
  t.left+=t.dl;t.right+=t.dr;return {b.l*t.left,b.r*t.right};
 }
 Pair shelf[CHANNELS]{};
 static Pair tap(const std::vector<Pair>& z,int p,float back){
  int n=int(back),i=p-n,j;float w=back-n;if(i<0)i+=int(z.size());j=i?i-1:int(z.size())-1;
  return {blend(z[i].l,z[j].l,w),blend(z[i].r,z[j].r,w)};
 }
 // Shared stereo return, wet signal only. Filters are upstream of the delay tank.
 template<class Sin> Pair color(Pair src,const float* v,Sin sine){
  Pair b=src;
  lp.l+=lpT*(b.l-lp.l);lp.r+=lpT*(b.r-lp.r);
  b={blend(b.l,lp.l,v[FILTERMIX]),blend(b.r,lp.r,v[FILTERMIX])};
  if(v[TAPEMIX]>.0001f){
   auto soft=[&](float f){float x=f*(1+7*v[DRIVE]);return x/std::sqrt(1+x*x)/(1+3.1f*v[DRIVE]);};
   b.l=blend(b.l,soft(b.l),v[TAPEMIX]);b.r=blend(b.r,soft(b.r),v[TAPEMIX]);
  }
  chorus[cp]=b;
  if(v[CHORUS]>.0001f){
   auto a=tap(chorus,cp,fs*(.018f+.0054f*sine(chorusPhase)));
   auto d=tap(chorus,cp,fs*(.021f+.0052f*sine(chorusPhase+.37f)));
   b.l=blend(b.l,a.l,v[CHORUS]*.6f);b.r=blend(b.r,d.r,v[CHORUS]*.6f);
  }
  chorusPhase+=dt*(.054f+1.3f*v[CHRATE]);chorusPhase-=floorf(chorusPhase);
  if(++cp==int(chorus.size()))cp=0;
  return b;
 }
 template<class Sin> Pair octave(Pair src,const float* v,Sin sine){
  shimmer[sp]=src;Pair out{};
  if(v[SHIM]>.00001f){
   float t=shimPhase,u=t+.5f;if(u>=1)u-=1;
   auto a=tap(shimmer,sp,fs*(.13f-.115f*t)),b=tap(shimmer,sp,fs*(.13f-.115f*u));
   float w=.5f-.5f*sine(t+.25f);
   pitched.l+=shimCut*(blend(b.l,a.l,w)-pitched.l);
   pitched.r+=shimCut*(blend(b.r,a.r,w)-pitched.r);
   out={v[SHIM]*.69f*pitched.l,v[SHIM]*.69f*pitched.r};
  }
  shimPhase+=dt/.115f;shimPhase-=floorf(shimPhase);if(++sp==int(shimmer.size()))sp=0;
  return out;
 }
 void protect(float& l,float& r,const float* v){
  float peak=max(fabsf(l),fabsf(r));
  compEnv+=(peak-compEnv)*min(1.f,dt*(peak>compEnv?260.f:5.5f));
  float threshold=master[THRESH];
  float target=compEnv>threshold?1-v[RATIO]*.94f*(1-threshold/compEnv):1;
  comp+=(target-comp)*min(1.f,dt*155.f);
  float limit=master[CEILING],wanted=peak*comp>limit?limit/(peak*comp):1;
  limited=min(wanted,limited+(1-limited)*master[RECOVER]);
  l*=limited*comp;r*=limited*comp;
 }
};
}
