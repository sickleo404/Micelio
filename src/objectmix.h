#pragma once
// One mono object per node, plus the stereo bed for returns and unmapped voices.
struct ObjectMix {
 float* buffers[N]{};
 float x[N]{},z[N]{};
 int bus[N]{},copies[CHANNELS]{};
 float weight[CHANNELS][N]{},level[N]{},want[N]{},raw[N]{},filter[N]{},lo[N]{},hi[N]{};
 float slew=0;
 void configure(Model& m,float rate){
  slew=1-expf(-1.f/(.016f*rate));
  std::fill_n(copies,CHANNELS,0);
  for(int n=0;n<N;n++){
   auto o=m.spatial.get(n);
   x[n]=sinf(o.angle());z[n]=-cosf(o.angle()); // Windows: negative Z is in front
   float d=o.radius*.01f;want[n]=1/(1+2.7f*d*d);
   bus[n]=buffers[n]&&m.spatial.enabled&&m.used(n)?m.soundFor(n,o):-1;
   if(bus[n]>=0)copies[bus[n]]++;
  }
 }
 float split(int c,float mono){
  float routed=0;
  for(int n=0;n<N;n++){
   auto& w=weight[c][n];
   float target=bus[n]==c?1.f/copies[c]:0;
   w+=slew*(target-w);if(w<1.e-7f)w=0;
   if(buffers[n]){raw[n]+=mono*w;routed+=w;}
  }
  return unit(routed);
 }
 void finish(int sample,float tone,float amp,float cut,float dc,float gain,float dynamics,float& l,float& r){
  float a=0,b=0;
  for(int n=0;n<N;n++){
   level[n]+=slew*(want[n]-level[n]);
   filter[n]+=tone*(raw[n]-filter[n]);raw[n]=0;
   lo[n]+=cut*(filter[n]*amp-lo[n]);hi[n]+=dc*(lo[n]-hi[n]);
   if(!buffers[n])continue;
   float v=(lo[n]-hi[n])*gain*level[n];
   v=.965f*v*dynamics/sqrtf(1+v*v);
   buffers[n][sample]=v;
   a+=v*sqrtf(.5f*(1-x[n]));b+=v*sqrtf(.5f*(1+x[n]));
  }
  // Recording and meters use a stereo fold-down, never the system renderer.
  l=std::clamp(l+a,-1.f,1.f);r=std::clamp(r+b,-1.f,1.f);
 }
 float *bedL=nullptr,*bedR=nullptr;
};
