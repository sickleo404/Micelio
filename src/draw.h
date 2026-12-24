#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include "engine.h"
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <commdlg.h>
#include <gdiplus.h>
#include <memory>
namespace mc {
using namespace Gdiplus;
constexpr int W=1160,H=710;
inline HINSTANCE module;
constexpr DWORD mint=0xff9aebc4,gold=0xffffc38e,light=0xffe6f4eb,muted=0xffa4bbb5,panel=0xff132323,edgeCol=0xff2b423f,bg=0xff0a1617,pale=0xff223a36,rose=0xffff9e91;
constexpr DWORD colors[]={0xfff6c586,0xffa4efbc,0xff75e4c8,0xffffac7b,0xff9ecdfa,0xffdfd398,0xffb3bcf6,0xff83e4dd,0xffb6d993,0xffefacbe};
inline DWORD alpha(DWORD color,int val){return (color&0xffffff)|(DWORD(std::clamp(val,0,255))<<24);}
struct Fonts {
 FontFamily ui{L"Segoe UI"},serif{L"Georgia"},backup{L"DejaVu Sans"},other{L"DejaVu Serif"};
 Font* cache[3][44]{};
 Font* get(int style,int size){
  auto& font=cache[style][size];
  if(!font){
   auto* family=style==2?&serif:&ui;
   if(family->GetLastStatus()!=Ok||!family->IsAvailable())family=style==2?&other:&backup;
   font=new Font(family,float(size),style==1?FontStyleBold:FontStyleRegular,UnitPixel);
  }
  return font;
 }
 ~Fonts(){for(auto& style:cache)for(auto f:style)delete f;}
};
#include "gardenpixels.h"
struct Painter {
 Graphics& g;Fonts* fonts;GardenPixels* fast=nullptr;
 void box(float x,float y,float w,float h,float r,DWORD fill,DWORD border=0){
  GraphicsPath p;float d=2*r;
  p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
  SolidBrush br(fill);g.FillPath(&br,&p);if(border){Pen pn(border);g.DrawPath(&pn,&p);}
 }
 void dot(float x,float y,float r,DWORD col){
  if(fast){fast->disk(x,y,r,col);return;}
  SolidBrush br(col);g.FillEllipse(&br,x-r,y-r,2*r,2*r);
 }
 void line(float x,float y,float a,float b,DWORD col,float width=1){
  if(fast){fast->segment({x,y},{a,b},width,col);return;}
  Pen p(col,width);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawLine(&p,x,y,a,b);
 }
 void text(const wstring& str,float x,float y,int size,DWORD color,int align=0,int style=0){
  SolidBrush br(color);StringFormat fmt;fmt.SetAlignment(StringAlignment(align));fmt.SetLineAlignment(StringAlignmentCenter);
  g.DrawString(str.c_str(),-1,fonts->get(style,size),PointF(x,y),&fmt,&br);
 }
 void down(float x,float y){
  line(x-4,y-2,x,y+2,muted,1.5);line(x,y+2,x+4,y-2,muted,1.5);
 }
 // Faces are decorative. Input geometry stays in UI.
 void face(float x,float y,float w,float h,float r,DWORD top,DWORD bottom,DWORD rim){
  GraphicsPath path;float d=2*r;
  path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
  path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);path.CloseFigure();
  LinearGradientBrush wash(PointF(x,y-1),PointF(x,y+h+1),Color(top),Color(bottom));
  g.FillPath(&wash,&path);Pen outline(rim);g.DrawPath(&outline,&path);
  line(x+r,y+1,x+w-r,y+1,0x14e4fff3);
 }
 void casing(int x,int y,int w,int h,int strip=0){
  box(x-1,y+3,w+2,h,13,0x90000504);
  face(x,y,w,h,12,0xff223531,0xff14201f,0xff4a635c);
  if(strip){
   face(x+1,y+1,w-2,strip-1,11,0xff344b44,0xff243934,0x20d3fff2);
   line(x+1,y+strip,x+w-1,y+strip,0xff526960);
  }
  if(h<80)return;
  for(int side:{x+13,x+w-13}){
   dot(side,y+h-9,3,0xff0a1312);dot(side,y+h-9,2,0xffa99977);
   line(side-1,y+h-8,side+1,y+h-10,0xff3d382f);
  }
 }
 void dial(float x,float y,float v,DWORD c){
  float a=2.27f+v*4.885f;
  for(int i=0;i<=10;i++){
   float b=2.27f+i*.4885f,dx=cosf(b),dy=sinf(b);
   line(x+dx*17,y+dy*17,x+dx*19,y+dy*19,i<=v*10?alpha(c,175):0xff60736e);
  }
  dot(x,y+1,15,0xff080f0e);
  auto arc=[&](DWORD ink,float w,float amt){
   if(amt<=0)return;
   Pen pen(ink,w);pen.SetStartCap(LineCapRound);pen.SetEndCap(LineCapRound);
   g.DrawArc(&pen,x-15,y-15,30.f,30.f,130.f,280.f*amt);
  };
  arc(0xff49605b,2,1);arc(alpha(c,36),6,v);arc(c,2,v);
  LinearGradientBrush cap(PointF(x-5,y-11),PointF(x+5,y+11),Color(0xff61706a),Color(0xff202827));
  g.FillEllipse(&cap,x-11,y-11,22.f,22.f);ring({x,y},11,0xff52605a);
  line(x+cosf(a)*4,y+sinf(a)*4,x+cosf(a)*10,y+sinf(a)*10,c,2);
 }
 void button(int x,int y,int w,int h,const wstring& str,int state=0,int size=13){
  if(y==20&&x==994)w-=12; // inset transport face within header
  bool selected=state==2,off=state==4;
  DWORD ink=state==1?0xff10241e:selected?0xffbffff2:state==3?rose:off?0xff82968d:0xffe6ece5;
  box(x,y+2,w,h,6,0x99091211);
  if(state==1)face(x,y,w,h,6,0xffb6efda,0xff72b5a7,0xffc7fae6);
  else if(selected)face(x,y,w,h,6,0xff3c6057,0xff24443f,0xff65978a);
  else face(x,y,w,h,6,off?0xff21302d:0xff30433f,0xff192725,off?0xff354740:0xff4a605b);
  if(selected&&h==36&&y==93)line(x+9,y+h-1,x+w-9,y+h-1,0xffa5f8e6,2);
  text(str,x+w*.5f,y+h*.5f,size,ink,1,state==1||selected||size>=16);
 }
 void halo(Pt a,float r,DWORD col,float opacity){
  for(int i=8;i>0;i--)dot(a.x,a.y,r*i/8.f,alpha(col,int((10-i)*opacity/40)));
 }
 void ring(Pt a,float r,DWORD col,float width=1,bool dashed=false){
  Pen pen(col,width);if(dashed)pen.SetDashStyle(DashStyleDash);g.DrawEllipse(&pen,a.x-r,a.y-r,2*r,2*r);
 }
};
#include "landscape.h"
struct Garden {
 static constexpr Pt origin={79,174};
 Pt q[N]{};
 struct Caption {float x=0,y=0,w=0;};
 Caption labelAt[N]{};
 float present[N]{},branch[N*N]{},time=0;
 int count=0;
 bool started=false;
 static Pt pt(Model& m,int i){return origin+m.point(i);}
 // One parametric centreline shared by the root tips and travelling pulses.
 Pt spine(int i,int j,float t,float offset=0)const{
  Pt d=q[j]-q[i];float l=d.len();
  float v=(3*i+7*j)*.83f;
  float wave=(sinf(t*tau+v+.40f*sinf(.61f*time+v))*.134f+sinf(t*tau*2+v+time*.53f)*.035f);
  float curve=sinf(t*tau*.5f)*(wave*min(214.f,l)+offset);
  return q[i]+d*t+d.perp()*(curve/max(l,1.f));
 }
 void update(Model& m,float dt){
  time+=dt;count=0;
  for(int i=0;i<N;i++){
   bool exists=m.used(i);Pt v=pt(m,i);
   if(exists){
    if(!started||present[i]<=0||m.held==i)q[i]=v;
    else q[i]=q[i]+(v-q[i])*(1.f-expf(-dt*38));
   }
   present[i]=unit(present[i]+dt*(exists?3.5f:-4.f));
  }
  for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){
   int k=edge(i,j);bool on=m.used(i)&&m.used(j)&&linked(m.policy[k],(q[i]-q[j]).len(),radiusPx(m.p[RADIUS]));
   if(on)count++;
   float seconds=.37f+.48f*unit((q[i]-q[j]).len()/340);
   branch[k]=unit(branch[k]+dt*(on?1/seconds:-2.1f));
  }
  started=true;
 }
 // Tapered vector ribbons. Draw each half from its node up to the moving tip.
 void root(Painter& p,int i,int j,int side,float growth,DWORD color,bool fixed,bool busy){
  int points=busy?10:17;float end=.502f*ease(growth);
  if(end<.006f)return;
  PointF outline[40],spinePts[20],thin[20];
  Pt endPt{};
  for(int k=0;k<=points;k++){
   float u=k/float(points),t=u*end;if(side)t=1-t;
   auto a=spine(i,j,t);auto direction=spine(i,j,min(1.f,t+.01f))-spine(i,j,max(0.f,t-.01f));
   Pt normal=direction.perp()*(1/max(.01f,direction.len()));
   float w=(fixed?5.5f:4.7f)*(1-u)*(1-u)+.28f+1.38f*ease((growth-.75f)*4);
   float strand=sin(t*16+i+j+time*.7f)*3.2f+sinf(t*9+j)*3.7f;
   Pt l=a+normal*w,r=a-normal*w,f=a+normal*(strand*sin(u*3.14f)*1.75f);
   outline[k]={l.x,l.y};outline[2*points+1-k]={r.x,r.y};spinePts[k]={a.x,a.y};thin[k]={f.x,f.y};endPt=a;
  }
  Pen outer(alpha(color,22),busy?7.f:12.f);p.g.DrawLines(&outer,spinePts,points+1);
  SolidBrush br(alpha(color,busy?88:132));p.g.FillPolygon(&br,outline,points*2+2);
  Pen stem(alpha(color,busy?150:230),1.45f);p.g.DrawCurve(&stem,spinePts,points+1);
  if(!busy){Pen thread(alpha(color,150),.85f);p.g.DrawCurve(&thread,thin,points+1);}
  if(growth<1){p.halo(endPt,10,color,82);p.dot(endPt.x,endPt.y,2.1f,color);}
 }
 // Smooth bifurcating fibres bend with the moving root. Their seed is stable.
 void fiber(Painter& p,Pt start,float angle,float length,float phase,int level,DWORD color,float alphaScale){
  Pt axis={cosf(angle),sinf(angle)};Pt normal=axis.perp();
  Pt tip=start+axis*length+normal*(length*.24f*sinf(phase*1.3f+time*.53f));
  Pt c1=start+axis*(length*.31f)+normal*(length*.48f*sinf(phase+time*.31f));
  Pt c2=tip-axis*(length*.37f)+normal*(length*.34f*cosf(phase+time*.47f));
  if(p.fast)p.fast->bezier(start,c1,c2,tip,level==2?1.55f:level?.94f:.68f,alpha(color,int(alphaScale*(level==2?155:level?106:73))));
  else{
  Pen pen(alpha(color,int(alphaScale*(level==2?155:level?106:73))),level==2?1.55f:level?.94f:.68f);
  pen.SetEndCap(LineCapRound);
  p.g.DrawBezier(&pen,start.x,start.y,c1.x,c1.y,c2.x,c2.y,tip.x,tip.y);}
  if(level>0){
   Pt mid=(start+c1*3+c2*3+tip)*.125f;
   fiber(p,mid,angle+.87f+.32f*sinf(phase),length*.45f,phase+2.42f,level-1,color,alphaScale);
   fiber(p,tip,angle-.55f+.47f*cosf(phase),length*.56f,phase+4.46f,level-1,color,alphaScale);
  }else if(sinf(phase*2)>.72f)p.dot(tip.x,tip.y,1.2f,alpha(color,int(alphaScale*182)));
 }
 void paint(Painter& p,Model& m,int selected,int drag,int linking){
  auto& g=p.g;auto state=g.Save();
  if(!p.fast)g.SetClip(Rect(25,139,638,351));
  bool running=m.running&&m.index(NETWORK);
  int env=m.index(ECO);auto pal=worlds[env];
  scene(p,env,25,139,638,351,time,unit(3*m.level),m.erosion);
  auto tone=[&](int i){return tint(colors[m.target(i)%10],pal.glow,.18f);};
  for(int i=0;i<N;i++)if(present[i]>0){
   Pt a=q[i];DWORD col=tone(i);float e=ease(present[i]);
   p.halo(a,117,col,32*e);
   for(int f=0;f<7;f++){
    float s=i*37.31f+f*10.83f;
    float angle=f*tau/7+i*2.52f+.12f*sinf(s+.48f*time);
    float len=e*(66+28*sinf(s)+6*cosf(s+.56f*time));
    fiber(p,a,angle,len,s,count>18?1:2,col,e);
   }
  }
  if(drag>=0)p.ring(q[drag],radiusPx(m.p[RADIUS]),0x889de4c8,1,true);
  for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){
   int k=edge(i,j),mode=m.policy[k];float a=branch[k];
   if(a<=0)continue;
   for(int side=0;side<2;side++){
    int u=side?j:i,v=side?i:j;DWORD col=tone(u);
    root(p,i,j,side,a,col,mode==LOCKED,count>14);
    float intensity=m.strength[u*N+v];
    if(intensity>.01f&&running&&a>.65f){
     float t=m.travel[u*N+v];auto head=spine(i,j,side?1-t:t);
     p.halo(head,8+intensity*12,col,153*intensity);
     p.dot(head.x,head.y,1.6f+intensity*2.7f,light);
    }
   }
   if(a>.96f){
    Pt center=spine(i,j,.5f);
    if(mode==LOCKED){p.dot(center.x,center.y,6,bg);p.ring(center,5,gold,1.5f);}
    p.dot(center.x,center.y,mode==LOCKED?2.3f:1.75f,mode==LOCKED?gold:light);
   }
  }
  if(!m.index(NETWORK)){SolidBrush dim(0x9c0a1515);g.FillRectangle(&dim,25,139,638,351);}
  Caption captions[N]{};int placed=0;
  for(auto& c:labelAt)c={};
  for(int t=0;t<=N;t++){
   int i=t==N?selected:t;
   if(!m.used(i)||(t<N&&i==selected))continue;
   int target=m.target(i);DWORD color=tone(i);Pt a=q[i];
   float fire=running?m.pulse[i].load():0;
   float breath=.5f+.5f*sinf(time*1.7f+i*2);
   p.halo(a,30+fire*22+breath*5,color,85+fire*85);
   if(i==selected||linking>=0)p.ring(a,21+breath*2,alpha(color,i==selected?200:106),1.15f,linking>=0);
   p.dot(a.x,a.y,15,0xff0d2120);p.ring(a,15,color,1.7f);
   p.dot(a.x,a.y,7+fire*4+breath,color);p.dot(a.x-1.6f,a.y-2,2.5f,light);
   wstring label=num(i+1)+L"  "+dest[target];
   if((target>=TGRAIN&&target<=TCRISP)||(target>=TFREEZE&&target<TREAD))label+=L" · "+wstring(buses[m.index(fBus(i))]);
   float w=label.size()*7.45f+14;
   Caption best{};float cost=1e6f;
   for(int side=0;side<4;side++){
    float x=std::clamp(a.x+(side<2?0.f:(side==2?1.f:-1.f)*(w/2+25)),68+w/2,661-w/2);
    float y=a.y+(side==0?34:side==1?-34:0);if(y<151||y>478)continue;
    float score=2*side;
    for(int j=0;j<N;j++)if(m.used(j)&&fabsf(q[j].x-x)<w/2+18&&fabsf(q[j].y-y)<28)score+=1000;
    for(int j=0;j<placed;j++)if(fabsf(captions[j].x-x)<(w+captions[j].w)/2+2&&fabsf(captions[j].y-y)<23)score+=100;
    if(score<cost){best={x,y,w};cost=score;}
   }
   if(cost>=100&&i!=selected){p.text(num(i+1),a.x,a.y,10,bg,1,1);continue;}
   captions[placed++]=labelAt[i]=best;
   p.box(best.x-w/2,best.y-11,w,22,7,0xf00a1717);
   p.text(label,best.x,best.y,12,color,1,1);
  }
  g.Restore(state);
 }
};
}
