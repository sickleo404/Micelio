#pragma once
#include <algorithm>
#include <array>
#include <memory>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <vector>
#include <string>
#include <cctype>
namespace mc {
using std::min;using std::max;using std::wstring;
constexpr float tau=6.28318530718f;
inline float unit(float x){return std::clamp(x,0.f,1.f);}
inline int step(float x,int n){return int(unit(x)*n+.5f);}
inline float blend(float a,float b,float t){return a+(b-a)*t;}
inline float ease(float x){x=unit(x);return x*x*(3-2*x);}
struct Rng {
 uint32_t a=43;
 float next(){a^=a<<13;a^=a>>17;a^=a<<5;return (a>>8)*(1.f/16777216);}
 float bi(){return next()*2-1;}
 int pick(int n){return int(next()*n);}
};
constexpr int N=10,LEGACY_DEST=10,FX=27,STRIDE=9,OLD=72,CAP=4096,FRAMES=1500,FPS=25;
constexpr float dx=530,dy=258;
enum {ROOTS,FOG,SPORES,WOODS,RATE,DRIFT,ECHO,ROOM,GAIN,KEY,SCALE,SEED,RUN,SYNC,BYPASS,NETWORK,RADIUS,XY};
enum {ENABLED,GRAINS,LENGTH,DENSITY,SCATTER,BITS,DITHER,CRISP,BLEND};
enum {GROW=OLD,MUTATION,FLOW,EXTRA,SLOTS=EXTRA+10,V25=SLOTS+N*4,ECO=V25,AMOUNT,V30,IDENTITY=V30,V31};
#include "parameters.h"
#include "field.h"
enum Habitat {FLOOR,NIGHT,CAVE,WATER,CLOUD,DECAY,GLOW,DEEP,COUNT_ECO};
constexpr const wchar_t* habitat[]={L"Forest Floor",L"Night Forest",L"Cave",L"Water",L"Spores",L"Decay",L"Bioluminescence",L"Abyss"};
constexpr const wchar_t* character[]={
 L"Warm strings and plucked wood",
 L"Paired beats and flute calls",
 L"Deep gongs and stone resonance",
 L"Sliding bass and cascading drops",
 L"Soft plucks and suspended grains",
 L"Unsteady reeds and worn tape",
 L"Glass arpeggios and bright bells",
 L"Continuous sub-bass and distant calls"};
enum {USED,TARGET,ENERGY,VELOCITY};
constexpr int xy(int i,int axis){return i<5?XY+2*i+axis:EXTRA+2*(i-5)+axis;}

constexpr int slot(int i,int f){return SLOTS+4*i+f;}
constexpr int edge(int i,int j){return (i<j?i:j)*N+(i<j?j:i);}
constexpr int NS=7,NPRE=7;
constexpr const wchar_t* presets[]={L"Moss",L"Pine Light",L"Moonlit Micelio",L"After the Rain",L"Fly Agaric",L"Quartz Caves",L"Deep Roots"};
constexpr const wchar_t* keys[]={L"C",L"C#",L"D",L"D#",L"E",L"F",L"F#",L"G",L"G#",L"A",L"A#",L"B"};
constexpr const wchar_t* scales[]={L"Minor pentatonic",L"Major pentatonic",L"Dorian",L"Hirajoshi",L"Lydian",L"Fifths",L"Natural minor"};
constexpr const wchar_t* names[]={buses[0],buses[1],buses[2],buses[3],L"Density",L"Drift",L"Echo",L"Space",L"Volume",L"Root",L"Scale",L"Seed",L"Start",L"Follow DAW",L"Bypass",L"Network",L"Radius"};
constexpr const wchar_t* fields[]={L"Filter",L"Grains",L"Duration",L"Density",L"Scatter",L"Bit",L"Dither",L"Crisp",L"Mix"};
constexpr const wchar_t* recipes[]={L"Frost",L"Fragments",L"Crystal",L"Reset voice"};
constexpr float textures[][STRIDE]={{1,.82f,.42f,.58f,.57f,.50f,.28f,.42f,.72f},{1,.96f,.085f,.24f,.84f,.20f,.57f,.58f,.86f},{1,.26f,.70f,.76f,.41f,.84f,.23f,.84f,.88f}};
constexpr int modes[NS][8]={{5,0,3,5,7,10},{5,0,2,4,7,9},{7,0,2,3,5,7,9,10},{5,0,2,3,7,8},{7,0,2,4,6,7,9,11},{2,0,7},{7,0,2,3,5,7,8,10}};
inline int degree(int s,int d){int n=modes[s][0];return 12*((d+n*16)/n-16)+modes[s][1+(d+n*16)%n];}
inline float hz(int midi){if(activeTuning)return activeTuning->frequency(midi);return 440.f*std::exp2((midi-69)/12.f);}
struct Patch {float v[9];int key,scale,seed;};
constexpr Patch bank[]={
 {{.63,.67,.67,.34,.42,.49,.38,.72,.72},2,0,2417},
 {{.45,.73,.60,.39,.39,.61,.34,.68,.72},7,1,7032},
 {{.62,.79,.43,.09,.19,.68,.52,.94,.70},0,3,502},
 {{.39,.53,.73,.70,.70,.46,.54,.67,.70},5,2,8509},
 {{.54,.48,.73,.27,.87,.94,.72,.64,.67},9,3,1731},
 {{.28,.49,.69,.03,.35,.27,.65,.97,.72},3,4,421},
 {{.89,.59,.22,.21,.17,.35,.23,.81,.70},0,5,9001}};
constexpr float layout[]={.08f,.57f,.30f,.175f,.477f,.70f,.671f,.245f,.90f,.595f,.39f,.39f,.78f,.84f,.13f,.19f,.60f,.91f,.92f,.08f};
inline float radiusPx(float v){return 80+300*v;}
inline float grainMs(float v){return 12+208*v*v;}
inline float clockRatio(float v){return .38f+2.02f*v;}
inline float gateHz(float v){return .22f+7.78f*v*v;}
inline float echoMs(float v){return 65+1100*v*v;}
constexpr auto steps=[](){
 std::array<int,NP> a{};a[KEY]=11;a[SCALE]=5;a[SEED]=9998;a[ECO]=COUNT_ECO-1;
 a[RUN]=a[SYNC]=a[BYPASS]=a[NETWORK]=a[GROW]=1;
 for(int i=0;i<CHANNELS;i++){a[ch(i,POWER)]=a[ch(i,MUTED)]=a[ch(i,SOLO)]=a[ch(i,LOOP_AUDIO)]=1;a[fx(i,ENABLED)]=1;a[fx(i,BITS)]=10;}
 for(int j=0;j<N;j++){a[slot(j,USED)]=1;a[slot(j,TARGET)]=9;a[ext(j)]=TFREEZE-10;a[labTarget(j)]=LAB_COUNT;a[fBus(j)]=CHANNELS-1;}
 for(int i=PARAM;i<V32;i++)a[i]=detail[i-PARAM].steps;
 for(int c=0;c<CHANNELS;c++){
  for(int e=0;e<LAB_COUNT;e++)a[lab(c,e)]=1;
  a[lab(c,RESONATOR,L_C)]=3;a[chain(c)]=perm[LAB_COUNT]-1;
 }
 a[BIO_CSV]=1;a[FIELD_ON]=a[FIELD_AUTO]=a[FIELD_REV]=1;a[BIO_CC]=127;a[TUNE_DIV]=48;
 for(int i=0;i<N;i++)a[fieldNode(i)]=3;
 return a;
}();
inline wstring num(int n){return std::to_wstring(n);}
inline wstring dec(float x){wchar_t s[24];swprintf(s,24,L"%.2f",double(x));return s;}
inline wstring title(int id){
 if(id>=FIELD_NODES)return L"Node "+num(id-FIELD_NODES+1)+L" sample";
 if(id>=TUNE_CENT)return wstring(L"Offset ")+keys[id-TUNE_CENT];
 if(id>=V35)return fieldNames[id-V35];
 if(id==ECO)return L"Habitat";
 if(id==AMOUNT)return L"Habitat intensity";
 if(id==IDENTITY)return L"Character";
 if(id<XY)return names[id];
 if(fxParam(id))return wstring(buses[fxChannel(id)])+L" "+fields[fxField(id)];
 if(id>=LAB_NODES)return L"Node "+num(id-LAB_NODES+1)+L" lab";
 if(id>=V32){
  int e=labEffect(id);wstring s=wstring(buses[labChannel(id)])+L" · ";
  return e==LAB_COUNT?s+L"Lab order":s+dest[TFREEZE+e]+L" "+labLabel(e,labField(id));
 }
 if(id>=PARAM)return detail[id-PARAM].label;
 if(id>=PFILTER)return L"Node "+num(id-PFILTER+1)+L" filter channel";
 if(id>=EXT)return L"Node "+num(id-EXT+1)+L" extended target";
 if(id>=VOLUMES)return wstring(buses[id-VOLUMES+4])+L" Volume";
 if(id>=MIX)return wstring(buses[(id-MIX)/CFIELDS])+L" "+mixerName[(id-MIX)%CFIELDS];
 if(id==GROW)return L"Growth";
 if(id==MUTATION)return L"Mutation";
 if(id==FLOW)return L"Growth rate";
 constexpr const wchar_t* labels[]={L"On",L"Target",L"Energy",L"Speed"};
 if(id>=SLOTS)return L"Node "+num((id-SLOTS)/4+1)+L" "+labels[(id-SLOTS)%4];
 int i=id<FX?id-XY:id-EXTRA+10;return L"Node "+num(i/2+1)+(i%2?L" Y":L" X");
}
inline wstring display(int id,float x){
 int n=step(x,steps[id]);
 if(id>=FIELD_NODES)return n?dest[TREAD+n-1]:L"Base";
 if(id>=TUNE_CENT)return dec(200*x-100)+L" ct";
 if(id==TUNE_DIV)return num(n+5)+L" EDO";
 if(id==TUNE_A)return dec(400+80*x)+L" Hz";
 if(id==BIO_CC)return L"CC "+num(n);
 if(id==BIO_GAP)return num(bioWait(x))+L" ms";
 if(id==FIELD_SPEED)return dec(fieldSpeed(x))+L"×";
 if(id==FIELD_PITCH)return dec(48*x-24)+L" st";
 if(id==FIELD_GRAIN)return num(int(fieldMs(x)+.5f))+L" ms";
 if(id>=V35)return steps[id]?(n?L"On":L"Off"):num(step(x,100))+L"%";
 if(id==ECO)return habitat[n];
 if(id==KEY)return keys[n];if(id==SCALE)return scales[n];if(id==SEED)return num(n+1);
 if(id>=SLOTS&&id<V25&&(id-SLOTS)%4==TARGET)return dest[n];
 if(id>=EXT&&id<PFILTER)return n?dest[n+9]:L"Base";
 if(id>=PFILTER&&id<PARAM)return buses[n];
 if(auto list=options(id))return list[n];
 if(id>=LAB_NODES)return n?dest[TFREEZE+n-1]:L"Base";
 if(id>=V32){
  int e=labEffect(id),f=labField(id);
  if(e==LAB_COUNT){wstring s;for(int k:decodeOrder(n))s+=num(k+1);return s;}
  if(f==L_A){float y=labUnits(e,x);return (e==WOW||e==BLUR?dec(y):num(int(y+.5f)))+labUnit(e);}
  if(e==REVERSE&&f==L_B)return num(step(x,78))+L"%";
 }
 if(id==BPM)return num(n+40);
 if(id==SEQLEN)return num(n+1);
 if(id==RANGE)return num(3+2*n)+L" deg.";
 if(id==LFOSEC||id==GAP||id==PROGTIME||id==FADE||id==SWELLTIME||id==RING||(id>=MIX&&id<VOLUMES&&(id-MIX)%CFIELDS==CYCLE))return dec(mappedSeconds(id,x))+L" s";
 if(id>=MIX&&id<VOLUMES&&(id-MIX)%CFIELDS==CPAN)return n==0&&fabsf(x-.5f)<.005f?L"Center":num(step(fabsf(x*2-1),100))+(x<.5f?L" L":L" R");
 if(id==CEILING)return dec(-12+11.7f*x)+L" dB";
 if(id==THRESH)return num(-42+step(x,36))+L" dB";
 if(fxParam(id)){
  if(fxField(id)==BITS)return num(6+n)+L" bit";
  if(fxField(id)==LENGTH)return num(int(.5f+grainMs(x)))+L" ms";
 }
 if(steps[id])return n?L"On":L"Off";
 return num(step(x,100))+L"%";
}
struct Pt {
 float x=0,y=0;
 Pt operator+(Pt b)const{return {x+b.x,y+b.y};}
 Pt operator-(Pt b)const{return {x-b.x,y-b.y};}
 Pt operator*(float f)const{return {x*f,y*f};}
 float len()const{return std::sqrt(x*x+y*y);}
 Pt perp()const{return {-y,x};}
 Pt clamp()const{return {std::clamp(x,0.f,dx),std::clamp(y,0.f,dy)};}
 uint32_t pack()const{return uint32_t(step(x/dx,65535))|(uint32_t(step(y/dy,65535))<<16);}
 static Pt unpack(uint32_t s){return {(s&65535)*dx/65535.f,(s>>16)*dy/65535.f};}
};
enum {AUTOMATIC,LOCKED,BROKEN};
#include "spatial.h"
struct Model {
 Spatial spatial;
 int soundFor(int i,Orbit o)const{
  if(o.source<CHANNELS)return o.source;
  int t=target(i),b=busFor(t);
  if(b>=0)return b;
  if(t>=TREAD)return MANUAL;
  if((t>=TGRAIN&&t<=TCRISP)||(t>=TFREEZE&&t<TREAD))return index(fBus(i));
  return i%CHANNELS;
 }
 std::atomic<bool> pedal{false},down[128]{};
 std::atomic<uint64_t> strike[2]{{0},{0}};
 std::atomic<float> keyDial[3]{{.1f},{.5f},{.85f}};
 float keyTime(int i)const{float v=keyDial[i];return i?.03f+3.88f*v*v:.004f+2*v*v;}

 std::atomic<float> p[NP]{},samples[CAP]{},pulse[N]{},level{0},lastHz{0},signal{0};
 std::atomic<unsigned> shuffle{0}; // UI publication counter, outside the saved format
 std::atomic<unsigned> labReload{0},recapture[CHANNELS]{};
 std::atomic<int> frozen[CHANNELS]{};
 std::atomic<int> loopState[CHANNELS]{};
 std::atomic<int> preset{0},touch{-1},length{0},revision{0},held{-1},reset{0};
 std::atomic<bool> running{false};
 std::atomic<uint32_t> visible[N]{},tape[FRAMES*N]{};
 std::atomic<uint32_t> moved[N]{},applied[N]{};
 std::atomic<int> policy[N*N]{},frames{0},playhead{0},recordMask{0};
 std::atomic<bool> writing{false},loop{false};
 // Published travelling impulses. One active pulse per directed path.
 std::atomic<float> travel[N*N]{},strength[N*N]{};
 std::atomic<float> erosion{0};
 SamplePtr recording,retiredClip;
 std::atomic<float> playPosition{0},liveValue{0},bioVelocity{0};
 std::atomic<int> bioNote{-1};
 std::atomic<bool> liveInput{false};
 SamplePtr clip()const{return std::atomic_load(&recording);}
 void publish(SamplePtr value){
  auto old=std::atomic_exchange(&recording,std::move(value));
  // Keep the last recording alive while the render thread swaps sources.
  std::atomic_store(&retiredClip,std::move(old));
 }
 Model(){
  for(int i=V35;i<TUNE_CENT;i++)p[i]=initialField[i-V35];
  for(int i=0;i<12;i++)p[TUNE_CENT+i]=.5f;
  load(0);defaults();p[AMOUNT]=.88f;p[IDENTITY]=1;
  for(int i=0;i<CHANNELS;i++){
   recipe(i,3);
   p[ch(i,POWER)]=i<5;p[ch(i,CPAN)]=.5f;p[ch(i,ROUTE)]=i<5?1.f:.55f;
   p[ch(i,CYCLE)]=(i%3==0?10.f:i%3==1?16.f:24.f)/30;
   p[ch(i,MOD)]=.64f;if(i>=4)p[vol(i)]=i==4?1.f:.58f;
  }
  for(int i=PARAM;i<V32;i++)p[i]=detail[i-PARAM].value;
  for(int c=0;c<CHANNELS;c++)for(int e=0;e<LAB_COUNT;e++)
   for(int f=0;f<L_FIELDS;f++)p[lab(c,e,f)]=labDefault(e,f);
 }
 void load(int i){
  const auto& b=bank[i];for(int j=0;j<=GAIN;j++)p[j]=b.v[j];
  p[KEY]=b.key/11.f;p[SCALE]=b.scale/5.f;p[MINORSCALE]=0;p[SEED]=(b.seed-1)/9998.f;preset=i;
 }
 void recipe(int c,int n){for(int j=0;j<STRIDE;j++)p[fx(c,j)]=n==3?(j?textures[0][j]:0):textures[n][j];}
 int index(int j)const{return step(p[j],steps[j]);}
 bool used(int i)const{return i>=0&&i<N&&index(slot(i,USED));}
 int count()const{int k=0;for(int i=0;i<N;i++)k+=used(i);return k;}
 int scaleId()const{return index(MINORSCALE)?6:index(SCALE);}
 int target(int i)const{int f=index(fieldNode(i));if(f)return TREAD+f-1;int l=index(labTarget(i));if(l)return TFREEZE+l-1;int e=index(ext(i));return e?e+9:index(slot(i,TARGET));}
 void assign(int i,int t,int c=0){
  if(t<=9)p[slot(i,TARGET)]=t/9.f;
  p[fieldNode(i)]=max(0,t-TREAD+1)/3.f;
  p[labTarget(i)]=(t>=TREAD?0:max(0,t-TFREEZE+1))/float(LAB_COUNT);
  p[ext(i)]=(t>=TFREEZE?0:max(0,t-9))/float(TFREEZE-10);p[fBus(i)]=c/float(CHANNELS-1);
 }
 int pad(int i)const{return 48+index(KEY)+degree(scaleId(),i);}
 Pt anchor(int i)const{return {dx*p[xy(i,0)],dy*p[xy(i,1)]};}
 Pt point(int i)const{return running&&held!=i&&moved[i]==applied[i]?Pt::unpack(visible[i]):anchor(i);}
 void setPoint(int i,Pt v){p[xy(i,0)]=unit(v.x/dx);p[xy(i,1)]=unit(v.y/dy);visible[i]=v.pack();}
 void clearTape(){writing=false;loop=false;frames=0;recordMask=0;playhead=0;}
 void defaults(){
  spatial.reset();
  clearTape();p[NETWORK]=1;p[RADIUS]=.405f;p[MUTATION]=.34f;p[FLOW]=.41f;p[GROW]=1;
  for(auto& q:policy)q=0;
  for(int i=0;i<N;i++){
   p[slot(i,USED)]=i<5;assign(i,i);
   p[slot(i,ENERGY)]=.64f;p[slot(i,VELOCITY)]=.52f;
   setPoint(i,{dx*layout[2*i],dy*layout[2*i+1]});
  }
  reset++;
 }
 void startGestures(){clearTape();p[RUN]=1;writing=true;}
 void finishGestures(){writing=false;loop=frames>1&&recordMask!=0;playhead=0;if(!loop)clearTape();}
 void remove(int i){
  p[slot(i,USED)]=0;recordMask.fetch_and(~(1<<i));
  if(!writing&&!recordMask)clearTape();
  for(int j=0;j<N;j++)policy[edge(i,j)]=0;
 }
 int add(int source,Pt v){
  for(int i=0;i<N;i++)if(!used(i)){
   assign(i,used(source)?target(source):i,used(source)?index(fBus(source)):0);
   for(int f=ENERGY;f<=VELOCITY;f++)p[slot(i,f)]=used(source)?p[slot(source,f)].load():(f==ENERGY?.64f:.52f);
   spatial.node[i]=Orbit::initial(i).pack();
   setPoint(i,v);p[slot(i,USED)]=1;return i;
  }return -1;
 }
 void trace(const float* v,int n){length=0;for(int i=0;i<n;i++)samples[i]=v[i];length=n;revision++;}
 struct State{
  uint32_t tag,patch;float data[NP];int32_t count;float values[CAP];
  int modes[N*N];int size,mask,repeat;uint32_t path[FRAMES*N];
 };
 State save()const{
  State st{};st.tag=0x3943494d;st.patch=preset;
  for(int i=0;i<NP;i++)st.data[i]=p[i];
  st.count=length;for(int i=0;i<st.count;i++)st.values[i]=samples[i];
  for(int i=0;i<N*N;i++)st.modes[i]=policy[i];
  st.size=frames;st.mask=recordMask;st.repeat=loop;
  for(int i=0;i<st.size*N;i++)st.path[i]=tape[i];
  return st;
 }
 bool restore(State& st,int bytes,bool keep=false){
  if(bytes<8||st.patch>=NPRE)return false;
  if(st.tag==0x3143494du||st.tag==0x3243494du){
   int n=st.tag==0x3143494du?15:OLD;
   if(bytes!=12+(n+CAP)*4)return false;
   int size=0;memcpy(&size,(char*)&st+8+n*4,4);
   memmove(st.values,(char*)&st+12+n*4,CAP*4);st.count=size;
   Model def;
   for(int i=n;i<NP;i++)st.data[i]=def.p[i];
   st.data[GROW]=0;st.data[AMOUNT]=0;if(n==15)st.data[NETWORK]=0;
   memset(st.modes,0,sizeof st.modes);st.size=st.repeat=st.mask=0;
  }else if(st.tag==0x3543494du||st.tag==0x3343494du||st.tag==0x3643494du||st.tag==0x3743494du||st.tag==0x3843494du){
   bool old=st.tag==0x3543494du;
   int n=old?V25:st.tag==0x3343494du?V30:st.tag==0x3643494du?int(V31):st.tag==0x3743494du?int(V32):V35;
   int extra=(NP-n)*int(sizeof(float));
   if(bytes!=sizeof(st)-extra)return false;
   char* tail=reinterpret_cast<char*>(&st.count);
   memmove(tail,tail-extra,sizeof(st)-(8+sizeof(st.data)));
   if(old){st.data[ECO]=0;st.data[AMOUNT]=0;}
   if(n<=V30)st.data[IDENTITY]=old?1:0;
   Model def;for(int i=max(int(V31),n);i<NP;i++)st.data[i]=def.p[i];
  }else if(st.tag!=0x3943494du||bytes!=sizeof st)return false;
  if(st.count<0||st.count>CAP||st.size<0||st.size>FRAMES||st.mask<0||st.mask>=(1<<N))return false;
  for(float x:st.data)if(!(x>=0&&x<=1))return false;
  for(int i=0;i<st.count;i++)if(!(st.values[i]>=0&&st.values[i]<=1))return false;
  for(int x:st.modes)if(x<0||x>2)return false;
  clearTape();preset=st.patch;
  for(int i=0;i<NP;i++)if(!keep||i<RUN||i>BYPASS)p[i]=st.data[i];
  for(int i=0;i<N*N;i++)policy[i]=st.modes[i];
  for(int i=0;i<st.size*N;i++)tape[i]=st.path[i];
  recordMask=st.mask;frames=st.size;loop=st.repeat&&st.size>1&&st.mask;
  trace(st.values,st.count);reset++;labReload++;return true;
 }
};
inline std::vector<float> readTrace(FILE* file){
 std::vector<double> raw;char buf[2048];size_t bytes=0;
 while(fgets(buf,sizeof buf,file)){
  size_t len=strlen(buf);bytes+=len;if(bytes>16777216||len>=2047)return {};
  if(bytes==len&&len>=3&&!memcmp(buf,"\xef\xbb\xbf",3))memmove(buf,buf+3,len-2);
  if(*buf=='#')continue;
  char* field=strrchr(buf,';');if(!field)field=strrchr(buf,'\t');
  if(field){field++;if(auto c=strchr(field,','))*c='.';}else if((field=strrchr(buf,',')))field++;else field=buf;
  while(*field=='"'||std::isspace((unsigned char)*field))field++;
  char* end;double v=strtod(field,&end);if(end==field||!std::isfinite(v))continue;
  while(*end=='"'||std::isspace((unsigned char)*end))end++;
  if(!*end)raw.push_back(v);
 }
 if(ferror(file)||raw.size()<4)return {};
 auto range=std::minmax_element(raw.begin(),raw.end());double lo=*range.first,span=*range.second-lo;
 if(!std::isfinite(span)||span<=0)return {};
 int n=min(int(raw.size()),CAP);std::vector<float> out(n);
 for(int j=0;j<n;j++){
  size_t a=j*raw.size()/n,b=(j+1)*raw.size()/n;double sum=0;
  for(size_t k=a;k<b;k++)sum+=(raw[k]-lo)/span;
  out[j]=float(sum/(b-a));
 }
 return out;
}
}
