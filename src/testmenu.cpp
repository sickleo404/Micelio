#include "src/ui.h"
#include <cassert>
using namespace mc;
int pick=0;
void CALLBACK menuKeys(HWND h,UINT,UINT_PTR id,DWORD){
 KillTimer(h,id);
 for(int v:{VK_HOME})PostMessage(h,WM_KEYDOWN,v,0);
 for(int i=0;i<pick;i++)PostMessage(h,WM_KEYDOWN,VK_DOWN,0);
 PostMessage(h,WM_KEYDOWN,VK_RETURN,0);
}
int main(){
 setbuf(stdout,nullptr);mc::module=GetModuleHandleW(nullptr);CoInitialize(nullptr);Host host;UI ui(host);assert(ui.open());
 auto paint=[&](){InvalidateRect(ui.win,nullptr,FALSE);UpdateWindow(ui.win);};
 auto choose=[&](int count){pick=count;SetTimer(ui.win,91,130,menuKeys);ui.press(791,166);paint();};
 ui.page=2;paint();assert(ui.hit(791,166).id==BUS);
 choose(10);printf("Dropdown index 10 maps to channel %d\n",ui.channel);assert(ui.channel==MANUAL);
 ui.press(750,218);paint();assert(ui.m.index(fx(MANUAL,0)));
 choose(0);assert(ui.channel==DRONE&&!ui.m.index(fx(DRONE,0)));
 ui.press(814,293);ReleaseCapture();paint();assert(ui.m.index(fx(DRONE,0)));
 ui.press(889,219);paint();assert(ui.page==4&&ui.channel==DRONE);
 choose(9);assert(ui.channel==DRUMS);
 ui.press(1013,167);paint();assert(ui.page==0&&ui.m.target(ui.selected)==TDRUMS);
 puts("PASS native dropdown, Note manuali, Drone, Batteria, mixer -> node");
}
