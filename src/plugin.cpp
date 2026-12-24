#include "vst.h"
#include "ui.h"
using namespace mc;
static const TUID cid=INLINE_UID(0x56A7405F,0xF9D4422C,0xBD12D867,0x6B88EA38);
#define MATCH(T) (!memcmp(iid,T##_iid,16))
#define OBJECT(T) std::atomic<uint32> refs{1};uint32 addRef()override{return ++refs;} uint32 release()override{uint32 n=--refs;if(!n)delete static_cast<T*>(this);return n;}
template<size_t L> static void copy16(TChar (&out)[L],const std::wstring& s){
 size_t i=0;for(;i+1<L&&i<s.size();i++)out[i]=TChar(s[i]);out[i]=0;
}
class Editor final:public IPlugView{
 IComponent* owner;
 UI ui;
public:
 Editor(Host& host,IComponent* c):owner(c),ui(host){owner->addRef();}
 ~Editor(){ui.close();owner->release();}
 OBJECT(Editor)
 tresult queryInterface(const TUID iid,void** out)override{
  if(!out)return kInvalidArgument;*out=nullptr;
  if(!MATCH(FUnknown)&&!MATCH(IPlugView))return kNoInterface;
  *out=static_cast<IPlugView*>(this);addRef();return kResultOk;
 }
 tresult isPlatformTypeSupported(FIDString type)override{return type&&!strcmp(type,kPlatformTypeHWND)?kResultTrue:kResultFalse;}
 tresult attached(void* parent,FIDString type)override{
  if(!parent||ui.win||isPlatformTypeSupported(type)!=kResultTrue)return kResultFalse;
  return ui.open((HWND)parent)?kResultTrue:kResultFalse;
 }
 tresult removed()override{ui.close();return kResultTrue;}
 tresult onWheel(float)override{return kResultFalse;}
 tresult onKeyDown(char16 c,int16,int16 mods)override{
  if(mods||!c)return kResultFalse;
  const wchar_t* key=wcschr(letters,towupper(c));if(!key)return kResultFalse;
  ui.play(int(key-letters));return kResultTrue;
 }
 tresult onKeyUp(char16,int16,int16)override{return kResultFalse;}
 tresult getSize(ViewRect* r)override{if(!r)return kInvalidArgument;*r=ViewRect(0,0,W,H);return kResultTrue;}
 tresult onSize(ViewRect* r)override{return r&&r->getWidth()==W&&r->getHeight()==H?kResultTrue:kResultFalse;}
 tresult onFocus(TBool)override{return kResultTrue;}
 tresult setFrame(IPlugFrame*)override{return kResultTrue;}
 tresult canResize()override{return kResultFalse;}
 tresult checkSizeConstraint(ViewRect* r)override{if(!r)return kInvalidArgument;r->right=r->left+W;r->bottom=r->top+H;return kResultTrue;}
};
class Plugin final:public IComponent,public IAudioProcessor,public IEditController,public IProcessContextRequirements,public Host {
 Engine engine{model};
 IComponentHandler* handler=nullptr;
 float defaults[NP]{};
 bool ready=false;
 void prepare(double rate){engine.prepare(rate);ready=true;}
public:
 Plugin(){model.p[SYNC]=1;for(int i=0;i<NP;i++)defaults[i]=model.p[i];}
 ~Plugin(){setComponentHandler(nullptr);}
 OBJECT(Plugin)
 bool plugin()override{return true;}
 void edit(int id,float x,int stage)override{
  if(!handler)return;
  if(!stage||stage==1)handler->beginEdit(id);
  if(!stage||stage==2)handler->performEdit(id,x);
  if(!stage||stage==3)handler->endEdit(id);
 }
 void dirty()override{
  IComponentHandler2* h=nullptr;
  if(handler&&handler->queryInterface(IComponentHandler2_iid,(void**)&h)==kResultOk&&h){h->setDirty(true);h->release();}
 }
 tresult queryInterface(const TUID iid,void** out)override{
  if(!out||!iid)return kInvalidArgument;
  if(MATCH(FUnknown)||MATCH(IPluginBase)||MATCH(IComponent))*out=static_cast<IComponent*>(this);
  else if(MATCH(IAudioProcessor))*out=static_cast<IAudioProcessor*>(this);
  else if(MATCH(IEditController))*out=static_cast<IEditController*>(this);
  else if(MATCH(IProcessContextRequirements))*out=static_cast<IProcessContextRequirements*>(this);
  else{*out=nullptr;return kNoInterface;}
  addRef();return kResultOk;
 }
 tresult initialize(FUnknown*)override{return kResultOk;}
 tresult terminate()override{setComponentHandler(nullptr);ready=false;return kResultOk;}
 tresult getControllerClassId(TUID)override{return kResultFalse;}
 tresult setIoMode(IoMode)override{return kResultOk;}
 int32 getBusCount(MediaType type,BusDirection dir)override{return (type==kAudio&&dir==kOutput)||(type==kEvent&&dir==kInput);}
 tresult getBusInfo(MediaType type,BusDirection dir,int32 index,BusInfo& bus)override{
  if(index||!getBusCount(type,dir))return kInvalidArgument;
  bus={};bus.mediaType=type;bus.direction=dir;bus.channelCount=type==kAudio?2:16;
  copy16(bus.name,type==kAudio?L"Stereo":L"MIDI");bus.busType=kMain;bus.flags=BusInfo::kDefaultActive;return kResultOk;
 }
 tresult getRoutingInfo(RoutingInfo&,RoutingInfo&)override{return kNotImplemented;}
 tresult activateBus(MediaType type,BusDirection dir,int32 index,TBool)override{return !index&&getBusCount(type,dir)?kResultOk:kInvalidArgument;}
 tresult setActive(TBool active)override{if(active&&!ready)prepare(44100);if(!active)model.running=false;return kResultOk;}
 tresult setState(IBStream* stream)override{
  if(!stream)return kInvalidArgument;
  bool ok=loadBank(model,false,[&](void* data,int n){
   int total=0;
   while(total<n){
    int32 got=0;auto result=stream->read((char*)data+total,n-total,&got);
    if(got<0||got>n-total)return -1;
    total+=got;if(!got||result!=kResultOk)break;
   }
   return total;
  },[]{return true;});
  return ok?kResultOk:kResultFalse;
 }
 tresult setComponentState(IBStream* stream)override{return setState(stream);}
 tresult getState(IBStream* stream)override{
  if(!stream)return kInvalidArgument;
  auto room=model.spatial.save();
  return writeBank(model.save(),model.clip(),[&](const void* data,int n){
   int32 got=0;return stream->write(const_cast<void*>(data),n,&got)==kResultOk&&got==n;
  },&room)?kResultOk:kResultFalse;
 }
 tresult setBusArrangements(SpeakerArrangement*,int32 ni,SpeakerArrangement* out,int32 no)override{
  return ni==0&&no==1&&out&&*out==SpeakerArr::kStereo?kResultTrue:kResultFalse;
 }
 tresult getBusArrangement(BusDirection dir,int32 index,SpeakerArrangement& a)override{
  if(index||dir!=kOutput)return kInvalidArgument;a=SpeakerArr::kStereo;return kResultOk;
 }
 tresult canProcessSampleSize(int32 size)override{return size==kSample32?kResultTrue:kResultFalse;}
 uint32 getLatencySamples()override{return 0;}
 uint32 getTailSamples()override{return kInfiniteTail;}
 uint32 getProcessContextRequirements()override{return kNeedTempo|kNeedTransportState;}
 tresult setupProcessing(ProcessSetup& s)override{
  if(!(s.sampleRate>=8000&&s.sampleRate<=384000)||s.symbolicSampleSize!=kSample32)return kResultFalse;
  prepare(s.sampleRate);return kResultOk;
 }
 tresult setProcessing(TBool processing)override{if(!processing)model.running=false;return kResultOk;}
 tresult process(ProcessData& d)override{
  if(auto* changes=d.inputParameterChanges){
   for(int i=0;i<changes->getParameterCount();i++){
    auto* q=changes->getParameterData(i);if(!q||!q->getPointCount())continue;
    int32 off=0;ParamValue v=0;
    if(q->getPoint(q->getPointCount()-1,off,v)==kResultOk)setParamNormalized(q->getParameterId(),v);
   }
  }
  if(d.numSamples<=0||d.numOutputs==0)return kResultOk;
  if(!ready||d.symbolicSampleSize!=kSample32||!d.outputs||d.outputs[0].numChannels!=2)return kResultFalse;
  auto** out=d.outputs[0].channelBuffers32;if(!out||!out[0]||!out[1])return kResultFalse;
  bool run=model.index(RUN);float speed=1;
  if(auto* ctx=d.processContext;model.index(SYNC)&&ctx){
   run=ctx->state&ProcessContext::kPlaying;
   if((ctx->state&ProcessContext::kTempoValid)&&std::isfinite(ctx->tempo))speed=std::clamp(float(ctx->tempo/80.),.35f,3.f);
  }
  d.outputs[0].silenceFlags=0;
  int32 cursor=0;
  auto render=[&](int32 end){if(end>cursor){engine.process(out[0]+cursor,out[1]+cursor,end-cursor,run,speed);cursor=end;}};
  if(auto* list=d.inputEvents)for(int j=0;j<list->getEventCount();j++){
   Event e{};if(list->getEvent(j,e)!=kResultOk||e.type!=Event::kNoteOnEvent)continue;
   if(e.noteOn.pitch<0||e.noteOn.pitch>127||!(e.noteOn.velocity>0&&e.noteOn.velocity<=1))continue;
   render(std::clamp(e.sampleOffset,cursor,d.numSamples));engine.midi(e.noteOn.pitch,e.noteOn.velocity);
  }
  render(d.numSamples);return kResultOk;
 }
 int32 getParameterCount()override{return NP;}
 tresult getParameterInfo(int32 i,ParameterInfo& a)override{
  if(i<0||i>=NP)return kInvalidArgument;a={};a.id=i;copy16(a.title,mc::title(i));copy16(a.shortTitle,mc::title(i));
  a.stepCount=steps[i];a.defaultNormalizedValue=defaults[i];a.flags=ParameterInfo::kCanAutomate;
  if(i==BYPASS)a.flags|=ParameterInfo::kIsBypass;return kResultOk;
 }
 tresult getParamStringByValue(ParamID i,ParamValue v,String128 s)override{
  if(i>=NP||!s||!std::isfinite(v))return kInvalidArgument;auto value=mc::display(i,unit(float(v)));
  int j=0;for(;j<127&&j<int(value.size());j++)s[j]=TChar(value[j]);s[j]=0;return kResultOk;
 }
 tresult getParamValueByString(ParamID i,TChar* s,ParamValue& v)override{
  if(i>=NP||!s)return kInvalidArgument;wstring str;for(int j=0;j<127&&s[j];j++)str+=wchar_t(s[j]);
  if(i>=V32&&i<LAB_NODES&&labEffect(i)==LAB_COUNT){
   if(str.size()!=LAB_COUNT)return kResultFalse;
   LabOrder seq{};int mask=0;for(int j=0;j<LAB_COUNT;j++){
    int k=int(str[j])-49;if(k<0||k>=LAB_COUNT||(mask&(1<<k)))return kResultFalse;mask|=1<<k;seq[j]=k;
   }
   v=double(encodeOrder(seq))/steps[i];return kResultOk;
  }
  if(steps[i]&&i!=SEED){
   for(int j=0;j<=steps[i];j++)if(mc::display(i,float(j)/steps[i])==str){v=double(j)/steps[i];return kResultOk;}
  }
  if(i>=MIX&&i<VOLUMES&&(i-MIX)%CFIELDS==CPAN&&str==L"Center"){v=.5;return kResultOk;}
  wchar_t* end=nullptr;double x=wcstod(str.c_str(),&end);
  if(end==str.c_str()||!std::isfinite(x))return kResultFalse;
  if(i>=V32&&i<LAB_NODES&&labField(i)==L_A){
   int e=labEffect(i);x=(x-labUnits(e,0))/(labUnits(e,1)-labUnits(e,0));
   if(e==RESONATOR)x=std::sqrt(std::max(0.,x));
  }else if(i>=V32&&i<LAB_NODES&&labEffect(i)==REVERSE&&labField(i)==L_B)x/=78.;
  else if(i==FIELD_SPEED)x=std::sqrt(std::max(0.,x/4));
  else if(i==FIELD_GRAIN)x=std::sqrt(std::max(0.,(x-30)/970));
  else if(i==FIELD_PITCH)x=(x+24)/48;
  else if(i==BIO_GAP)x=(x-60)/1940;
  else if(i==TUNE_A)x=(x-400)/80;
  else if(i>=TUNE_CENT&&i<FIELD_NODES)x=(x+100)/200;
  else if(i==SEED)x=(x-1)/9998.;
  else if(i==CEILING)x=(x+12)/11.7;
  else if(i==THRESH)x=(x+42)/36.;
  else if(i==LFOSEC||i==GAP||i==PROGTIME||i==FADE||i==SWELLTIME||i==RING||(i>=MIX&&i<VOLUMES&&(i-MIX)%CFIELDS==CYCLE))
   x=(x-mappedSeconds(i,0))/(mappedSeconds(i,1)-mappedSeconds(i,0));
  else if(i>=MIX&&i<VOLUMES&&(i-MIX)%CFIELDS==CPAN)x=.5+(str.find(L" L")!=wstring::npos?-1:1)*x/200;
  else if(fxParam(i)&&fxField(i)==LENGTH)x=std::sqrt(std::max(0.,(x-12)/208));
  else x/=steps[i]?steps[i]:100;
  v=std::clamp(x,0.,1.);return kResultOk;
 }
 ParamValue normalizedParamToPlain(ParamID i,ParamValue x)override{return i<NP&&steps[i]?step(x,steps[i]):x;}
 ParamValue plainParamToNormalized(ParamID i,ParamValue x)override{return i<NP&&steps[i]?unit(x/steps[i]):x;}
 ParamValue getParamNormalized(ParamID i)override{return i<NP?model.p[i].load():0;}
 tresult setParamNormalized(ParamID i,ParamValue x)override{
  if(i>=NP||!std::isfinite(x))return kInvalidArgument;
  model.p[i]=steps[i]?step(float(x),steps[i])/float(steps[i]):unit(float(x));return kResultOk;
 }
 tresult setComponentHandler(IComponentHandler* h)override{
  if(h)h->addRef();if(handler)handler->release();handler=h;return kResultOk;
 }
 IPlugView* createView(FIDString type)override{return type&&!strcmp(type,ViewType::kEditor)?new Editor(*this,this):nullptr;}
};
class Factory final:public IPluginFactory2{
public:
 OBJECT(Factory)
 tresult queryInterface(const TUID iid,void** out)override{
  if(!out)return kInvalidArgument;*out=nullptr;
  if(!MATCH(FUnknown)&&!MATCH(IPluginFactory)&&!MATCH(IPluginFactory2))return kNoInterface;
  *out=static_cast<IPluginFactory2*>(this);addRef();return kResultOk;
 }
 tresult getFactoryInfo(PFactoryInfo* info)override{
  if(!info)return kInvalidArgument;*info=PFactoryInfo("Micelio","","",PFactoryInfo::kUnicode);return kResultOk;
 }
 int32 countClasses()override{return 1;}
 tresult getClassInfo(int32 i,PClassInfo* info)override{
  if(i||!info)return kInvalidArgument;*info=PClassInfo(cid,PClassInfo::kManyInstances,kVstAudioEffectClass,"Micelio");return kResultOk;
 }
 tresult getClassInfo2(int32 i,PClassInfo2* info)override{
  if(i||!info)return kInvalidArgument;
  *info=PClassInfo2(cid,PClassInfo::kManyInstances,kVstAudioEffectClass,"Micelio",0,"Instrument|Synth","Micelio","4.3.1",kVstVersionString);return kResultOk;
 }
 tresult createInstance(FIDString cls,FIDString iid,void** out)override{
  if(!out||!cls||!iid)return kInvalidArgument;*out=nullptr;if(memcmp(cls,cid,16))return kNoInterface;
  auto* p=new Plugin;auto r=p->queryInterface(iid,out);p->release();return r;
 }
};
extern "C" {
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH)mc::module=dll;return TRUE;}
__declspec(dllexport) bool InitDll(){return true;}
__declspec(dllexport) bool ExitDll(){UnregisterClassW(L"MicelioSynthUI431",mc::module);return true;}
__declspec(dllexport) IPluginFactory* GetPluginFactory(){return new Factory;}
}
