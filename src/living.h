#pragma once
#include "model.h"
namespace mc {
inline bool linked(int mode,float distance,float radius){
 return mode==LOCKED||(mode==AUTOMATIC&&distance<radius);
}
struct Motion {
 Pt pos[N]{},velocity[N]{},heading[N]{},last[N]{};
 bool present[N]{};
 float elapsed=0,frame=0,wander=0;
 int revision=-1;
 bool recording=false,playing=false;
 Rng rng{317};
 void update(Model& m,float dt,bool run){
  bool reset=m.reset!=revision;
  if(reset){revision=m.reset;wander=0;elapsed=0;frame=0;rng.a=87913u+m.index(SEED);}
  bool rec=m.writing;
  if(rec&&!recording)elapsed=0;
  recording=rec;
  int size=m.frames,mask=m.recordMask,hold=m.held;
  bool replay=m.loop&&size>1&&!rec;
  if(!playing||!replay||frame>=size)frame=0;
  playing=replay;
  float mut=m.p[MUTATION],pace=m.p[FLOW];
  bool grow=run&&m.index(GROW)&&m.index(NETWORK);
  wander-=dt;
  if(wander<=0){
   wander=1.15f+2.6f*(1-mut);
   for(auto& d:heading){float angle=rng.next()*tau;d={cosf(angle),sinf(angle)};}
  }
  uint32_t version[N];
  for(int i=0;i<N;i++){
   version[i]=m.moved[i];
   bool exists=m.used(i);Pt base=m.anchor(i);
   if(reset||!present[i]||!exists||!run||i==hold||version[i]!=m.applied[i]||(base-last[i]).len()>.001f){
    pos[i]=base;velocity[i]={};
   }
   last[i]=base;present[i]=exists;
  }
  if(rec&&hold>=0&&hold<N)m.recordMask.fetch_or(1<<hold);
  for(int i=0;i<N;i++)if(present[i]){
   bool tracked=replay&&(mask&(1<<i));
   if(i==hold||!run)continue;
   if(tracked){
    auto read=[&](int f){return Pt::unpack(m.tape[f*N+i]);};
    int a=int(frame);float t=frame-a;
    Pt q=read(a)*(1-t)+read((a+1)%size)*t;
    // Gentle seam at the end of each cycle.
    float seam=min(8.f,float(size)*.20f);
    if(frame>size-seam){float w=ease((frame-size+seam)/seam);q=read(a)*(1-w)+read(0)*w;}
    pos[i]=pos[i]+(q-pos[i])*min(1.f,dt*29);velocity[i]={};continue;
   }
   if(!grow){velocity[i]={};continue;}
   Pt repel{},seek{};float nearest=1000;
   for(int j=0;j<N;j++)if(j!=i&&present[j]){
    Pt r=pos[j]-pos[i];float l=max(.01f,r.len());
    if(l<92)repel=repel-r*((92-l)*.048f/l);
    int mode=m.policy[edge(i,j)];
    if(mode!=BROKEN&&l>radiusPx(m.p[RADIUS])*.76f&&l<nearest){
     nearest=l;seek=r*(1.f/l);
    }
   }
   Pt v=pos[i];
   Pt border={unit((43-v.x)/43)-unit((43-dx+v.x)/43),unit((39-v.y)/39)-unit((39-dy+v.y)/39)};
   Pt desire=seek*(.95f-.34f*mut)+repel+heading[i]*(mut*2.35f)+border*2.1f;
   desire=desire*(1/max(1.f,desire.len()));
   velocity[i]=velocity[i]+(desire*(5+pace*39)-velocity[i])*min(1.f,dt*(.95f+1.6f*mut));
   pos[i]=(v+velocity[i]*dt).clamp();
  }
  for(int i=0;i<N;i++){m.visible[i]=pos[i].pack();m.applied[i]=version[i];}
  if(!run)return;
  if(rec){
   elapsed-=dt;
   if(elapsed<=0){
    int f=m.frames;if(f>=0&&f<FRAMES&&m.writing){
     for(int i=0;i<N;i++)m.tape[f*N+i]=pos[i].pack();
     if(m.writing){m.frames=f+1;m.playhead=f;}
    }
    elapsed+=1.f/FPS;if(m.frames>=FRAMES)m.finishGestures();
   }
  }else if(replay){frame+=dt*FPS;if(frame>=size)frame-=size;m.playhead=int(frame);}
 }
};
struct Packet {float t=0,step=0,power=0;};
struct Cell {float charge=0,rest=0,fire=0;int index=0,notes[4]{};};
struct Network {
 Motion motion;
 Cell cells[N]{};
 Packet packet[N*N]{};
 float connection[N*N]{},near[N]{};
 float x[DEST]{},y[DEST]{},push[DEST]{},weight[DEST]{};
 bool active[N]{};
 float distance(int i,int j)const{return (motion.pos[i]-motion.pos[j]).len();}
 void topology(Model& m,float dt,bool run){
  motion.update(m,dt,run);
  for(int k=0;k<DEST;k++){x[k]=y[k]=push[k]=weight[k]=0;}
  float radius=radiusPx(m.p[RADIUS]);
  for(int i=0;i<N;i++){active[i]=m.used(i);near[i]=0;}
  for(int i=0;i<N;i++)for(int j=0;j<i;j++){
   int e=edge(i,j),mode=m.policy[e];float len=distance(i,j);
   bool on=active[i]&&active[j]&&linked(mode,len,radius)&&m.index(NETWORK);
   float& c=connection[e];c=unit(c+dt*(on?1.55f:-2.05f));
   float power=ease(c)*(mode==LOCKED?.88f:.22f+.78f*unit(1-len/radius));
   if(on){near[i]+=power*.15f;near[j]+=power*.15f;}
   for(int k:{i*N+j,j*N+i}){
    auto& p=packet[k];
    if(!on||!run){if(p.power){p={};m.strength[k]=0;}continue;}
    if(p.power<=0)continue;
    p.t+=p.step*dt;
    if(p.t>=1){
     auto& peer=cells[k%N];
     peer.charge=min(.995f,peer.charge+p.power*.69f);
     peer.fire=max(peer.fire,.6f*p.power);p={};m.strength[k]=0;
    }else{m.travel[k]=p.t;m.strength[k]=p.power;}
   }
  }
  for(int i=0;i<N;i++){
   auto& c=cells[i];c.fire*=max(0.f,1-2.4f*dt);m.pulse[i]=active[i]?c.fire:0;
   if(!active[i])continue;
   int t=m.target(i);float w=.25f+.75f*m.p[slot(i,ENERGY)];
   weight[t]+=w;x[t]+=motion.pos[i].x/dx*w;y[t]+=motion.pos[i].y/dy*w;
   push[t]+=w*(near[i]+c.fire*.75f);
  }
  for(int k=0;k<DEST;k++)if(weight[k]>0){x[k]/=weight[k];y[k]/=weight[k];push[k]=unit(push[k]/weight[k]);}
 }
 void fire(Model& m,int i){
  auto& c=cells[i];c.fire=1;m.pulse[i]=1;
  if(!m.index(NETWORK))return;
  float energy=m.p[slot(i,ENERGY)],speed=m.p[slot(i,VELOCITY)];
  for(int j=0;j<N;j++)if(j!=i&&active[j]){
   int e=edge(i,j);float len=distance(i,j),radius=radiusPx(m.p[RADIUS]);int mode=m.policy[e];
   if(!linked(mode,len,radius)||connection[e]<.75f)continue;
   auto& p=packet[i*N+j];if(p.power)continue;
   p={0,(58.f+455*speed)/(len+60.f),energy*(mode==LOCKED?1.f:.46f+.54f*unit(1-len/radius))};
  }
 }
};
}
