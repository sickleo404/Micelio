#include "audio.h"
#include <cassert>
using namespace mc;
int main(){
 SetErrorMode(SEM_NOGPFAULTERRORBOX);mc::module=GetModuleHandleW(nullptr);CoInitialize(nullptr);setbuf(stdout,nullptr);
 auto d=std::make_unique<Desktop>();UI u(*d);auto& m=d->model;assert(u.open());
 auto h=u.win;UpdateWindow(h);
 RECT before{},after{};GetWindowRect(h,&before);
 for(auto s:{0,1}){
  if(s)ShowWindow(h,SW_MAXIMIZE);
  SendMessageW(h,WM_KEYDOWN,VK_F11,0);UpdateWindow(h);
  assert(u.full&&u.view.w>0&&u.view.h>0);
  auto click=[&](int x,int y){auto pt=u.view.device(x,y);LPARAM l=MAKELPARAM(pt.x,pt.y);
   SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,l);SendMessageW(h,WM_LBUTTONUP,0,l);UpdateWindow(h);};
  assert(u.wide()&&u.pw==u.view.w&&u.ph==u.view.h);
  int keys=0;for(int j=0;j<u.nHits;j++)if(u.hits[j].id>=UI::PIANO)keys++;
  assert(keys==88);
  assert(u.hit(49,751).id==UI::PIANO+21&&u.hit(63,696).id==UI::PIANO+22&&u.hit(1104,751).id==UI::PIANO+108);
  click(190,644);assert(u.octave==1);
  click(258,643);assert(m.pedal);
  SendMessageW(h,WM_KEYDOWN,'A',0);SendMessageW(h,WM_KEYDOWN,'F',0);
  assert(m.down[m.pad(0)+12]&&m.down[m.pad(3)+12]);u.drawFrame();
  CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
  assert(u.surface->Save(L"Keyboard.png",&png,nullptr)==Ok);
  SendMessageW(h,WM_KEYUP,'A',0);SendMessageW(h,WM_KEYUP,'F',0);
  click(258,643);click(56,644);assert(!m.pedal&&u.octave==0);
  u.press(372,645);u.move(372,605);ReleaseCapture();assert(m.keyDial[0]>.3f);
  click(871,111);assert(u.page==1);
  assert(u.hit(818,524).id==BASE_TOGGLE&&u.hit(935,524).id==BASE_SOUND);
  assert(m.spatial.baseSound);click(818,524);assert(!m.spatial.baseSound);
  assert(u.surface->Save(L"NodesOnly.png",&png,nullptr)==Ok);
  click(818,524);assert(m.spatial.baseSound);
  auto sound=m.save();
  for(int scale=0;scale<7;scale++){
   m.p[MINORSCALE]=scale==6;m.p[SCALE]=min(scale,5)/5.f;
   for(int octave=-2;octave<=2;octave++){
    u.octave=octave;
    for(int n=21;n<=108;n++){
     bool expected=false;
     for(int j=0;j<9;j++)if(m.pad(j)+12*octave==n)expected=true;
     assert(u.mappedKey(n)==expected);
    }
   }
  }
  u.octave=0;assert(m.restore(sound,sizeof sound));u.ready=false;u.drawFrame();
  click(1000,639);assert(fabsf(m.p[GAIN]-.5f)<.01f);
  POINT wheel=u.view.device(1000,639);ClientToScreen(h,&wheel);
  float old=m.p[GAIN];
  SendMessageW(h,WM_MOUSEWHEEL,MAKEWPARAM(0,30),MAKELPARAM(wheel.x,wheel.y));
  assert(fabsf(m.p[GAIN]-old-.0025f)<.0001f);
  click(int(u.garden.q[2].x),int(u.garden.q[2].y));assert(u.page==0&&u.selected==2);
  SendMessageW(h,WM_KEYDOWN,VK_ESCAPE,0);UpdateWindow(h);assert(!u.full);
  if(s){assert(IsZoomed(h));ShowWindow(h,SW_RESTORE);}
  GetWindowRect(h,&after);assert(EqualRect(&before,&after));
 }
 puts("Fullscreen, restore, keyboard, scaled input OK");
 assert(!u.wide());
 u.view.fit(776,492);u.drawFrame();assert(!u.wide()&&u.pw<=776&&u.ph<=492);
 u.view.fit(3840,2160,true);u.drawFrame();
 assert(u.pw>3000&&u.ph==2160);u.view.fit(W,H);u.drawFrame();
 assert(d->init());d->record(h);assert(d->recording());Sleep(500);
 SetTimer(h,73,125,[](HWND w,UINT,UINT_PTR id,DWORD){
  auto dlg=GetLastActivePopup(w);
  if(dlg&&dlg!=w){KillTimer(w,id);PostMessageW(dlg,WM_COMMAND,IDCANCEL,0);}
 });
 d->record(h);assert(!d->recording());d->closeDevice();assert(d->pending()&&d->rec.size>0);
 for(bool mp3:{false,true}){
  Bounce job{d->takePath,mp3?L"Test.mp3":L"Test.wav",mp3,int(d->rec.rate)};
  assert(job.run(h));
 }
 d->clearTake();puts("Native 4K rendering, immediate recording, WAV and MP3 export OK");
 for(int i=0;i<8;i++){u.habitatSelect(i);u.page=i%7;u.drawFrame();u.drawFrame();}
 u.habitatSelect(0);u.page=1;for(int z=0;z<80;z++)u.garden.update(m,.02f);u.drawFrame();
 CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};

 assert(u.surface->Save(L"Preview.png",&png,nullptr)==Ok);
 wchar_t cwd[4096];GetCurrentDirectoryW(4096,cwd);wstring dir=wstring(cwd)+L"\\test-"+std::to_wstring(GetTickCount());assert(CreateDirectoryW(dir.c_str(),nullptr));
 for(int i=0;i<7;i++){dir+=L"\\Trees and roots - àèìòù - long path test";assert(CreateDirectoryW(diskPath(dir.c_str()).c_str(),nullptr)||GetLastError()==ERROR_ALREADY_EXISTS);}
 auto name=dir+L"\\synth.micelio";auto st=m.save();assert(saveState(name.c_str(),st));assert(saveState(name.c_str(),st));assert(readState(name.c_str(),m));
 assert(!saveState((dir+L"\\missing\\test.micelio").c_str(),st));
 FILE* f=openDisk(name.c_str(),L"ab");assert(f);fputc(0,f);fclose(f);assert(!readState(name.c_str(),m));
 auto csv=dir+L"\\rain.csv";f=openDisk(csv.c_str(),L"wb");assert(f);fprintf(f,"\xef\xbb\xbf" "1\n2\n3\n4\n");fclose(f);
 f=openDisk(csv.c_str(),L"rb");assert(f&&readTrace(f).size()==4);fclose(f);
 assert(d->rec.start(openDisk((dir+L"\\rain.wav").c_str(),L"wb"),48000));d->rec.stop();assert(!d->rec.failed);
 std::vector<unsigned char> data(44+64,128);
 auto put=[&](size_t k,unsigned v,int n=4){for(int i=0;i<n;i++)data[k+i]=v>>(8*i);};
 memcpy(data.data(),"RIFF",4);memcpy(data.data()+8,"WAVEfmt ",8);memcpy(data.data()+36,"data",4);
 put(4,data.size()-8);put(16,16);put(20,1,2);put(22,1,2);put(24,44100);put(28,44100);
 put(32,1,2);put(34,8,2);put(40,64);data[52]=192;
 auto clip=decodeWave(data);assert(clip);m.publish(clip);m.p[FIELD_ON]=1;
 assert(saveState(name.c_str(),m.save(),m.clip()));m.publish({});m.p[FIELD_ON]=0;
 assert(readState(name.c_str(),m)&&m.clip()->original==data&&m.index(FIELD_ON));
 u.page=7;u.drawFrame();
 u.bio.log={{0,0x0101b0},{130,0x0001b0}};
 auto file=dir+L"\\control.mid";assert(u.bio.exportFile(file.c_str()));
 f=openDisk(file.c_str(),L"rb");unsigned char midi[64]={};
 assert(f&&fread(midi,1,sizeof midi,f)==35&&!memcmp(midi,"MThd",4)&&midi[21]==13&&midi[26]==129&&midi[27]==2);fclose(f);
 puts("Embedded WAV on disk and MIDI control-event container OK");
 puts("Long Unicode paths, WAV, CSV, preset replace and invalid files OK");
}
