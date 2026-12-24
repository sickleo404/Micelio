#include "engine.h"
#include <cassert>
#include <array>
using namespace mc;
static void checkOld(){
 Model m;Model::State st{};FILE* f=fopen("dist/Rugiada.micelio","rb");assert(f);
 int bytes=int(fread(&st,1,sizeof st,f));fclose(f);
 assert(bytes==77308&&st.tag==0x3543494du&&m.restore(st,bytes));
 assert(m.count()==6&&m.p[AMOUNT]==0&&m.p[ECO]==0&&m.frames==400&&m.recordMask==8&&m.loop);
 assert(m.policy[edge(0,3)]==LOCKED&&m.policy[edge(1,4)]==BROKEN&&m.index(fx(2,ENABLED)));
 assert(m.tape[3]!=m.tape[3+100*N]);
 m.p[ECO]=float(GLOW)/7;m.p[AMOUNT]=.67f;
 Model b;auto v=m.save();assert(b.restore(v,sizeof v));
 assert(b.count()==6&&b.loop&&b.index(ECO)==GLOW&&b.p[AMOUNT]==.67f);
 for(int j=0;j<m.frames*N;j++)assert(b.tape[j]==m.tape[j]);
 assert(b.p[IDENTITY]==1&&!b.restore(v,sizeof v-1));
 // 3.0 ended the parameter vector immediately after the environment amount.
 v.tag=0x3343494d;auto* raw=reinterpret_cast<unsigned char*>(&v);
 memmove(raw+8+4*V30,raw+8+4*NP,sizeof v-(8+4*NP));
 assert(b.restore(v,sizeof v-4*(NP-V30))&&b.p[IDENTITY]==0&&b.p[AMOUNT]==.67f&&b.index(ECO)==GLOW);
 assert(b.policy[edge(0,3)]==LOCKED&&b.count()==6&&b.loop&&b.recordMask==8);
 for(int j=0;j<m.frames*N;j++)assert(b.tape[j]==m.tape[j]);
 puts("PASS 2.5/3.0 scenes, loop, connections, filters, 3.2 roundtrip, truncated data");
}
static void transitions(){
 Model m;Engine e(m);e.prepare(48000);
 float l[480],r[480],prev=0,jump=0;
 for(int n=0;n<2000;n++){
  m.p[ECO]=float((n/5)%8)/7.f;m.p[AMOUNT]=n%15?.94f:.07f;
  m.p[IDENTITY]=(n/55)%2?0.f:1.f;
  e.process(l,r,480,true);
  for(auto a:l){jump=std::max(jump,fabsf(a-prev));prev=a;assert(std::isfinite(a));}
 }
 assert(jump<.29f);printf("PASS rapid changes, largest sample delta %.5f\n",jump);
}
int main(int argc,char** argv){
 checkOld();transitions();
 std::array<std::vector<float>,8> early;
 for(int j=0;j<COUNT_ECO;j++){
  Model m;Engine e(m);
  m.p[ECO]=j/7.f;m.p[AMOUNT]=.88f;assert(m.index(ECO)==j&&m.p[IDENTITY]==1);
  if(argc>2&&!strcmp(argv[2],"classic"))m.p[IDENTITY]=0;
  assert(display(ECO,m.p[ECO])==habitat[j]&&display(AMOUNT,m.p[AMOUNT])==L"88%");
  e.prepare(48000);
  char name[256];FILE* out=nullptr;
  if(argc>1){
   snprintf(name,sizeof name,"%s/Eco%d.raw",argv[1],j);
   out=fopen(name,"wb");assert(out);
  }
  int seconds=j==DECAY?72:16;
  float l[480],r[480],pairs[960],peak=0,jump=0,prev=0;double sum=0;
  for(int n=0;n<seconds*100;n++){
   e.process(l,r,480,true);
   for(int k=0;k<480;k++){
    pairs[k*2]=l[k];pairs[k*2+1]=r[k];
    if(n<500&&k%24==0)early[j].push_back(l[k]);
    peak=max(peak,max(fabsf(l[k]),fabsf(r[k])));jump=max(jump,fabsf(l[k]-prev));prev=l[k];
    sum+=double(l[k])*l[k]+double(r[k])*r[k];
   }
   if(out)assert(fwrite(pairs,4,960,out)==960);
   if(j==DECAY&&n==3000)assert(m.erosion>.43f&&m.erosion<.49f);
  }
  if(out)fclose(out);
  assert((j==DECAY?m.erosion>.99f:m.erosion==0));
  double rms=std::sqrt(sum/(seconds*96000));assert(rms>.003&&rms<.4&&peak<.97&&jump<.3);
  printf("Env %d, %d s. RMS %5.2f dBFS, peak %.3f, largest step %.4f\n",j,seconds,20*log10(rms),peak,jump);fflush(stdout);
  for(int i=0;i<j;i++){
   double diff=0;for(size_t k=0;k<early[i].size();k++)diff+=fabs(early[i][k]-early[j][k]);
   assert(diff/early[i].size()>.004);
  }
 }
 puts("PASS distinct stereo renders for all 8 habitats and decay over 65 seconds");
}
