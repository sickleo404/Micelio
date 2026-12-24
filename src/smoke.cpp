#include "vst.h"
#include <windows.h>
#include "model.h"
#include <cassert>
struct Stream final:IBStream {
 unsigned char data[100000];int pos=0,n=0;
 uint32 addRef()override{return 1;}uint32 release()override{return 1;}
 tresult queryInterface(const TUID,void**)override{return kNoInterface;}
 tresult read(void* b,int32 size,int32* nr)override{int cnt=std::min(n-pos,size);memcpy(b,data+pos,cnt);pos+=cnt;*nr=cnt;return kResultOk;}
 tresult write(void* b,int32 size,int32* nr)override{assert(size<int(sizeof data));memcpy(data,b,size);n=*nr=size;return kResultOk;}
 tresult seek(int64,int32,int64*)override{return kNotImplemented;}
 tresult tell(int64* p)override{*p=pos;return kResultOk;}
};
struct List final:IEventList{
 uint32 addRef()override{return 1;}uint32 release()override{return 1;}
 tresult queryInterface(const TUID,void**)override{return kNoInterface;}
 int32 getEventCount()override{return 1;}
 tresult getEvent(int32,Event& e)override{e.type=Event::kNoteOnEvent;e.sampleOffset=230;e.noteOn.pitch=60;e.noteOn.velocity=.9f;return kResultOk;}
 tresult addEvent(Event&)override{return kResultFalse;}
};
int main(int argc,char** argv){
 SetErrorMode(SEM_NOGPFAULTERRORBOX);CoInitialize(nullptr);
 auto lib=LoadLibraryA(argc>1?argv[1]:"../dist/Micelio.vst3/Contents/x86_64-win/Micelio.vst3");assert(lib);
 assert(((bool(*)())GetProcAddress(lib,"InitDll"))());
 auto* f=((IPluginFactory*(*)())GetProcAddress(lib,"GetPluginFactory"))();assert(f&&f->countClasses()==1);
 PClassInfo info;assert(f->getClassInfo(0,&info)==kResultOk);
 IComponent* c=nullptr;assert(f->createInstance(info.cid,IComponent_iid,(void**)&c)==kResultOk&&c);
 assert(c->initialize(nullptr)==kResultOk);
 IEditController* ctrl=nullptr;IAudioProcessor* dsp=nullptr;
 assert(c->queryInterface(IEditController_iid,(void**)&ctrl)==kResultOk&&ctrl);
 assert(c->queryInterface(IAudioProcessor_iid,(void**)&dsp)==kResultOk&&dsp);
 assert(ctrl->getParameterCount()==mc::NP);
 for(int i=0;i<mc::NP;i++){
  ParameterInfo p{};assert(ctrl->getParameterInfo(i,p)==kResultOk&&p.id==unsigned(i)&&p.title[0]);
  String128 s{};assert(ctrl->getParamStringByValue(i,ctrl->getParamNormalized(i),s)==kResultOk&&s[0]);
  ParamValue decoded=0;
  assert(ctrl->getParamValueByString(i,s,decoded)==kResultOk);
  assert(fabs(ctrl->getParamNormalized(i)-decoded)<.018);
 }
 ctrl->setParamNormalized(mc::lab(mc::PADBUS,mc::WOW),1);
 ctrl->setParamNormalized(mc::chain(mc::PADBUS),1);
 Stream stream;ctrl->setParamNormalized(mc::MUTATION,.78);
 ctrl->setParamNormalized(mc::ECO,3./7.);ctrl->setParamNormalized(mc::AMOUNT,.81);ctrl->setParamNormalized(mc::IDENTITY,.86);
 assert(c->getState(&stream)==kResultOk);ctrl->setParamNormalized(mc::MUTATION,.1);
 ctrl->setParamNormalized(mc::chain(mc::PADBUS),0);ctrl->setParamNormalized(mc::lab(mc::PADBUS,mc::WOW),0);
 ctrl->setParamNormalized(mc::ECO,0);ctrl->setParamNormalized(mc::IDENTITY,.13);
 assert(c->setState(&stream)==kResultOk&&fabs(ctrl->getParamNormalized(mc::MUTATION)-.78)<.00001);
 assert(fabs(ctrl->getParamNormalized(mc::ECO)-3./7.)<.00001&&fabs(ctrl->getParamNormalized(mc::AMOUNT)-.81)<.00001);
 assert(fabs(ctrl->getParamNormalized(mc::IDENTITY)-.86)<.00001);
 assert(ctrl->getParamNormalized(mc::chain(mc::PADBUS))==1&&ctrl->getParamNormalized(mc::lab(mc::PADBUS,mc::WOW))==1);
 printf("State %d bytes, %d params\n",stream.n,mc::NP);
 auto* ui=ctrl->createView(ViewType::kEditor);assert(ui);ViewRect r;assert(ui->getSize(&r)==kResultOk);
 auto host=CreateWindowA("STATIC","Host",WS_VISIBLE|WS_OVERLAPPEDWINDOW,10,10,r.getWidth(),r.getHeight(),nullptr,nullptr,GetModuleHandleA(nullptr),nullptr);
 assert(host&&ui->attached(host,kPlatformTypeHWND)==kResultOk);
 HWND ed=FindWindowExA(host,nullptr,"MicelioSynthUI410",nullptr);assert(ed);
 auto click=[&](int x){
  SendMessageW(ed,WM_PAINT,0,0);
  SendMessageW(ed,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,111));
  SendMessageW(ed,WM_LBUTTONUP,0,MAKELPARAM(x,111));
 };
 auto habitat=ctrl->getParamNormalized(mc::ECO),gain=ctrl->getParamNormalized(mc::GAIN);
 click(181);assert(ctrl->getParamNormalized(mc::ECO)!=habitat&&ctrl->getParamNormalized(mc::GAIN)==gain);
 click(266);assert(ctrl->getParamNormalized(mc::ECO)==habitat);
 puts("VST randomize and undo OK");
 click(1101);SendMessageW(ed,WM_PAINT,0,0);
 SendMessageW(ed,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(876,369));
 SendMessageW(ed,WM_LBUTTONUP,0,MAKELPARAM(876,369));
 assert(ctrl->getParamNormalized(mc::lab(mc::LEADBUS,mc::BLUR))==1);
 for(int e=0;e<mc::LAB_COUNT;e++)ctrl->setParamNormalized(mc::lab(mc::PADBUS,e),1);
 puts("VST Lab, order and parameters OK");
 for(int sr:{44100,48000,96000}){
  ProcessSetup cfg{};cfg.sampleRate=sr;cfg.maxSamplesPerBlock=512;cfg.symbolicSampleSize=kSample32;
  assert(dsp->setupProcessing(cfg)==kResultOk);c->setActive(true);dsp->setProcessing(true);
  ProcessContext ctx{};ctx.tempo=103;ctx.sampleRate=sr;
  ProcessData d{};AudioBusBuffers buf{};float l[512]{},right[512]{};float* pair[]={l,right};buf.channelBuffers32=pair;buf.numChannels=2;
  d.processContext=&ctx;d.numOutputs=1;d.outputs=&buf;d.numSamples=512;d.symbolicSampleSize=kSample32;
  List events;d.inputEvents=&events;assert(dsp->process(d)==kResultOk);
  for(int j=0;j<230;j++)assert(fabs(l[j])<1e-8);
  assert(fabs(l[511])>1.e-6);d.inputEvents=nullptr;ctx.state=ProcessContext::kPlaying|ProcessContext::kTempoValid;
  double sum=0;
  ctrl->setParamNormalized(mc::ch(mc::ARP,mc::POWER),1);
  ctrl->setParamNormalized(mc::ch(mc::DRUMS,mc::POWER),1);
  ctrl->setParamNormalized(mc::SHIM,.75);
  ctrl->setParamNormalized(mc::PROG,1);
  for(int i=0;i<sr/256;i++){
   if(i%20==0)ctrl->setParamNormalized(mc::ECO,((i/20)%8)/7.);
   assert(dsp->process(d)==kResultOk);
   for(int j=0;j<512;j++){assert(fabs(l[j])<1&&fabs(right[j])<1);sum+=l[j]*l[j]+right[j]*right[j];}
   if(i%120==0){MSG msg;for(int cnt=0;cnt<4&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);cnt++){TranslateMessage(&msg);DispatchMessageW(&msg);}}
  }
  printf("VST stereo %d Hz, RMS %.6f\n",sr,sqrt(sum/(4*sr)));assert(sum>10);
  dsp->setProcessing(false);c->setActive(false);
 }
 ui->removed();ui->release();DestroyWindow(host);dsp->release();ctrl->release();c->terminate();c->release();f->release();
 assert(((bool(*)())GetProcAddress(lib,"ExitDll"))());FreeLibrary(lib);CoUninitialize();puts("VST OK");
}
