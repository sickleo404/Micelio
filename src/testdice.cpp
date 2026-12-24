#include "engine.h"
#include "randomize.h"
#include <cassert>
#include <set>
using namespace mc;
static void properties(){
 Model m;PresetDice dice(32177);std::set<int> masks,areas,scales;
 m.p[NETWORK]=0;m.p[GROW]=0;m.p[GAIN]=.323f;m.p[CEILING]=.71f;m.p[SYNC]=1;m.p[RUN]=1;
 for(int k=0;k<10000;k++){
  auto last=m.save();int scale=m.scaleId(),bpm=m.index(BPM);
  assert(dice.generate(m));auto now=m.save();
  int mask=0,changes=0,filters=0;
  for(int id=0;id<NP;id++){
   float x=now.data[id];assert(x>=0&&x<=1);
   if(steps[id])assert(std::abs(x-m.index(id)/float(steps[id]))<1e-6f);
   if(Sound::reserved(id))assert(x==last.data[id]);
  }
  assert(m.count()>=5&&m.count()<=8);
  assert(last.patch!=now.patch&&scale!=m.scaleId()&&std::abs(m.index(BPM)-bpm)>=9);
  for(int id:std::array<int,4>{KEY,PROG,ECO,SEED})assert(last.data[id]!=now.data[id]);
  for(int c:order)if(c!=MANUAL){
   int id=ch(c,POWER);changes+=last.data[id]!=now.data[id];
   if(m.index(id))mask|=1<<c;
   assert(!m.index(ch(c,SOLO))&&!m.index(ch(c,MUTED)));
   if(m.index(fx(c,ENABLED))){assert(m.index(id));filters++;}
  }
  assert(changes>=2&&filters>=1&&filters<=2);
  for(int i=0;i<N;i++)if(m.used(i)){
   int t=m.target(i);if(busFor(t)>=0)assert(m.index(ch(busFor(t),POWER)));
   if(t>=TGRAIN&&t<=TCRISP)assert(m.index(fx(m.index(fBus(i)),ENABLED)));
   for(int j=0;j<i;j++)if(m.used(j))assert((m.anchor(i)-m.anchor(j)).len()>47);
  }
  masks.insert(mask);areas.insert(m.index(ECO));scales.insert(m.scaleId());
  if(k%317==0){Model loaded;assert(loaded.restore(now,sizeof now));auto again=loaded.save();assert(!memcmp(&again,&now,sizeof now));}
 }
 assert(masks.size()==12&&areas.size()==COUNT_ECO&&scales.size()==NS);
 printf("PASS 10000 consecutive rolls, %zu ensembles, %zu habitats, %zu scales, parameter bounds and round trips\n",masks.size(),areas.size(),scales.size());
}
static void history(){
 Model m;PresetDice dice(0);assert(!dice.back(m));
 FILE* f=fopen("dist/Rugiada.micelio","rb");assert(f);Model::State st{};
 int bytes=int(fread(&st,1,sizeof st,f));fclose(f);assert(m.restore(st,bytes));
 const float data[]={0,.12f,.25f,.99f,.8f};m.trace(data,5);
 auto before=m.save();m.writing=true;assert(!dice.generate(m));m.writing=false;
 std::vector<Model::State> states;
 for(int k=0;k<12;k++){
  states.push_back(m.save());assert(dice.generate(m));
  auto s=m.save();assert(s.size==before.size&&s.repeat==before.repeat&&s.mask==before.mask&&s.count==before.count);
  assert(!memcmp(s.path,before.path,sizeof s.path)&&!memcmp(s.values,before.values,sizeof s.values)&&!memcmp(s.modes,before.modes,sizeof s.modes));
  for(int i:{0,1,3,4})for(int id:{xy(i,0),xy(i,1),slot(i,TARGET),slot(i,USED),ext(i),fBus(i)})assert(s.data[id]==before.data[id]);
 }
 for(int j=11;j>=4;j--){assert(dice.back(m));auto q=m.save();assert(!memcmp(&q,&states[j],sizeof q));}
 assert(!dice.back(m));dice.generate(m);m.p[GAIN]=.05f;m.p[RUN]=1;assert(dice.back(m)&&m.p[GAIN]==.05f&&m.index(RUN));
 puts("PASS eight undos, manual links, gesture recording, CSV, transport and gain");
}
static void render(int sr,bool demo){
 Model m;Engine engine(m);engine.prepare(sr);PresetDice dice(32177);
 FILE* out=demo?fopen("build/casuale.raw","wb"):nullptr;if(demo)assert(out);
 float l[960],r[960],stereo[1920],peak=0,jump=0,previous[2]{};
 for(int n=0;n<(demo?4:48);n++){
  int old=m.index(SEED);assert(dice.generate(m)&&m.index(SEED)!=old);
  if(demo){
   printf("Scene %d eco %d seed %d bpm %d\n",n+1,m.index(ECO),m.index(SEED)+1,m.index(BPM)+40);
   auto state=m.save();std::string path="build/Casuale-"+std::to_string(n+1)+".micelio";
   auto f=fopen(path.c_str(),"wb");assert(f&&fwrite(&state,sizeof state,1,f)==1);fclose(f);
  }
  int blocks=demo?1200:(n<16?4:19);double sq=0;
  for(int j=0;j<blocks;j++){
   int block=sr/100;engine.process(l,r,block,true);
   for(int k=0;k<block;k++)for(int s=0;s<2;s++){
    float a=s?r[k]:l[k];assert(std::isfinite(a)&&fabsf(a)<.966f);
    peak=max(peak,fabsf(a));jump=max(jump,fabsf(a-previous[s]));previous[s]=a;
    stereo[k*2+s]=a;sq+=a*a;
   }
   if(out)assert(fwrite(stereo,2*sizeof(float),block,out)==size_t(block));
  }
  if(demo){double rms=sqrt(sq/(2*blocks*sr/100));assert(rms>.003);printf("  %.2f dBFS RMS\n",20*log10(rms));}
 }
 if(out)fclose(out);
 printf("PASS live rolls %d Hz, peak %.4f, max step %.4f\n",sr,peak,jump);assert(peak>.03f&&jump<.25f);
}
int main(int argc,char** argv){
 setbuf(stdout,nullptr);
 if(argc==2&&!strcmp(argv[1],"demo")){render(48000,true);return 0;}
 properties();history();for(int sr:{44100,48000,96000})render(sr,false);
}
