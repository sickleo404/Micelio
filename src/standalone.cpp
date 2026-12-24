#include "audio.h"
int WINAPI wWinMain(HINSTANCE dll,HINSTANCE,LPWSTR,int){
 mc::module=dll;auto dpi=(BOOL(WINAPI*)(HANDLE))GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext");
 if(!dpi||!dpi((HANDLE)-4))SetProcessDPIAware();CoInitialize(nullptr);int result=0;
 {
  auto desktop=std::make_unique<mc::Desktop>();mc::UI ui(*desktop);
  if(!ui.open())result=2;
  else{
   if(!desktop->init())MessageBoxW(ui.win,L"Output unavailable. Select a stereo device in Windows, then choose Audio > Reopen default output.",L"Micelio",MB_ICONWARNING);
   MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
  }
 }
 CoUninitialize();return result;
}
