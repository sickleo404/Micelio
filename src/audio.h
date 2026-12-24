#pragma once
#include "ui.h"
#include <process.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <mmsystem.h>
#include <avrt.h>
#include <spatialaudioclient.h>
namespace mc {
struct Recorder {
 static constexpr uint32_t capacity=1u<<22;
 std::vector<unsigned char> queue;
 std::atomic<uint32_t> put{0},take{0};
 std::atomic<bool> failed{false},closing{false},active{false};
 SRWLOCK gate=SRWLOCK_INIT;
 HANDLE worker=nullptr;
 FILE* out=nullptr;
 uint32_t size=0,rate=48000;
 Recorder():queue(capacity){}
 ~Recorder(){stop();}
 void header(){
  unsigned char header[44]={'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,0,0,0,0,0,0,0,0,6,0,24,0,'d','a','t','a',0,0,0,0};
  uint32_t end=size+36,bytes=rate*6;
  memcpy(header+4,&end,4);memcpy(header+24,&rate,4);memcpy(header+28,&bytes,4);memcpy(header+40,&size,4);
  if(_fseeki64(out,0,SEEK_SET)!=0||fwrite(header,1,44,out)!=44)failed=true;
 }
 static unsigned __stdcall drain(void* arg){
  auto& r=*static_cast<Recorder*>(arg);
  while(true){
   bool done=r.closing.load();
   uint32_t pos=r.take.load(),n=r.put.load()-pos;
   if(!n){if(done)break;Sleep(8);continue;}
   if(r.size>0xffff0000u-n){r.failed=true;break;}
   uint32_t at=pos%capacity,first=std::min(n,capacity-at);
   if(fwrite(r.queue.data()+at,1,first,r.out)!=first||(first<n&&fwrite(r.queue.data(),1,n-first,r.out)!=n-first)){r.failed=true;break;}
   r.size+=n;r.take=pos+n;
  }return 0;
 }
 bool start(FILE* f,uint32_t sr){
  if(!f)return false;
  size=0;rate=sr;out=f;put=0;take=0;failed=false;closing=false;header();
  if(!failed)worker=(HANDLE)_beginthreadex(nullptr,0,drain,this,0,nullptr);
  if(!worker){fclose(out);out=nullptr;return false;}
  active=true;return true;
 }
 void stop(){
  if(!worker)return;
  AcquireSRWLockExclusive(&gate);active=false;closing=true;ReleaseSRWLockExclusive(&gate);
  WaitForSingleObject(worker,INFINITE);CloseHandle(worker);worker=nullptr;
  header();if(fclose(out))failed=true;out=nullptr;
 }
 void write(const unsigned char* b,uint32_t n){
  if(!active||failed||!TryAcquireSRWLockShared(&gate))return;
  if(active){
   uint32_t pos=put,used=pos-take,at=pos%capacity;
   if(n>capacity-used)failed=true;
   else{
    uint32_t first=std::min(n,capacity-at);
    memcpy(queue.data()+at,b,first);if(first<n)memcpy(queue.data(),b+first,n-first);
    put=pos+n;
   }
  }
  ReleaseSRWLockShared(&gate);
 }
};
struct OutputFormat {
 unsigned rate=48000,channels=2,bytes=2;bool floating=false;
 bool configure(const WAVEFORMATEX& f){
  unsigned type=f.wFormatTag;
  if(type==WAVE_FORMAT_EXTENSIBLE){
   if(f.cbSize<sizeof(WAVEFORMATEXTENSIBLE)-sizeof(f))return false;
   auto& g=reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(f).SubFormat;
   const GUID pcm={1,0,0x10,{0x80,0,0,0xaa,0,0x38,0x9b,0x71}};
   GUID ieee=pcm;ieee.Data1=3;
   if(g==pcm)type=1;else if(g==ieee)type=3;else return false;
  }
  floating=type==3;channels=f.nChannels;bytes=f.wBitsPerSample/8;rate=f.nSamplesPerSec;
  return channels>=2&&channels<=32&&f.nBlockAlign==channels*bytes&&rate>=22050&&rate<=192000&&f.wBitsPerSample==bytes*8&&(floating?bytes==4:type==1&&bytes>=2&&bytes<=4);
 }
 void pack(BYTE* dest,float l,float r)const{
  if(floating){memcpy(dest,&l,4);memcpy(dest+4,&r,4);}
  else{
   int32_t a=int32_t(double(l)*2147483647.),b=int32_t(double(r)*2147483647.);
   memcpy(dest,(BYTE*)&a+4-bytes,bytes);memcpy(dest+bytes,(BYTE*)&b+4-bytes,bytes);
  }
  if(channels>2)memset(dest+2*bytes,0,(channels-2)*bytes);
 }
};
template<class T> struct ComHandle {
 T* p=nullptr;ComHandle()=default;ComHandle(const ComHandle&)=delete;
 ~ComHandle(){if(p)p->Release();}T* operator->()const{return p;}
};
struct SharedEndpoint {
 ComHandle<IMMDeviceEnumerator> devices;ComHandle<IMMDevice> device;
 ComHandle<IAudioClient> client;ComHandle<IAudioRenderClient> sink;UINT32 frames=0;
 bool open(OutputFormat& format,unsigned ms){
  if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&devices.p)))||
     FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device.p))||
     FAILED(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)&client.p)))return false;
  WAVEFORMATEX* mix=nullptr;
  if(FAILED(client->GetMixFormat(&mix)))return false;
  bool ok=format.configure(*mix)&&SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,0,ms*10000LL,0,mix,nullptr));
  CoTaskMemFree(mix);
  return ok&&SUCCEEDED(client->GetBufferSize(&frames))&&frames&&SUCCEEDED(client->GetService(IID_PPV_ARGS(&sink.p)));
 }
};
struct AudioPriority {
 DWORD task=0;HANDLE id=AvSetMmThreadCharacteristicsW(L"Audio",&task);
 AudioPriority(){if(!id)SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);}
 ~AudioPriority(){if(id)AvRevertMmThreadCharacteristics(id);}
};
#include "export.h"
#include "windowsobjects.h"
struct Desktop:Host {
 Recorder rec;Engine synth{model};OutputFormat format;
 static constexpr unsigned block=512;
 HANDLE ready=CreateEventW(nullptr,TRUE,FALSE,nullptr),cancel=CreateEventW(nullptr,TRUE,FALSE,nullptr),thread=nullptr;
 std::atomic<bool> alive{false};std::atomic<unsigned> underruns{0};
 bool preferSpatial=false;
 std::atomic<int> objectCount{-1};
 bool legacy=false,usingWave=false;unsigned latency=120,actual=0;
 int spatialStatus()override{return preferSpatial?objectCount.load():-2;}
 bool recording()override{return rec.active;}
 bool audioProblem()override{return !alive||rec.failed;}
 wstring takePath;
 bool busy=false;
 bool pending()override{return !recording()&&!takePath.empty();}
 void clearTake(){DeleteFileW(takePath.c_str());takePath.clear();rec.failed=false;}
 bool canClose(HWND h)override{
  if(busy)return false;
  if(recording())record(h);
  if(!pending())return true;
  int answer=MessageBoxW(h,L"Save the recording before closing? Choose No to discard it.",L"Micelio",MB_YESNOCANCEL|MB_ICONQUESTION);
  if(answer==IDYES)record(h);
  if(answer==IDNO)clearTake();
  return !pending();
 }
 void record(HWND h)override{
  if(busy)return;
  if(takePath.empty()){
   if(!alive){MessageBoxW(h,L"Reopen the output from the Audio menu.",L"Micelio",MB_ICONWARNING);return;}
   wchar_t dir[MAX_PATH+1]{},tmp[MAX_PATH+1]{};
   DWORD n=GetTempPathW(MAX_PATH,dir);
   if(n&&n<MAX_PATH-14&&GetTempFileNameW(dir,L"Mic",0,tmp)){
    if(rec.start(openDisk(tmp,L"wb"),format.rate)){takePath=tmp;return;}
    DeleteFileW(tmp);
   }
   MessageBoxW(h,L"Cannot start recording. Check your temporary folder and free space.",L"Micelio",MB_ICONWARNING);return;
  }
  busy=true;
  rec.stop();
  if(rec.failed)MessageBoxW(h,L"Capture was interrupted. Save the available audio now.",L"Micelio",MB_ICONWARNING);
  wchar_t file[pathCapacity]=L"Micelio";
  OPENFILENAMEW p{sizeof(p)};p.hwndOwner=h;p.lpstrFile=file;p.nMaxFile=pathCapacity;
  p.lpstrTitle=L"Save recording";
  p.lpstrFilter=L"WAV · 24-bit stereo (*.wav)\0*.wav\0MP3 · 320 kbps stereo (*.mp3)\0*.mp3\0\0";
  p.nFilterIndex=1;p.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_EXPLORER;
  if(GetSaveFileNameW(&p)){
   wstring target=file;
   bool mp3=p.nFilterIndex==2;
   if(target.size()>=4){
    auto ext=target.c_str()+target.size()-4;
    if(!_wcsicmp(ext,L".mp3")||!_wcsicmp(ext,L".wav"))target.resize(target.size()-4);
   }
   target+=mp3?L".mp3":L".wav";
   if(GetFileAttributesW(diskPath(target.c_str()).c_str())==INVALID_FILE_ATTRIBUTES||
      MessageBoxW(h,(L"Replace "+target+L"?").c_str(),L"Micelio",MB_YESNO|MB_DEFBUTTON2)==IDYES){
    Bounce job{takePath,target,mp3,int(rec.rate)};
    if(job.run(h))clearTake();
    else MessageBoxW(h,L"Could not export. Check the destination and free space. MP3 requires libmp3lame.dll beside Micelio.exe. Click Save to retry or choose WAV.",L"Micelio",MB_ICONWARNING);
   }
  }
  busy=false;
 }
 void fill(BYTE* dest,unsigned count,ObjectMix* objects=nullptr){
  float l[block],r[block];BYTE wav[block*6];
  while(count){
   unsigned n=min(count,block);bool capture=rec.active;
   synth.process(l,r,n,model.index(RUN),1,objects);
   for(unsigned i=0;i<n;i++){
    if(dest){format.pack(dest,l[i],r[i]);dest+=format.channels*format.bytes;}
    if(capture){int a=int(l[i]*8388607.f),b=int(r[i]*8388607.f);memcpy(wav+6*i,&a,3);memcpy(wav+6*i+3,&b,3);}
   }
   if(objects){
    objects->bedL+=n;objects->bedR+=n;
    for(auto& buf:objects->buffers)if(buf)buf+=n;
   }
   if(capture)rec.write(wav,n*6);count-=n;
  }
 }
 void started(bool fallback,unsigned frames){
  usingWave=fallback;actual=(frames*1000+format.rate/2)/format.rate;alive=true;SetEvent(ready);
 }
 bool nativeOutput(){
  WindowsObjects endpoint;
  if(!endpoint.open())return false;
  format=OutputFormat{};synth.prepare(48000);
  HANDLE events[]={cancel,endpoint.event};AudioPriority priority;
  bool running=false;
  for(;;){
   DWORD result=WaitForMultipleObjects(2,events,FALSE,1000);
   if(result==WAIT_OBJECT_0)return true;
   if(result!=WAIT_OBJECT_0+1)break;
   UINT32 available=0,frames=0;
   if(FAILED(endpoint.stream->BeginUpdatingAudioObjects(&available,&frames)))break;
   int count=0;
   bool ok=frames&&endpoint.begin(model,frames,available,count);
   if(ok)fill(nullptr,frames,&endpoint.mix);
   if(FAILED(endpoint.stream->EndUpdatingAudioObjects())||!ok)break;
   objectCount=count;
   if(!running){started(false,frames);running=true;}
  }
  // After first playback do not change sample rate under an active recording.
  objectCount=-1;
  return running;
 }
 bool shared(){
  SharedEndpoint ep;if(!ep.open(format,latency))return false;
  synth.prepare(format.rate);
  BYTE* p=nullptr;if(FAILED(ep.sink->GetBuffer(ep.frames,&p)))return false;
  fill(p,ep.frames);
  if(FAILED(ep.sink->ReleaseBuffer(ep.frames,0))||FAILED(ep.client->Start()))return false;
  started(false,ep.frames);AudioPriority priority;
  while(WaitForSingleObject(cancel,4)==WAIT_TIMEOUT){
   UINT32 queued=0;if(FAILED(ep.client->GetCurrentPadding(&queued))||queued>ep.frames)break;
   if(!queued)++underruns;unsigned free=ep.frames-queued;if(!free)continue;
   if(FAILED(ep.sink->GetBuffer(free,&p)))break;
   fill(p,free);if(FAILED(ep.sink->ReleaseBuffer(free,0)))break;
  }
  ep.client->Stop();return true;
 }
 bool waveOut(){
  constexpr unsigned frames=480;unsigned blocks=latency/10;
  std::vector<short> samples(blocks*frames*2);std::vector<WAVEHDR> hdr(blocks);
  format=OutputFormat{};synth.prepare(format.rate);
  WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};HWAVEOUT wave=nullptr;
  HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!event)return false;
  if(waveOutOpen(&wave,WAVE_MAPPER,&fmt,(DWORD_PTR)event,0,CALLBACK_EVENT)){CloseHandle(event);return false;}
  bool ok=!waveOutPause(wave);
  for(unsigned i=0;ok&&i<blocks;i++){
   WAVEHDR& h=hdr[i];h.lpData=(LPSTR)(samples.data()+i*frames*2);h.dwBufferLength=frames*4;
   if(waveOutPrepareHeader(wave,&h,sizeof h)){ok=false;break;}
   fill((BYTE*)h.lpData,frames);if(waveOutWrite(wave,&h,sizeof h))ok=false;
  }
  if(ok&&!waveOutRestart(wave)){
   started(true,blocks*frames);AudioPriority priority;unsigned i=0;HANDLE wait[]={cancel,event};
   while(WaitForSingleObject(cancel,0)==WAIT_TIMEOUT){
    auto& h=hdr[i];
    if(h.dwFlags&WHDR_INQUEUE){
     auto r=WaitForMultipleObjects(2,wait,FALSE,8);if(r==WAIT_OBJECT_0||r==WAIT_FAILED)break;continue;
    }
    if(!(hdr[(i+blocks-1)%blocks].dwFlags&WHDR_INQUEUE))++underruns;
    fill((BYTE*)h.lpData,frames);if(waveOutWrite(wave,&h,sizeof h))break;i=(i+1)%blocks;
   }
  }else ok=false;
  waveOutReset(wave);for(auto& h:hdr)if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(wave,&h,sizeof h);
  waveOutClose(wave);CloseHandle(event);return ok;
 }
 static unsigned __stdcall loop(void* arg){
  auto& self=*static_cast<Desktop*>(arg);
  HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
  if(self.legacy||FAILED(hr))self.waveOut();
  else if(!(self.preferSpatial&&self.nativeOutput())&&!self.shared())self.waveOut();
  self.alive=false;self.model.running=false;SetEvent(self.ready);if(SUCCEEDED(hr))CoUninitialize();return 0;
 }
 void closeDevice(){
  if(!thread)return;SetEvent(cancel);WaitForSingleObject(thread,INFINITE);CloseHandle(thread);thread=nullptr;
 }
 bool init(){
  closeDevice();objectCount=-1;if(!ready||!cancel)return false;ResetEvent(ready);ResetEvent(cancel);underruns=0;
  thread=(HANDLE)_beginthreadex(nullptr,0,loop,this,0,nullptr);
  return thread&&WaitForSingleObject(ready,INFINITE)==WAIT_OBJECT_0&&alive;
 }
 void audioMenu(HWND h)override{
  HMENU menu=CreatePopupMenu();
  int objects=objectCount;
  wstring line=alive?wstring(objects>=0?L"Windows Spatial Sound":usingWave?L"WaveOut":L"WASAPI")+L"   ·   "+num(format.rate)+L" Hz   ·   "+num(actual)+L" ms":L"Output unavailable";
  AppendMenuW(menu,MF_GRAYED,0,line.c_str());
  AppendMenuW(menu,MF_GRAYED,0,(L"Buffer underruns   "+num(underruns.load())).c_str());AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  AppendMenuW(menu,MF_STRING|(preferSpatial?MF_CHECKED:0),6,L"Windows Spatial Sound  ·  Sonic / DTS");
  if(objects>=0)AppendMenuW(menu,MF_GRAYED,0,(num(objects)+L" dynamic objects  ·  "+num(model.count())+L" nodes").c_str());
  else if(preferSpatial)AppendMenuW(menu,MF_GRAYED,0,L"Unavailable  ·  stereo fallback");
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  const unsigned options[]={50,120,240};const wchar_t* labels[]={L"Fast   50 ms",L"Stable   120 ms",L"Extra   240 ms"};
  for(int i=0;i<3;i++)AppendMenuW(menu,MF_STRING|(!preferSpatial&&latency==options[i]?MF_CHECKED:0),i+1,labels[i]);
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  AppendMenuW(menu,MF_STRING|(legacy?MF_CHECKED:0),4,L"WaveOut compatibility");
  AppendMenuW(menu,MF_STRING,5,L"Reopen default output");
  RECT r{};GetClientRect(h,&r);UI::Viewport view;view.fit(r.right,r.bottom,IsZoomed(h)||(r.right>=1160&&r.bottom>=800)||!(GetWindowLongPtrW(h,GWL_STYLE)&WS_CAPTION));POINT pt=view.device(792,67);ClientToScreen(h,&pt);
  int result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,h,nullptr);
  DestroyMenu(menu);if(!result)return;
  if(recording()){MessageBoxW(h,L"Stop recording with REC first.",L"Micelio",MB_ICONINFORMATION);return;}
  closeDevice();
  if(result<=3){latency=options[result-1];preferSpatial=false;legacy=false;}
  if(result==4){legacy=!legacy;preferSpatial=false;}
  if(result==6){preferSpatial=!preferSpatial;legacy=false;}
  if(!init())MessageBoxW(h,L"Check the default Windows output and select Reopen default output.",L"Micelio",MB_ICONWARNING);
  else if(preferSpatial&&objectCount<0)MessageBoxW(h,L"Stereo fallback is active. In Windows Settings > System > Sound, select your default output and enable Windows Sonic for Headphones or DTS Headphone:X under Spatial sound. Then choose Audio > Reopen default output.",L"Micelio",MB_ICONINFORMATION);
 }
 ~Desktop(){closeDevice();if(ready)CloseHandle(ready);if(cancel)CloseHandle(cancel);}
};
}
