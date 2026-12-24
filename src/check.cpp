#include "engine.h"
#include <cassert>
using namespace mc;
static void checkNetwork(){
 Model m;Network n;
 m.p[GROW]=0;m.p[RADIUS]=.10f;
 for(int i=2;i<5;i++)m.remove(i);
 m.setPoint(0,{23,70});m.setPoint(1,{420,70});
 auto run=[&](int steps){for(int i=0;i<steps;i++)n.topology(m,.005f,true);};
 run(150);int k=edge(0,1);assert(!n.connection[k]);
 m.setPoint(1,{90,70});run(30);assert(n.connection[k]>0&&n.connection[k]<.5f);
 run(120);assert(n.connection[k]==1);
 m.p[slot(0,ENERGY)]=.36f;m.p[slot(0,VELOCITY)]=0;n.fire(m,0);run(20);
 float a=m.travel[1],b=m.strength[1];assert(a>0&&b>0);
 m.policy[k]=BROKEN;run(150);assert(!m.strength[1]&&!n.connection[k]);
 m.policy[k]=LOCKED;m.setPoint(1,{420,70});run(150);assert(n.connection[k]==1);
 m.p[slot(0,ENERGY)]=.81f;m.p[slot(0,VELOCITY)]=1;n.fire(m,0);run(20);
 assert(m.travel[1]>a&&m.strength[1]>b);run(200);assert(n.cells[1].charge>.4f);
 m.policy[k]=AUTOMATIC;run(150);assert(n.connection[k]==0);
 m.p[GROW]=1;m.p[MUTATION]=0;m.p[FLOW]=1;run(1600);assert(n.connection[k]==1);
 for(int i=2;i<N;i++){assert(m.add(1,{float(40*i),90})==i);assert(m.target(i)==1);}
 assert(m.add(1,{})==-1&&m.count()==N);
 m.remove(3);assert(m.count()==N-1&&m.add(-1,{20,20})==3&&m.target(3)==3);
 m.startGestures();run(10);m.finishGestures();assert(!m.loop&&!m.frames);
 m.p[GROW]=0;m.startGestures();m.held=1;
 for(int i=0;i<100;i++){m.setPoint(1,{80.f+3*i,52});run(4);}
 m.held=-1;m.finishGestures();assert(m.loop&&m.recordMask==2&&abs(int(m.frames)-50)<=1);
 m.policy[k]=LOCKED;auto state=m.save();m.defaults();assert(m.restore(state,sizeof state)&&m.loop&&m.policy[k]==LOCKED);
 run(30);float x=n.motion.pos[1].x;run(200);assert(n.motion.pos[1].x>x+80);
 run(200);assert(fabs(n.motion.pos[1].x-x)<18);
 m.startGestures();m.held=4;run(12100);assert(m.frames==FRAMES&&m.loop&&!m.writing);m.remove(4);assert(!m.frames&&!m.loop);
 state.size=FRAMES+1;assert(!m.restore(state,sizeof state));
 puts("OK proximity, gradual growth, pin, disconnect, pulse velocity and energy, ten nodes, gestures, loop, 60s cap, save/restore");
}
static void legacy(){
 Model m;
 for(int n:{15,72}){
  Model::State d{};d.tag=n==15?0x3143494du:0x3243494du;d.patch=2;
  for(int i=0;i<n;i++)d.data[i]=.25f;
  char* base=(char*)&d+8+n*4;int length=4;memcpy(base,&length,4);
  float values[]={.7f,.5f,.2f,.8f};memcpy(base+4,values,16);
  assert(m.restore(d,12+4*(n+CAP))&&m.p[ROOM]==.25f&&m.samples[3]==.8f&&m.length==4);
  assert(m.p[NETWORK]==(n==15?0:.25f)&&!m.index(GROW)&&m.count()==5);
 }
 puts("OK simulated legacy states (15/72 parameters)");
}
static void audio(){
 for(int sr:{44100,48000,96000}){
  Model m;Engine e(m);e.prepare(sr);
  float l[512],r[512],peak=0,jump=0,last=0;
  double sq=0;
  for(int i=0;i<sr*10/512;i++){
   if(i%20==0)m.setPoint(3,{float((i*71)%530),float((i*37)%258)});
   if(i==sr*5/512){for(int c=0;c<5;c++)m.recipe(c,1);m.p[FLOW]=1;m.p[MUTATION]=1;}
   e.process(l,r,512,true);
   for(int j=0;j<512;j++){
    assert(fabs(l[j])<=.9651&&fabs(r[j])<=.9651);peak=max(peak,fabsf(l[j]));
    sq+=l[j]*l[j];jump=max(jump,fabsf(l[j]-last));last=l[j];
   }
  }
  printf("OK %d Hz stress peak %.4f rms %.4f max delta %.4f\n",sr,peak,sqrt(sq/(10*sr)),jump);
  assert(peak>.02f&&jump<.35f);
 }
 Model a,b;Engine e1(a),e2(b);b.recipe(4,1);e1.prepare(48000);e2.prepare(48000);
 float l[512],r[512],v[512],w[512];double diff=0;
 for(int i=0;i<400;i++){
  if(i==200){e1.midi(70,.95f);e2.midi(70,.95f);}
  e1.process(l,r,512,true);e2.process(v,w,512,true);
  for(int j=0;j<512;j++){if(i<200)assert(l[j]==v[j]&&r[j]==w[j]);else diff+=fabs(l[j]-v[j]);}
 }
 assert(diff>1);puts("OK independent per-instrument filter");
}
static void scene(const char* path){
 Model m;m.load(1);
 m.p[RADIUS]=.31f;m.p[FLOW]=.25f;m.p[MUTATION]=.46f;
 m.p[slot(3,VELOCITY)]=.88f;m.p[slot(3,ENERGY)]=.76f;
 m.recipe(2,0);m.p[fx(2,BLEND)]=.48f;
 m.policy[edge(0,3)]=LOCKED;m.policy[edge(1,4)]=BROKEN;
 m.add(-1,{391,206});m.assign(5,6);
 m.recordMask=1<<3;m.frames=FPS*16;m.loop=true;
 for(int f=0;f<m.frames;f++){
  float t=tau*f/float(m.frames);
  for(int j=0;j<N;j++)m.tape[f*N+j]=(j==3?Pt{265+195*cosf(t),130+98*sinf(2*t)}:m.anchor(j)).pack();
 }
 m.setPoint(3,Pt::unpack(m.tape[3]));auto v=m.save();
 FILE* file=fopen(path,"wb");assert(file&&fwrite(&v,sizeof v,1,file)==1);fclose(file);
 Model loaded;assert(loaded.restore(v,sizeof v)&&loaded.loop&&loaded.count()==6);
}
int main(int argc,char** argv){checkNetwork();legacy();audio();if(argc>1)scene(argv[1]);}
