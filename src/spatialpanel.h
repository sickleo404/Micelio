// Included in UI. Keep room coordinates separate from the root gesture tape.
enum {ROOT_TOOL=1900,SPACE_TOOL,ROOM_POWER,ROOM_SOURCE,ROOM_TIME,ROOM_DIRECTION,ROOM_RESET,
      ORBIT_SWITCH=1920,ROOM_ROW=1940,ROOM_DOT=1960};
bool roomView=false;
static constexpr Pt listener{249,314};
Pt roomPoint(int i)const{
 auto o=m.spatial.get(i);float a=o.angle();
 return listener+Pt{sinf(a),-cosf(a)}*(42.f+o.radius);
}
int rowAt(int y)const{
 if(y<184)return -1;
 int row=(y-184)/29;
 for(int i=0;i<N;i++)if(m.used(i)&&!row--)return i;
 return -1;
}
Hit roomHit(int x,int y)const{
 if(x>=441){
  int i=rowAt(y);
  if(i>=0)return {(x>=609?ORBIT_SWITCH:ROOM_ROW)+i};
  return {};
 }
 int nearest=-1;float best=19;
 for(int i=0;i<N;i++)if(m.used(i)){
  float d=(roomPoint(i)-Pt{float(x),float(y)}).len();
  if(d<best||(d==best&&selected==i)){best=d;nearest=i;}
 }
 return nearest<0?Hit{}:Hit{ROOM_DOT+nearest};
}
template<class Edit>void editOrbit(int i,Edit edit){
 auto& cell=m.spatial.node[i];uint64_t before=cell;
 for(;;){auto o=Orbit::unpack(before);edit(o);if(cell.compare_exchange_weak(before,o.pack()))break;}
 ready=false;host.dirty();
}
void roomAction(int id,int x,int y){
 auto& room=m.spatial;
 if(id==ROOT_TOOL||id==SPACE_TOOL){
  roomView=id==SPACE_TOOL;linking=-1;
  if(roomView){page=0;if(!room.visited.exchange(true)){room.enabled=true;host.dirty();}}
  ready=false;return;
 }
 if(id==ROOM_ROW+N){channel=m.soundFor(selected,room.get(selected));page=4;return;}
 if(id>=ORBIT_SWITCH){
  int i=id>=ROOM_ROW?id-ROOM_ROW:id-ORBIT_SWITCH;
  if(!m.used(i))return;
  follow(i);page=0;
  if(id<ROOM_ROW)editOrbit(i,[](Orbit& o){o.spin=!o.spin;});
  return;
 }
 int i=selected;auto o=room.get(i);
 if(id==ROOM_POWER){room.enabled=!room.enabled;room.visited=true;ready=false;host.dirty();}
 if(id==ROOM_DIRECTION)editOrbit(i,[](Orbit& v){v.reverse=!v.reverse;});
 if(id==ROOM_RESET)editOrbit(i,[&](Orbit& v){v=Orbit::initial(i);});
 if(id==ROOM_SOURCE){
  const wchar_t* list[CHANNELS+1];for(int c=0;c<CHANNELS;c++)list[c]=buses[c];
  list[CHANNELS]=L"Auto";
  int k=popup(list,CHANNELS+1,o.source,x,y);
  if(k>=0)editOrbit(i,[&](Orbit& v){v.source=k;});
 }
 if(id==ROOM_TIME){
  const wchar_t* times[]={L"4 s",L"8 s",L"12 s",L"16 s",L"24 s",L"32 s",L"48 s",L"60 s",L"90 s",L"120 s",L"180 s"};
  int seconds[]={4,8,12,16,24,32,48,60,90,120,180};
  int k=popup(times,11,-1,x,y);
  if(k>=0)editOrbit(i,[&](Orbit& v){v.period=seconds[k];});
 }
}
void roomMove(int i,int x,int y){
 Pt d=Pt{float(x),float(y)}-grab-listener;
 if(!moving&&(Pt{float(x),float(y)}-downAt).len()<3)return;
 moving=true;
 editOrbit(i,[&](Orbit& o){
  if(d.len()>1){double angle=atan2(double(d.x),double(-d.y))/6.283185307179586;
   o.phase=uint32_t(int64_t(angle*4294967296.));}
  o.radius=std::clamp(int(d.len()+.5f)-42,0,100);
 });
}
void roomPanel(Painter& p){
 int i=selected;auto o=m.spatial.get(i);int c=m.soundFor(i,o);
 DWORD col=colors[m.target(i)%10];
 p.text(L"SPATIAL AUDIO",701,162,12,mint,0,1);
 button(p,ROOM_POWER,954,145,162,33,m.spatial.enabled?L"Spatial ON":L"Spatial OFF",m.spatial.enabled?2:0);
 p.dot(709,213,6,col);p.text(L"Node "+num(i+1),724,213,14,col,0,1);
 button(p,ASSIGN,824,194,292,37,dest[m.target(i)],2);p.down(1097,213);
 p.text(L"Audio source",702,265,14,light);
 button(p,ROOM_SOURCE,824,246,292,37,(o.source==CHANNELS?L"Auto  ·  ":L"")+wstring(buses[c]));p.down(1097,265);
 p.line(700,300,1116,300,edgeCol);
 button(p,ORBIT_SWITCH+i,700,321,121,37,o.spin?L"Orbit ON":L"Orbit OFF",o.spin?1:0);
 button(p,ROOM_TIME,831,321,110,37,num(o.period)+L" s");p.down(923,340);
 button(p,ROOM_DIRECTION,951,321,165,37,o.reverse?L"Counterclockwise":L"Clockwise");
 button(p,DUPLICATE,700,378,126,35,L"Duplicate",m.count()==N?4:0);
 button(p,REMOVE,837,378,111,35,L"Delete",m.count()>1?3:4);
 button(p,ROOM_RESET,959,378,157,35,L"Reset orbit");
 p.line(700,434,1116,434,edgeCol);
 p.text(L"Drag a node around the listener to place its sound.",702,461,13,light);
 int status=host.spatialStatus();
 wstring info=host.plugin()?L"Stereo output  ·  spatial rendering by the DAW or plugin":
  status==-2?L"Stereo  ·  Audio menu for Windows Spatial Sound":
  status<0?L"Stereo fallback  ·  check Windows spatial sound settings":
  L"Windows Spatial Sound  ·  "+num(status)+L" active objects";
 p.text(info,702,484,13,status==-1?gold:muted);
 button(p,ROOM_ROW+N,700,510,416,34,L"Mixer  ·  "+wstring(buses[c]),2);
}
void toolRail(Painter& p){
 p.box(25,139,40,351,1,0xff0f201f);p.line(65,139,65,489,edgeCol);
 for(int j=0;j<2;j++){
  bool active=roomView==bool(j);int y=163+42*j;
  DWORD c=active?mint:muted;
  p.box(29,y-17,32,34,7,active?0xff285346:hover==ROOT_TOOL+j?0xff233a37:panel);
  if(active)p.line(26,y-11,26,y+11,mint,2);
  if(!j){
   p.line(45,y-10,45,y+6,c,1.5f);
   for(int sign:{-1,1}){
    p.line(45,y-5,45+sign*6,y,c,1.4f);
    p.line(45+sign*6,y,45+sign*9,y+7,c,1.4f);
    p.line(45,y+2,45+sign*4,y+9,c,1.4f);
    p.dot(45+sign*9,y+7,1.6f,c);
   }
   p.dot(45,y-9,2.2f,c);
  }else{
   Pen pen(c,1.55f);
   p.g.DrawBezier(&pen,40,y+10,41,y+3,34,y+3,38,y-6);
   p.g.DrawBezier(&pen,38,y-6,42,y-13,52,y-9,51,y-3);
   Point a[]={{51,y-3},{54,y+1},{51,y+2},{50,y+6},{46,y+6},{46,y+10},{40,y+10}};
   p.g.DrawLines(&pen,a,7);p.g.DrawArc(&pen,41,y-1,4,5,80,240);
  }
 }
 if(m.spatial.enabled)p.dot(45,231,2,mint);
}
void roomMap(Painter& p){
 p.box(25,139,638,351,1,0xff091919);
 p.halo(listener,180,0xff3f9783,48);
 for(int r:{42,75,109,142})p.ring(listener,r,0xff34534e,1,r!=142);
 for(int j=0;j<72;j++){
  float a=j*tau/72;Pt d={sinf(a),-cosf(a)};
  Pt a1=listener+d*(j%6?139:134),b=listener+d*142;
  p.line(a1.x,a1.y,b.x,b.y,muted,1);
  if(j%9==0)p.line(listener.x+d.x*31,listener.y+d.y*31,b.x,b.y,0xff31504c);
 }
 p.text(L"FRONT",249,154,10,muted,1,1);p.text(L"REAR",249,474,10,muted,1,1);
 p.text(L"L",88,314,12,mint,1,1);p.text(L"R",410,314,12,mint,1,1);
 p.line(430,151,430,477,edgeCol);
 p.text(L"SOURCE",448,162,11,muted,0,1);p.text(L"ORBIT",634,162,11,muted,1,1);
 int y=198;
 for(int i=0;i<N;i++)if(m.used(i)){
  auto o=m.spatial.get(i);Pt v=roomPoint(i);DWORD c=colors[m.target(i)%10];
  float rad=42+o.radius;
  if(selected==i)p.ring(listener,rad,alpha(c,126),1.2f);
  for(int j=-6;j<=6;j++){
   Pt tip=listener+(v-listener)*.19f+(v-listener).perp()*(j*.019f);
   p.line(v.x,v.y,tip.x,tip.y,alpha(c,selected==i?105:45),.8f);
  }
  if(o.spin)for(int j=1;j<=20;j++){
   float a=o.angle()+(o.reverse?1:-1)*j*.028f;
   p.dot(249+sinf(a)*rad,314-cosf(a)*rad,1.7f,alpha(c,180-8*j));
  }
  if(i==selected||hover==ROOM_ROW+i)p.box(440,y-13,215,26,6,0xff203936);
  p.text(num(i+1),456,y,12,c,1,1);
  p.text(buses[m.soundFor(i,o)],474,y,13,i==selected?light:muted,0,1);
  p.box(617,y-8,32,16,8,o.spin?0xff387765:edgeCol);
  p.dot(o.spin?641:625,y,6,o.spin?mint:muted);
  y+=29;
 }
 // Head seen from above, nose pointing towards the front.
 p.halo(listener,37,mint,90);
 SolidBrush fill(0xff24443f);Pen outline(0xffb3e8d6,1.6f);
 for(int x:{230,263}){p.g.FillEllipse(&fill,x,308,6,14);p.g.DrawEllipse(&outline,x,308,6,14);}
 Point nose[]={{244,296},{249,289},{254,296}};
 p.g.DrawLines(&outline,nose,3);p.g.FillEllipse(&fill,233,293,32,42);p.g.DrawEllipse(&outline,233,293,32,42);
 p.g.DrawArc(&outline,238,299,22,27,210,120);
 for(int j=0;j<=N;j++){
  int i=j==N?selected:j;if(!m.used(i)||(i==selected&&j<N))continue;
  Pt v=roomPoint(i);DWORD c=colors[m.target(i)%10];
  p.halo(v,23,c,80);p.dot(v.x,v.y,12,bg);p.ring(v,12,c,1.8f);
  if(i==selected)p.ring(v,16,alpha(c,190),1.2f);
  p.text(num(i+1),v.x,v.y,12,c,1,1);
 }
}
