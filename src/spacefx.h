#pragma once
// Stereo headphone cues. Each voice retains its stereo image near the centre.
// Delay and head shadow are interpolated independently of the UI frame rate.
struct SpaceFX {
 struct Strip {
  float delay[512]{},last=0;
  float x=0,far=0,rear=0,mix=0,tx=0,tf=0,tr=0,tm=0;
  int count=0;
 } strip[CHANNELS];
 std::vector<float> room[2];
 int pos[2]{},head=0;
 float smooth=0,maxLag=0,low=0,wet=0,send=0;
 bool active=false;
 void init(float fs){
  for(auto& s:strip)s={};
  head=pos[0]=pos[1]=0;wet=send=0;active=false;
  smooth=1-expf(-1/(.019f*fs));maxLag=.00058f*fs;
  low=1-expf(-tau*3400/fs);
  room[0].assign(int(.0437f*fs)+1,0);room[1].assign(int(.0593f*fs)+1,0);
 }
 void update(Model& m,float seconds,bool run){
  bool on=m.spatial.enabled;
  if(!on&&!active)return;
  for(auto& s:strip){s.count=0;s.tx=s.tf=s.tr=s.tm=0;}
  if(on)for(int i=0;i<N;i++)if(m.used(i)){
   auto& cell=m.spatial.node[i];uint64_t a=cell;auto o=Orbit::unpack(a);
   if(run&&o.spin&&i!=m.spatial.held){
    auto d=uint32_t(4294967296.0*seconds/o.period);
    o.phase+=o.reverse?-d:d;
    if(!cell.compare_exchange_strong(a,o.pack()))o=Orbit::unpack(a);
   }
   auto& s=strip[m.soundFor(i,o)];
   float angle=o.angle(),distance=o.radius*.01f;
   s.tx+=sinf(angle)*(.46f+.54f*distance);
   s.tr+=max(0.f,-cosf(angle));s.tf+=distance;s.count++;
  }
  active=on;
  for(auto& s:strip){
   if(s.count){s.tm=1;s.tx/=s.count;s.tr/=s.count;s.tf/=s.count;}
   else if(s.mix>.00001f)active=true;
   else s.mix=0;
  }
 }
 void place(int i,float& l,float& r){
  auto& s=strip[i];
  if(!s.tm&&!s.mix)return;
  s.mix+=smooth*(s.tm-s.mix);s.x+=smooth*(s.tx-s.x);
  s.far+=smooth*(s.tf-s.far);s.rear+=smooth*(s.tr-s.rear);
  float mid=.5f*(l+r);
  s.delay[head]=mid;s.last+=low*(mid-s.last);
  float side=fabsf(s.x),lag=maxLag*side;int n=int(lag);
  float opposite=blend(s.delay[(head-n)&511],s.delay[(head-n-1)&511],lag-n);
  float gain=1.f/(1+2.7f*s.far*s.far);
  float shadow=(s.last-mid)*s.rear*.65f;
  float cross=(opposite-mid)*.75f+(s.last-mid)*.18f*side;
  float a=l+shadow,b=r+shadow;
  if(s.x>0)a=(a+cross)*(1-.74f*side);
  else b=(b+cross)*(1-.74f*side);
  l=blend(l,a*gain,s.mix);r=blend(r,b*gain,s.mix);
  send+=mid*s.mix*s.far*s.far*.105f;
 }
 void reflect(float& l,float& r){
  if(!active&&!wet)return;
  head=(head+1)&511;
  wet+=smooth*((active?1.f:0.f)-wet);
  float& a=room[0][pos[0]];float& b=room[1][pos[1]];
  float x=a,y=b;l+=wet*x;r+=wet*y;
  a=send+.32f*y+.21f*x;b=send+.32f*x-.21f*y;send=0;
  for(int j=0;j<2;j++)if(++pos[j]==int(room[j].size()))pos[j]=0;
  if(!active&&wet<.000001f)wet=0;
 }
};
