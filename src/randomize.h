#pragma once
#include "model.h"

namespace mc {
// The history contains only the musical state. The live transport, recording,
// user CSV, gesture tape and link policies never belong to the dice.
struct Sound {
 std::array<float,NP> p{};
 int base=0;
 explicit Sound(const Model& m):base(m.preset){
  for(int i=0;i<NP;i++)p[i]=m.p[i];
 }
 static bool reserved(int id){
  return id>=V35||(id>=V32&&id<LAB_NODES)||id==GAIN||(id>=RUN&&id<=NETWORK)||id==GROW||id==CEILING||id==RECOVER||
         id==vol(MANUAL)||(fxParam(id)&&fxChannel(id)==MANUAL)||
         (id>=ch(MANUAL,0)&&id<ch(MANUAL,CFIELDS)&&id!=ch(MANUAL,SOLO));
 }
 static bool anchored(const Model& m,int i){
  if(m.used(i)&&m.target(i)>=TREAD)return true;
  if(m.recordMask&(1<<i))return true;
  for(int j=0;j<N;j++)if(j!=i&&m.policy[edge(i,j)]!=AUTOMATIC)return true;
  return false;
 }
 void publish(Model& m)const{
  // Build first, then commit the small parameter array in one pass. No
  // file dialogs, random searches or host calls inside the audio callback.
  std::array<bool,NP> keep{};
  for(int i=0;i<N;i++)if(anchored(m,i)){
   keep[xy(i,0)]=keep[xy(i,1)]=keep[labTarget(i)]=keep[ext(i)]=keep[fBus(i)]=true;
   for(int f=0;f<4;f++)keep[slot(i,f)]=true;
  }
  ++m.shuffle;
  for(int i=0;i<NP;i++)if(!keep[i]&&!reserved(i))m.p[i]=p[i];
  m.preset=base;
  for(int i=0;i<N;i++)if(!keep[xy(i,0)])m.visible[i]=m.anchor(i).pack();
  ++m.reset;++m.revision;++m.shuffle;
 }
};

struct PresetDice {
 Rng random;
 std::vector<Sound> past;
 explicit PresetDice(uint32_t seed):random{seed?seed:1731u}{}
 float between(float a,float b){return blend(a,b,random.next());}
 bool chance(float p){return random.next()<p;}
 int other(int old,int count){return (old+1+random.pick(count-1))%count;}
 // Each arrangement has exactly one featured voice and its own supporting
 // voices. Eligible bands differ by at least two switches from the live mix.
 static constexpr int bit(int c){return 1<<c;}
 struct Band {int featured,mask;};
 Band ensemble(const Model& m){
  constexpr int bass=1<<BASSBUS,pad=1<<PADBUS,lead=1<<LEADBUS,nature=1<<NATUREBUS,
   drone=1<<DRONE,arp=1<<ARP,bell=1<<BELL,noise=1<<TEXTURE,swells=1<<EVENTBUS,kit=1<<DRUMS;
  constexpr Band bands[]={
   {DRONE,drone|lead|nature|noise}, {PADBUS,bass|pad|nature|swells|bell},
   {BELL,drone|pad|bell|noise}, {ARP,bass|arp|pad|nature},
   {LEADBUS,bass|lead|noise|swells}, {ARP,drone|arp|bell|kit|noise},
   {PADBUS,pad|drone|nature|lead|swells}, {DRUMS,bass|pad|lead|nature|kit},
   {BELL,bass|bell|nature|noise|swells}, {DRONE,drone|pad|arp|swells|nature},
   {LEADBUS,drone|lead|bell|kit|nature}, {BASSBUS,bass|pad|arp|bell|noise|swells}
  };
  int active=0,eligible[sizeof bands/sizeof *bands],n=0;
  for(int c:order)if(c!=MANUAL&&m.index(ch(c,POWER)))active|=bit(c);
  for(unsigned i=0;i<sizeof bands/sizeof *bands;i++){
   int diff=active^bands[i].mask;
   if(diff&(diff-1))eligible[n++]=i;
  }
  return bands[eligible[random.pick(n)]];
 }
 void score(Model& out,const Model& old,int eco,bool rhythmic){
  auto& v=out.p;
  auto set=[&](int id,int value){v[id]=float(value)/steps[id];};
  set(ECO,eco);set(SEED,other(old.index(SEED),9999));
  set(KEY,(old.index(KEY)+2+random.pick(9))%12);
  int scale=other(old.scaleId(),NS);set(SCALE,scale==6?0:scale);v[MINORSCALE]=scale==6;
  set(PROG,other(old.index(PROG),4));
  int bpm=old.index(BPM)+40;
  int choices[60],n=0;
  for(int k=rhythmic?64:46;k<=(rhythmic?108:92);k++)if(std::abs(k-bpm)>=9)choices[n++]=k;
  set(BPM,choices[random.pick(n)]-40);
  // A second independent draw blends a base patch with the current biome.
  constexpr float light[]={.38f,.25f,.40f,.60f,.70f,.32f,.78f,.15f};
  constexpr float depth[]={.50f,.69f,.90f,.63f,.73f,.52f,.78f,.84f};
  float glow=unit(light[eco]+between(-.18f,.18f));
  float pace=rhythmic?between(.43f,.78f):between(.16f,.60f);
  v[AMOUNT]=between(.61f,.99f);v[IDENTITY]=between(.48f,1);
  v[BRIGHT]=glow;v[RATE]=blend(v[RATE],pace,.78f);v[DRIFT]=blend(v[DRIFT],random.next(),.72f);
  v[TENSION]=between(.16f,.84f);v[MOVEMENT]=between(.16f,.74f);
  v[LFOSEC]=between(.02f,.51f);v[WALK]=between(.18f,.68f);v[FADE]=between(.06f,.23f);
  v[PROGTIME]=between(.05f,.52f);
  v[ECHO]=blend(v[ECHO],between(.10f,.65f),.73f);
  v[ROOM]=unit(.27f*v[ROOM]+.73f*depth[eco]+between(-.16f,.12f));
  v[VERBTAIL]=between(.35f,.58f);v[DELAYTIME]=between(.28f,.72f);v[REGEN]=between(.28f,.55f);
  v[SHIM]=chance(.66f)?between(.10f,.17f+.44f*glow):0;v[SHIMTONE]=between(.22f,.91f);
  v[CHORUS]=chance(.72f)?between(.12f,.58f):0;v[CHRATE]=between(.05f,.57f);
  v[FILTERMIX]=between(.04f,.46f);v[CUTOFF]=between(.21f,.54f)+glow*.33f;
  v[TAPEMIX]=chance(.61f)?between(.09f,.48f):0;v[DRIVE]=between(.14f,.59f);
  v[THRESH]=between(.42f,.61f);v[RATIO]=between(.21f,.48f);
  v[FIFTH]=between(.08f,.84f);v[DETUNE]=between(.04f,.70f);v[DRONEFILTER]=between(.13f,.46f)+glow*.42f;
  set(BASSOCT,eco==DEEP?0:(chance(.66f)?1:random.pick(3)));
  v[BASSLEN]=between(.33f,.83f);v[BASSSPARSE]=between(.05f,.52f);
  set(VOICING,random.pick(4));v[PADATT]=between(.19f,.67f);v[PADREL]=between(.27f,.76f);v[PADLIGHT]=glow;
  v[MELODY]=chance(.80f);set(RANGE,random.pick(5));v[NOTES]=between(.38f,.87f);v[REST]=between(.23f,.69f);
  set(PATTERN,random.pick(4));set(ARPRATE,random.pick(3)+(rhythmic?1:0));set(SEQLEN,4+random.pick(12));
  v[ARPFILL]=between(.33f,.88f);v[ARPCHANCE]=between(.62f,.98f);
  v[RARITY]=between(.17f,.82f);v[RING]=between(.20f,.85f);v[STEREO]=between(.21f,.89f);
  v[NOISELV]=between(.08f,.46f);v[VINYL]=chance(.2f)?between(.02f,.13f):0;
  v[TAPENOISE]=between(.07f,.47f);v[CLOUDLV]=between(.22f,.92f);
  constexpr int field[]={BIRDS,WIND,RAIN,SEA,WIND,FIRE,BIRDS,SEA};
  v[field[eco]]=between(.21f,.69f);v[RAIN+random.pick(5)]=between(.12f,.51f);v[NATFREQ]=between(.12f,.71f);
  set(EVENTTYPE,random.pick(4));v[EVENTPROB]=between(.38f,.86f);v[GAP]=between(.04f,.35f);
  v[SWELLTIME]=between(.20f,.74f);v[BEATS]=between(.23f,.56f);v[SWING]=between(.02f,.45f);
  v[HUMAN]=between(.13f,.54f);v[CHANCE]=between(.60f,.97f);
  v[KICK]=between(.40f,.80f);v[RIM]=between(.13f,.53f);v[SHAKER]=between(.19f,.62f);
 }
 int arrange(Model& out,Band band){
  auto& v=out.p;
  constexpr float levels[]={.68f,.70f,.63f,.50f,1,.48f,.59f,.53f,.37f,.30f,.50f};
  constexpr int cycles[]={11,13,17,19,23,29,31,37};
  int candidates[CHANNELS]{},n=0;
  for(int c:order)if(c!=MANUAL){
   bool on=band.mask&bit(c);v[ch(c,POWER)]=on;
   bool low=c==BASSBUS||c==DRONE;
   if(on&&!low&&c!=DRUMS&&c!=EVENTBUS)candidates[n++]=c;
   float level=levels[c]*(c==band.featured?between(.99f,1.15f):between(.58f,.95f));
   if(c<4)level=blend(level,v[vol(c)],.21f);
   v[vol(c)]=level;v[ch(c,CPAN)]=.5f+random.bi()*(low?.04f:.20f);
   v[ch(c,ROUTE)]=low||c==DRUMS?between(.16f,.52f):between(.47f,.97f);
   v[ch(c,CYCLE)]=(cycles[random.pick(8)]-7)/30.f;
   v[ch(c,MOD)]=between(.15f,.88f);v[ch(c,PULSATE)]=low?between(0,.15f):between(.03f,.64f);
  }
  int filtered=candidates[random.pick(n)];
  auto color=[&](int c){
   out.recipe(c,random.pick(3));v[fx(c,BLEND)]=between(.18f,.56f);
   v[fx(c,LENGTH)]=between(.18f,.82f);v[fx(c,SCATTER)]=between(.18f,.79f);
   v[fx(c,BITS)]=(5+random.pick(6))/10.f;v[fx(c,DITHER)]=between(.03f,.37f);
   v[fx(c,CRISP)]=between(.05f,.40f);
  };
  color(filtered);
  if(n>1&&chance(.37f)){
   int j=0;while(candidates[j]!=filtered)j++;color(candidates[other(j,n)]);
  }
  return filtered;
 }
 void roots(Model& out,const Model& old,Band band,int filtered){
  // Place the main voice near centre. Jitter a staggered layout so that
  // fresh nodes are easy to pick and neighbours can grow into each other.
  constexpr Pt spots[]={{.50f,.36f},{.21f,.56f},{.80f,.58f},{.35f,.84f},
                        {.65f,.84f},{.11f,.17f},{.89f,.17f},{.36f,.09f}};
  constexpr int colors[]={TSHIM,TCHORUS,TFILTER,TTAPE};
  constexpr int motions[]={TRHYTHM,TDRIFT,TMOVE,TTENSE,TTEMPO};
  int targets[]={nodeFor(band.featured),TDELAY,colors[random.pick(4)],TGRAIN+random.pick(3),
                 motions[random.pick(5)],TSPACE,TBRIGHT,TDENSE};
  int count=5+random.pick(4);
  if(chance(.5f))std::swap(targets[1],targets[2]);
  if(chance(.5f))std::swap(targets[3],targets[4]);
  float sign=chance(.5f)?1.f:-1.f;
  out.p[RADIUS]=between(.29f,.49f);out.p[FLOW]=between(.12f,.60f);out.p[MUTATION]=between(.16f,.72f);
  Pt placed[N]{};int used=0;
  for(int i=0;i<N;i++)if(Sound::anchored(old,i)&&old.used(i))placed[used++]=old.anchor(i);
  int next=0;
  for(int i=0;i<N;i++){
   if(Sound::anchored(old,i))continue;
   bool active=used<count;out.p[slot(i,USED)]=active;
   if(!active)continue;
   int t=targets[next];Pt pos=spots[next++];
   float x=.5f+sign*(pos.x-.5f)+between(-.06f,.06f);
   float y=pos.y+between(-.07f,.07f);
   if(t==TTEMPO)x=between(.19f,.47f);
   if(t==TDENSE)x=between(.26f,.70f);
   // Search around the intended position if another root or a user anchor
   // occupies it. Keep X near its intended value for tempo and pan nodes.
   Pt ideal{dx*x,dy*y},best=ideal;float score=-1.e6f;
   for(int k=0;k<=120;k++){
    Pt q=k?Pt{dx*(.05f+.90f*((43*k)%113)/112),dy*(.07f+.86f*((73*k)%109)/108)}:ideal;
    float gap=1.e6f;
    for(int j=0;j<used;j++)gap=min(gap,(q-placed[j]).len());
    float quality=min(91.f,gap)-.08f*(q-ideal).len()-(gap<72?1000.f:0.f);
    if(quality>score){best=q;score=quality;}
    if(!k&&gap>=83)break;
   }
   placed[used++]=best;
   out.setPoint(i,best);out.assign(i,t,t>=TGRAIN&&t<=TCRISP?filtered:0);
   out.p[slot(i,ENERGY)]=between(.31f,.85f);out.p[slot(i,VELOCITY)]=between(.19f,.84f);
  }
 }
 bool generate(Model& m){
  if(m.writing)return false;
  Model out;int eco=other(m.index(ECO),COUNT_ECO);
  out.load(other(m.preset,NPRE));
  auto band=ensemble(m);
  score(out,m,eco,(band.mask&bit(DRUMS))!=0);
  int filtered=arrange(out,band);roots(out,m,band,filtered);
  if(past.size()==8)past.erase(past.begin());
  past.emplace_back(m);Sound(out).publish(m);return true;
 }
 bool back(Model& m){
  if(m.writing||past.empty())return false;
  past.back().publish(m);past.pop_back();return true;
 }
};
}
