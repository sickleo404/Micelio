#pragma once
// Accumulate the gain matrix of each point, never the mean of its coordinates.
// L/R are constant-power gains, normalized to unity per speaker at the centre.
struct SpaceFX {
 struct Gains {
  float left=0,right=0,width=0,room=0;
  void glide(const Gains& to,float k){
   left+=k*(to.left-left);right+=k*(to.right-right);
   width+=k*(to.width-width);room+=k*(to.room-room);
  }
  void normalize(float factor){left*=factor;right*=factor;width*=factor;room*=factor;}
 };
 struct Strip {
  Gains current{1,1,1,0},target{};
  int count=0;
  float mix=0;
 } strip[CHANNELS];
 std::vector<float> room[2];
 int pos[2]{};
 float smooth=0,wet=0,send=0;
 bool active=false;
 void init(float fs){
  for(auto& s:strip)s={};
  wet=send=0;active=false;
  smooth=1-expf(-1/(.012f*fs));
  room[0].assign(int(.0437f*fs)+1,0);room[1].assign(int(.0593f*fs)+1,0);
 }
 void update(Model& m,float seconds,bool run){
  bool on=m.spatial.enabled;
  if(!on&&!active)return;
  for(auto& s:strip){s.count=0;s.target={};}
  if(on)for(int i=0;i<N;i++)if(m.used(i)){
   auto& cell=m.spatial.node[i];uint64_t a=cell;auto o=Orbit::unpack(a);
   if(run&&o.spin&&i!=m.spatial.held){
    auto d=uint32_t(4294967296.0*seconds/o.period);
    o.phase+=o.reverse?-d:d;
    if(!cell.compare_exchange_strong(a,o.pack()))o=Orbit::unpack(a);
   }
   auto& s=strip[m.soundFor(i,o)];
   float pan=sinf(o.angle()),distance=o.radius*.01f;
   float gain=1.f/(1+2.7f*distance*distance);
   float l=gain*sqrtf(max(0.f,1-pan)),r=gain*sqrtf(max(0.f,1+pan));
   s.target.left+=l;s.target.right+=r;
   s.target.width+=min(l,r);
   s.target.room+=.105f*distance*distance;
   ++s.count;
  }
  active=on;
  for(auto& s:strip){
   if(s.count)s.target.normalize(1.f/s.count);
   else{
    s.target={1,1,1,0};
    if(s.mix>.00001f)active=true;
    else s.mix=0;
   }
  }
 }
 void place(int i,float& l,float& r){
  auto& s=strip[i];if(!s.count&&!s.mix)return;
  s.mix+=smooth*((s.count?1.f:0.f)-s.mix);
  s.current.glide(s.target,smooth);
  float mid=.5f*(l+r),side=.5f*(l-r)*s.current.width;
  l=mid*s.current.left+side;r=mid*s.current.right-side;
  send+=mid*s.current.room;
 }
 void reflect(float& l,float& r){
  if(!active&&!wet)return;

  wet+=smooth*((active?1.f:0.f)-wet);
  float& a=room[0][pos[0]];float& b=room[1][pos[1]];
  float x=a,y=b;l+=wet*x;r+=wet*y;
  a=send+.32f*y+.21f*x;b=send+.32f*x-.21f*y;send=0;
  for(int j=0;j<2;j++)if(++pos[j]==int(room[j].size()))pos[j]=0;
  if(!active&&wet<.000001f)wet=0;
 }
};
