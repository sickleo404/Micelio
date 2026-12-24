#pragma once
#include "effects.h"
#include <complex>

namespace mc {
// Stereo short-time Fourier transform. Two square-root Hann windows sum
// to unity at a half-frame hop. Tables are prepared outside the audio thread.
struct SpectrumPlan {
 using C=std::complex<float>;
 static constexpr int size=1024,hop=size/2;
 C roots[hop];int flip[size];float window[size];
 SpectrumPlan(){
  for(int k=0;k<size;k++){
   window[k]=sinf((k+.5f)*tau/(2*size));
   int r=0;for(int j=1;j<size;j*=2)r=r*2+((k/j)&1);
   flip[k]=r;
   if(k<hop)roots[k]=C(cosf(tau*k/size),-sinf(tau*k/size));
  }
 }
 void transform(C* a,bool inverse)const{
  for(int k=0;k<size;k++)if(flip[k]>k)std::swap(a[k],a[flip[k]]);
  for(int half=1;half<size;half*=2){
   for(int i=0;i<size;i+=2*half)for(int j=0;j<half;j++){
    C w=roots[j*hop/half];C x=a[i+j],y=a[i+j+half]*(inverse?std::conj(w):w);
    a[i+j]=x+y;a[i+j+half]=x-y;
   }
  }
 }
};
struct SpectralMist {
 using C=SpectrumPlan::C;
 static constexpr int size=SpectrumPlan::size,hop=size/2;
 struct Side {float in[size]{},out[size]{},power[hop+1]{};};
 Side side[2];C bins[size];float freq[hop+1];
 int cursor=0;Rng rng;
 void reset(int c){side[0]={};side[1]={};cursor=(c*181)%hop;rng.a=72833+2713*c;}
 template<class Sin> void frame(Side& s,const SpectrumPlan& plan,float fs,const float* p,Sin sine){
  for(int k=0;k<size;k++)bins[k]=C(s.in[(cursor+k)%size]*plan.window[k],0);
  plan.transform(bins,false);
  float retain=std::exp(-hop/(fs*labUnits(BLUR,p[L_A])));
  // Follow attacks more quickly than releases. Spread energy across
  // neighbouring bins, retaining independent phase detail in both channels.
  for(int k=0;k<=hop;k++){
   float in=std::norm(bins[k]),old=s.power[k];
   s.power[k]=blend(in,old,in>old?.57f:retain);
   freq[k]=s.power[k];
  }
  float width=p[L_B],kappa=.88f*width;
  for(int k=1;k<=hop;k++)freq[k]=blend(freq[k],freq[k-1],kappa);
  for(int k=hop-1;k>=0;k--)freq[k]=blend(freq[k],freq[k+1],kappa);
  bins[0]=bins[hop]=C{};
  for(int k=1;k<hop;k++){
   float magnitude=std::sqrt(std::norm(bins[k]));
   float a=.5f*rng.bi();
   C phase(sine(a+.25f),sine(a));
   if(magnitude>1.e-6f){
    float angle=a*p[L_C];phase=bins[k]/magnitude*C(sine(angle+.25f),sine(angle));
   }
   bins[k]=phase*std::sqrt(max(0.f,freq[k]));
   bins[size-k]=std::conj(bins[k]);
  }
  plan.transform(bins,true);
  for(int k=0;k<size;k++)s.out[(cursor+k)%size]+=plan.window[k]*bins[k].real()/size;
 }
 template<class Sin> Pair process(Pair x,const SpectrumPlan& plan,float fs,const float* p,Sin sine){
  Pair y{side[0].out[cursor],side[1].out[cursor]};
  side[0].in[cursor]=x.l;side[1].in[cursor]=x.r;
  side[0].out[cursor]=side[1].out[cursor]=0;
  cursor=(cursor+1)%size;
  if((cursor%hop)==0)for(auto& channel:side)frame(channel,plan,fs,p,sine);
  return y;
 }
};
}
