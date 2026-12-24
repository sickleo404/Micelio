#pragma once
 // Tools for imported audio and measurements. Device choices are session-local.
 enum {LOAD_WAV=1280,DROP_WAV,WAV_NODE,WAV_MIX,IN_DEVICE,OUT_DEVICE,BAUD,SERIAL_RANGE,BIO_REC,BIO_SAVE,BIO_SOURCE,TUNE_KEY,TUNE_DEFAULT,TUNE_CHOICE};
 BioDevice bio;
 int tuningKey=0,deviceRevision=0;
 bool csvActive()const{return m.index(BIO_CSV)&&m.length&&!bio.input&&bio.serial==INVALID_HANDLE_VALUE;}
 SamplePtr shownClip;
 void importWave(){
  wchar_t file[pathCapacity]={};if(!choose(win,file,false,true))return;
  FILE* f=openDisk(file,L"rb");SamplePtr clip;
  if(f){
   if(!_fseeki64(f,0,SEEK_END)){
    auto size=_ftelli64(f);
    if(size>=44&&size<=wavMax&&!_fseeki64(f,0,SEEK_SET)){
     std::vector<unsigned char> data(size_t(size),0);
     if(fread(data.data(),1,data.size(),f)==data.size())clip=decodeWave(std::move(data));
    }
   }
   fclose(f);
  }
  if(!clip){MessageBoxW(win,L"Usa un WAV mono o stereo di massimo 60 secondi e 48 MB, PCM 8/16/24/32 bit o float 32 bit.",L"Campioni",MB_ICONWARNING);return;}
  m.publish(clip);change(FIELD_ON,1);change(ch(MANUAL,POWER),1);change(ch(MANUAL,MUTED),0);
  host.dirty();
 }
 void inputSelect(){
  HMENU menu=CreatePopupMenu();
  AppendMenuW(menu,MF_STRING,1,L"Disconnetti");
  AppendMenuW(menu,MF_STRING,2,L"Misure CSV…");
  HMENU midi=CreatePopupMenu(),serial=CreatePopupMenu();
  for(UINT j=0;j<midiInGetNumDevs();j++){
   MIDIINCAPSW cap{};if(!midiInGetDevCapsW(j,&cap,sizeof cap))AppendMenuW(midi,MF_STRING,1000+j,cap.szPname);
  }
  for(int j=1;j<=256;j++){
   auto port=L"COM"+num(j);wchar_t path[1024];
   if(QueryDosDeviceW(port.c_str(),path,1024))AppendMenuW(serial,MF_STRING,10+j,port.c_str());
  }
  if(!GetMenuItemCount(midi))AppendMenuW(midi,MF_GRAYED,0,L"Nessun ingresso");
  if(!GetMenuItemCount(serial))AppendMenuW(serial,MF_GRAYED,0,L"Nessuna porta");
  AppendMenuW(menu,MF_POPUP,(UINT_PTR)midi,L"MIDI CC");
  AppendMenuW(menu,MF_POPUP,(UINT_PTR)serial,L"Porta seriale");
  int cmd=menuAt(menu,700,183)+1;if(cmd<=0)return;
  if(cmd==2){
   int before=m.revision;trace();if(m.revision==before)return;
  }
  bio.disconnect(m);bio.failed=false;change(BIO_CSV,0);
  if(cmd==1){m.trace(nullptr,0);host.dirty();return;}
  if(cmd==2){change(BIO_CSV,m.length>0);return;}
  if(cmd>=1000){
   MIDIINCAPSW cap{};UINT id=cmd-1000;
   if(!midiInGetDevCapsW(id,&cap,sizeof cap)&&!midiInOpen(&bio.input,id,(DWORD_PTR)win,0,CALLBACK_WINDOW)&&!midiInStart(bio.input)){
    bio.inputName=cap.szPname;return;
   }
  }else if(bio.openSerial(L"COM"+num(cmd-10)))return;
  bio.disconnect(m);MessageBoxW(win,L"Ingresso non disponibile. Controlla la porta o chiudi l'altra applicazione che la usa.",L"Biodata",MB_ICONWARNING);
 }
 void outputSelect(){
  HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Solo interno");
  for(UINT j=0;j<midiOutGetNumDevs();j++){
   MIDIOUTCAPSW cap{};if(!midiOutGetDevCapsW(j,&cap,sizeof cap))AppendMenuW(menu,MF_STRING,2+j,cap.szPname);
  }
  int cmd=menuAt(menu,921,183);if(cmd<0)return;
  bio.closeOut();bio.failed=false;if(!cmd)return;
  MIDIOUTCAPSW cap{};
  if(!midiOutGetDevCapsW(cmd-1,&cap,sizeof cap)&&!midiOutOpen(&bio.output,cmd-1,0,0,CALLBACK_NULL))bio.outputName=cap.szPname;
  else MessageBoxW(win,L"Uscita MIDI non disponibile.",L"Biodata",MB_ICONWARNING);
 }
 void toolsAction(int id,int x,int y){
  int k;deviceRevision++;
  switch(id){
   case LOAD_WAV:importWave();break;
   case DROP_WAV:change(FIELD_ON,0);m.publish({});host.dirty();break;
   case FIELD_ON:case FIELD_AUTO:case FIELD_REV:change(id,!m.index(id));break;
   case WAV_NODE:k=popup(dest+TREAD,3,-1,x,y);if(k>=0)insert(TREAD+k);break;
   case WAV_MIX:channel=MANUAL;page=4;break;
   case IN_DEVICE:inputSelect();break;
   case OUT_DEVICE:outputSelect();break;
   case BAUD:{
    const wchar_t* items[]={L"9600",L"19200",L"38400",L"57600",L"115200",L"230400"};
    k=popup(items,6,-1,x,y);if(k<0)return;
    bio.baud=unsigned(_wtoi(items[k]));
    if(bio.serial!=INVALID_HANDLE_VALUE){auto port=bio.inputName;bio.disconnect(m);bio.failed=!bio.openSerial(port);}
    break;
   }
   case SERIAL_RANGE:{
    const wchar_t* items[]={L"0 – 1",L"0 – 100",L"0 – 127",L"0 – 1023",L"0 – 4095",L"0 – 65535"};
    const unsigned ranges[]={1,100,127,1023,4095,65535};k=popup(items,6,-1,x,y);
    if(k>=0){bio.range=ranges[k];bio.seen=false;}break;
   }
   case BIO_REC:
    if(!bio.recording&&!bio.log.empty()&&MessageBoxW(win,L"Sostituire la registrazione MIDI precedente?",L"Biodata",MB_YESNO)!=IDYES)return;
    bio.capture(!bio.recording);break;
   case BIO_SAVE:{
    wchar_t file[pathCapacity]=L"Biodata.mid";
    if(choose(win,file,true,false,false,true)&&!bio.exportFile(file))MessageBoxW(win,L"Impossibile salvare il file MIDI.",L"Biodata",MB_ICONWARNING);
    break;
   }
   case TUNE_KEY:k=popup(keys,12,tuningKey,x,y);if(k>=0)tuningKey=k;break;
   case TUNE_DEFAULT:
    change(TUNE_A,.5f);change(TUNE_DIV,7.f/48);for(int i=0;i<12;i++)change(TUNE_CENT+i,.5f);break;
   case TUNE_CHOICE:{
    const wchar_t* items[]={L"12 EDO",L"19 EDO",L"24 EDO",L"31 EDO",L"53 EDO"};
    k=popup(items,5,-1,x,y);if(k>=0)change(TUNE_DIV,(_wtoi(items[k])-5)/48.f);break;
   }
  }
 }
 void toolGraph(Painter& p){
  bool wav=page==7;int y=wav?191:249;
  p.box(700,y,416,71,7,0xff0c1a19,edgeCol);
  for(int i=0;i<=8;i++)p.line(712+i*49,y+7,712+i*49,y+64,0xff1a302c);
  p.line(712,y+35,1104,y+35,0xff28433d);
  if(wav){
   auto clip=m.clip();
   if(!clip){p.text(L"Importa una registrazione WAV · massimo 60 s",908,y+35,13,light,1);return;}
   for(int i=0;i<196;i++){float h=clip->peaks[i]*29;p.line(712+2*i,y+35-h,712+2*i,y+35+h,0xff80cbb7,1.3f);}
   float pos=m.running?m.playPosition.load():m.p[FIELD_POS].load();
   p.line(712+392*pos,y+6,712+392*pos,y+64,gold,2);
  }else{
   if(!bio.head){p.text(bio.failed?L"Errore dispositivo":L"In attesa di misure  ·  premi Avvia per ascoltare",908,y+35,13,bio.failed?rose:muted,1);return;}
   for(int i=1;i<192;i++){
    auto at=[&](int j){return y+62-54*bio.graph[(bio.head+j)%192];};
    p.line(712+2.05f*(i-1),at(i-1),712+2.05f*i,at(i),mint,1.6f);
   }
   p.box(707,y+4,188,19,4,0xe0122523);
   p.text(bio.failed?L"Errore dispositivo":!bio.seen?L"Segnale assente":num(step(bio.graph[(bio.head-1)%192],100))+L"%   ·   "+(bio.lastNote<0?wstring(L"In ascolto"):L"MIDI "+num(bio.lastNote)),712,y+14,12,gold);
  }
 }
 void samplePanel(Painter& p){
  auto clip=m.clip();
  button(p,LOAD_WAV,700,145,151,35,L"Importa WAV",2);
  button(p,FIELD_ON,859,145,112,35,m.index(FIELD_ON)?L"Attivo":L"Spento",!clip?4:m.index(FIELD_ON)?1:0);
  button(p,DROP_WAV,979,145,137,35,L"Rimuovi",clip?0:4);
  if(!caching)toolGraph(p);
  slider(p,FIELD_POS,L"Posizione",702,289,188);slider(p,FIELD_SPEED,L"Velocità",924,289,188,gold);
  slider(p,FIELD_GRAIN,L"Grano",702,346,188);slider(p,FIELD_PITCH,L"Intonazione",924,346,188,gold);
  slider(p,FIELD_ODDS,L"Probabilità",702,403,188);slider(p,FIELD_VOL,L"Volume WAV",924,403,188,gold);
  button(p,FIELD_AUTO,700,457,130,33,m.index(FIELD_AUTO)?L"Automatico":L"Solo tasti",m.index(FIELD_AUTO)?2:0);
  button(p,FIELD_REV,838,457,132,33,m.index(FIELD_REV)?L"Inverso":L"Avanti",m.index(FIELD_REV)?2:0);
  button(p,WAV_NODE,978,457,138,33,L"+ Nodo",m.count()==N?4:2);
  button(p,WAV_MIX,700,508,184,35,L"Mixer · Note manuali");
  p.text(clip?dec(float(clip->frames.size())/clip->rate)+L" s  ·  "+num(clip->rate)+L" Hz":L"Usa i tasti A – L o MIDI",901,526,13,muted);
 }
 void bioPanel(Painter& p){
  auto shortName=[](wstring s){return s.size()>19?s.substr(0,18)+L"…":s;};
  button(p,IN_DEVICE,700,145,204,36,bio.inputName.empty()?(csvActive()?L"Misure CSV":L"Ingresso sensore"):shortName(bio.inputName),2,12);p.down(888,163);
  button(p,OUT_DEVICE,912,145,204,36,bio.outputName.empty()?L"Uscita MIDI":shortName(bio.outputName),0,12);p.down(1100,163);
  button(p,BAUD,700,195,119,35,num(bio.baud)+L" baud",0,12);
  button(p,SERIAL_RANGE,825,195,105,35,L"0 – "+num(bio.range),0,12);
  slider(p,BIO_CC,L"MIDI",947,201,164);
  if(!caching)toolGraph(p);
  slider(p,BIO_SENS,L"Sensibilità",702,345,188);slider(p,BIO_GAP,L"Intervallo",924,345,188,gold);
  slider(p,BIO_LOW,L"Minimo",702,400,188);slider(p,BIO_HIGH,L"Massimo",924,400,188,gold);
  slider(p,BIO_LEVEL,L"Intensità",702,455,188);button(p,TAB+9,922,448,194,36,L"Accordatura",2);
  button(p,BIO_REC,700,507,200,35,bio.recording?L"■  Fine MIDI":L"●  Registra MIDI",bio.recording?3:2);
  button(p,BIO_SAVE,912,507,204,35,L"Esporta .mid",!bio.recording&&!bio.log.empty()?0:4);
 }
 void tuningPanel(Painter& p){
  p.text(L"ACCORDATURA",701,162,12,mint,0,1);
  button(p,TUNE_DEFAULT,980,144,136,35,L"Ripristina");
  slider(p,TUNE_A,L"La4",702,201,188);slider(p,TUNE_DIV,L"Divisioni ottava",924,201,188,gold);
  button(p,TUNE_CHOICE,700,252,416,34,L"Accordature equabili",2);p.down(1094,269);
  button(p,TUNE_KEY,700,305,188,39,keys[tuningKey],2);p.down(868,324);
  slider(p,TUNE_CENT+tuningKey,L"Scarto",924,313,188);
  for(int i=0;i<12;i++){
   int x=701+(i%6)*70,y=385+(i/6)*48;
   p.text(keys[i],x+30,y,12,i==tuningKey?gold:light,1,1);
   p.text(dec(200*m.p[TUNE_CENT+i]-100),x+30,y+18,12,muted,1);
  }
  p.text(L"Scarti in cent per nota. La scala si sceglie in Sintesi.",701,486,13,muted);
  button(p,TAB+8,700,512,416,31,L"‹   Biodata");
 }
