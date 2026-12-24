#include "audio.h"
int WINAPI wWinMain(HINSTANCE dll,HINSTANCE,LPWSTR,int){
 mc::module=dll;SetProcessDPIAware();CoInitialize(nullptr);int result=0;
 {
  auto desktop=std::make_unique<mc::Desktop>();mc::UI ui(*desktop);
  if(!ui.open())result=2;
  else{
   if(!desktop->init())MessageBoxW(ui.win,L"Uscita non disponibile. Seleziona un dispositivo stereo in Windows, poi scegli Audio > Riapri uscita predefinita.",L"Micelio",MB_ICONWARNING);
   MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
  }
 }
 CoUninitialize();return result;
}
