#include "engine.h"
#include <cassert>
#include <chrono>
using namespace mc;
static void rich(Model& m){
 for(int c=0;c<CHANNELS;c++){m.p[ch(c,POWER)]=1;m.p[ch(c,PULSATE)]=.36f;m.p[ch(c,ROUTE)]=.61f;}
 for(int id:{RAIN,WIND,SEA,BIRDS,FIRE,SHIM,CHORUS,TAPEMIX,FILTERMIX,RATIO,MOVEMENT})m.p[id]=.56f;
 m.p[NOTES]=.9f;m.p[MELODY]=1;m.p[REST]=.28f;m.p[VOICING]=2.f/3;
 m.p[PROG]=2.f/3;m.p[PROGTIME]=0;m.p[MINORSCALE]=1;m.p[EVENTPROB]=1;m.p[GAP]=0;
 m.p[ARPFILL]=1;m.p[ARPCHANCE]=1;m.p[CHANCE]=1;m.p[EVENTTYPE]=1.f/3;
}
static void models(){
 for(int n=1;n<17;n++)for(int k=0;k<=n;k++){int count=0;for(int j=0;j<n;j++)count+=euclid(j,k,n);assert(count==k);}
 for(int t=0;t<DEST;t++){
  Model a;rich(a);a.assign(2,t,BELL);auto st=a.save();Model b;assert(b.restore(st,sizeof st));
  assert(b.target(2)==t&&b.index(fBus(2))==BELL);
  for(int id=0;id<NP;id++)assert(a.p[id]==b.p[id]&&!display(id,a.p[id]).empty()&&!title(id).empty());
 }
 Model m;Network n;Mixer mix;m.assign(1,TCRISP,BELL);m.p[GROW]=0;m.setPoint(1,{dx*.57f,0});
 n.topology(m,.02f,true);float v[NP]{};mix.init(m,48000);mix.update(m,n,v,.02f,true);
 assert(mix.controls[fx(BELL,CRISP)]==1&&fabsf(mix.controls[fx(BELL,BLEND)]-.57f)<.001f);
 assert(mix.controls[fx(DRONE,CRISP)]==m.p[fx(DRONE,CRISP)]);
 Harmony h;h.tick(36,6,2,.5f,8,7.99f);assert(!h.offset);h.tick(36,6,2,.5f,8,.02f);assert(h.offset==-1&&h.pitch(0)==34);
 Clocked c;c.restart(371);int prior=0;
 for(int k=0;k<256;k++){int p=c.melodyStep(7,.5f);assert(abs(prior-p)<=2&&p>=0&&p<7);prior=p;}
 puts("PASS Euclidean hits, shared harmony, motifs, 30 destinations, per-voice modulation and save");
}
static void loops(){
 Model m;StripLoop loop;
 for(int sr:{44100,48000,96000}){
  loop.init(sr);m.p[ch(DRONE,LOOP_AUDIO)]=1;m.p[ch(DRONE,POWER)]=1;m.p[ch(DRONE,CYCLE)]=0;
  loop.control(m,DRONE,true);float last=0,maxJump=0;
  std::vector<float> pass(sr*7);
  for(int i=0;i<sr*22;i++){
   float w=.3f*sinf(tau*197.13f*(i/float(sr)));
   Pair out=loop.process({w,-w});assert(out.l==-out.r);
   maxJump=max(maxJump,fabsf(out.l-last));last=out.l;
   if(i>=8*sr&&i<15*sr)pass[i-8*sr]=out.l;
   if(i>=15*sr)assert(out.l==pass[i-15*sr]);
  }
  assert(maxJump<.012f);
  m.p[ch(DRONE,LOOP_AUDIO)]=0;loop.control(m,DRONE,true);
  for(int i=0;i<sr/10;i++)loop.process({});
  loop.control(m,DRONE,true);assert(!loop.length);
  printf("PASS %d Hz loop, peak step %.6f\n",sr,maxJump);
 }
}
static void solo(){
 for(int c=0;c<CHANNELS;c++){
  Model m;rich(m);m.p[REST]=0;m.p[RATE]=.78f;m.p[ch(c,SOLO)]=1;m.p[ch(c,ROUTE)]=0;m.p[FADE]=0;
  Engine e(m);e.prepare(24000);float l[240],r[240];double signal=0,silence=0;
  for(int i=0;i<365;i++){
   if(i==32)e.midi(60,.85f);
   if(i==300)m.p[ch(c,MUTED)]=1;
   e.process(l,r,240,true);
   for(int j=0;j<240;j++){
    float q=l[j]*l[j]+r[j]*r[j];
    if(i<300)signal+=q;if(i>=350)silence+=q;
   }
  }
  printf("Strip %d rms %.6f muted %.2e\n",c,sqrt(signal/144000),silence);
  assert(signal>.001&&silence<1.e-10);
 }
}
static void deterministic(){
 Model a,b;rich(a);a.p[SEED]=.2f;a.p[ch(ARP,LOOP_AUDIO)]=1;a.p[ch(ARP,CYCLE)]=0;
 auto state=a.save();
 Engine x(a),y(b);x.prepare(48000);y.prepare(48000);float l[480],r[480],s[480],t[480];
 for(int i=0;i<41;i++)y.process(s,t,480,false);
 assert(b.restore(state,sizeof state));
 for(int i=0;i<920;i++){
  x.process(l,r,480,true);y.process(s,t,109,true);y.process(s+109,t+109,371,true);
  for(int j=0;j<480;j++)assert(l[j]==s[j]&&r[j]==t[j]);
 }
 assert(a.loopState[ARP]==2&&b.loopState[ARP]==2);
 puts("PASS sample-accurate seed recall across two block sizes and pre-roll silence");
}
static void stress(int sr){
 Model m;rich(m);m.p[GAIN]=1;m.p[CEILING]=.42f;
 for(int c=0;c<CHANNELS;c++){m.p[vol(c)]=1;m.recipe(c,0);}
 Engine e(m);e.prepare(sr);Rng rng;float l[512],r[512],peak=0,jump=0,last=0;
 auto begin=std::chrono::steady_clock::now();
 for(int i=0;i<sr*7/512;i++){
  if(i%8==0){
   int c=rng.pick(CHANNELS);
   m.p[ch(c,CPAN)]=rng.next();m.p[ch(c,MUTED)]=rng.pick(2);m.p[ch(c,ROUTE)]=rng.next();
   m.assign(3,3+rng.pick(DEST-3),c);m.setPoint(3,{dx*rng.next(),dy*rng.next()});
   m.p[SEED]=rng.next();m.p[ECO]=rng.next();m.p[DRIVE]=rng.next();
   e.midi(42+rng.pick(40),1);
  }
  e.process(l,r,512,true);
  for(int j=0;j<512;j++){
   assert(std::isfinite(l[j])&&std::isfinite(r[j]));
   peak=max(peak,max(fabsf(l[j]),fabsf(r[j])));
   jump=max(jump,fabsf(l[j]-last));last=l[j];
  }
 }
 double time=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
 printf("Stress %d Hz %.2fx realtime, peak %.5f, peak step %.5f\n",sr,7/time,peak,jump);assert(peak<.9651f&&jump<.32f);
}
int main(){setbuf(stdout,nullptr);models();loops();solo();deterministic();for(int sr:{44100,48000,96000})stress(sr);}
