#include "audio.h"
#include "showcase.h"
#include <cassert>
#include <fcntl.h>
#include <io.h>
using namespace mc;
int main(int argc,char** argv){
 SetErrorMode(SEM_NOGPFAULTERRORBOX);mc::module=GetModuleHandleW(nullptr);CoInitialize(nullptr);
 auto d=std::make_unique<Desktop>();UI ui(*d);assert(ui.open());auto& m=d->model;
 CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
 std::vector<BYTE> pixels(W*H*4),large(4*W*H*4);
 Bitmap surface(2*W,2*H,W*8,PixelFormat32bppARGB,large.data());
 Bitmap image(W,H,W*4,PixelFormat32bppARGB,pixels.data());
 auto screen=[&](const wchar_t* name=nullptr){
  // Supersample the preview as some Wine GDI+ backends ignore SmoothingMode.
  {Graphics g(&surface);g.ScaleTransform(2,2);ui.paint(g);}
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   auto q=large.data()+16*W*y+8*x;
   for(int c=0;c<4;c++)pixels[4*(y*W+x)+c]=(q[c]+q[c+4]+q[c+8*W]+q[c+4+8*W]+2)/4;
  }
  if(name)assert(image.Save(name,&png,nullptr)==Ok);
 };
 auto click=[&](int x,int y){ui.press(x,y);if(GetCapture()==ui.win)ReleaseCapture();};
 if(argc>1&&(!strcmp(argv[1],"tour")||!strcmp(argv[1],"soundtrack"))){
  bool soundtrack=!strcmp(argv[1],"soundtrack");
  // Capture the same UI and engine as the stand-alone application at 25 fps.
  _setmode(_fileno(stdout),_O_BINARY);
  FILE* sound=fopen(soundtrack?"mix.raw":"tour.raw","wb");assert(sound);
  d->synth.prepare(48000);d->alive=true;m.p[RUN]=1;
  const int block=48000/25;float l[block],r[block],stereo[block*2];
  Pt initial{};
  for(int n=0;n<1050;n++){
   if(n==42){initial=ui.garden.q[3];click(int(initial.x),int(initial.y));assert(ui.page==0&&ui.selected==3);}
   if(n==60){initial=ui.garden.q[3];ui.press(int(initial.x)+4,int(initial.y)-3);}
   if(n>=60&&n<139){
    float t=ease((n-60)/78.f);
    ui.move(int(blend(initial.x,211,t))+4,int(blend(initial.y,392,t)-31*sinf(6*t))-3);
   }
   if(n==139)ReleaseCapture();
   if(n==157)click(736,111);
   if(n>=175&&(n-175)%125==0){
    int j=1+(n-175)/125;
    click(788+217*(j%2),180+80*(j/2));assert(m.index(ECO)==j);
   }
   d->synth.process(l,r,block,true);
   for(int j=0;j<block;j++){stereo[2*j]=l[j];stereo[2*j+1]=r[j];}
   fwrite(stereo,sizeof(float),2*block,sound);
   ui.garden.update(m,.04f);
   if(!soundtrack||n==0||n==42||n==157)screen();
   if(!soundtrack&&fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size())return 2;
  }
  fclose(sound);return 0;
 }
 if(argc>1&&strcmp(argv[1],"movie")==0){
  d->synth.prepare(48000);d->alive=true;m.p[RUN]=1;m.p[GROW]=1;
  FILE* file=fopen("living.bgra","wb");FILE* sound=fopen("sound.raw","wb");assert(file&&sound);
  for(int n=0;n<360;n++){
   static Pt start;
   if(n==40)ui.action(REC_GESTURE,0,0);
   if(n==48){start=ui.garden.q[3];ui.press(int(start.x),int(start.y));}
   if(n>=48&&n<150){float t=ease((n-48)/100.f);ui.move(int(blend(start.x,189,t)),int(blend(start.y,343,t)-35*sinf(6*t)));}
   if(n==150)ReleaseCapture();
   if(n==165)ui.action(REC_GESTURE,0,0);
   if(n==188){m.policy[edge(0,3)]=LOCKED;}
   if(n==227)ui.newNode(false,{409,127});
   if(n==277){m.p[MUTATION]=.88f;m.p[FLOW]=.77f;}
   float l[1600],r[1600],stereo[3200];d->synth.process(l,r,1600,true);
   for(int j=0;j<1600;j++){stereo[j*2]=l[j];stereo[j*2+1]=r[j];}
   fwrite(stereo,sizeof(float),3200,sound);
   ui.garden.update(m,1.f/30);screen();assert(fwrite(pixels.data(),1,pixels.size(),file)==pixels.size());
  }
  fclose(file);fclose(sound);return 0;
 }
 d->synth.prepare(48000);d->alive=true;m.p[RUN]=1;m.p[GROW]=1;
 float l[480],r[480];auto run=[&](int ticks){while(ticks--){d->synth.process(l,r,480,true);ui.garden.update(m,.01f);}};
 if(argc>1&&!strcmp(argv[1],"endpoint")){
  d->preferSpatial=true;m.spatial.enabled=true;m.spatial.visited=true;
  assert(d->init());Sleep(800);assert(d->alive);
  printf("Windows objects: %d (-1 means stereo fallback)\n",int(d->objectCount));d->closeDevice();return 0;
 }
 if(argc>1&&!strcmp(argv[1],"space")){
  m.p[GROW]=0;run(30);screen(L"Roots42.png");auto base=m.anchor(0);
  click(45,205);assert(ui.roomView&&m.spatial.enabled);
  auto a=m.spatial.get(0),b=m.spatial.get(1);
  run(150);assert(m.spatial.get(0).phase!=a.phase&&m.spatial.get(1).phase==b.phase);
  screen(L"Spatial.png");ui.drawFrame();assert(ui.surface->Save(L"Native.png",&png,nullptr)==Ok);
  click(633,198);assert(!m.spatial.get(0).spin&&m.spatial.get(2).spin);
  auto pt=ui.roomPoint(0);ui.press(int(pt.x),int(pt.y));ui.move(389,314);ReleaseCapture();
  assert(m.spatial.get(0).radius>95&&(m.anchor(0)-base).len()<.01f);
  screen();click(753,395);assert(m.count()==6);
  click(45,164);assert(!ui.roomView&&m.used(5)&&m.spatial.enabled);
  ui.insert(TDRONE);assert(m.count()==7);
  click(45,205);screen();assert(ui.roomHit(500,372).id==UI::ROOM_ROW+6);
  click(1000,162);assert(!m.spatial.enabled);
  auto room=m.spatial.save();assert(saveState(L"Space.micelio",m.save(),m.clip(),room));
  m.defaults();assert(readState(L"Space.micelio",m));assert(m.count()==7&&m.spatial.node[0]==room.node[0]);
  puts("PASS spatial tool, independent rotation, dragging, shared nodes, bypass and preset");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"field")){
  run(120);screen();click(300,603);screen(L"Samples.png");assert(ui.page==7);
  for(int t=TREAD;t<DEST;t++){
   ui.insert(t);assert(m.target(ui.selected)==t);screen();
   click(905,521);screen();assert(ui.page==7);
  }
  click(443,602);screen();assert(ui.page==8);
  ui.bio.capture(true);ui.bio.range=1023;
  const char* data="broken\n123\n";ui.bio.serialBytes(m,data,strlen(data),GetTickCount64());
  assert(ui.bio.head==1);
  ui.bio.last=0;ui.bio.serialBytes(m,"999\n",4,GetTickCount64());
  assert(m.bioNote>=0&&m.liveInput&&ui.bio.log.size()==2);
  ui.bio.capture(false);assert(ui.bio.log.size()==4);ui.bio.disconnect(m);
  ui.bio.log.clear();m.trace(nullptr,0);
  FILE* csv=fopen("../../dist/Example.csv","rb");assert(csv);
  auto values=readTrace(csv);fclose(csv);assert(!values.empty());
  m.trace(values.data(),int(values.size()));m.p[BIO_CSV]=1;
  for(int i=0;i<192;i++)ui.bio.measure(m,values[i*values.size()/192],GetTickCount64(),false);
  screen(L"Biodata.png");assert(!m.liveInput);
  click(991,465);screen();assert(ui.page==9);
  click(1050,228);screen();assert(m.index(TUNE_DIV)>7);
  click(1075,337);screen(L"Tuning.png");assert(m.p[TUNE_CENT]>.5f);
  click(1033,156);screen();assert(m.index(TUNE_DIV)==7&&m.p[TUNE_CENT]==.5f);
  ui.drawFrame();ui.page=8;ui.drawFrame();ui.page=7;ui.drawFrame();
  puts("PASS field controls, routing, serial parser, MIDI capture, CSV graph, tuning");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"lab")){
  showcase(m,false);ui.channel=PADBUS;run(170);screen();
  click(1098,110);screen();assert(ui.page==6&&ui.activeLab(PADBUS)==0);
  click(877,240);run(60);screen();
  assert(m.index(lab(PADBUS,FREEZE))&&m.frozen[PADBUS]==2);
  click(957,518);run(85);screen();assert(m.recapture[PADBUS]==1&&m.frozen[PADBUS]==2);
  click(877,240+3*43);run(50);screen(L"Lab.png");
  assert(m.index(lab(PADBUS,BLUR))&&ui.activeLab(PADBUS)==2&&!ui.activeLab(BASSBUS));
  click(965,240);screen();assert(!m.index(lab(PADBUS,BLUR)));
  click(1036,353);screen();assert(m.index(lab(PADBUS,BLUR)));
  ui.press(752,240+3*43);ui.move(764,239);screen(L"Drag.png");ReleaseCapture();run(38);screen();
  auto seq=decodeOrder(m.index(chain(PADBUS)));assert(seq[0]==BLUR&&seq[1]==FREEZE);
  assert(m.index(chain(BASSBUS))==0);
  click(748,283);screen(L"Freeze.png");
  click(877,240+5*43);run(45);screen(L"Resonator.png");
  assert(m.index(lab(PADBUS,RESONATOR))&&ui.labPick[PADBUS]==RESONATOR);
  click(1050,160);run(15);screen(L"Node.png");
  assert(ui.page==0&&m.target(ui.selected)==TRESONATOR&&m.index(fBus(ui.selected))==PADBUS);
  click(1030,518);screen(L"VoiceLab.png");assert(ui.page==6&&ui.channel==PADBUS);
  auto state=m.save();m.p[chain(PADBUS)]=0;m.remove(ui.selected);
  assert(m.restore(state,sizeof state)&&m.target(ui.selected)==TRESONATOR&&m.index(chain(PADBUS))>0);
  run(150);assert(m.frozen[PADBUS]==2);
  puts("PASS Lab toggles, freeze, recapture, order, independence, node and preset roundtrip");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"dice")){
  ui.dice.random.a=32177;
  run(120);screen(L"Initial.png");
  assert(ui.hit(187,112).id==DICE&&ui.hit(260,112).id==-1);
  auto original=m.save();click(187,112);run(80);screen(L"Random.png");
  assert(m.running&&m.index(RUN)&&m.p[ECO]!=original.data[ECO]&&ui.hit(260,112).id==DICEBACK);
  auto a=m.save();click(205,113);run(90);screen(L"Next.png");
  assert(m.p[ECO]!=a.data[ECO]&&(m.p[SCALE]!=a.data[SCALE]||m.p[MINORSCALE]!=a.data[MINORSCALE]));
  click(269,112);run(10);screen();auto restored=m.save();
  assert(!memcmp(&restored,&a,sizeof a));click(265,110);run(30);screen();
  restored=m.save();assert(!memcmp(&restored,&original,sizeof original));
  m.startGestures();screen();assert(ui.hit(187,112).id==-1);
  m.finishGestures();ui.rollFlash=0;screen();
  click(78,112);assert(!m.index(NETWORK));
  for(int j=0;j<20;j++){int eco=m.index(ECO);click(191,115);assert(m.index(ECO)!=eco&&!m.index(NETWORK));run(7);screen();}
  puts("PASS button placement, live generation, two exact undos, network off, recording guard, rapid clicks");
  return 0;
 }
 if(argc>1&&!strcmp(argv[1],"studio")){
  showcase(m,false);ui.follow(7);ui.page=4;
  run(365);screen(L"Lichens.png");ui.page=2;ui.channel=LEADBUS;screen(L"Grains.png");
  ui.page=0;ui.follow(6);screen(L"LichensNode.png");return 0;
 }
 run(240);screen(L"Roots.png");
 if(argc>1&&strcmp(argv[1],"gallery")==0){
  assert(display(AMOUNT,m.p[AMOUNT])==L"88%");
  auto state=m.save();m.policy[edge(2,3)]=LOCKED;m.recipe(2,1);
  for(int j=0;j<COUNT_ECO;j++){
   click(788+217*(j%2),180+80*(j/2));assert(m.index(ECO)==j);
   run(85);screen((L"Echo"+num(j)+L".png").c_str());
   assert(m.policy[edge(2,3)]==LOCKED&&m.index(fx(2,ENABLED)));
  }
  click(548,41);assert(!m.index(ECO));click(289,41);assert(m.index(ECO)==7);
  click(796,532);assert(fabs(m.p[AMOUNT]-.5f)<.01f);
  click(924,532);assert(m.p[IDENTITY]==0);
  click(1112,532);assert(m.p[IDENTITY]==1);
  assert(m.restore(state,sizeof state));
  puts("PASS gallery, all 8 environments, navigation, intensity and routing");return 0;
 }
 {
  auto st=m.save();m.p[GROW]=0;m.p[NETWORK]=0;
  run(40);ui.page=2;screen();
  auto at=ui.garden.q[1];auto anchor=m.anchor(1);
  ui.press(int(at.x),int(at.y));ui.move(int(at.x)+1,int(at.y)-2);
  ReleaseCapture();
  assert(ui.page==0&&ui.selected==1&&m.held<0&&!ui.moving&&!m.index(NETWORK));
  assert((m.anchor(1)-anchor).len()<.001f);
  auto tag=ui.garden.labelAt[3];assert(tag.w>0);click(int(tag.x),int(tag.y));assert(ui.selected==3);
  m.setPoint(0,{40,100});m.setPoint(1,{180,100});run(65);screen();
  auto q=ui.garden.q[0];int x=int(q.x)+6,y=int(q.y)-4;
  ui.press(x,y);assert(!ui.moving);
  for(int j=4;j<=280;j++){
   ui.move(x+j,y);assert(m.held==0);
   auto expected=q+Pt{float(j),0};
   assert((ui.garden.q[0]-expected).len()<.01f);
   if(j%3==0)run(1);
   assert((ui.garden.q[0]-expected).len()<.01f);
  }
  ReleaseCapture();run(1);assert((ui.garden.q[0]-q-Pt{280,0}).len()<.02f);
  assert(m.restore(st,sizeof st));run(40);screen();
  puts("PASS click, label, filter-to-node, 277 cursor events over another node, audio handoff");
 }
 int before=m.count();
 ui.insert(TDRONE);assert(m.index(ch(DRONE,POWER)));assert(m.count()==before+1);
 run(46);screen();click(756,416);assert(m.count()==before+2);
 run(30);screen();click(888,418);assert(m.count()==before+1);
 run(40);screen();click(201,534);assert(m.writing);
 run(5);ui.press(int(ui.garden.q[3].x),int(ui.garden.q[3].y));assert(ui.selected==3&&!ui.moving);
 for(int j=0;j<160;j++){ui.move(450-j,224+int(30*sinf(j*.07f)));run(1);}
 ReleaseCapture();run(15);screen();click(209,528);assert(!m.writing&&m.loop&&m.frames>10);
 run(55);screen(L"Gestures.png");
 auto st=m.save();assert(m.restore(st,sizeof st));
 ui.channel=LEADBUS;click(1017,114);screen();assert(ui.page==2);click(744,220);assert(m.index(fx(2,ENABLED)));
 run(100);screen(L"Filters.png");click(869,107);screen(L"Synth.png");assert(ui.page==1);
 click(998,278);screen(L"Generation.png");assert(ui.synFold==2);
 click(938,112);screen();assert(ui.page==4);
 ui.channel=DRUMS;screen();click(720,212);assert(m.index(ch(DRUMS,POWER)));
 click(843,211);assert(m.index(ch(DRUMS,MUTED)));click(843,211);
 click(955,211);assert(m.index(ch(DRUMS,SOLO)));click(955,211);
 click(1090,263);assert(m.p[ch(DRUMS,ROUTE)]>.82f);screen(L"Drums.png");
 click(962,307);screen(L"Cycles.png");assert(ui.mixFold==2);click(768,469);assert(m.index(ch(DRUMS,LOOP_AUDIO)));
 click(962,307);screen();assert(!ui.mixFold);click(734,307);screen();assert(ui.mixFold==1);
 click(1030,165);assert(ui.page==0&&m.target(ui.selected)==TDRUMS);
 screen();click(752,513);assert(ui.page==4&&ui.channel==DRUMS);
 ui.channel=ARP;screen(L"Mixer.png");click(1051,109);assert(ui.page==5);
 ui.fxIndex=2;screen(L"FX.png");click(1030,167);
 assert(ui.page==0&&m.target(ui.selected)==TSHIM);screen(L"Junction.png");
 click(793,514);assert(ui.page==5&&ui.fxIndex==2);
 ui.channel=BELL;ui.insert(TCRISP);int id=ui.selected;screen(L"Voice.png");
 assert(m.index(fBus(id))==BELL&&m.index(fx(BELL,ENABLED)));
 ui.channel=NATUREBUS;click(1054,515);assert(ui.page==2&&ui.channel==BELL);
 ui.channel=TEXTURE;ui.assign(TGRAIN);assert(m.index(fBus(id))==TEXTURE);
 auto snap=m.save();m.remove(id);assert(m.restore(snap,sizeof snap));
 ui.follow(id);assert(ui.channel==TEXTURE&&m.target(id)==TGRAIN);
 puts("PASS mixer, foldouts, insert routing, FX, nodes and save");
 d->alive=false;
 for(int k=0;k<2;k++){
  d->legacy=k;assert(d->init());FILE* f=fopen("app.wav","wb");assert(f&&d->rec.start(f,d->format.rate));
  Sleep(1150);d->rec.stop();d->closeDevice();
  printf("Driver %s, WAV %u bytes, empty buffers %u\n",d->usingWave?"WaveOut":"WASAPI",d->rec.size,d->underruns.load());assert(!d->rec.failed&&d->rec.size>0);
 }
 puts("UI OK");return 0;
}
