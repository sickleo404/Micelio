#pragma once
#include "draw.h"
#include "randomize.h"
#include <chrono>
#include <mmsystem.h>
namespace mc {
#include "windowsfiles.h"
#include "biodata.h"
inline bool choose(HWND parent,wchar_t (&path)[pathCapacity],bool save,bool wav=false,bool csv=false,bool mid=false){
 OPENFILENAMEW p{sizeof(p)};p.hwndOwner=parent;p.lpstrFile=path;p.nMaxFile=pathCapacity;
 p.lpstrFilter=mid?L"MIDI (*.mid)\0*.mid\0\0":csv?L"Data (*.csv, *.txt)\0*.csv;*.txt\0\0":wav?L"WAV audio (*.wav)\0*.wav\0\0":L"Micelio preset\0*.micelio\0\0";
 p.lpstrDefExt=mid?L"mid":csv?L"csv":wav?L"wav":L"micelio";p.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(save?GetSaveFileNameW(&p):GetOpenFileNameW(&p))return true;
 if(CommDlgExtendedError())MessageBoxW(parent,L"File selection failed. Check the path.",L"Micelio",MB_ICONWARNING);
 return false;
}
struct Host {
 Model model;
 virtual void edit(int,float,int){}
 virtual void dirty(){}
 virtual bool recording(){return false;}
 virtual void record(HWND){}
 virtual bool pending(){return false;}
 virtual bool canClose(HWND){return true;}
 virtual void audioMenu(HWND){}
 virtual bool audioProblem(){return false;}
 virtual bool plugin(){return false;}
};
enum {PREV=1200,NEXT,LIST,FILEMENU,RECORD,ROLL,TRACE,AUDIO_MENU,HOME_ROOT,RECIPE,ADDNODE,DUPLICATE,REMOVE,ASSIGN,CONNECT,REC_GESTURE,LOOP_GESTURE,ERASE_GESTURE,VIEW,BASE_SOUND,ADDVOICE,ADDEFFECT,ADDFILTER,FXMENU,ROOTBUS,MIXFOLD,CYCLEFOLD,SYNFOLD,GENFOLD,FXFOLD,MASTERFOLD,TOCONTROLS,DICE,DICEBACK,ADDLAB,LABDEFAULT,RETAKE,BASE_TOGGLE,LABROW=1260,LABTOGGLE=1270,PICK=1300,PAD=1350,NODE=1400,BUS=1450,TAB=1500};
constexpr const wchar_t* letters=L"ASDFGHJKL";
struct Hit {int id=-1,x=0,y=0,w=0,h=0;bool slider=false;};
struct UI {
 Host& host;Model& m;HWND win=nullptr;ULONG_PTR token=0;Fonts* fonts=nullptr;
 Garden garden;
 std::unique_ptr<Bitmap> thumbnail[COUNT_ECO];
 int page=3,channel=2,selected=2,linking=-1,lit=-1,hover=-1;
 int labPick[CHANNELS]{},labFrom=-1,labTo=-1;
 int mixFold=1,synFold=1,fxIndex=0;
 bool fxFold=true,masterFold=true;
 static constexpr int rack[]={TSPACE,TDELAY,TSHIM,TCHORUS,TFILTER,TTAPE,TCOMP,TLIMIT};

 float age=0,rollFlash=0;
 PresetDice dice{uint32_t(std::chrono::steady_clock::now().time_since_epoch().count())^GetCurrentProcessId()^uint32_t(uintptr_t(this))};
 bool rolledBack=false;
 using Clock=std::chrono::steady_clock;
 Clock::time_point stamp=Clock::now();
 // A fixed logical canvas keeps hit-testing independent of screen size.
 struct Viewport{
  int x=0,y=0,w=W,h=H;
  int height=H;
  void fit(int a,int b,bool expanded=false){
   height=expanded?800:H;
   double scale=std::min(double(a)/W,double(b)/height);
   w=max(1,int(W*scale+.5));h=max(1,int(height*scale+.5));x=(a-w)/2;y=(b-h)/2;
  }
  POINT logical(int a,int b)const{return {MulDiv(a-x,W,w),MulDiv(b-y,height,h)};}
  POINT device(int a,int b)const{return {x+MulDiv(a,w,W),y+MulDiv(b,h,height)};}
 } view;
 bool full=false,windowDrag=false,ready=false;
 WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
 LONG_PTR oldStyle=0;
 void fullscreen(){
  if(host.plugin()||!win)return;
  if(GetCapture()==win)ReleaseCapture();
  if(!full){
   MONITORINFO info{sizeof(info)};
   if(!GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&info)||!GetWindowPlacement(win,&saved))return;
   oldStyle=GetWindowLongPtrW(win,GWL_STYLE);full=true;
   if(IsZoomed(win))ShowWindow(win,SW_RESTORE);
   SetWindowLongPtrW(win,GWL_STYLE,(oldStyle&~(WS_OVERLAPPEDWINDOW|WS_MAXIMIZE))|WS_POPUP);
   RECT r=info.rcMonitor;
   SetWindowPos(win,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
  }else{
   full=false;SetWindowLongPtrW(win,GWL_STYLE,oldStyle&~WS_MAXIMIZE);
   SetWindowPlacement(win,&saved);
   SetWindowPos(win,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);
  }
  InvalidateRect(win,nullptr,FALSE);
 }
 std::vector<BYTE> pixels,backdrop;
 struct Control{int id,x,y,w;wstring label;DWORD color;float shown;};
 std::vector<Control> controls;
 bool caching=false;
 int wheelId=-1,wheelRemainder=0;
 int meterBars=-1,lastFrame=-1,lastHead=-1;
 uint32_t lastPoint=0;
 int pw=0,ph=0;
 float sx=1,sy=1;
 // Render only dirty logical rectangles, directly into physical pixels.
 template<class Fn>void patch(int x,int y,int w,int h,Fn fn,bool restore=true){
  int l=int(x*sx),t=int(y*sy),r=min(pw,int(ceilf((x+w)*sx))),b=min(ph,int(ceilf((y+h)*sy)));
  if(restore)for(int line=t;line<b;line++){
   int offset=4*(line*pw+l);
   memcpy(pixels.data()+offset,backdrop.data()+offset,(r-l)*4);
  }
  Bitmap tile(r-l,b-t,pw*4,PixelFormat32bppPARGB,pixels.data()+4*(t*pw+l));
  Graphics g(&tile);g.TranslateTransform(float(-l),float(-t));g.ScaleTransform(sx,sy);
  g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  Painter p{g,fonts};fn(p);
 }
 std::unique_ptr<Bitmap> surface;
 // Only refresh panel chrome when controls, automation or status change.
 float previous[NP]{};
 uint64_t lastOrbit=0;bool lastEnabled=false;
 int indicators[48]{},modes[N*N]{};
 bool panelsChanged(){
  bool dirty=!ready;
  uint64_t settings=m.used(selected)?(m.spatial.node[selected].load()>>32):0;
  if(settings!=lastOrbit||lastEnabled!=m.spatial.enabled){dirty=true;lastOrbit=settings;lastEnabled=m.spatial.enabled;}
  auto current=m.clip();if(current!=shownClip){shownClip=current;dirty=true;}
  for(int i=0;i<NP;i++){
   float value=m.p[i];
   if(previous[i]!=value){
    previous[i]=value;
    // Sliders are drawn independently from their backing panel.
    bool local=(i>=XY&&i<XY+10)||(i>=EXTRA&&i<SLOTS);
    for(const auto& c:controls)if(c.id==i&&i!=SEED&&i<TUNE_CENT){local=true;break;}
    if(!local)dirty=true;
   }
  }
  int state[]={m.spatial.baseSound,deviceRevision,tuningKey,bio.recording,bio.failed,m.liveInput,csvActive(),page,channel,selected,linking,lit,hover,drag.id,labPick[channel],labFrom,labTo,
   mixFold,synFold,fxIndex,fxFold,masterFold,rollFlash>0,rolledBack,dice.past.empty(),
   m.preset,m.running,m.length,m.frames>1,m.writing,m.loop,
   int(m.recordMask),m.frozen[channel],m.loopState[channel],garden.count,host.recording(),host.pending(),
   host.audioProblem(),page==3&&m.index(ECO)==DECAY?step(m.erosion,100):0,m.p[AMOUNT]<.001f,m.p[IDENTITY]<.001f};
  static_assert(sizeof(state)<=sizeof(indicators));
  if(memcmp(indicators,state,sizeof state)){memcpy(indicators,state,sizeof state);dirty=true;}
  if(page==0)for(int i=0;i<N*N;i++){int v=m.policy[i];if(v!=modes[i]){dirty=true;modes[i]=v;}}
  return dirty;
 }
 void drawFrame(){
  if(!surface||pw!=view.w||ph!=view.h){
   surface.reset();ready=false;pw=view.w;ph=view.h;
   pixels.resize(size_t(pw)*ph*4);
   surface=std::make_unique<Bitmap>(pw,ph,pw*4,PixelFormat32bppPARGB,pixels.data());
  }
  sx=float(pw)/W;sy=float(ph)/view.height;
  bool refresh=panelsChanged();
  if(refresh){
   controls.clear();caching=true;
   {Graphics g(surface.get());g.ScaleTransform(sx,sy);paint(g);}
   caching=false;backdrop=pixels;meterBars=-1;
  }
  for(auto& c:controls){
   float value=m.p[c.id];
   if(c.shown==value)continue;
   c.shown=value;
   patch(c.x-8,c.y-14,c.w+16,50,[&](Painter& p){drawSlider(p,c.id,c.label,c.x,c.y,c.w,c.color,value);});
  }
  if(page==0&&!roomView){
   auto point=m.point(selected);auto packed=point.pack();
   if(refresh||lastPoint!=packed){
    lastPoint=packed;
    patch(697,299,425,28,[&](Painter& p){coordinates(p,point,m.target(selected));});
   }
  }
  int frames=m.frames,head=m.playhead;
  if(refresh||lastFrame!=frames||lastHead!=head){
   lastFrame=frames;lastHead=head;
   patch(38,529,89,26,[&](Painter& p){gestureTime(p,frames);});
   patch(391,522,161,15,[&](Painter& p){gestureLine(p,frames,m.writing,head);});
  }
  if(page==7||page==8)patch(696,page==7?188:246,424,77,[&](Painter& p){toolGraph(p);});
  int bars=int(ceilf(37*sqrtf(m.level.load())));
  if(meterBars!=bars){
   meterBars=bars;
   patch(887,656,226,18,[&](Painter& p){meter(p,bars);});
  }
  patch(25,139,638,351,[&](Painter& p){
   GardenPixels raster{reinterpret_cast<DWORD*>(pixels.data()),pw,sx,sy};
   p.fast=&raster;network(p);
  },false);
  ready=true;
 }
 void present(HDC dc,RECT area){
  if(!ready||!windowDrag){timer();drawFrame();}
  BITMAPINFO info{};auto& b=info.bmiHeader;b.biSize=sizeof(b);b.biWidth=pw;b.biHeight=-ph;
  b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
  if(view.x||view.y||area.right>view.w||area.bottom>view.h){
   ExcludeClipRect(dc,view.x,view.y,view.x+view.w,view.y+view.h);
   FillRect(dc,&area,(HBRUSH)GetStockObject(BLACK_BRUSH));SelectClipRgn(dc,nullptr);
  }
  SetDIBitsToDevice(dc,view.x,view.y,pw,ph,0,0,0,ph,pixels.data(),&info,DIB_RGB_COLORS);
 }

 Hit hits[256]{},drag{};int nHits=0;
 Pt grab{},downAt{};
 bool moving=false;
 bool previousRecord=false;
 UI(Host& h):host(h),m(h.model){}
 ~UI(){close();}
 void close(){
  if(win)DestroyWindow(win);
  shownClip.reset();
  surface.reset();ready=false;
  for(auto& mini:thumbnail)mini.reset();
  delete fonts;fonts=nullptr;if(token)GdiplusShutdown(token);token=0;
 }
 void change(int id,float x,int stage=0){
  if(id<0||id>=NP)return;
  x=unit(x);if(steps[id])x=step(x,steps[id])/float(steps[id]);
  m.p[id]=x;host.edit(id,x,stage);
 }
 void announce(int first,int last){for(int i=first;i<last;i++)if(i<RUN||i>BYPASS)host.edit(i,m.p[i],0);host.dirty();}
 void toggle(){if(host.plugin()&&m.index(SYNC))change(SYNC,0);change(RUN,!m.running);}
#include "keyboard.h"
#include "spatialpanel.h"
 void play(int i){m.touch=m.pad(i);lit=i;age=.27f;}
 void select(int idx){m.load((idx+NPRE)%NPRE);announce(0,SEED+1);announce(MINORSCALE,MINORSCALE+1);}
 void habitatSelect(int idx){
  change(ECO,((idx+COUNT_ECO)%COUNT_ECO)/float(COUNT_ECO-1));
  if(m.p[AMOUNT]<=.0001f)change(AMOUNT,.88f);
  host.dirty();
 }
 int effect(int f)const{return fx(channel,f);}
 void file(bool save){
  wchar_t path[pathCapacity]={};if(!choose(win,path,save))return;
  bool ok=save?saveState(path,m.save(),m.clip(),m.spatial.save()):readState(path,m);
  if(!ok)MessageBoxW(win,L"Cannot read or write this file.",L"Micelio",MB_ICONWARNING);
  if(!save&&ok){roomView=m.spatial.visited&&m.spatial.enabled;ready=false;bio.disconnect(m);deviceRevision++;dice.past.clear();rollFlash=0;linking=-1;if(m.used(selected))follow(selected);announce(0,NP);}
 }
 int popup(const wchar_t* const* list,int n,int value,int x,int y){
  HMENU menu=CreatePopupMenu();
  for(int i=0;i<n;i++)AppendMenuW(menu,MF_STRING|(value==i?MF_CHECKED:0),i+1,list[i]);
  POINT p=view.device(x,y);ClientToScreen(win,&p);
  int result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,win,nullptr);DestroyMenu(menu);return result-1;
 }
 int menuAt(HMENU menu,int x,int y){
  POINT p=view.device(x,y);ClientToScreen(win,&p);
  int result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,win,nullptr);DestroyMenu(menu);return result-1;
 }
 int channelMenu(int x,int y){
  HMENU menu=CreatePopupMenu();
  for(int c:order){
   auto v=wstring(buses[c])+((page==6?activeLab(c):m.index(fx(c,ENABLED)))?L"    •":L"");
   AppendMenuW(menu,MF_STRING|(c==channel?MF_CHECKED:0),c+1,v.c_str());
  }
  return menuAt(menu,x,y);
 }
 int targets(int x,int y,int current=-1){
  HMENU menu=CreatePopupMenu();
  auto group=[&](const wchar_t* name,std::initializer_list<int> ts){
   HMENU sub=CreatePopupMenu();
   for(int t:ts)AppendMenuW(sub,MF_STRING|(t==current?MF_CHECKED:0),t+1,dest[t]);
   AppendMenuW(menu,MF_POPUP,(UINT_PTR)sub,name);
  };
  group(L"Instruments",{TDRONE,TBASS,TPAD,TLEAD,TARP,TBELLS,TTEXTURE,TNATURE,TEVENT,TDRUMS,TMANUAL});
  group(L"Samples",{TREAD,TGRAINSIZE,TDIRECTION});
  group(L"Effects",{TSPACE,TDELAY,TSHIM,TCHORUS,TFILTER,TTAPE,TCOMP,TLIMIT});
  group(L"Per-channel Lab",{TFREEZE,TOXIDE,TWOW,TBLUR,TREVERSE,TRESONATOR,TMICRO});
  group(L"Per-channel filters",{TGRAIN,TDITHER,TCRISP});
  group(L"Macros and network",{TDENSE,TBRIGHT,TMOVE,TTENSE,TRHYTHM,TTEMPO,TTONE,TDRIFT});
  return menuAt(menu,x,y);
 }
 void follow(int i){
  selected=i;int t=m.target(i);
  if(busFor(t)>=0)channel=busFor(t);
  if((t>=TGRAIN&&t<=TCRISP)||(t>=TFREEZE&&t<TREAD))channel=m.index(fBus(i));
  if(t>=TFREEZE&&t<TREAD)labPick[channel]=t-TFREEZE;
  for(int k=0;k<8;k++)if(rack[k]==t)fxIndex=k;
 }
 void assign(int t){
  m.assign(selected,t,channel);follow(selected);
  int j=slot(selected,TARGET);
  announce(j,j+1);announce(ext(selected),ext(selected)+1);announce(fBus(selected),fBus(selected)+1);
  if(busFor(t)>=0)change(ch(channel,POWER),1);
  if(t>=TGRAIN&&t<=TCRISP)change(effect(ENABLED),1);
  announce(fieldNode(selected),fieldNode(selected)+1);
  announce(labTarget(selected),labTarget(selected)+1);
  if(t>=TFREEZE&&t<TREAD)change(lab(channel,t-TFREEZE),1);
  change(NETWORK,1);
 }
 void trace(){
  const wchar_t* items[]={L"Simulated network",L"Import CSV data..."};
  int k=popup(items,2,m.length?1:0,636,67);
  if(k==0)m.trace(nullptr,0);
  else if(k==1){
   wchar_t path[pathCapacity]={};if(!choose(win,path,false,false,true))return;
   FILE* f=openDisk(path,L"rb");std::vector<float> data;
   if(f){data=readTrace(f);fclose(f);}
   else{MessageBoxW(win,L"Cannot open the selected file.",L"CSV data",MB_ICONWARNING);return;}
   if(data.empty()){MessageBoxW(win,L"The last column needs at least four numeric readings with some variation. Maximum size 16 MB.",L"CSV data",MB_ICONWARNING);return;}
   m.trace(data.data(),int(data.size()));
  }else return;
  host.dirty();
 }
 void bind(int id,int x,int y,int w,int h,bool slider=false){if(nHits<256)hits[nHits++]={id,x,y,w,h,slider};}
 Hit hit(int x,int y)const{
  if(y>=139&&y<490&&x>=25&&x<=663){
   if(x<66)return {y>=146&&y<180?ROOT_TOOL:y>=188&&y<222?SPACE_TOOL:-1};
   if(roomView)return roomHit(x,y);
   int id=-1;float best=26;
   for(int i=0;i<N;i++)if(m.used(i)){
    float l=(Pt{float(x),float(y)}-garden.q[i]).len();if(l<best){best=l;id=i;}
   }
   if(id>=0&&best<18)return {NODE+id};
   for(int i=0;i<N;i++)if(m.used(i)){
    const auto& c=garden.labelAt[i];
    if(c.w>0&&fabsf(x-c.x)<=c.w*.5f&&fabsf(y-c.y)<=11)return {NODE+i};
   }
   if(id>=0)return {NODE+id};
  }
  for(int i=nHits-1;i>=0;i--){auto h=hits[i];if(x>=h.x&&x<=h.x+h.w&&y>=h.y&&y<=h.y+h.h)return h;}
  return {};
 }
 void newNode(bool copy,Pt v){
  if(m.count()>=N)return;
  Pt best=v;float score=-1000;
  for(int i=0;i<122;i++){
   Pt candidate=i?Pt{float(((i*43)%109)+4)*dx/117.f,float(((i*73)%113)+5)*dy/123.f}:v;
   float gap=1000;
   for(int j=0;j<N;j++)if(m.used(j))gap=min(gap,(candidate-m.point(j)).len());
   float s=min(90.f,gap)-.22f*(candidate-v).len();
   if(s>score){best=candidate;score=s;}
   if(i==0&&gap>65)break;
  }
  int id=m.add(copy?selected:-1,best);
  if(id>=0){follow(id);linking=-1;announce(fieldNode(id),fieldNode(id)+1);announce(labTarget(id),labTarget(id)+1);announce(ext(id),ext(id)+1);announce(fBus(id),fBus(id)+1);change(NETWORK,1);announce(xy(id,0),xy(id,0)+2);announce(slot(id,0),slot(id,0)+4);page=0;}
 }
 void insert(int t){
  if(t<0||m.count()>=N)return;
  int c=channel;newNode(false,{dx*.5f,dy*.4f});channel=c;assign(t);
 }
 void randomPreset(bool back){
  Sound before(m);
  if(!(back?dice.back(m):dice.generate(m)))return;
  linking=-1;lit=-1;
  if(!m.used(selected))for(int i=0;i<N;i++)if(m.used(i)){selected=i;break;}
  if(page==0)follow(selected);
  if((page==2||page==4)&&!m.index(ch(channel,POWER))){
   for(int c:order)if(c!=MANUAL&&m.index(ch(c,POWER))&&(page==4||m.index(fx(c,ENABLED)))){channel=c;break;}
  }
  rollFlash=1.65f;rolledBack=back;
  if(host.plugin())for(int i=0;i<NP;i++)if(before.p[i]!=m.p[i]&&!Sound::reserved(i))host.edit(i,m.p[i],0);
  host.dirty();
 }
#include "fieldpanel.h"
 void action(int id,int x,int y){
  if((id>=LOAD_WAV&&id<=TUNE_CHOICE)||id==FIELD_ON||id==FIELD_AUTO||id==FIELD_REV){toolsAction(id,x,y);return;}
  int k;
  if(id>=TAB){page=id-TAB;return;}
  if(id==BUS||id==ROOTBUS){
   k=channelMenu(x,y);if(k>=0){channel=k;if(id==ROOTBUS)assign(m.target(selected));}return;
  }
  if(id>=LABTOGGLE&&id<LABTOGGLE+LAB_COUNT){
   int e=id-LABTOGGLE;labPick[channel]=e;int a=lab(channel,e);change(a,!m.index(a));return;
  }
  if(id>=V32&&id<LAB_NODES&&labField(id)==L_ON&&labEffect(id)!=LAB_COUNT){change(id,!m.index(id));return;}
  if(id>=PARAM&&id<NP&&options(id)){
   k=popup(options(id),steps[id]+1,m.index(id),x,y);if(k>=0){
    if(id>=V32)change(lab(channel,labEffect(id)),1);
    change(id,float(k)/steps[id]);
   }return;
  }
  if(id>=MIX&&id<VOLUMES&&steps[id]==1){change(id,!m.index(id));return;}
  if(id>=PAD&&id<PAD+9){play(id-PAD);return;}
  if(id>=PICK&&id<PICK+COUNT_ECO){habitatSelect(id-PICK);return;}
  switch(id){
   case RUN:toggle();break;
   case SYNC:change(RUN,0);change(SYNC,!m.index(SYNC));break;
   case AUDIO_MENU:host.audioMenu(win);break;
   case RECORD:host.record(win);break;
   case PREV:habitatSelect(m.index(ECO)-1);break;
   case NEXT:habitatSelect(m.index(ECO)+1);break;
   case LIST:page=3;break;
   case BASE_TOGGLE:m.spatial.baseSound=!m.spatial.baseSound;host.dirty();break;
   case BASE_SOUND:k=popup(presets,NPRE,m.preset,890,544);if(k>=0)select(k);break;
   case FILEMENU:{const wchar_t* files[]={L"Open preset...",L"Save preset...",full?L"Exit full screen    F11":L"Full screen    F11"};k=popup(files,host.plugin()?2:3,-1,x,66);if(k==2)fullscreen();else if(k>=0)file(k==1);break;}
   case TRACE:{auto rev=m.revision.load();trace();if(rev!=m.revision){bio.disconnect(m);change(BIO_CSV,0);deviceRevision++;}break;}
   case KEY:k=popup(keys,12,m.index(KEY),x,y);if(k>=0)change(KEY,k/11.f);break;
   case SCALE:k=popup(scales,NS,m.scaleId(),x,y);if(k>=0){if(k<6)change(SCALE,k/5.f);change(MINORSCALE,k==6);}break;
   case MIXFOLD:case CYCLEFOLD:k=id-MIXFOLD+1;mixFold=mixFold==k?0:k;break;
   case SYNFOLD:case GENFOLD:k=id-SYNFOLD+1;synFold=synFold==k?0:k;break;
   case FXFOLD:fxFold=!fxFold;break;
   case MASTERFOLD:masterFold=!masterFold;break;
   case FXMENU:{
    const wchar_t* list[8];for(int j=0;j<8;j++)list[j]=dest[rack[j]];
    k=popup(list,8,fxIndex,x,y);if(k>=0){fxIndex=k;fxFold=true;}break;
   }
   case TOCONTROLS:{
    int t=m.target(selected);follow(selected);
    if(busFor(t)>=0)page=4;
    else if(t>=TREAD)page=7;
    else if(t>=TFREEZE)page=6;
    else if(t>=TGRAIN&&t<=TCRISP)page=2;
    else if(t>=TDENSE||t==TDRIFT){page=1;synFold=t==TDRIFT?2:1;}
    else{page=5;fxFold=true;}
    break;
   }
   case ADDLAB:insert(TFREEZE+labPick[channel]);break;
   case RETAKE:m.recapture[channel]++;break;
   case LABDEFAULT:{
    int e=labPick[channel];for(int f=1;f<L_FIELDS;f++)change(lab(channel,e,f),labDefault(e,f));break;
   }
   case ADDVOICE:insert(nodeFor(channel));break;
   case ADDEFFECT:insert(rack[fxIndex]);break;
   case ADDFILTER:k=popup(dest+TGRAIN,3,-1,x,y);if(k>=0)insert(TGRAIN+k);break;
   case DICE:case DICEBACK:randomPreset(id==DICEBACK);break;
   case ROLL:change(SEED,((GetTickCount()*247139u)%9999)/9998.f);break;
   case NETWORK:change(NETWORK,!m.index(NETWORK));break;
   case GROW:
    if(m.index(GROW)&&m.running){
     for(int i=0;i<N;i++)if(m.used(i)&&!(m.loop&&(m.recordMask&(1<<i)))){
      auto q=m.point(i);change(xy(i,0),q.x/dx);change(xy(i,1),q.y/dy);
     }
    }
    change(GROW,!m.index(GROW));if(m.index(GROW))change(NETWORK,1);break;
   case HOME_ROOT:
    if(roomView){for(int i=0;i<N;i++)m.spatial.node[i]=Orbit::initial(i).pack();host.dirty();ready=false;break;}
    if((m.frames||m.writing)&&MessageBoxW(win,L"Reset the network and clear recorded gestures?",L"Micelio",MB_YESNO|MB_ICONQUESTION)!=IDYES)break;
    m.defaults();follow(2);linking=-1;announce(NETWORK,FX);announce(OLD,V25);announce(EXT,PARAM);announce(LAB_NODES,V35);announce(FIELD_NODES,NP);break;
   case RECIPE:k=popup(recipes,4,-1,x,y);if(k>=0){m.recipe(channel,k);announce(effect(0),effect(0)+STRIDE);}break;
   case ADDNODE:insert(targets(x,y));break;
   case DUPLICATE:newNode(true,m.point(selected)+Pt{62,-15});break;
   case REMOVE:if(m.count()>1){
    m.remove(selected);change(slot(selected,USED),0);host.dirty();linking=-1;
    for(int i=0;i<N;i++)if(m.used(i)){follow(i);break;}
   }break;
   case ASSIGN:k=targets(x,y,m.target(selected));if(k>=0)assign(k);break;
   case CONNECT:linking=linking==-1?selected:-1;break;
   case REC_GESTURE:
    if(m.writing)m.finishGestures();
    else{
     if(m.frames>1&&MessageBoxW(win,L"Replace the recorded gesture?",L"Gestures",MB_YESNO|MB_ICONQUESTION)!=IDYES)break;
     change(NETWORK,1);if(host.plugin()&&!m.running)change(SYNC,0);change(RUN,1);m.startGestures();
    }host.dirty();break;
   case LOOP_GESTURE:
    if(m.frames>1&&m.recordMask&&!m.writing){
     m.loop=!m.loop;if(m.loop){change(NETWORK,1);if(!m.running){if(host.plugin())change(SYNC,0);change(RUN,1);}}
     host.dirty();
    }break;
   case ERASE_GESTURE:if(m.frames&&!m.writing&&MessageBoxW(win,L"Delete the gesture loop?",L"Micelio",MB_YESNO|MB_ICONQUESTION)==IDYES){m.clearTape();host.dirty();}break;
   default:if(id==effect(ENABLED))change(id,!m.index(id));
  }
 }
 void pairMenu(int a,int b,int x,int y){
  int e=edge(a,b);
  const wchar_t* modes[]={L"Auto by distance",L"Lock link",L"Block link"};
  int k=popup(modes,3,m.policy[e],x,y);
  if(k>=0){m.policy[e]=k;change(NETWORK,1);host.dirty();}
  linking=-1;
 }
 void context(int x,int y){
  auto h=hit(x,y);
  if(y>=139&&y<490&&x>=25&&x<=663){
   if(x<66)return;
   if(roomView){
    if(h.id>=ROOM_DOT){follow(h.id-ROOM_DOT);page=0;roomAction(ROOM_SOURCE,x,y);}
    else if(x<430&&m.count()<N){newNode(false,{dx*.5f,dy*.5f});grab={};moving=true;roomMove(selected,x,y);moving=false;}
    return;
   }
  }
  if(h.id>=NODE&&h.id<NODE+N){
   follow(h.id-NODE);page=0;
   const wchar_t* choices[]={L"Assign parameter...",L"Duplicate node",L"Delete node",L"Edit link..."};
   int ids[]={ASSIGN,DUPLICATE,REMOVE,CONNECT};
   int k=popup(choices,4,-1,x,y);if(k>=0){linking=-1;action(ids[k],x,y);}
  }else if(y>=139&&y<490&&x>=25&&x<=663){
   float best=15;int a=-1,b=-1;
   for(int i=0;i<N;i++)for(int j=i+1;j<N;j++)if(garden.branch[edge(i,j)]>.9f)for(int n=0;n<40;n++){
    float d=(garden.spine(i,j,n/40.f)-Pt{float(x),float(y)}).len();if(d<best){a=i;b=j;best=d;}
   }
   if(a>=0)pairMenu(a,b,x,y);else newNode(false,(Pt{float(x),float(y)}-Garden::origin).clamp());
  }
 }
 void press(int x,int y){
  SetFocus(win);auto h=hit(x,y);int id=h.id;
  if(id>=ROOM_DOT){
   int i=id-ROOM_DOT;follow(i);page=0;drag=h;m.spatial.held=i;
   downAt={float(x),float(y)};grab=downAt-roomPoint(i);moving=false;SetCapture(win);
  }else if(id>=ROOT_TOOL)roomAction(id,x,y);
  else if(id>=PIANO){
   drag=h;SetCapture(win);keyDown(9,id-PIANO);
  }else if(id>=ATTACK_DIAL&&id<=VELOCITY_DIAL){
   drag=h;SetCapture(win);dialStart=m.keyDial[id-ATTACK_DIAL];dialY=y;
  }else if(id==PEDAL){m.pedal=!m.pedal;ready=false;}
  else if(id==OCT_DOWN||id==OCT_UP){octave=std::clamp(octave+(id==OCT_UP?1:-1),-2,2);ready=false;}
  else if(id>=LABROW&&id<LABROW+LAB_COUNT){
   labFrom=labTo=id-LABROW;labPick[channel]=decodeOrder(m.index(chain(channel)))[labFrom];
   drag=h;SetCapture(win);
  }else if(id>=NODE&&id<NODE+N){
   int i=id-NODE;
   if(linking>=0){if(i!=linking)pairMenu(linking,i,x,y);else linking=-1;return;}
   // Selection is read-only. Only a deliberate drag edits the two axes.
   follow(i);page=0;drag=h;moving=false;downAt={float(x),float(y)};
   grab=downAt-garden.q[i];SetCapture(win);
  }else if(h.slider){
   if(id>=V32&&id<LAB_NODES&&!m.index(lab(channel,labEffect(id))))change(lab(channel,labEffect(id)),1);
   if(fxParam(id)&&!m.index(effect(ENABLED)))change(effect(ENABLED),1);
   if((id==RANGE||id==REST||id==NOTES)&&!m.index(MELODY))change(MELODY,1);
   drag=h;SetCapture(win);change(id,m.p[id],1);move(x,y);
  }else if(id>=0)action(id,x,y);
  else linking=-1;
  InvalidateRect(win,nullptr,FALSE);
 }
 void move(int x,int y){
  hover=drag.id>=0?drag.id:hit(x,y).id;SetCursor(LoadCursor(nullptr,hover>=0?IDC_HAND:IDC_ARROW));
  int id=drag.id;if(id<0)return;
  if(id>=ROOM_DOT){roomMove(id-ROOM_DOT,x,y);return;}
  if(id>=PIANO){int k=hit(x,y).id;if(k>=PIANO)keyDown(9,k-PIANO);else keyUp(9);return;}
  if(id>=ATTACK_DIAL){m.keyDial[id-ATTACK_DIAL]=unit(dialStart+(dialY-y)*.006f);ready=false;return;}
  if(labFrom>=0){
   labTo=x<682||x>913||y<203||y>542?labFrom:std::clamp((y-219)/43,0,LAB_COUNT-1);
   InvalidateRect(win,nullptr,FALSE);return;
  }
  if(id>=NODE){
   int i=id-NODE;Pt pointer={float(x),float(y)};
   if(!m.used(i)){ReleaseCapture();return;}
   if(!moving){
    if((pointer-downAt).len()<4.f)return;
    moving=true;if(!m.index(NETWORK))change(NETWORK,1);
    for(int a=0;a<2;a++){int j=xy(i,a);host.edit(j,m.p[j],1);}
    m.held=i;
   }
   // No radial snap when crossing another node. Keep the pointer offset.
   Pt v=(pointer-Garden::origin-grab).clamp();
   change(xy(i,0),v.x/dx,2);change(xy(i,1),v.y/dy,2);
   m.visible[i]=v.pack();garden.q[i]=Garden::origin+v;
   if(m.writing)m.recordMask.fetch_or(1<<i);
  }else change(id,(x-drag.x)/float(drag.w),2);
 }
 void endDrag(){
  int id=drag.id;drag={};if(id<0)return;
  if(id>=ROOM_DOT){m.spatial.held=-1;moving=false;return;}
  if(id>=ATTACK_DIAL){if(id>=PIANO)keyUp(9);return;}
  if(labFrom>=0){reorder();labFrom=labTo=-1;InvalidateRect(win,nullptr,FALSE);return;}
  if(id>=NODE){
   if(!moving)return;
   moving=false;int i=id-NODE;
   m.moved[i]++;m.held=-1;
   for(int a=0;a<2;a++){int j=xy(i,a);host.edit(j,m.p[j],3);}
  }
  else change(id,m.p[id],3);
 }
 void button(Painter& p,int id,int x,int y,int w,int h,const wstring& s,int state=0,int size=13){
  p.button(x,y,w,h,s,state==0&&hover==id?2:state,size);
  if(state!=4)bind(id,x,y,w,h);
 }
 void slider(Painter& p,int id,const wstring& label,int x,int y,int w,DWORD col=mint){
  bind(id,x,y-9,w,42,true);
  if(caching){controls.push_back({id,x,y,w,label,col,-1.f});return;}
  drawSlider(p,id,label,x,y,w,col,m.p[id]);
 }
 void drawSlider(Painter& p,int id,const wstring& label,int x,int y,int w,DWORD col,float v){
  float cx=x+v*w,cy=y+28;
  if(col==mint)col=x>910?0xffc4b8ff:0xff8fdfd2;
  p.dial(x+18,y+6,v,col);
  p.text(label,x+43,y-2,13,light);
  p.text(display(id,v),x+43,y+13,12,col,0,1);
  p.line(x,cy,x+w,cy,0xff0a1514,6);
  p.line(x,cy,x+w,cy,0xff435450,2);p.line(x,cy,cx,cy,col,2);
  p.dot(cx,cy,6,0xff091413);p.dot(cx,cy,4.6f,(hover==id||drag.id==id)?light:col);
  p.line(cx,cy-2,cx,cy+2,0xff344542,1.4f);
 }
 void coordinates(Painter& p,Pt a,int t){
  float x=a.x/dx,y=a.y/dy;
  wstring value= t==0?dec(gateHz(x))+L" Hz":t==1?dec(clockRatio(x))+L" x":t==3?num(int(echoMs(x)+.5f))+L" ms":
   (t==2||busFor(t)>=0)?num(step(x,200)-100):num(step(x,100))+L"%";
  if(t>=TREAD){
   int a=t==TREAD?FIELD_POS:t==TGRAINSIZE?FIELD_GRAIN:FIELD_REV;
   p.text(L"X   "+wstring(axisName(t,0))+L"  "+display(a,x),702,313,13,muted);
   p.text(L"Y   "+wstring(axisName(t,1))+L"  "+display(a+1,1-y),924,313,13,muted);return;
  }
  p.text(L"X   "+wstring(axisName(t,0))+L"  "+value,702,313,13,muted);
  p.text(L"Y   "+wstring(axisName(t,1))+L"  "+num(step(1-y,100))+L"%",924,313,13,muted);
 }
 void rootPanel(Painter& p){
  if(roomView){roomPanel(p);return;}
  bool grow=m.index(GROW);int i=selected,t=m.target(i);
  p.text(L"EVOLUTION",700,159,12,mint,0,1);
  button(p,GROW,935,143,181,31,grow?L"Growth on":L"Growth off",grow?1:0);
  slider(p,RADIUS,L"Radius",702,197,122);
  slider(p,FLOW,L"Growth",849,197,116);
  slider(p,MUTATION,L"Mutation",990,197,122);
  p.line(698,243,1118,243,edgeCol);
  p.dot(708,271,6,colors[t%10]);p.text(L"NODE "+num(i+1),723,271,12,colors[t%10],0,1);
  button(p,ASSIGN,824,253,292,37,dest[t],2,15);p.down(1096,272);
  if(!caching)coordinates(p,m.point(i),t);
  slider(p,slot(i,ENERGY),L"Energy",702,350,188,gold);
  slider(p,slot(i,VELOCITY),L"Pulse speed",924,350,188,gold);
  button(p,DUPLICATE,700,400,128,35,L"Duplicate",m.count()==N?4:0);
  button(p,REMOVE,840,400,118,35,L"Delete",m.count()>1?3:4);
  button(p,CONNECT,970,400,146,35,linking<0?L"Link…":L"Cancel",linking<0?0:1);
  p.line(698,454,1118,454,edgeCol);
  if(linking>=0){
   p.text(L"Choose the second node",701,482,16,gold,0,1);
   p.text(L"Then lock, block or restore the automatic",701,512,13,light);
   p.text(L"link between the nodes.",701,534,13,light);
  }else{
   p.text(L"CONNECTIONS",701,479,12,mint,0,1);
   int locked=0,blocked=0;
   for(int j=0;j<N;j++)if(m.used(j)&&j!=i){int v=m.policy[edge(i,j)];locked+=v==LOCKED;blocked+=v==BROKEN;}
   p.text(num(locked)+L" locked   ·   "+num(blocked)+L" blocked",1114,479,13,muted,2);
   if(busFor(t)>=0){
    button(p,TOCONTROLS,700,501,244,40,L"Mixer  ·  "+wstring(dest[t]),2);
    button(p,TAB+2,955,501,161,40,L"Filters");
   }else if(t>=TREAD){button(p,TOCONTROLS,700,501,416,40,L"Open Samples",2);
   }else if((t>=TGRAIN&&t<=TCRISP)||t>=TFREEZE){
    button(p,ROOTBUS,700,501,244,40,buses[m.index(fBus(i))],2);p.down(926,521);
    button(p,TOCONTROLS,955,501,161,40,t>=TFREEZE?L"Open Lab":L"Open Filters");
   }else if(t==TSPACE||t==TDELAY||t>=TSHIM||t==TDRIFT)
    button(p,TOCONTROLS,700,501,416,40,t>=TDENSE||t==TDRIFT?L"Open Synth":L"Open FX",2);
   else{
    p.text(L"Click a node to open its controls.",701,508,14,light);
    p.text(L"Right-click a link to edit it.",701,534,14,muted);
   }
  }
 }
 int activeLab(int c)const{
  int n=0;for(int e=0;e<LAB_COUNT;e++)n+=m.index(lab(c,e));return n;
 }
 void reorder(){
  if(labFrom<0||labTo<0||labFrom==labTo)return;
  auto list=decodeOrder(m.index(chain(channel)));
  int d=labFrom<labTo?1:-1;
  for(int j=labFrom;j!=labTo;j+=d)std::swap(list[j],list[j+d]);
  change(chain(channel),float(encodeOrder(list))/steps[chain(channel)]);
  host.dirty();
 }
 void labPanel(Painter& p){
  sourceBar(p,ADDLAB);
  auto list=decodeOrder(m.index(chain(channel)));
  int chosen=labPick[channel],id=lab(channel,chosen);
  bool on=m.index(id);
  p.text(L"CHAIN",701,206,11,muted,0,1);
  p.text(num(activeLab(channel))+L" / 7",894,206,11,mint,2,1);
  p.line(905,201,905,546,edgeCol);
  for(int row=0;row<LAB_COUNT;row++){
   int e=list[row],y=222+43*row;bool focus=e==chosen;
   bool hoverRow=hover==LABROW+row,active=m.index(lab(channel,e));
   bool movingHere=labFrom>=0&&labTo!=labFrom&&row==labTo;
   DWORD accent=focus?mint:hoverRow?light:muted;
   p.face(700,y,194,37,6,focus?0xff494758:0xff293a37,focus?0xff303141:0xff182522,movingHere?gold:focus?0xffa6a0d4:0xff465a54);
   for(int a:{0,1})for(int b:{0,1,2})p.dot(711+4*a,y+14+5*b,1.15f,accent);
   p.text(dest[TFREEZE+e],725,y+19,12,focus?0xffe1dbff:light,0,focus);
   if(active)p.halo({877.f,y+19.f},13,gold,85);
   p.dot(877,y+19,6,active?gold:0xff506762);
   if(!active)p.dot(877,y+19,4,0xff192d2c);
   bind(LABROW+row,700,y,162,37);
   bind(LABTOGGLE+e,863,y,31,37);
   if(movingHere){int py=labFrom<row?y+40:y-3;p.line(702,py,891,py,gold,2.4f);}
  }
  p.text(L"Drag to reorder",701,539,12,muted);
  p.text(dest[TFREEZE+chosen],919,206,14,light,0,1);
  button(p,id,919,222,96,36,on?L"On":L"Off",on?1:0);
  button(p,LABDEFAULT,1023,222,93,36,L"Reset",0,12);
  for(int f=L_MIX;f<L_FIELDS;f++){
   int y=281+(f-1)*52;
   if(options(id+f)){
    p.text(labLabel(chosen,f),920,y-2,12,muted,0,1);
    button(p,id+f,919,y+10,197,31,display(id+f,m.p[id+f]),0);p.down(1098,y+26);
   }else slider(p,id+f,labLabel(chosen,f),921,y,191,f==L_MIX?gold:mint);
  }
  int node=-1;
  if(m.index(NETWORK))for(int i=0;i<N;i++)if(m.used(i)&&m.target(i)==TFREEZE+chosen&&m.index(fBus(i))==channel){node=i;break;}
  if(!m.index(ch(channel,POWER))){
   button(p,ch(channel,POWER),919,493,197,35,L"Enable "+wstring(buses[channel]),2,12);
  }else if(chosen==FREEZE){
   int state=on?m.frozen[channel].load():0;
   p.text(!on?L"Turn on to freeze":state<2?L"Waiting for audio":L"Fragment frozen",919,490,12,state==2?gold:muted);
   button(p,RETAKE,919,505,197,32,L"New fragment",state==2?2:4,12);
  }else{
   constexpr const wchar_t* hints[][2]={{L"",L""},{L"The tape wears down",L"as the voice plays."},
    {L"Slow wow and fast flutter",L"vary the pitch."},{L"Sound spreads across",L"nearby frequencies."},
    {L"Reverse echoes with",L"feedback up to 78%."},{L"The material shapes",L"the resonance modes."},
    {L"The fragment repeats",L"and changes each pass."}};
   p.text(hints[chosen][0],919,497,12,muted);p.text(hints[chosen][1],919,516,12,muted);
  }
  if(node>=0)p.text(L"Node "+num(node+1)+L" · "+labLabel(chosen,L_A)+L" and mix",919,548,11,gold);
 }
 void filters(Painter& p){
  sourceBar(p,ADDFILTER);
  bool on=m.index(effect(0));
  button(p,effect(0),700,203,104,34,on?L"On":L"Off",on?1:0);
  button(p,TAB+4,815,203,141,34,L"Mixer");
  button(p,RECIPE,967,203,149,34,L"Filter preset",0);p.down(1101,220);
  for(int j=0;j<8;j++)slider(p,effect(j+1),fields[j+1],702+222*(j/4),267+58*(j%4),188,j<4?mint:gold);
  p.line(700,489,1116,489,edgeCol);
  p.text(L"Each voice has its own pre-mix filter.",701,514,14,light);
  p.text(channel==MANUAL?L"Manual notes = A–L keys and MIDI input.":L"A dot in the menu marks an active filter.",701,540,14,muted);
 }
 void sourceBar(Painter& p,int cmd){
  button(p,BUS,700,145,280,39,buses[channel],2,15);p.down(961,165);
  button(p,cmd,990,145,126,39,m.count()==N?L"10 / 10 nodes":L"+ Node",m.count()==N?4:0);
 }
 void settings(Painter& p,std::initializer_list<int> ids,int first,int stride=55){
  int i=0;
  for(int id:ids){
   int x=702+(i%2)*222,y=first+(i/2)*stride;
   if(options(id)){
    p.text(title(id),x,y-4,12,muted,0,1);
    button(p,id,x,y+7,188,28,display(id,m.p[id]),0,12);p.down(x+172,y+21);
   }else slider(p,id,title(id),x,y+3,188,(i%2)?gold:mint);
   i++;
  }
 }
 void folds(Painter& p,int id,int active,int y,const wchar_t* a,const wchar_t* b){
  button(p,id,700,y,202,32,a,active==1?2:0);
  button(p,id+1,912,y,204,32,b,active==2?2:0);
  p.text(active==1?L"−":L"+",885,y+16,16,mint,1);
  p.text(active==2?L"−":L"+",1099,y+16,16,gold,1);
 }
 void mixerPanel(Painter& p){
  int c=channel;sourceBar(p,ADDVOICE);
  auto toggle=[&](int f,int x,const wchar_t* label){
   int id=ch(c,f);bool hot=m.index(id);
   button(p,id,x,194,98,31,label,hot?(f==MUTED?3:1):0);
  };
  toggle(POWER,700,m.index(ch(c,POWER))?L"On":L"Off");toggle(MUTED,806,L"Mute");toggle(SOLO,912,L"Solo");
  button(p,TAB+2,1018,194,98,31,L"Filters",m.index(effect(0))?2:0);
  slider(p,vol(c),L"Volume",702,247,122);
  slider(p,ch(c,CPAN),L"Pan",847,247,118);
  slider(p,ch(c,ROUTE),L"FX send",989,247,123,gold);
  folds(p,MIXFOLD,mixFold,291,L"Instrument",L"Cycle and motion");
  auto row=[&](std::initializer_list<int> ids){settings(p,ids,348);};
  if(mixFold==2){
   slider(p,ch(c,CYCLE),L"Cycle length",702,353,188);
   slider(p,ch(c,PULSATE),L"Fade",924,353,188,gold);
   slider(p,ch(c,MOD),L"Modulation",702,410,188);
   slider(p,FADE,L"Global fade-in",924,410,188,gold);
   int loop=ch(c,LOOP_AUDIO);
   button(p,loop,700,460,188,33,L"Audio loop",m.index(loop)?1:0);
   p.text(!m.index(loop)?L"Off":m.loopState[c]==2?L"Looping":m.loopState[c]==1?L"Capturing":L"Waiting",924,477,13,mint,0,1);
   p.text(L"Fade brings the voice in and out each cycle.",702,518,13,light);
   p.text(L"Set global motion and LFO period in Synth.",702,541,13,muted);
  }else if(mixFold==1){
   const wchar_t* hint=nullptr;
   switch(c){
    case BASSBUS:row({BASSOCT,BASSLEN,BASSSPARSE});hint=L"Duration and rarity shape the habitat bass.";break;
    case PADBUS:row({VOICING,PADLIGHT,PADATT,PADREL});hint=L"Chords follow the progression in Synth.";break;
    case LEADBUS:row({MELODY,RANGE,NOTES,REST});hint=L"Choose Motifs for smaller leaps and more rests.";break;
    case NATUREBUS:row({RAIN,WIND,SEA,BIRDS,FIRE,NATFREQ});hint=L"The five sources blend with the habitat sounds.";break;
    case MANUAL:hint=L"Play with A–L, the mouse or MIDI in the VST3.";break;
    case DRONE:row({FIFTH,DETUNE,DRONEFILTER});hint=L"The fifth plays alongside the drone root.";break;
    case ARP:row({PATTERN,ARPRATE,SEQLEN,ARPFILL,ARPCHANCE,BPM});hint=L"Tempo is shared with the drums.";break;
    case BELL:row({RARITY,RING,STEREO});hint=L"Random pan spreads the bells across the stereo field.";break;
    case TEXTURE:row({NOISELV,VINYL,TAPENOISE,CLOUDLV});hint=L"Use Filters to further shape the grains.";break;
    case EVENTBUS:row({EVENTTYPE,EVENTPROB,GAP,SWELLTIME});hint=L"Reverse plays other mixer voices backwards.";break;
    case DRUMS:row({BPM,BEATS,SWING,HUMAN,CHANCE,KICK,RIM,SHAKER});break;
   }
   if(hint)p.text(hint,702,535,13,muted);
  }
 }
 void synth(Painter& p){
  p.text(L"ROOT",703,152,11,muted,0,1);p.text(L"SCALE",824,152,11,muted,0,1);
  button(p,KEY,700,166,111,32,display(KEY,m.p[KEY]));p.down(793,182);
  button(p,SCALE,824,166,292,32,scales[m.scaleId()]);p.down(1095,182);
  slider(p,SEED,L"Seed",702,221,300,mint);button(p,ROLL,1022,212,94,34,L"New");
  folds(p,SYNFOLD,synFold,261,L"Macro",L"Generation");
  if(synFold==1)settings(p,{RATE,BRIGHT,ROOM,MOVEMENT,TENSION,DRIFT},320);
  if(synFold==2)settings(p,{PROG,PROGTIME,LFOSEC,WALK,FADE,BPM},320);
  p.line(700,485,1116,485,edgeCol);
  p.text(L"BASE SOUND",701,524,12,mint,0,1);
  bool baseOn=m.spatial.baseSound;
  p.box(801,514,38,20,10,baseOn?0xff387765:edgeCol,hover==BASE_TOGGLE?light:0xff42655a);
  p.dot(baseOn?829:811,524,7,baseOn?mint:muted);
  p.text(baseOn?L"ON":L"OFF",848,524,11,baseOn?mint:gold,0,1);
  bind(BASE_TOGGLE,696,505,181,38);
  button(p,BASE_SOUND,889,505,227,38,presets[m.preset]);p.down(1095,524);
 }
 void rackPanel(Painter& p){
  int t=rack[fxIndex];
  button(p,FXMENU,700,145,280,39,dest[t],2,15);p.down(961,165);
  button(p,ADDEFFECT,990,145,126,39,m.count()==N?L"10 / 10 nodes":L"+ Node",m.count()==N?4:0);
  button(p,FXFOLD,700,199,416,32,fxIndex<6?L"FX return":L"Master dynamics",fxFold?2:0);
  p.text(fxFold?L"−":L"+",1098,215,16,mint,1);
  auto row=[&](std::initializer_list<int> ids){settings(p,ids,255);};
  if(fxFold)switch(t){
   case TSPACE:row({ROOM,VERBTAIL});break;
   case TDELAY:row({ECHO,DELAYTIME,REGEN});break;
   case TSHIM:row({SHIM,SHIMTONE});break;
   case TCHORUS:row({CHORUS,CHRATE});break;
   case TFILTER:row({FILTERMIX,CUTOFF});break;
   case TTAPE:row({TAPEMIX,DRIVE});break;
   case TCOMP:row({THRESH,RATIO});break;
   case TLIMIT:row({CEILING,RECOVER});break;
  }
  button(p,MASTERFOLD,700,360,416,32,fxIndex<6?L"Master  ·  Compressor and limiter":L"Space and delay",masterFold?2:0);
  p.text(masterFold?L"−":L"+",1098,376,16,gold,1);
  if(masterFold){
   if(fxIndex<6)settings(p,{THRESH,RATIO,CEILING,RECOVER},413);
   else settings(p,{ROOM,VERBTAIL,ECHO,REGEN},413);
  }
  bool controlled=false;
  for(int i=0;i<N;i++)if(m.used(i)&&m.target(i)==t&&m.index(NETWORK))controlled=true;
  if(controlled)p.text(L"Network control · move node "+wstring(dest[t])+L".",702,536,13,gold);
  else p.text(fxIndex<6?L"Set each voice’s send in Mixer.":L"Dynamics affect the entire mix.",702,536,13,muted);
 }
 void habitats(Painter& p){
  int chosen=m.index(ECO);
  for(int i=0;i<COUNT_ECO;i++){
   int x=695+217*(i%2),y=144+80*(i/2),w=209,h=72;
   DWORD accent=worlds[i].glow;
   if(!thumbnail[i]){
    thumbnail[i]=std::make_unique<Bitmap>(2*(w-6),2*(h-6),PixelFormat32bppPARGB);
    Graphics g(thumbnail[i].get());g.ScaleTransform(2,2);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Painter mini{g,fonts};scene(mini,i,0,0,w-6,h-6,1.8f,0,.4f,true);
    LinearGradientBrush shade(Point(0,11),Point(0,h-6),Color(0x00051415),Color(0xf5040c10));
    g.FillRectangle(&shade,0,11,w-6,h-17);
   }
   p.box(x,y,w,h,7,chosen==i?accent:hover==PICK+i?muted:edgeCol);
   p.g.DrawImage(thumbnail[i].get(),x+3,y+3,w-6,h-6);
   p.text(habitat[i],x+12,y+52,14,light,0,1);
   if(chosen==i){
    p.dot(x+w-18,y+17,9,accent);p.line(x+w-22,y+17,x+w-19,y+20,bg,1.8f);
    p.line(x+w-19,y+20,x+w-14,y+14,bg,1.8f);
   }
   bind(PICK+i,x,y,w,h);
  }
  auto color=worlds[chosen].glow;
  p.dot(705,479,4.2f,color);
  const wchar_t* detail=m.p[AMOUNT]<.001f?L"Raise Intensity to hear the environment":
   m.p[IDENTITY]<.001f?L"Original habitat timbres":character[chosen];
  p.text(detail,718,479,14,light);
  if(chosen==DECAY)p.text(num(step(m.erosion,100))+L"%",1115,479,13,color,2,1);
  slider(p,AMOUNT,L"Intensity",702,512,188,color);
  slider(p,IDENTITY,L"Character",924,512,188,gold);
 }
 void diceBar(Painter& p){
  bool locked=m.writing,undo=!locked&&!dice.past.empty();
  bool hot=hover==DICE&&!locked;
  DWORD ink=locked?0xff64817c:hot?bg:gold;
  p.box(144,97,103,30,8,locked?0xff192d2c:hot?gold:0xff382e22,locked?edgeCol:hot?gold:0xff786044);
  p.box(155,104,16,16,3,ink);
  for(Pt v:{Pt{159,108},Pt{167,108},Pt{163,112},Pt{159,116},Pt{167,116}})
   p.dot(v.x,v.y,1.35f,hot?gold:bg);
  p.text(L"Random",207,112,13,ink,1,1);
  if(!locked)bind(DICE,144,97,103,30);
  button(p,DICEBACK,253,97,32,30,L"",undo?0:4);
  DWORD line=undo?mint:0xff57706a;
  p.line(262,109,270,109,line,1.8f);p.line(262,109,266,105,line,1.8f);p.line(262,109,266,113,line,1.8f);
  Pen pen(line,1.8f);p.g.DrawArc(&pen,266,109,10,10,-90,180);p.line(266,119,271,119,line,1.8f);
  wstring label=num(m.count())+(m.count()==1?L" node · ":L" nodes · ")+num(garden.count)+(garden.count==1?L" link":L" links");
  if(locked)label=L"Recording";
  else if(hover==DICEBACK&&undo)label=L"Previous sound";
  else if(rollFlash>0)label=(rolledBack?L"Restored · ":L"Seed ")+num(m.index(SEED)+1);
  else if(hot)label=L"New preset";
  p.text(label,350,112,12,rollFlash>0&&!locked?mint:muted,1);
 }
 void paint(Graphics& g){
  g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  Painter p{g,fonts};
  if(roomView&&!m.spatial.visited)roomView=false;
  if(!m.used(selected)){
   for(int i=0;i<N;i++)if(m.used(i)){follow(i);break;}
  }
  nHits=0;g.Clear(Color(bg));
  p.casing(24,9,1112,65);
  // Fine line mushroom emblem
  Pen pen(Color(0xffc2e5d6),1.6f);
  g.DrawBezier(&pen,38,43,41,17,71,17,74,43);
  g.DrawBezier(&pen,38,43,46,38,66,38,74,43);
  g.DrawBezier(&pen,38,43,43,47,50,48,54,48);
  g.DrawBezier(&pen,74,43,69,47,62,48,58,48);
  g.DrawBezier(&pen,54,41,55,51,46,60,56,60);
  g.DrawBezier(&pen,58,41,57,51,66,60,56,60);
  for(int j:{-1,1})for(int k=1;k<4;k++)p.line(56+j*(3+k),41,56+j*(4+k*3),46-k*.5f,0xff82b6a4);
  int env=m.index(ECO);DWORD ink=worlds[env].glow;
  p.text(L"Micelio",85,32,28,light);p.text(L"ECOSYSTEMS   /   4.3.2",87,56,11,0xffd5bf98);
  button(p,PREV,268,20,40,44,L"‹",0,25);
  p.face(314,20,209,44,6,0xff101b19,tint(panel,ink,hover==LIST?.21f:.08f),tint(panel,ink,.41f));
  p.text(habitat[env],418,42,15,ink,1,1);bind(LIST,314,20,209,44);
  button(p,NEXT,529,20,40,44,L"›",0,25);button(p,FILEMENU,583,20,72,44,L"File");
  button(p,TRACE,669,20,109,44,m.liveInput?L"Sensor":m.length?L"CSV data":L"Simulated",m.liveInput||m.length?2:0);
  if(!host.plugin())button(p,AUDIO_MENU,792,20,82,44,L"Audio",host.audioProblem()?3:0);
  if(host.plugin())button(p,SYNC,889,20,91,44,L"DAW",m.index(SYNC)?2:0);
  else button(p,RECORD,889,20,91,44,host.recording()?L"■  Stop":host.pending()?L"Save…":L"●  REC",host.recording()?3:0);
  button(p,RUN,994,20,142,44,m.running?L"■   Stop":L"▶   Start",1,16);
  p.casing(24,84,640,486,54);
  button(p,NETWORK,40,97,96,30,m.index(NETWORK)?L"Net ON":L"Net OFF",m.index(NETWORK)?2:0);
  diceBar(p);
  button(p,HOME_ROOT,415,97,108,30,roomView?L"Reset space":L"Reset");
  button(p,ADDNODE,534,97,114,30,L"+ Node",m.count()<N?2:4);
  bool rec=m.writing;int size=m.frames;
  p.text(L"GESTURES",43,515,11,gold,0,1);
  if(!caching)gestureTime(p,size);
  button(p,REC_GESTURE,132,510,147,38,rec?L"■  End gesture":L"●  Record",rec?3:0);
  button(p,LOOP_GESTURE,290,510,89,38,L"Loop",m.loop?1:size>1&&m.recordMask&&!rec?0:4);
  if(!caching)gestureLine(p,size,rec,m.playhead);
  button(p,ERASE_GESTURE,558,510,91,38,L"Clear",size&&!rec?0:4,12);
  p.casing(680,84,456,486,52);
  const wchar_t* tabs[]={L"Roots",L"Synth",L"Filters",L"Habitats",L"Mixer",L"FX",L"Lab"};
  constexpr int pages[]={3,0,1,4,2,5,6},widths[]={74,62,64,58,58,42,49};
  int left=689;
  for(int j=0;j<7;j++){
   int i=pages[j];button(p,TAB+i,left,93,widths[j],36,tabs[i],page==i?2:0,12);
   left+=widths[j]+5;
  }
  if(page==7)samplePanel(p);else if(page==8)bioPanel(p);else if(page==9)tuningPanel(p);else if(page==0)rootPanel(p);else if(page==1)synth(p);else if(page==2)filters(p);
  else if(page==4)mixerPanel(p);else if(page==5)rackPanel(p);else if(page==6)labPanel(p);else habitats(p);
  p.casing(24,585,1112,wide()?197:106);
  button(p,TAB+7,215,592,146,24,L"Samples",page==7?2:0,12);
  button(p,TAB+8,371,592,142,24,L"Biodata",page==8?2:0,12);
  button(p,TAB+9,523,592,153,24,L"Tuning",page==9?2:0,12);
  p.text(L"MANUAL NOTES",43,605,11,mint,0,1);
  p.text(L"Keys A – L",835,605,12,muted,2);
  if(wide())keyboard(p);else for(int i=0;i<9;i++){
   int note=m.pad(i),x=43+89*i;bool hot=lit==i;
   p.box(x,624,82,55,6,0xff080e0c);
   p.face(x,621,82,55,6,hot?mint:hover==i+PAD?0xff516c62:0xff364944,hot?0xff68ac98:0xff1e2d29,hot?mint:0xff52645c);
   p.box(x+1,622,80,53,5,0x00000000,0xffd68c54);
   p.text(wstring(keys[note%12])+num(note/12-1),x+41,649,14,hot?bg:light,1,1);
   bind(PAD+i,x,621,82,55);
  }
  p.line(864,601,864,675,edgeCol);slider(p,GAIN,L"Volume",889,611,222);
  if(!caching){network(p);meter(p,int(ceilf(37*sqrtf(m.level.load()))));}
 }
 void gestureTime(Painter& p,int size){p.text(dec(size/float(FPS))+L" s",42,541,14,light);}
 void gestureLine(Painter& p,int size,bool rec,int head){
  p.line(398,529,544,529,edgeCol,4);
  float progress=rec?size/float(FRAMES):m.loop&&size?head/float(size):size>1?1.f:0.f;
  if(size)p.line(398,529,398+146*unit(progress),529,rec?rose:gold,4);
 }
 void network(Painter& p){
  if(roomView){roomMap(p);toolRail(p);return;}
  garden.paint(p,m,selected,moving?drag.id-NODE:-1,linking);
  if(linking>=0){p.box(190,450,308,30,10,bg);p.text(L"Choose the second node",344,466,14,gold,1,1);}
  if(m.lastHz>0)p.text(num(int(m.lastHz+.5f))+L" Hz",645,475,12,muted,2);
  if(m.length||m.liveInput){p.line(78,474,162,474,edgeCol,2);p.dot(78+84*m.signal,474,3,mint);}
  toolRail(p);
 }
 void meter(Painter& p,int bars){
  SolidBrush trough(0xff14201f);p.g.FillRectangle(&trough,887,656,226,18);
  for(int j=0;j<37;j++)p.box(889+j*6,658,4,13,1,j<bars?(j>28?gold:j>20?0xffc4b8ff:0xff8fdfd2):edgeCol);
 }
 void timer(){
  auto now=Clock::now();float dt=min(.12f,std::chrono::duration<float>(now-stamp).count());stamp=now;
  if(rollFlash>0)rollFlash-=dt;
  if(age>0){age-=dt;if(age<=0)lit=-1;}
  if(previousRecord&&!m.writing)host.dirty();previousRecord=m.writing;
  garden.update(m,dt);
 }
 static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
  UI* u=(UI*)GetWindowLongPtrW(h,GWLP_USERDATA);
  if(msg==WM_NCCREATE){u=(UI*)((CREATESTRUCTW*)lp)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)u);u->win=h;}
  if(!u)return DefWindowProcW(h,msg,wp,lp);
  int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
  if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONDOWN||msg==WM_RBUTTONUP){
   POINT a=u->view.logical(x,y);x=a.x;y=a.y;
  }
  switch(msg){
   case WM_GETMINMAXINFO:
    if(!u->host.plugin()){reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={760,490};return 0;}break;
   case WM_DPICHANGED:
    if(!u->host.plugin()&&!u->full){auto r=(RECT*)lp;SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);}return 0;
   case WM_SIZE:
    if(wp!=SIZE_MINIMIZED){int w=LOWORD(lp),b=HIWORD(lp);
     bool was=u->wide();u->view.fit(w,b,!u->host.plugin()&&(u->full||wp==SIZE_MAXIMIZED||(w>=1160&&b>=800)));
     if(was&&!u->wide())u->releaseKeys();u->ready=false;InvalidateRect(h,nullptr,FALSE);}return 0;
   case WM_ENTERSIZEMOVE:u->windowDrag=true;return 0;
   case WM_EXITSIZEMOVE:u->windowDrag=false;u->stamp=Clock::now();InvalidateRect(h,nullptr,FALSE);return 0;

   case WM_CREATE:u->stamp=Clock::now();SetTimer(h,1,16,nullptr);return 0;
   case MM_MIM_DATA:
    if(u->bio.input&&HMIDIIN(wp)==u->bio.input&&(lp&0xf0)==0xb0&&((lp>>8)&127)==u->m.index(BIO_CC))
     u->bio.measure(u->m,((lp>>16)&127)/127.f,GetTickCount64());
    return 0;
   case WM_TIMER:
    if(wp==1){
     u->bio.poll(u->m);
     if(u->csvActive()&&u->m.running)u->bio.measure(u->m,u->m.signal,GetTickCount64(),false);
    }
    if(wp==1&&!u->windowDrag&&!IsIconic(h)&&IsWindowVisible(h))InvalidateRect(h,nullptr,FALSE);return 0;
   case WM_ERASEBKGND:return 1;
   case WM_PAINT:{
    PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);
    u->present(dc,ps.rcPaint);EndPaint(h,&ps);return 0;}
   case WM_MOUSEMOVE:{
    int old=u->hover;u->move(x,y);
    if(u->drag.id>=0||old!=u->hover)InvalidateRect(h,nullptr,FALSE);
    return 0;}
   case WM_LBUTTONDOWN:u->press(x,y);return 0;
   case WM_RBUTTONUP:if(u->drag.id<0)u->context(x,y);return 0;
   case WM_LBUTTONUP:if(GetCapture()==h)ReleaseCapture();return 0;
   case WM_CAPTURECHANGED:u->endDrag();InvalidateRect(h,nullptr,FALSE);return 0;
   case WM_MOUSEWHEEL:{
    POINT pt{x,y};ScreenToClient(h,&pt);pt=u->view.logical(pt.x,pt.y);auto q=u->hit(pt.x,pt.y);
    if(q.id!=u->wheelId){u->wheelId=q.id;u->wheelRemainder=0;}
    if(q.id>=ATTACK_DIAL&&q.id<=VELOCITY_DIAL){
     auto& v=u->m.keyDial[q.id-ATTACK_DIAL];v=unit(v+GET_WHEEL_DELTA_WPARAM(wp)/6000.f);u->ready=false;return 0;
    }
    if(!q.slider)return 0;
    int i=q.id,delta=GET_WHEEL_DELTA_WPARAM(wp);
    float amount=delta/float(WHEEL_DELTA*100);
    if(steps[i]){
     u->wheelRemainder+=delta;
     int ticks=u->wheelRemainder/WHEEL_DELTA;u->wheelRemainder%=WHEEL_DELTA;
     if(!ticks)return 0;
     amount=ticks/float(steps[i]);
    }
    if(i>=V32&&i<LAB_NODES)u->change(lab(u->channel,labEffect(i)),1);
    if(fxParam(i))u->change(u->effect(ENABLED),1);
    u->change(i,u->m.p[i]+amount);
    InvalidateRect(h,nullptr,FALSE);return 0;}
   case WM_KEYDOWN:if(!(lp&(1<<30))){
    if(wp==VK_F11||(wp==VK_ESCAPE&&u->full))u->fullscreen();else if(wp==VK_SPACE)u->toggle();else if(wp==VK_ESCAPE)u->linking=-1;
    else if(wp>='A'&&wp<='Z'){auto pos=wcschr(letters,wchar_t(wp));if(pos){int j=int(pos-letters);if(u->wide())u->keyDown(j,u->m.pad(j)+12*u->octave);else u->play(j);}}
   }return 0;
   case WM_KEYUP:if(wp>='A'&&wp<='Z'){auto pos=wcschr(letters,wchar_t(wp));if(pos)u->keyUp(int(pos-letters));}return 0;
   case WM_KILLFOCUS:u->releaseKeys();return 0;
   case WM_CLOSE:if(!u->host.canClose(h))return 0;break;
   case WM_DESTROY:u->releaseKeys();u->bio.capture(false);u->bio.disconnect(u->m);u->bio.closeOut();KillTimer(h,1);u->win=nullptr;if(!u->host.plugin())PostQuitMessage(0);return 0;
  }
  return DefWindowProcW(h,msg,wp,lp);
 }
 bool open(HWND parent=nullptr){
  GdiplusStartupInput input;
  if(GdiplusStartup(&token,&input,nullptr)!=Ok)return false;
  fonts=new Fonts;garden.update(m,.05f);
  WNDCLASSW wc{};wc.hInstance=module;wc.lpfnWndProc=proc;wc.lpszClassName=L"MicelioSynthUI432";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(module,MAKEINTRESOURCEW(1));RegisterClassW(&wc);
  DWORD style=(parent?WS_CHILD:WS_OVERLAPPED|WS_THICKFRAME|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX)|WS_VISIBLE;
  RECT r{0,0,W,H};AdjustWindowRect(&r,style,FALSE);
  return CreateWindowW(wc.lpszClassName,L"Micelio 4.3.2  /  Sound Ecosystems",style,parent?0:CW_USEDEFAULT,parent?0:CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,parent,nullptr,module,this)!=nullptr;
 }
};
}
