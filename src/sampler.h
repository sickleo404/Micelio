#pragma once
// Only immutable user recordings are read on the audio thread.
struct FieldPlayer{
 struct Grain{double position=0,increment=0;float age=1,step=0,gain=0;};
 Grain grains[24];
 SamplePtr wave;
 Rng rng{204833};
 double scan=0;
 float wait=0;
 Pair tail{},last{};
 void sync(Model& model){
  auto next=model.clip();if(next==wave)return;
  wave=std::move(next);scan=wait=0;tail=last;
  for(auto& g:grains)g.age=1;
 }
 void start(const float* v,float sr,float ratio,float level){
  if(!wave)return;
  for(auto& g:grains)if(g.age>=1){
   double pos=scan+v[FIELD_POS];pos-=floor(pos);
   double rate=ratio*std::exp2(4*v[FIELD_PITCH]-2)*wave->rate/sr;
   g={pos*wave->frames.size(),v[FIELD_REV]>.5f?-rate:rate,0,1000/(sr*fieldMs(v[FIELD_GRAIN])),level};
   break;
  }
 }
 void process(Pair& output,Model& m,const float* v,float sr,bool run){
  if(!wave&&tail.l==0&&tail.r==0)return;
  Pair a=tail;
  float release=1-180/sr;
  tail.l*=release;tail.r*=release;
  if(fabsf(tail.l)+fabsf(tail.r)<1.e-9f)tail={};
  if(wave){
   auto& f=wave->frames;const double length=f.size();
   if(run&&m.index(FIELD_ON)&&m.index(FIELD_AUTO)){
    scan+=(v[FIELD_REV]>.5f?-1:1)*fieldSpeed(v[FIELD_SPEED])*wave->rate/(sr*length);
    scan-=floor(scan);
    if(--wait<=0){
     if(rng.next()<v[FIELD_ODDS])start(v,sr,1,.42f);
     wait=sr*fieldMs(v[FIELD_GRAIN])*.00033f;
    }
   }else wait=0;
   for(auto& g:grains)if(g.age<1){
    double p=g.position;
    if(p>=length||p<0)p-=floor(p/length)*length;
    auto i=size_t(p);if(i>=f.size())i=0;
    auto& x=f[i];auto& y=f[i+1==f.size()?0:i+1];
    float q=4*g.age*(1-g.age);q*=q*g.gain;
    // Short taper at the wrap boundary avoids a discontinuity on a cut WAV.
    if(length>=512)q*=ease(float(std::min(p,length-p)/min(length*.05,wave->rate*.002)));
    a.l+=q*blend(x[0],y[0],float(p-i));a.r+=q*blend(x[1],y[1],float(p-i));
    g.position=p+g.increment;g.age+=g.step;
   }
  }
  last=a;
  float gain=v[FIELD_VOL]*v[FIELD_ON]*.68f;
  output.l+=a.l*gain;output.r+=a.r*gain;
 }
};
