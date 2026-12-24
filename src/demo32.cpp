#include "engine.h"
#include "showcase.h"
#include <cassert>
#include <chrono>
using namespace mc;
int main(){
 for(int i=0;i<2;i++){
  Model m;showcase(m,i);auto st=m.save();auto path=i?"dist/Marea.micelio":"dist/Licheni.micelio";
  FILE* f=fopen(path,"wb");assert(f&&fwrite(&st,sizeof st,1,f)==1);fclose(f);
  Model replay;f=fopen(path,"rb");assert(f&&fread(&st,sizeof st,1,f)==1&&replay.restore(st,sizeof st));fclose(f);
  Engine e(replay);e.prepare(48000);
  FILE* out=fopen(i?"build/Marea.raw":"build/Licheni.raw","wb");assert(out);
  const int blocks=3600;float l[480],r[480],stereo[960],peak=0,jump=0,last=0;
  double rms=0;auto begin=std::chrono::steady_clock::now();
  for(int j=0;j<blocks;j++){
   e.process(l,r,480,true);
   for(int k=0;k<480;k++){
    stereo[k*2]=l[k];stereo[k*2+1]=r[k];
    rms+=l[k]*l[k]+r[k]*r[k];jump=max(jump,fabsf(l[k]-last));last=l[k];
    peak=max(peak,max(fabsf(l[k]),fabsf(r[k])));
   }
   assert(fwrite(stereo,sizeof stereo,1,out)==1);
  }
  fclose(out);double duration=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
  printf("%s peak %.4f, max step %.5f, RMS %.2f dBFS, %.1fx realtime\n",path,peak,jump,10*log10(rms/(blocks*960)),36/duration);
 }
}
