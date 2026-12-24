#pragma once
// The capture thread only writes PCM. Compression runs after the queue drains.
struct Mp3 {
 using Set=int(*)(void*,int);
 using Encode=int(*)(void*,const float*,const float*,int,unsigned char*,int);
 using Flush=int(*)(void*,unsigned char*,int);
 HMODULE dll=nullptr;
 void* ctx=nullptr;
 int (*close)(void*)=nullptr;
 Encode encode=nullptr;
 Flush flush=nullptr;
 ~Mp3(){if(ctx)close(ctx);if(dll)FreeLibrary(dll);}
 bool init(int rate){
  wchar_t file[pathCapacity]{};
  if(!GetModuleFileNameW(nullptr,file,pathCapacity))return false;
  wstring path=file;
  path.resize(path.find_last_of(L"\\/")+1);
  dll=LoadLibraryW(diskPath((path+L"libmp3lame.dll").c_str()).c_str());
  if(!dll)return false;
  auto proc=[&](const char* n){return GetProcAddress(dll,n);};
  auto create=(void*(*)())proc("lame_init");
  close=(int(*)(void*))proc("lame_close");
  encode=(Encode)proc("lame_encode_buffer_ieee_float");
  flush=(Flush)proc("lame_encode_flush");
  auto setup=(int(*)(void*))proc("lame_init_params");
  if(!create||!close||!encode||!flush||!setup||!(ctx=create()))return false;
  auto set=[&](const char* name,int v){auto f=(Set)proc(name);return f&&f(ctx,v)==0;};
  return set("lame_set_in_samplerate",rate)&&set("lame_set_num_channels",2)&&
   set("lame_set_out_samplerate",rate%44100==0?44100:48000)&&set("lame_set_brate",320)&&
   set("lame_set_bWriteVbrTag",0)&&setup(ctx)==0;
 }
};
struct Bounce {
 wstring source,target;
 bool mp3;
 int rate;
 bool save(){
  FILE* in=openDisk(source.c_str(),L"rb");if(!in)return false;
  bool ok=atomicFile(target.c_str(),[&](auto write){
   Mp3 encoder;
   if(mp3&&(!encoder.init(rate)||_fseeki64(in,44,SEEK_SET)))return false;
   constexpr int frames=4096;
   unsigned char pcm[6*frames],out[65536];float l[frames],r[frames];
   auto sample=[](const unsigned char* b){
    int v=b[0]|(b[1]<<8)|(b[2]<<16);
    return (v>=8388608?v-16777216:v)/8388608.f;
   };
   while(size_t bytes=fread(pcm,1,sizeof pcm,in)){
    if(!mp3){if(!write(pcm,DWORD(bytes)))return false;continue;}
    if(bytes%6)return false;
    int count=int(bytes/6);
    for(int j=0;j<count;j++){l[j]=sample(pcm+6*j);r[j]=sample(pcm+6*j+3);}
    int n=encoder.encode(encoder.ctx,l,r,count,out,sizeof out);
    if(n<0||(n&&!write(out,n)))return false;
   }
   if(ferror(in))return false;
   if(mp3){int n=encoder.flush(encoder.ctx,out,sizeof out);return n>=0&&(!n||write(out,n));}
   return true;
  });
  fclose(in);return ok;
 }
 static unsigned __stdcall worker(void* arg){return static_cast<Bounce*>(arg)->save()?0:1;}
 bool run(HWND h){
  HANDLE job=(HANDLE)_beginthreadex(nullptr,0,worker,this,0,nullptr);
  if(!job)return false;
  EnableWindow(h,FALSE);wchar_t title[200]{};GetWindowTextW(h,title,200);
  SetWindowTextW(h,L"Micelio — Saving recording…");
  while(MsgWaitForMultipleObjects(1,&job,FALSE,INFINITE,QS_ALLINPUT)==WAIT_OBJECT_0+1){
   MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
    if(msg.message!=WM_CLOSE)DispatchMessageW(&msg);
   }
  }
  DWORD code=1;GetExitCodeThread(job,&code);CloseHandle(job);
  SetWindowTextW(h,title);EnableWindow(h,TRUE);SetActiveWindow(h);return code==0;
 }
};
