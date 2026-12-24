#pragma once
// Drawn in the garden and the environment picker. All geometry is local to
// this rectangle, so changing environments never changes the node transform.
struct Palette {DWORD sky,horizon,land,shadow,glow,secondary;};
constexpr Palette worlds[]={
 {0xff183c32,0xff496a43,0xff142e26,0xff071916,0xfface8a5,0xffffd78c},
 {0xff111636,0xff485984,0xff172441,0xff080e21,0xffadcfff,0xffe6d9fc},
 {0xff271d39,0xff785579,0xff382645,0xff100e22,0xffd1abff,0xffffcfb3},
 {0xff116571,0xff052439,0xff0a3b50,0xff062236,0xff7af2e5,0xff9bcfff},
 {0xff572f48,0xff241930,0xff372338,0xff1a1524,0xffffac91,0xffffd9a8},
 {0xff663627,0xff39231e,0xff41231b,0xff160f12,0xffefa660,0xffffd999},
 {0xff17163e,0xff063d49,0xff121b36,0xff050d1e,0xff5bffdf,0xffc7a6ff},
 {0xff0c3150,0xff030719,0xff08152b,0xff030514,0xff6ebcfe,0xff8a91ff}
};
inline DWORD tint(DWORD a,DWORD b,float q){
 DWORD ret=0xff000000;
 for(int k=0;k<24;k+=8)ret|=DWORD(blend((a>>k)&255,(b>>k)&255,q))<<k;
 return ret;
}
struct Landscape {
 Painter& p;int id;
 float x,y,w,h,t,flash,rot;
 bool small;
 Palette c;
 Rng r;
 Pt at(float a,float b){return {x+a*w,y+b*h};}
 void stroke(float a,float b,float u,float v,DWORD col,float width=1){
  p.line(x+a*w,y+b*h,x+u*w,y+v*h,col,width);
 }
 void oval(float a,float b,float rx,float ry,DWORD col,bool outline=false){
  if(outline){Pen pen(col,small?.8f:1.15f);p.g.DrawEllipse(&pen,x+w*(a-rx),y+h*(b-ry),w*2*rx,h*2*ry);}
  else{SolidBrush brush(col);p.g.FillEllipse(&brush,x+w*(a-rx),y+h*(b-ry),w*2*rx,h*2*ry);}
 }
 void shape(std::initializer_list<Pt> pts,DWORD col){
  PointF points[20];int n=0;
  for(Pt v:pts)points[n++]={x+w*v.x,y+h*v.y};
  if(p.fast)p.fast->polygon(points,n,col);else{SolidBrush br(col);p.g.FillPolygon(&br,points,n);}
 }
 void hill(float base,float wave,float phase,DWORD col,bool live=false){
  PointF points[83];int n=small?32:80;
  for(int j=0;j<=n;j++){
   float u=j/float(n),v=base+wave*(sinf(phase+u*7)+.42f*sinf(u*18+phase*2)+.18f*sinf(31*u+phase*.6f));
   points[j]={x+w*u,y+h*v};
  }
  if(live){Pen line(alpha(c.glow,small?149:92),small?.8f:1.2f);p.g.DrawCurve(&line,points,n+1);}
  points[n+1]={x+w,y+h};points[n+2]={x,y+h};
  if(p.fast)p.fast->polygon(points,n+3,col);else{SolidBrush br(col);p.g.FillPolygon(&br,points,n+3);}
 }
 void rays(float sun,float size){
  for(int i=0;i<8;i++){
   float a=sun+r.bi()*.23f,b=a+.01f+.056f*r.next(),v=.15f+.045f*sinf(t*.28f+i);
   shape({{a,0},{b,0},{b-v*size,.96f},{a-v*size-.075f,.96f}},alpha(c.glow,5+r.pick(14)));
  }
 }
 void fern(float a,float base,float len,float bend,DWORD col){
  float prev=a,pv=base;
  for(int j=1;j<=11;j++){
   float s=j/11.f,u=a+bend*s*s+.009f*s*sinf(2*a+t*.43f),v=base-len*s;
   stroke(prev,pv,u,v,col,small?.75f:1.48f);prev=u;pv=v;
   for(int sign:{-1,1}){
    float span=len*(.14f-.09f*s)*sign,up=len*(.07f+.10f*s);
    shape({{u,v},{u+span*.49f,v-up*.23f},{u+span+bend*.08f,v-up},{u+span*.18f,v-up*.44f}},col);
   }
  }
 }
 void trees(){
  for(int j=0;j<2;j++){
   hill(.72f+.14f*j,.066f,3.8f*j,c.land);
   for(int i=0;i<24;i++){
    float a=i/23.f+r.bi()*.016f,b=.85f+.14f*j;
    float high=.09f+r.next()*.24f+powf(fabsf(.5f-a)*2,4)*.43f;
    DWORD col=j?c.shadow:tint(c.land,c.shadow,.45f);
    for(int k=0;k<4;k++){
     float u=b-high*(1-.18f*k),s=(.049f+.042f*k)*high;
     shape({{a,u},{a+s,u+high*.44f},{a-s,u+high*.44f}},col);
    }
   }
  }
 }
 void quartz(float a,float b,float height,float wide){
  float end=a+r.bi()*.047f,tip=b-height;
  shape({{a-wide,b},{end-wide*.66f,tip+height*.21f},{end,tip},{end+wide*.8f,tip+height*.24f},{a+wide,b}},c.land);
  shape({{a-wide,b},{end-wide*.66f,tip+height*.21f},{end,tip},{a+.05f*wide,b}},alpha(c.glow,42));
  shape({{end-wide*.66f,tip+height*.21f},{end,tip},{end+wide*.8f,tip+height*.24f},{end,tip+height*.32f}},alpha(c.glow,91));
  stroke(end,tip,a,b,alpha(c.glow,75),small?.55f:1);
  stroke(end,tip,end+wide*.8f,tip+height*.24f,alpha(c.secondary,126),small?.5f:1);
 }
 void medusa(float a,float b,float size){
  float z=.95f+.09f*sinf(t*.9f+12*a);
  auto center=at(a,b);
  p.halo(center,h*size*1.6f,c.glow,96+flash*60);
  for(int j=0;j<7;j++){
   float u=a+(j-3)*size*.089f;
   Pt start=at(u,b),end=at(u+.016f*sinf(t*.69f+j*.52f),b+size*(.74f+.59f*cosf(j*2.35f)));
   Pen pen(alpha(c.glow,87+j*9),small?.6f:1.f);
   float wiggle=.027f*w*sinf(j*1.5f+t*.5f);
   p.g.DrawBezier(&pen,start.x,start.y,start.x-wiggle,start.y+size*h*.58f,end.x+wiggle,end.y-.26f*h*size,end.x,end.y);
  }
  RectF bell(center.x-size*w*.38f*z,center.y-size*h*.55f, .76f*size*w*z,1.10f*size*h);
  SolidBrush br(alpha(c.glow,79));p.g.FillPie(&br,bell,180.f,180.f);
  Pen rim(alpha(c.glow,212),small?1.f:1.65f);p.g.DrawArc(&rim,bell,180.f,180.f);
  oval(a,b,size*.38f*z,size*.07f,alpha(c.glow,130),true);
  oval(a-size*.07f,b-size*.23f,size*.065f,size*.068f,alpha(light,178));
 }
 void draw(){
  auto state=p.g.Save();if(!p.fast)p.g.SetClip(RectF(x,y,w,h),CombineModeIntersect);
  if(p.fast){for(int j=p.fast->y0;j<p.fast->y1;j++)p.fast->span(j,p.fast->x0,p.fast->x1,tint(c.sky,c.horizon,(j-p.fast->y0)/float(p.fast->y1-p.fast->y0)));}
  else{LinearGradientBrush fill(PointF(x,y),PointF(x,y+h),Color(c.sky),Color(c.horizon));
  p.g.FillRectangle(&fill,x,y,w,h);}
  if(id==FLOOR){
   rays(.41f,1.3f);
   for(int i=0;i<13;i++){
    float a=r.next(),b=a+.017f+r.next()*.045f,lean=r.bi()*.14f;
    shape({{a,0},{b,0},{b+lean+.025f,1},{a+lean-.019f,1}},alpha(c.shadow,14+r.pick(32)));
   }
   for(int j=0;j<3;j++)hill(.71f+j*.104f,.069f,j*3.4f,alpha(j==2?c.shadow:c.land,125+53*j));
   for(int s=0;s<2;s++)for(int j=0;j<5;j++)
    fern(s?1.f-.038f*j:.038f*j,1.045f,.51f-.062f*j,(s?-1:1)*(.07f+.026f*j),j%2?0xff285139:0xff487450);
  }else if(id==NIGHT){
   Pt moon=at(.77f,.208f);p.halo(moon,.25f*h,0xffd1d9ff,115);
   p.dot(moon.x,moon.y,h*.091f,0xffe8e2d4);
   p.dot(moon.x+h*.037f,moon.y-h*.018f,h*.084f,0xff25305a);
   trees();hill(.93f,.04f,1.5f,c.shadow);
  }else if(id==CAVE){
   for(int i=0;i<14;i++){
    float u=i/13.f;
    shape({{u-.16f,0},{u+.045f,.044f+r.next()*.12f+.47f*powf(fabsf(.5f-u)*2,4)},{u+.12f,0}},alpha(c.shadow,174));
   }
   for(int i=0;i<23;i++){
    float u=r.next();
    quartz(u,1.06f,.14f+r.next()*.17f+.3f*powf(2*fabsf(.5f-u),2),.023f+r.next()*.048f);
   }
  }else if(id==WATER){
   rays(.64f,.9f);
   for(int i=0;i<10;i++)hill(.049f+.115f*i,.026f+.009f*sinf(i+t*.24f),t*.38f+i*.8f,alpha(i%2?c.land:c.shadow,37),true);
   for(int i=0;i<9;i++){
    float a=r.next(),b=r.next()*.87f+.07f,q=fmodf(11+i*.32f+.27f*t,1.f);
    oval(a,b,.12f*q,.056f*q,alpha(c.glow,int((1-q)*109)),true);
    if(q<.66f)oval(a,b,.084f*q,.033f*q,alpha(c.secondary,int((.66f-q)*132)),true);
   }
  }else if(id==CLOUD){
   for(int i=0;i<36;i++){
    float a=r.next()+.043f*sinf(i+t*.21f),b=1.15f-fmodf(r.next()*1.3f+.018f*t,1.3f);
    float rad=h*(.011f+.071f*r.next());auto z=at(a,b);auto col=i%3?c.glow:c.secondary;
    p.dot(z.x,z.y,rad,alpha(col,13+r.pick(20)));p.ring(z,rad,alpha(col,53),1);
    p.dot(z.x-rad*.33f,z.y-rad*.34f,.19f*rad,alpha(col,119));
    if(i%4==0)p.ring(z,rad*.66f,alpha(col,76));
   }
  }else if(id==DECAY){
   auto sun=at(.21f,.19f);p.halo(sun,.32f*h,c.glow,110);p.dot(sun.x,sun.y,.087f*h,alpha(c.secondary,183));
   for(int j=0;j<4;j++)hill(.61f+j*.11f,.058f,j*3.54f,alpha(j%2?c.shadow:c.land,143+31*j));
   for(int j=0;j<57;j++){
    float a=r.next(),b=fmodf(r.next()+.045f*t,1.f),span=r.next()*.018f*(.65f+rot);
    shape({{a,b},{a+span,b+span*2},{a+span*1.17f,b-span}},alpha(c.glow,29+r.pick(73)));
   }
   for(int j=0;j<4;j++)fern(.98f-j*.047f,1.07f,.57f-j*.075f,-.13f,0xff824728);
  }else if(id==GLOW){
   rays(.58f,1);
   medusa(.155f,.209f+.031f*sinf(.72f*t),.186f);
   medusa(.842f,.695f+.03f*cosf(.62f*t),.145f);
   medusa(.74f,.197f+.04f*cosf(.54f*t),.085f);
   hill(.94f,.054f,.32f*t,c.shadow);
  }else{
   rays(.69f,.8f);
   for(int i=0;i<9;i++)hill(.11f+.115f*i,.034f,.17f*t+1.1f*i,alpha(c.shadow,39));
   for(int i=0;i<12;i++){
    float a=r.next(),b=1-fmodf(r.next()+.023f*t,1.f);
    auto v=at(a,b);p.ring(v,(.003f+.01f*r.next())*h,alpha(c.secondary,96));
   }
   for(int i=0;i<3;i++)hill(.79f+.065f*i,.106f,1.79f+i*.5f,alpha(c.shadow,126+42*i));
  }
  if(!small){
   DWORD shade=alpha(c.shadow,id==FLOOR?74:57);
   if(p.fast){for(int j=p.fast->y0;j<p.fast->y1;j++)p.fast->span(j,p.fast->x0,p.fast->x1,shade);}
   else{SolidBrush dark(shade);p.g.FillRectangle(&dark,x,y,w,h);}
  }
  for(int j=0;j<(small?33:124);j++){
   float u=r.next(),v=r.next(),phase=r.next()*tau;
   float a=u+.014f*sinf(phase+t*.38f),b=v+.017f*cosf(phase+t*.31f);
   float z=.5f+.5f*sinf(phase+t*(.49f+.56f*u));
   auto l=at(a,b);float radius=(small?.47f:.62f)+z*(j%9?.64f:1.84f);
   if(!small&&j%9==0)p.halo(l,8+z*6,c.secondary,z*64);
   p.dot(l.x,l.y,radius,alpha(j%3?c.glow:c.secondary,49+int(145*z)));
  }
  p.g.Restore(state);
 }
};
inline void scene(Painter& p,int id,float x,float y,float w,float h,float t,float flash=0,float rot=0,bool small=false){
 Landscape v{p,id,x,y,w,h,t,flash,rot,small,worlds[id],Rng{15442u+unsigned(id)*7581u}};v.draw();
}
