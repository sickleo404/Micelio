// Included in UI. Key gestures are local performance state, outside preset IDs.
enum {OCT_DOWN=1600,OCT_UP,PEDAL,ATTACK_DIAL,RELEASE_DIAL,VELOCITY_DIAL,PIANO=1700};
int octave=0,heldKeys[10]{},dialY=0;
float dialStart=0;
bool wide()const{return view.height>H;}
void keyUp(int slot){
 int n=heldKeys[slot];heldKeys[slot]=0;
 if(n&&!std::count(heldKeys,heldKeys+10,n)){m.down[n]=false;ready=false;}
}
void keyDown(int slot,int note){
 if(heldKeys[slot]==note)return;
 keyUp(slot);heldKeys[slot]=note;m.down[note]=true;
 m.strike[note/64].fetch_or(uint64_t(1)<<(note%64));ready=false;
}
void releaseKeys(){
 for(int i=0;i<10;i++)keyUp(i);
 m.pedal=false;ready=false;
}
bool mappedKey(int note)const{
 for(int i=0;i<9;i++)if(m.pad(i)+12*octave==note)return true;
 return false;
}
void copperEdge(Painter& p,int n,int x,int w,bool black){
 // Outline the exposed shoulders as well as the foot of each white key.
 Pen rim(Color(black?0xfff1a767:0xffb96935),2.f);
 rim.SetLineJoin(LineJoinRound);
 if(black){p.g.DrawRectangle(&rim,x+1,682,w-2,50);return;}
 int c=n%12;
 bool before=c==2||c==4||c==7||c==9||c==11;
 bool after=n<108&&(c==0||c==2||c==5||c==7||c==9);
 int l=x+1,r=x+w-1,a=l+(before?6:0),b=r-(after?5:0);
 Point outline[]={{a,682},{b,682},{b,734},{r,734},{r,768},{l,768},{l,734},{a,734}};
 p.g.DrawPolygon(&rim,outline,8);
}
void keyboard(Painter& p){
 button(p,OCT_DOWN,43,630,35,32,L"−");
 p.text(L"Octave  "+num(octave),125,646,13,light,1,1);
 button(p,OCT_UP,173,630,35,32,L"+");
 button(p,PEDAL,221,630,108,32,L"Sustain",m.pedal?1:0);
 const wchar_t* labels[]={L"Attack",L"Release",L"Velocity"};
 for(int i=0;i<3;i++){
  int x=372+166*i;
  float v=m.keyDial[i];
  p.dial(x,645,v,i==1?gold:mint);
  p.text(labels[i],x+28,636,12,muted);
  p.text(i==2?num(step(v,126)+1):num(int(1000*m.keyTime(i)+.5f))+L" ms",x+28,653,13,light,0,1);
  bind(ATTACK_DIAL+i,x-22,621,128,48);
 }
 // Place accidentals after naturals for both painting and hit testing.
 for(int pass=0;pass<2;pass++){
  int white=0;
  for(int n=21;n<=108;n++){
   int c=n%12;bool black=c==1||c==3||c==6||c==8||c==10;
   int x=43+white*1074/52;
   if(!black)white++;
   if(black!=pass)continue;
   if(black)x-=6;
   int w=black?12:43+white*1074/52-x-1,h=black?52:88;
   bool down=m.down[n];
   DWORD top=down?mint:black?0xff34453f:0xfff0f3e8;
   DWORD bot=down?0xff58bb99:black?0xff08100f:0xffb6c8c0;
   if(hover==PIANO+n&&!down)bot=0xff80b6aa;
   p.face(x,681,w,h,2,top,bot,0xff14231f);
   if(!c)p.text(L"C"+num(n/12-1),x+w/2,756,10,bg,1,1);
   if(mappedKey(n))copperEdge(p,n,x,w,black);
   bind(PIANO+n,x,681,w,h);
  }
 }
}
