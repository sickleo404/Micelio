#pragma once
// Included from model.h. Keep the 782 existing host IDs intact.
enum { FIELD_ON=V35, FIELD_POS, FIELD_SPEED, FIELD_GRAIN, FIELD_PITCH, FIELD_REV, FIELD_ODDS, FIELD_VOL, FIELD_AUTO,
 BIO_SENS,BIO_GAP,BIO_LOW,BIO_HIGH,BIO_LEVEL,BIO_CC,BIO_CSV, TUNE_A,TUNE_DIV,TUNE_CENT,FIELD_NODES=TUNE_CENT+12,NP=FIELD_NODES+N };
constexpr int fieldNode(int i){return FIELD_NODES+i;}
constexpr const wchar_t* fieldNames[]={L"Campione attivo",L"Posizione",L"Velocità",L"Grano",L"Intonazione",L"Inverso",L"Probabilità",L"Volume WAV",L"Automatico",
 L"Sensibilità",L"Intervallo",L"Minimo",L"Massimo",L"Intensità",L"Controller MIDI",L"CSV Biodata",L"La4",L"Divisioni ottava"};
constexpr float initialField[]={0,0,.5f,.45f,.5f,0,1,.65f,1,.75f,.2f,0,1,.72f,1.f/127,0,.5f,7.f/48};
constexpr float fieldSpeed(float v){return 4*v*v;}
constexpr float fieldMs(float v){return 30+970*v*v;}
constexpr int bioWait(float v){return 60+int(1940*v);}
struct Recording{
 unsigned rate=0;
 std::vector<std::array<float,2>> frames;
 std::vector<unsigned char> original;
 float peaks[196]{};
};
using SamplePtr=std::shared_ptr<const Recording>;
constexpr size_t wavMax=48*1024*1024;
inline SamplePtr decodeWave(std::vector<unsigned char> bytes){
 size_t len=bytes.size();
 if(len<44||len>wavMax||memcmp(bytes.data(),"RIFF",4)||memcmp(bytes.data()+8,"WAVE",4))return {};
 auto read=[&](size_t i,int n){uint32_t x=0;for(int j=0;j<n;j++)x|=uint32_t(bytes[i+j])<<(8*j);return x;};
 size_t end=8ull+read(4,4);if(end>len)return {};
 unsigned fmt=0,ch=0,rate=0,bits=0,stride=0;size_t audio=0,size=0;
 for(size_t pos=12;pos+8<=end;){
  auto tag=bytes.data()+pos;size_t n=read(pos+4,4);pos+=8;
  if(n>end-pos)return {};
  if(!memcmp(tag,"fmt ",4)&&n>=16){
   fmt=read(pos,2);ch=read(pos+2,2);rate=read(pos+4,4);stride=read(pos+12,2);bits=read(pos+14,2);
   if(fmt==65534&&n>=40)fmt=read(pos+24,4);
  }else if(!memcmp(tag,"data",4)){audio=pos;size=n;}
  pos+=n+(n&1);
 }
 if(rate<8000||rate>192000||(ch!=1&&ch!=2)||!size||
   !((fmt==1&&(bits==8||bits==16||bits==24||bits==32))||(fmt==3&&bits==32))||
   stride!=ch*(bits/8)||size%stride||size/stride<8||size/stride>60*rate)return {};
 auto clip=std::make_shared<Recording>();clip->rate=rate;clip->frames.resize(size/stride);
 for(size_t i=0;i<clip->frames.size();i++){
  auto& v=clip->frames[i];
  for(unsigned j=0;j<ch;j++){
   uint32_t raw=read(audio+i*stride+j*(bits/8),bits/8);float f;
   if(fmt==3)memcpy(&f,&raw,4);
   else f=bits==8?(int(raw)-128)/128.f:int32_t(raw<<(32-bits))/2147483648.f;
   if(!std::isfinite(f))return {};
   v[j]=std::clamp(f,-1.f,1.f);
  }
  if(ch==1)v[1]=v[0];
  auto& peak=clip->peaks[i*196/clip->frames.size()];peak=max(peak,max(fabsf(v[0]),fabsf(v[1])));
 }
 clip->original=std::move(bytes);return clip;
}
struct Tuning{
 float reference=440;int divisions=12;float cents[12]{};
 void set(const std::atomic<float>* p){
  reference=400+80*p[TUNE_A];divisions=5+step(p[TUNE_DIV],48);
  for(int i=0;i<12;i++)cents[i]=200*p[TUNE_CENT+i]-100;
 }
 float pitch(int note)const{
  int k=std::clamp(note,-128,255);
  return 69+12.f*std::round((k-69)*divisions/12.f)/divisions+cents[(k%12+12)%12]*.01f;
 }
 float frequency(int note)const{return reference*std::exp2((pitch(note)-69)/12.f);}
};
// Scoped to each processing call so DAW instances never share a tuning.
inline thread_local const Tuning* activeTuning=nullptr;
struct TuningScope{
 const Tuning* before=activeTuning;
 explicit TuningScope(const Tuning& t){activeTuning=&t;}
 ~TuningScope(){activeTuning=before;}
};
