#pragma once
#include "living.h"
#include "ecosystems.h"
#include "mixer.h"
#include "laboratory.h"
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
namespace mc {
#include "sampler.h"
struct Voice {float phase=0,duo=0,speed=0,detune=0,age=0,att=0,fall=0,amp=0,pan=0,color=0;int kind=0,key=-1;};
#include "spacefx.h"
class Engine {
 SpaceFX spaceFX;
 // Keep the mixer and modulation running when isolating the mapped voices.
 // A bit per bus means that duplicate assignments never multiply its level.
 unsigned included=0;
 float focusGain[CHANNELS]{};
 unsigned sources()const{
  if(m.spatial.baseSound)return (1u<<CHANNELS)-1;
  unsigned mask=0;
  for(int n=0;n<N;n++)if(m.used(n))
   mask|=1u<<m.soundFor(n,m.spatial.get(n));
  return mask;
 }
 Model& m;
 FieldPlayer sampler;Tuning tuning;
 float fs=48000,dt=1.f/48000,table[8193]{},v[NP]{},meter=0,go=0,mute=1;
 float sin1(float p)const{p-=floorf(p);p=min(p*8192,8191.9995f);int k=int(p);return blend(table[k],table[k+1],p-k);}
 Rng gen,noise;Voice voices[64]{};
 Pair residual[5]{},priorVoice[64]{};float releaseVoice=0;
 Line fd[8];EchoTap echo[2];Texture filters[CHANNELS],cloud;
 Clocked clocked;
 Mixer mixer;
 SpectrumPlan spectrum;std::unique_ptr<Laboratory[]> laboratories;
 Harmony harmony;
 Pair routeLP{},padLP{},padHigh{};
 float padColor=1;
 int lastVoicing=0;
 unsigned lastShuffle=0;
 HabitatSound habitatAudio;
 int key=0,scale=0,seed=-1,tick=0,phrase=0,place=0,revision=-1,netTick=0,period=0;
 double cursor=0;
 float nextPad=0,rootPhase[6]{},lf[6]{},base=0,w1[2]{},w2[2]{},w3[2]{},w4[2]{};
 float lowL=0,lowR=0,highL=0,highR=0,cut=0,dc=0,damp=0,ramp=0,slew=0;
 float gatePos=0,gateStep=0,depth=0,pan=0,tone=0,space=0,spread=1,send=0,feedback=0,drift=0,rate=0;
 float gain[4]{},balance[4]{},speed=1;
 Pair toneLP{};bool on=false,cold=true;
 int fundamental()const{return 36+key-(key>=7?12:0);}
 void resetGrowth(){
  harmony={};clocked.restart(seed);mixer.seed=-1;
  gen.a=uint32_t(seed+1)*2654435761u;noise.a=gen.a^0x295a71u;
  phrase=place=0;nextPad=0;cursor=0;revision=m.revision;
  for(int i=0;i<N;i++){
   auto& n=net.cells[i];n={};n.charge=i==0?.93f:gen.next()*.65f;
   for(int& note:n.notes)note=gen.pick(modes[scale][0])+i%3;
  }
  net.cells[0].notes[0]=0;
 }
 void add(int note,int kind,float weight,float x,float color,int key=-1){
  float f=hz(note);if(f>fs*.45)return;
  auto* q=&voices[0];
  for(auto& u:voices){if(u.amp<=0){q=&u;break;}if(u.amp<q->amp)q=&u;}
  if(q->amp>0){
   auto p=priorVoice[q-voices];auto& r=residual[q->kind==3?MANUAL:q->kind];
   r.l+=p.l;r.r+=p.r;
  }
  priorVoice[q-voices]={};
  float speed=f*dt;
  float atk=kind==1?1.7f+2*color:kind==3?.024f:.018f+color*.095f;
  float decay=kind==1?4.4f+color*2.7f:kind==3?1.8f:1.04f+color*1.6f;
  if(key>=0)atk=m.keyTime(0);
  if(kind==1){atk*=std::exp2(4*(v[PADATT]-.5f));decay*=std::exp2(3*(v[PADREL]-.5f));}
  *q={0,0,speed,speed*(1+.004f*(color-.33f)),0,dt/atk,float(std::exp(-dt/decay)),weight,x,color,kind,key};
  if(kind!=1)m.lastHz=f;
 }
 void growth(float d){
  float pace=.20f+rate*rate*2.55f;int count=m.length;
  float level=.5f;
  if(m.liveInput){level=m.liveValue;pace*=.28f+1.24f*level;m.signal=level;count=2;}else if(count>1){
   cursor+=d*(.4+rate*1.5);if(cursor>=count)cursor=0;
   int j=int(cursor);float a=m.samples[j],b=m.samples[(j+1)%count];
   level=blend(a,b,float(cursor-j));pace*=.28f+1.24f*level+1.45f*std::abs(b-a);m.signal=level;
  }
  int voicing=m.index(VOICING);
  if(lastVoicing!=voicing){lastVoicing=voicing;nextPad=0;}
  nextPad-=d*(.66f+.65f*rate);
  if(nextPad<=0){
   int n=modes[scale][0];if(phrase%4==0)place=(phrase%8==0)?0:gen.pick(n);
   int pos=place+(phrase%2?gen.pick(n):0);
   if(!voicing){
    add(harmony.pitch(pos)+12,1,.098f,gen.bi()*.69f,gen.next());
    add(harmony.pitch(pos+max(1,n/2))+12,1,.078f,gen.bi()*.76f,gen.next());
   }else{
    int third=max(1,int(std::round(n*.28f))),fifth=max(1,int(std::round(n*.57f)));
    int ds[]={0,third,fifth, n+third};
    for(int j=0;j<(v[TENSION]>.69f?4:3);j++){
     int octave=(voicing==2&&j==1)||(voicing==3&&j==0)?24:12;
     add(harmony.pitch(ds[j])+octave,1,.081f,(-.48f+j*.38f),.65f);
    }
   }
   nextPad=4.5f+gen.next()*3.5f;phrase++;
  }
  float noteDensity=std::exp2(3.f*(v[NOTES]-.5f));
  bool linked=m.index(NETWORK);
  for(int i=0;i<N;i++){
   if(linked?!net.active[i]:i>=5)continue;
   auto& n=net.cells[i];n.rest-=d;if(n.rest>0)continue;
   float x=linked?net.motion.pos[i].x/dx:.5f;
   n.charge+=d*pace*noteDensity*(.62f+.76f*x)*(.104f+.023f*(i%3)+.069f*drift*sin1(lf[i%6]+i*.31f));
   if(n.charge>=1){
    n.charge=0;n.rest=(1.08f+gen.next()*2.9f)/(.48f+pace);
    net.fire(m,i);
    if(!linked){auto& other=net.cells[(i+1+gen.pick(2))%5];other.charge=min(.984f,other.charge+.085f+drift*gen.next()*.49f);}
    int &a=n.notes[n.index];n.index=(n.index+1)%4;
    if(gen.next()<.08f+drift*.51f)a=gen.pick(modes[scale][0])+i%3;
    int offset=count>1?int(std::round((level-.5f)*4)):0;
    int pitch=harmony.pitch(place+a+offset)+24+(i%5==4?12:0);
    if(m.index(MELODY)){
     if(clocked.note.next()<v[REST])continue;
     pitch=harmony.pitch(clocked.melodyStep(3+2*m.index(RANGE),v[TENSION]))+24;
    }
    float power=linked?.46f+.76f*m.p[slot(i,ENERGY)]:1;
    habitatAudio.pulse(i,power);
    add(pitch,2,(.075f+.084f*gen.next())*(i%5==4?.63f:1.f)*(.74f+.52f*level)*power,(i%5)*.36f-.72f,gen.next());
   }
  }
 }
 void control(float tempo){
  unsigned change=m.shuffle;
  if(change&1)return; // A UI update in flight can wait one control block.
  included=sources();
  spaceFX.update(m,32*dt,on);
  if(change!=lastShuffle){
   lastShuffle=change;netTick=0;
   // Let held harmonies make room for the new key, leaving the stereo
   // delay, reverb, master processing and played notes uninterrupted.
   float fall=std::exp(-dt*7.f);
   for(auto& u:voices)if(u.kind!=3&&u.amp>0)u.fall=min(u.fall,fall);
   for(auto& n:habitatAudio.ensemble.poly)if(n.gain)n.fade=min(n.fade,.99999f);
   for(auto& n:clocked.sounds)if(n.amp)n.inc=max(n.inc,dt*2.7f);
  }
  int newSeed=m.index(SEED),s=m.scaleId(),k=m.index(KEY);
  if(revision!=m.revision||seed!=newSeed||s!=scale||k!=key){key=k;scale=s;seed=newSeed;resetGrowth();}
  const float d=dt*32;
  if(netTick<=0){net.topology(m,period*d,on);netTick=period;}netTick--;
  mixer.update(m,net,v,d,on);
  for(int c=0;c<CHANNELS;c++)laboratories[c].control(m,v,mixer.audible[c]);
  padColor=v[PADLIGHT]>=.5f?1.f:1-(1-2*v[PADLIGHT])*std::exp(-dt*1150);
  bool newChord=false;int old=harmony.offset;
  harmony.tick(fundamental(),scale,m.index(PROG),v[TENSION],mappedSeconds(PROGTIME,v[PROGTIME]),on?d*tempo:0);
  newChord=old!=harmony.offset;
  if(newChord)nextPad=0;
  habitatAudio.ensemble.chord=harmony.offset;
  auto track=[&](float& x,float y){x+=min(1.f,d*25)*(y-x);};
  bool enabled=m.index(NETWORK);
  auto present=[&](int i){return enabled&&net.weight[i]>0;};
  auto& x=net.x;auto& y=net.y;auto& z=net.push;
  float variation=unit(v[DRIFT]+.59f*(v[TENSION]-.5f));
  track(drift,present(9)?unit(variation+x[9]-.5f+z[9]*.2f):variation);
  track(rate,present(9)?unit(v[RATE]+.5f-y[9]):v[RATE]);
  track(speed,present(1)?clockRatio(x[1])*(1+.34f*z[1])*(1+(1-y[1])*.26f*sin1(lf[4]*3)):1);
  float activity=0;
  if(enabled)for(int j=0;j<N;j++)if(net.active[j])activity+=net.cells[j].fire*.16f+net.near[j]*.085f;
  habitatAudio.control(m,on,tempo*speed,rate,unit(activity),fundamental(),scale);
  clocked.control(m,v,harmony,tempo*speed,rate,on,d);
  if(on)growth(d*tempo*speed*habitatAudio.clock);
  track(gateStep,dt*tempo*speed*gateHz(x[0])*(1+.6f*z[0]));
  track(depth,present(0)?unit(.82f*(1-y[0])+.25f*z[0]):0);
  track(pan,!m.spatial.enabled&&present(2)?(x[2]-.5f)*1.6f:0);
  float q=unit(1-y[2]+z[2]*.32f);
  track(tone,present(2)?1-std::exp(-tau*dt*(220.f+16500.f*q*q)):1);
  track(spread,!m.spatial.enabled&&present(4)?.12f+1.60f*x[4]:1);
  track(space,unit(v[ROOM]+habitatAudio.room+(present(4)?(.5f-y[4])*.9f+.25f*z[4]:0)));
  track(send,present(3)?unit(v[ECHO]+(.5f-y[3])*.9f+.24f*z[3]):v[ECHO]);
  track(feedback,std::clamp(.25f+.43f*send+(present(3)?.16f*z[3]:0.f)+1.4f*(v[REGEN]-.5f),0.f,.84f));
  float delay=echoMs(unit(x[3]+(v[DELAYTIME]-.5f)))*.001f;
  echo[0].request=int(fs*(present(3)?delay:.577f+(v[DELAYTIME]-.5f)));echo[1].request=int(fs*(present(3)?delay*1.28f:.817f+1.32f*(v[DELAYTIME]-.5f)));
  for(int i=0;i<4;i++){
   track(gain[i],present(5+i)?min(1.55f,1.38f*(1-y[i+5])+.33f*z[5+i]):1.f);
   track(balance[i],present(i+5)?2*x[i+5]-1:0);
  }
  for(int i=0;i<6;i++){lf[i]+=d*(.0047f+.0033f*i)*(1+1.9f*drift);if(lf[i]>=1)lf[i]-=1;}
  for(int i=0;i<8;i++)fd[i].delay(fs*(.00087f+.00082f*sin1(lf[i%6]*(i%3+2)+i*.183f)));
  if(sampler.wave){double pos=sampler.scan+v[FIELD_POS];m.playPosition=float(pos-floor(pos));}
  int event=m.bioNote.exchange(-1);if(event>=0&&on)midi(event,m.bioVelocity);
  for(int bank=0;bank<2;bank++){
   auto bits=m.strike[bank].exchange(0);
   while(bits){
    int n=64*bank+__builtin_ctzll(bits);bits&=bits-1;
    midi(n,(1+126*m.keyDial[2])/127.f,n);
   }
  }
  for(auto& u:voices)if(u.key>=0&&!m.down[u.key]&&!m.pedal){u.key=-1;u.fall=float(std::exp(-dt/m.keyTime(1)));}
  int pad=m.touch.exchange(-1);if(pad>=0)midi(pad,.85f);
  float low=hz(harmony.pitch(0)+12*(m.index(BASSOCT)-1));while(low<25)low*=2;
  if(!base)base=low;
  base+=(low-base)*d*3;
 }
public:
 Network net;
 explicit Engine(Model& model):m(model){for(int i=0;i<=8192;i++)table[i]=float(std::sin(tau*i/8192));}
 void prepare(double sr){
  included=sources();
  for(int i=0;i<CHANNELS;i++)focusGain[i]=float((included>>i)&1);
  fs=sr;spaceFX.init(fs);dt=1/fs;net={};netTick=0;period=max(1,int(fs/32/180));
  const float len[]={.05311,.06137,.07129,.07907,.09157,.10181,.11549,.12983};
  for(int i=0;i<8;i++)fd[i].init(int(sr*len[i])|1);
  echo[0].init(fs,.577f);echo[1].init(fs,.817f);
  for(int i=0;i<CHANNELS;i++)filters[i].init(fs,i);
  laboratories=std::make_unique<Laboratory[]>(CHANNELS);
  for(int i=0;i<CHANNELS;i++)laboratories[i].init(fs,i,m);
  mixer.init(m,fs);clocked.init(fs);cloud.init(fs,43);routeLP=padLP=padHigh={};lastVoicing=0;
  habitatAudio.init(fs);
  toneLP={};spread=1;gatePos=gateStep=pan=depth=0;tone=1;speed=1;
  space=m.p[ROOM];send=m.p[ECHO];feedback=.25f+.43f*send;rate=m.p[RATE];drift=m.p[DRIFT];
  for(int i=0;i<4;i++){gain[i]=1;balance[i]=0;}
  for(int i=0;i<6;i++){lf[i]=.153f*i;rootPhase[i]=0;}
  for(auto& u:voices)u={};
  for(auto& p:priorVoice)p={};
  for(auto& p:residual)p={};
  releaseVoice=std::exp(-dt*800.f);
  for(int j=0;j<NP;j++)v[j]=m.p[j];
  for(int i=0;i<2;i++)w1[i]=w2[i]=w3[i]=w4[i]=0;
  lastShuffle=m.shuffle;cold=true;go=lowL=lowR=highL=highR=base=meter=0;on=false;seed=-1;tick=0;mute=1;
  cut=1-std::exp(-dt*38000);dc=1-std::exp(-dt*114);damp=1-std::exp(-dt*14400);
  ramp=1-std::exp(-dt*2.4);slew=1-std::exp(-dt*40);
 }
 void midi(int pitch,float amp,int key=-1){
  if(cold){cold=false;mixer.prime(m);for(int i=0;i<NP;i++)v[i]=m.p[i];}
  tuning.set(m.p);TuningScope scope(tuning);
  if(m.index(FIELD_ON)){
   sampler.sync(m);
   if(sampler.wave){sampler.start(v,fs,hz(pitch)/hz(60),amp);return;}
  }
  add(pitch,3,.145f*amp,.31f*sin1(pitch*.191f),.58f,key);}
 void process(float* left,float* right,int count,bool run,float tempo=1){
#ifdef __SSE2__
  // Avoid subnormal slowdowns in decaying filters, restore the DAW's state.
  struct DenormalGuard{
   unsigned before=_mm_getcsr();
   DenormalGuard(){_mm_setcsr(before|0x8040u);}
   ~DenormalGuard(){_mm_setcsr(before);}
  } denormals;
#endif
  tuning.set(m.p);TuningScope scope(tuning);sampler.sync(m);
  // Silence before the first note must not advance any oscillator or random stream.
  if(cold){
   if(!run&&m.touch<0&&!m.strike[0]&&!m.strike[1]){std::fill_n(left,count,0.f);std::fill_n(right,count,0.f);m.running=false;m.level=0;return;}
   cold=false;mixer.prime(m);
   for(int i=0;i<NP;i++)v[i]=m.p[i];
   space=v[ROOM];send=v[ECHO];feedback=.25f+.43f*send;rate=v[RATE];drift=v[DRIFT];
  }
  if(run&&!on){net.motion.revision=-1;seed=-1;tick=netTick=0;for(int i=0;i<6;i++)lf[i]=.153f*i;}
  if(!run&&on&&m.writing)m.finishGestures();
  on=run;m.running=run;
  for(int j=0;j<count;j++){
   if(!tick)control(tempo);tick=(tick+1)&31;
   go+=((on?1.f:0.f)-go)*ramp;if(go<1e-12f)go=0;
   mute+=((m.p[BYPASS]>.5f?0.f:1.f)-mute)*slew;
   Pair buses[CHANNELS]{};
   for(auto& u:voices)if(u.amp>0){
    float p=u.phase,c=u.color,t;
    if(u.kind==1)t=.62f*sin1(p)+.38f*sin1(u.duo)+.18f*sin1(p*2)+.066f*sin1(u.duo*3);
    else{
     const float shine=c*(1-.83f*min(1.f,u.age*.114f));
     t=.77f*sin1(p+.025f*shine*sin1(2*u.duo))+.23f*sin1(u.duo);
     if(u.speed<.24f)t+=shine*.42f*sin1(p*2);
     if(u.speed<.16f)t+=shine*.16f*sin1(u.duo*3);
     if(u.speed<.095f)t+=shine*.11f*sin1(p*5);
    }
    float out=t*ease(u.age)*u.amp;auto& bus=buses[u.kind==3?4:u.kind];
    auto& previous=priorVoice[&u-voices];
    previous={out*(1-u.pan),out*(1+u.pan)};
    bus.l+=previous.l;bus.r+=previous.r;
    u.age+=u.att;if(u.key<0)u.amp*=u.fall;if(u.amp<.00007f)u.amp=0;
    u.phase+=u.speed;u.duo+=u.detune;if(u.phase>=1)u.phase-=1;if(u.duo>=1)u.duo-=1;
   }
   for(int c=1;c<=4;c++)if(c!=3){
    auto& r=residual[c];buses[c].l+=r.l;buses[c].r+=r.r;r.l*=releaseVoice;r.r*=releaseVoice;
   }
   for(int i=0;i<6;i++){
    const float ratio[]={1,1.0012f,1.5f,2.001f,3.003f,.5f},weight[]={.089f,.045f,.055f,.036f,.018f,.035f};
    float mod=sin1(lf[i]),&p=rootPhase[i];
    p+=base*ratio[i]*dt*(1+.0033f*drift*mod);if(p>=1)p-=1;
    float y=(sin1(p)+.13f*sin1(p*2))*weight[i]*(.79f+.20f*mod);
    float pos=i==5?0:((i%2)?.28f:-.28f);buses[0].l+=y*(1-pos);buses[0].r+=y*(1+pos);
   }
   float air[2];
   for(int i=0;i<2;i++){
    float z=air[i]=noise.bi();float wind=.58f+.23f*sin1(lf[3]+.11f*i)+.16f*sin1(lf[5]+.05f*i);
    w1[i]+=min(.97f,dt*(3300+6900*wind))*(z-w1[i]);
    w2[i]+=dt*960*(w1[i]-w2[i]);w3[i]+=dt*266*(w2[i]-w3[i]);
    w4[i]+=min(.97f,dt*21900)*(z-w4[i]);
    (i?buses[3].r:buses[3].l)+=wind*(.039f*(w1[i]-w2[i])+.142f*(w2[i]-w3[i])+.007f*(w4[i]-w1[i]));
   }
   habitatAudio.process(buses,base,air[0],air[1],[this](float x){return sin1(x);});
   auto sine=[this](float p){return sin1(p);};
   clocked.render(buses,v,mixer.audible,sine);
   if(mixer.audible[TEXTURE]){
    float c[STRIDE]={1,1,.43f,.55f,.81f,1,0,0,v[CLOUDLV]};
    auto& track=buses[TEXTURE];
    Pair source{clocked.dust.l+track.l,clocked.dust.r+track.r};
    auto out=cloud.process(source,c);
    track.l+=out.l-source.l*(1-cloud.mix);track.r+=out.r-source.r*(1-cloud.mix);
   }
   sampler.process(buses[MANUAL],m,v,fs,on);
   auto& pad=buses[PADBUS];padLP.l+=padColor*(pad.l-padLP.l);padLP.r+=padColor*(pad.r-padLP.r);
   if(padColor<1)pad=padLP;
   float pk=min(.96f,dt*5100);
   padHigh.l+=pk*(pad.l-padHigh.l);padHigh.r+=pk*(pad.r-padHigh.r);
   if(v[PADLIGHT]>.5f){float q=3.1f*(v[PADLIGHT]-.5f);pad.l+=q*(pad.l-padHigh.l);pad.r+=q*(pad.r-padHigh.r);}
   float l=0,r=0,auxL=0,auxR=0;
   Pair capture{};
   for(int i=0;i<CHANNELS;i++){
    float target=float((included>>i)&1);
    float& focus=focusGain[i];
    if(focus!=target){
     focus+=std::clamp(target-focus,-dt*40,dt*40);
    }
    if(i>=5&&!mixer.audible[i]){
     if(spaceFX.active){float a=0,b=0;spaceFX.place(i,a,b);}
     continue;
    }
    Pair b=filters[i].process(mixer.loops[i].process(buses[i]),v+fx(i,0));
    if(mixer.audible[i])b=laboratories[i].process(b,v,spectrum,sine);
    b=mixer.strip(i,b,v[BRIGHT]);
    float level=i==MANUAL?v[vol(i)]:v[vol(i)]*go*(i<4?gain[i]:1.f),pos=i<4?balance[i]:0;
    level*=focus; // before panning, FX sends and reverse capture
    float al=b.l*level*(1-max(0.f,pos)),ar=b.r*level*(1+min(0.f,pos));
    if(spaceFX.active)spaceFX.place(i,al,ar);
    l+=al;r+=ar;
    if(i!=EVENTBUS){capture.l+=al;capture.r+=ar;}
    // At hard pans, keep diffuse returns from masking the direct signal.
    float feed=mixer.tracks[i].send;
    if(spaceFX.active){
     const auto& g=spaceFX.strip[i].current;
     feed*=1-.68f*fabsf(g.left-g.right)/(g.left+g.right+.0001f);
    }
    auxL+=al*feed;auxR+=ar*feed;
   }
   clocked.capture(capture);
   gatePos+=gateStep;if(gatePos>=1)gatePos-=1;
   float amp=1-depth*(.5f-.5f*sin1(gatePos));
   toneLP.l+=tone*(l-toneLP.l);toneLP.r+=tone*(r-toneLP.r);
   l=toneLP.l*amp*(1-max(0.f,pan));r=toneLP.r*amp*(1+min(0.f,pan));
   routeLP.l+=tone*(auxL-routeLP.l);routeLP.r+=tone*(auxR-routeLP.r);
   Pair input{routeLP.l*amp*(1-max(0.f,pan)),routeLP.r*amp*(1+min(0.f,pan))};
   auto wet=mixer.color(input,v,sine);auto high=mixer.octave(wet,v,sine);
   float el=echo[0].read(),er=echo[1].read();
   echo[0].put(.54f*wet.l+er*feedback);echo[1].put(.54f*wet.r+el*feedback);
   wet.l+=el*send+high.l;wet.r+=er*send+high.r;
   float a[8],wetL=0,wetR=0;
   for(int i=0;i<8;i++){
    auto& f=fd[i];f.smooth+=damp*(f.diffuse()-f.smooth);a[i]=f.smooth;
    (i%2?wetR:wetL)+=(i&2?-1:1)*a[i];
   }
   for(int stride=1;stride<=4;stride*=2)for(int k=0;k<8;k+=2*stride)for(int b=k;b<k+stride;b++){
    float val=a[b];a[b]+=a[b+stride];a[b+stride]=val-a[b+stride];
   }
   float decay=min(.993f,.67f+.276f*space+habitatAudio.tail+.53f*(v[VERBTAIL]-.5f));
   for(int i=0;i<8;i++)fd[i].put(a[i]*decay*.35355339f+(i&4?-.24f:.24f)*(i%2?wet.l:wet.r)+1.e-20f);
   l=(l-input.l)+wet.l*(1-.29f*space)+wetL*space*.89f;r=(r-input.r)+wet.r*(1-.29f*space)+wetR*space*.89f;
   spaceFX.reflect(l,r);
   float side=(l-r)*.5f*(spread-1);l+=side;r-=side;
   lowL+=cut*(l-lowL);lowR+=cut*(r-lowR);highL+=dc*(lowL-highL);highR+=dc*(lowR-highR);
   float g=v[GAIN]*mute*2.227f;
   auto limit=[](float x){return .965f*x/std::sqrt(1+x*x);};
   left[j]=limit((lowL-highL)*g);right[j]=limit((lowR-highR)*g);
   mixer.protect(left[j],right[j],v);
   meter=max(meter*(1-4*dt),max(std::abs(left[j]),std::abs(right[j])));
  }
  if(meter<1.e-12f)meter=0;m.level=meter;
 }
};
}
