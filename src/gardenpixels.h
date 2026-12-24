#pragma once
// Fast paths for the hundreds of small translucent primitives on the opaque
// garden. Coordinates stay in the original logical space and are clipped here.
struct GardenPixels{
 DWORD* base;
 int stride=W;
 float sx=1,sy=1;
 int x0=int(25*sx),x1=int(ceilf(663*sx)),y0=int(139*sy),y1=int(ceilf(490*sy));
 static DWORD over(DWORD dst,DWORD src,unsigned a){
  unsigned b=256-a;
  return 0xff000000|((((src&0xff00ff)*a+(dst&0xff00ff)*b)>>8)&0xff00ff)|
    ((((src&0xff00)*a+(dst&0xff00)*b)>>8)&0xff00);
 }
 void span(int y,int left,int right,DWORD c){
  int l=max(x0,left),r=min(x1,right);
  if(l>=r)return;
  auto row=base+y*stride;
  unsigned a=c>>24;
  if(a==255)std::fill(row+l,row+r,c);
  else if(a)for(int i=l;i<r;i++)row[i]=over(row[i],c,a);
 }
 void pixel(int x,int y,DWORD c,float coverage){
  if(x<x0||x>=x1||y<y0||y>=y1||coverage<=0)return;
  auto& v=base[y*stride+x];v=over(v,c,unsigned(((c>>24)+1)*min(1.f,coverage)));
 }
 void disk(float x,float y,float r,DWORD c){
  x*=sx;y*=sy;r*=sy;
  if(!(c>>24))return;
  for(int j=max(y0,int(y-r-1));j<min(y1,int(y+r+2));j++){
   float dy=j+.5f-y,hh=r*r-dy*dy;
   if(hh<0&&fabsf(dy)>=r+.5f)continue;
   float a=sqrtf(max(0.f,hh));
   int l=int(ceilf(x-a)),h=int(floorf(x+a));
   span(j,l,h,c);
   for(int i=int(x-a)-2;i<l;i++)pixel(i,j,c,r+.5f-sqrtf((i+.5f-x)*(i+.5f-x)+dy*dy));
   for(int i=max(l,h);i<=int(x+a)+2;i++)pixel(i,j,c,r+.5f-sqrtf((i+.5f-x)*(i+.5f-x)+dy*dy));
  }
 }
 void segment(Pt a,Pt b,float width,DWORD c){
  a={a.x*sx,a.y*sy};b={b.x*sx,b.y*sy};width*=sy;
  Pt d=b-a;float len=d.len();
  if(len<.001f)return;
  bool vertical=fabsf(d.y)>fabsf(d.x);
  if(vertical){std::swap(a.x,a.y);std::swap(b.x,b.y);}
  if(a.x>b.x)std::swap(a,b);
  float slope=(b.y-a.y)/(b.x-a.x),normal=(b.x-a.x)/len;
  for(int x=int(floorf(a.x));x<b.x;x++){
   float y=a.y+(x+.5f-a.x)*slope;
   float part=min(x+1.f,b.x)-max(float(x),a.x);
   float extent=(width*.5f+.5f)/normal;
   for(int j=int(floorf(y-extent));j<y+extent;j++){
    float q=min(1.f,width*.5f+.5f-fabsf(j+.5f-y)*normal);
    pixel(vertical?j:x,vertical?x:j,c,part*q);
   }
  }
 }
 void bezier(Pt a,Pt b,Pt c,Pt d,float w,DWORD col){
  int n=std::clamp(int((a-d).len()*.22f),5,32);
  Pt previous=a;
  for(int i=1;i<=n;i++){
   float t=i/float(n),s=1-t;
   Pt v=a*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+d*(t*t*t);
   segment(previous,v,w,col);previous=v;
  }
 }
 void polygon(const PointF* pts,int n,DWORD col){
  float lo=pts[0].Y,hi=lo;
  for(int i=1;i<n;i++){lo=min(lo,pts[i].Y);hi=max(hi,pts[i].Y);}
  for(int y=max(y0,int(lo*sy));y<min(y1,int(hi*sy+1));y++){
   float cuts[84],scan=(y+.5f)/sy;int k=0;
   for(int i=0,j=n-1;i<n;j=i++){
    auto a=pts[i],b=pts[j];
    if((a.Y>scan)!=(b.Y>scan))cuts[k++]=a.X+(b.X-a.X)*(scan-a.Y)/(b.Y-a.Y);
   }
   std::sort(cuts,cuts+k);
   for(int i=1;i<k;i+=2){
    float a=cuts[i-1]*sx,b=cuts[i]*sx;int l=int(floorf(a)),r=int(floorf(b));
    if(l==r){pixel(l,y,col,b-a);continue;}
    pixel(l,y,col,l+1-a);span(y,l+1,r,col);pixel(r,y,col,b-r);
   }
  }
 }
};
