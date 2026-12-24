#pragma once
struct BioDevice{
 HMIDIIN input=nullptr;HMIDIOUT output=nullptr;
 HANDLE serial=INVALID_HANDLE_VALUE;
 wstring inputName,outputName;
 unsigned baud=115200,range=1;
 std::string line;
 bool skip=false,seen=false,failed=false,recording=false;
 float graph[192]{},anchor=0;unsigned head=0;
 uint64_t last=0,startTime=0,off=0,received=0;
 int playing=-1,lastNote=-1;
 struct Event{uint32_t time;DWORD data;};
 std::vector<Event> log;
 static DWORD message(int type,int a,int b){return DWORD(type|(a<<8)|(b<<16));}
 void send(uint64_t now,DWORD data){
  if(output&&midiOutShortMsg(output,data)!=MMSYSERR_NOERROR)failed=true;
  if(recording)log.push_back({uint32_t(now-startTime),data});
 }
 void finish(uint64_t now){
  if(playing<0)return;
  send(now,message(0x80,playing,0));send(now,message(0xe0,0,64));playing=-1;
 }
 void capture(bool on){
  auto now=GetTickCount64();finish(now);
  if(on){log.clear();startTime=now;}
  recording=on;
 }
 void disconnect(Model& m){
  finish(GetTickCount64());
  if(input){midiInStop(input);midiInReset(input);midiInClose(input);input=nullptr;}
  if(serial!=INVALID_HANDLE_VALUE){CloseHandle(serial);serial=INVALID_HANDLE_VALUE;}
  inputName.clear();line.clear();skip=seen=false;last=received=0;lastNote=-1;
  std::fill_n(graph,192,0.f);head=0;m.liveInput=false;m.bioNote=-1;
 }
 void closeOut(){
  finish(GetTickCount64());
  if(output){midiOutClose(output);output=nullptr;}
  outputName.clear();
 }
 bool openSerial(const wstring& port){
  HANDLE h=CreateFileW((L"\\\\.\\"+port).c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
  if(h==INVALID_HANDLE_VALUE)return false;
  DCB d{};d.DCBlength=sizeof d;
  if(!GetCommState(h,&d)){CloseHandle(h);return false;}
  d.BaudRate=baud;d.ByteSize=8;d.Parity=NOPARITY;d.StopBits=ONESTOPBIT;d.fBinary=TRUE;
  d.fParity=d.fOutX=d.fInX=d.fOutxCtsFlow=d.fOutxDsrFlow=d.fDsrSensitivity=d.fAbortOnError=FALSE;
  d.fDtrControl=DTR_CONTROL_ENABLE;d.fRtsControl=RTS_CONTROL_ENABLE;
  COMMTIMEOUTS timeouts{};timeouts.ReadIntervalTimeout=MAXDWORD;
  if(!SetCommState(h,&d)||!SetCommTimeouts(h,&timeouts)){CloseHandle(h);return false;}
  serial=h;inputName=port;return true;
 }
 void measure(Model& m,float value,uint64_t now,bool live=true){
  if(!std::isfinite(value))return;
  float lo=m.p[BIO_LOW],hi=m.p[BIO_HIGH];
  float x=unit((value-min(lo,hi))/max(.001f,fabsf(hi-lo)));if(hi<lo)x=1-x;
  graph[head++%192]=x;m.liveValue=x;m.liveInput=live;received=now;
  if(!seen||!m.running){anchor=x;seen=true;return;}
  float delta=fabsf(x-anchor),threshold=.004f+.4f*std::pow(1.f-m.p[BIO_SENS],2.f);
  if(delta<threshold||now-last<unsigned(bioWait(m.p[BIO_GAP])))return;
  last=now;anchor=x;finish(now);
  int scale=m.scaleId(),key=48+m.index(KEY)+degree(scale,step(x,modes[scale][0]*2));
  float intensity=unit((.32f+delta*2)*m.p[BIO_LEVEL]);if(intensity<.005f)return;
  m.bioVelocity=intensity;m.bioNote=key;lastNote=key;
  Tuning tuning;tuning.set(m.p);
  float exact=tuning.pitch(key)+12*std::log2(tuning.reference/440.f);
  playing=std::clamp(int(roundf(exact)),0,127);
  int bend=std::clamp(int(8192+4096*(exact-playing)),0,16383);
  send(now,message(0xe0,bend&127,bend>>7));send(now,message(0x90,playing,max(1,step(intensity,127))));
  off=now+340;
 }
 void serialBytes(Model& m,const char* data,int n,uint64_t now){
  for(int i=0;i<n;i++){
   char c=data[i];
   if(c=='\r'||c=='\n'){
    if(!skip&&!line.empty()){
     char* end=nullptr;float v=strtof(line.c_str(),&end);
     if(end!=line.c_str()){
      while(*end==' '||*end=='\t')++end;
      if(!*end)measure(m,v/range,now);
     }
    }
    skip=false;line.clear();
   }else if(!c||line.size()>=80)skip=true;
   else if(!skip)line+=c;
  }
 }
 void poll(Model& m){
  auto now=GetTickCount64();
  if(playing>=0&&(now>=off||!m.running))finish(now);
  if(recording&&(log.size()>=300000||now-startTime>86400000))capture(false);
  if(serial!=INVALID_HANDLE_VALUE){
   char data[4096];DWORD n=0;
   if(!ReadFile(serial,data,sizeof data,&n,nullptr)){failed=true;disconnect(m);}
   else serialBytes(m,data,int(n),now);
  }
  if(seen&&now-received>3000){seen=false;m.liveInput=false;}
 }
 // Timestamped sensor events only. 500 PPQN at 120 BPM gives one tick/ms.
 bool exportFile(const wchar_t* name){
  if(log.empty()||recording)return false;
  std::vector<BYTE> file={'M','T','h','d',0,0,0,6,0,0,0,1,1,244,'M','T','r','k',0,0,0,0};
  uint32_t previous=0;
  for(auto e:log){
   unsigned delta=e.time-previous;previous=e.time;
   BYTE bytes[5];int n=0;bytes[n++]=delta&127;
   while((delta>>=7))bytes[n++]=128|(delta&127);
   while(n)file.push_back(bytes[--n]);
   for(int i=0;i<3;i++)file.push_back(BYTE(e.data>>(8*i)));
  }
  file.insert(file.end(),{0,255,47,0});unsigned len=unsigned(file.size()-22);
  for(int i=0;i<4;i++)file[21-i]=BYTE(len>>(8*i));
  return atomicFile(name,[&](auto write){return write(file.data(),DWORD(file.size()));});
 }
};
