// Build twice, with the original 3.1 headers first and then with 3.2.
// Supply the same output directory to both executables.
#include <src/engine.h>
#include <cassert>
using namespace mc;
int main(int argc,char** argv){
 assert(argc>=2);
 const std::string base=std::string(argv[1])+"/";
 int duration=argc>2?atoi(argv[2]):4;assert(duration>=1);
 constexpr int block=480;
 for(int patch=0;patch<NPRE;patch++)for(int habitat=0;habitat<COUNT_ECO;habitat++){
  Model m;
  auto path=base+std::to_string(patch)+"-"+std::to_string(habitat);
#ifdef MAKE_REFERENCE
  m.load(patch);m.p[ECO]=habitat/7.f;m.policy[edge(2,4)]=LOCKED;m.recipe(4,1);m.recipe(2,2);
  auto state=m.save();
  FILE* f=fopen((path+".micelio").c_str(),"wb");assert(f&&fwrite(&state,sizeof state,1,f)==1);fclose(f);
  f=fopen((path+".pcm").c_str(),"wb");
#else
  Model::State state{};
  FILE* f=fopen((path+".micelio").c_str(),"rb");assert(f);
  int bytes=int(fread(&state,1,sizeof state,f));fclose(f);
  assert(m.restore(state,bytes)&&m.preset==patch&&m.index(ECO)==habitat);
  assert(m.index(fx(4,ENABLED))&&m.policy[edge(2,4)]==LOCKED);
  f=fopen((path+".pcm").c_str(),"rb");
#endif
  assert(f);Engine engine(m);engine.prepare(48000);
  for(int j=0;j<100*duration;j++){
   float stereo[2*block];
   if(j==12)engine.midi(60,.85f);
   engine.process(stereo,stereo+block,block,true);
#ifdef MAKE_REFERENCE
   assert(fwrite(stereo,sizeof stereo,1,f)==1);
#else
   float reference[2*block];assert(fread(reference,sizeof reference,1,f)==1);
   if(memcmp(reference,stereo,sizeof stereo)){
    fprintf(stderr,"Mismatch in preset %d habitat %d, block %d\n",patch,habitat,j);return 1;
   }
#endif
  }
  fclose(f);
 }
 printf("PASS %d scenes, %d s of stereo per scene\n",NPRE*COUNT_ECO,duration);
}
