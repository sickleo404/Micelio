#include "engine.h"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 for(int i=0;i<5040;i++)assert(encodeOrder(decodeOrder(i))==i);
 Model m;SpectrumPlan plan;
 for(int c=0;c<CHANNELS;c++){
  m.p[chain(c)]=(c*423)/5039.f;
  for(int e=0;e<LAB_COUNT;e++)m.p[lab(c,e)]=(e+c)%2;
 }
 for(int j=0;j<LAB_COUNT;j++)m.assign(j,TFREEZE+j,j);
 auto st=m.save();Model b;assert(b.restore(st,sizeof st));auto state=b.save();assert(!memcmp(&st,&state,sizeof st));
 for(int j=0;j<LAB_COUNT;j++)assert(b.target(j)==TFREEZE+j&&b.index(fBus(j))==j);
 puts("PASS permutations, all channels, preset roundtrip");
 for(int sr:{44100,48000,96000}){
  for(int e=0;e<LAB_COUNT;e++){
   Model x;Laboratory unit;unit.init(sr,0,x);
   x.p[lab(0,e)]=1;x.p[lab(0,e,L_MIX)]=1;
   float v[NP];for(int i=0;i<NP;i++)v[i]=x.p[i];
   double energy=0,diff=0,tail=0;Rng rng;
   for(int i=0;i<sr*3;i++){
    if(i%32==0)unit.control(x,v,true);
    float a=i<sr/2||i>sr*2?0.f:.07f*rng.bi();
    Pair out=unit.process({a,a},v,plan,[](float p){return sinf(tau*p);});
    assert(std::isfinite(out.l)&&std::isfinite(out.r)&&fabsf(out.l)<1);
    if(i<sr/2)assert(out.l==0);
    if(i>sr){energy+=out.l*out.l;diff+=fabsf(out.l-a);}
    if(i>sr*2+sr/5)tail+=out.l*out.l;
   }
   assert(diff>1&&energy>.00001);
   if(e==FREEZE||e==BLUR||e==REVERSE||e==MICRO)assert(tail>.0001);
   if(e==FREEZE)assert(unit.ice.held);
   if(e==OXIDE)assert(unit.tape.age>.01f);
  }
  printf("PASS %d Hz all seven effects, silence, capture, tails\n",sr);
 }
 Model a,d;Engine r(a),s(d);d.p[lab(BELL,REVERSE)]=1;r.prepare(48000);s.prepare(48000);
 float l[480],rr[480],u[480],v[480];
 for(int i=0;i<200;i++){
  r.process(l,rr,480,true);s.process(u,v,480,true);
  assert(!memcmp(l,u,sizeof l)&&!memcmp(rr,v,sizeof rr));
 }
 puts("PASS inactive channel isolation");
}
