#include <windows.h>
#include <initializer_list>
#include <cstdio>
#include <cassert>
int main(){
 STARTUPINFOA si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
 assert(CreateProcessA("Micelio.exe",nullptr,nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi));
 HWND hwnd=nullptr;
 for(int i=0;i<200;i++){
  hwnd=FindWindowA("MicelioSynthUI430",nullptr);
  if(hwnd){DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);if(pid==pi.dwProcessId)break;hwnd=nullptr;}
  Sleep(100);
 }
 assert(hwnd&&IsWindowVisible(hwnd));Sleep(800);
 DWORD_PTR res=0;assert(SendMessageTimeoutA(hwnd,WM_NULL,0,0,SMTO_ABORTIFHUNG,5000,&res));
 assert(!GetLastActivePopup(hwnd)||GetLastActivePopup(hwnd)==hwnd);
 PostMessageA(hwnd,WM_KEYDOWN,VK_SPACE,0);Sleep(500);
 for(int x:{191,195,268}){
  PostMessageA(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,112));
  PostMessageA(hwnd,WM_LBUTTONUP,0,MAKELPARAM(x,112));Sleep(400);
 }
 assert(SendMessageTimeoutA(hwnd,WM_NULL,0,0,SMTO_ABORTIFHUNG,5000,&res));
 PostMessageA(hwnd,WM_CLOSE,0,0);
 assert(WaitForSingleObject(pi.hProcess,12000)==WAIT_OBJECT_0);
 DWORD exitCode;GetExitCodeProcess(pi.hProcess,&exitCode);assert(exitCode==0);
 CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
 puts("Standalone window, play, close OK");
}
