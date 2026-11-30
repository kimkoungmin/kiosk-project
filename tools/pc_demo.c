/* Windows simulator. Same core/UI/pixel renderer as firmware; not uC/OS-II. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include "ttg_ui.h"
#include "ttg_graphics.h"
static TTG_App app;static TTG_Frame frame;static uint32_t last;static HWND entry;static HFONT font;
static void advance(void){uint32_t now=GetTickCount();ttg_app_tick(&app,now-last);last=now;ttg_app_frame(&app,&frame);}
static void command(const char *s){advance();ttg_app_command(&app,s);ttg_app_frame(&app,&frame);}
static void text(HDC dc,int x,int y,const char *s){TextOutA(dc,x,y,s,(int)lstrlenA(s));}
static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){unsigned i;
 if(msg==WM_CREATE){static const char *const labels[]={"S1 unused","S2 unused","S3 Menu 1","S4 Menu 2","S5 Menu 3","S6 ENTER","S7 unused","S8 unused","S9 +1min","S10 -1min","S11 5min","S12 10min","S13 15min","S14 20min","S15 Type 1","S16 Type 2","S17 Prev","S18 Next","S19 Normal","S20 Timed"};
  font=CreateFontA(19,0,0,0,FW_NORMAL,0,0,0,ANSI_CHARSET,0,0,0,FIXED_PITCH,"Consolas");
  for(i=0;i<20;i++){HWND b=CreateWindowA("BUTTON",labels[i],WS_VISIBLE|WS_CHILD,555+(i%4)*86,55+(i/4)*43,83,38,w,(HMENU)(uintptr_t)(101+i),0,0);SendMessage(b,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);}
  entry=CreateWindowA("EDIT","SKILL MID",WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,20,430,430,30,w,(HMENU)301,0,0);SendMessage(entry,WM_SETFONT,(WPARAM)font,TRUE);
  CreateWindowA("BUTTON","Send command",WS_VISIBLE|WS_CHILD,460,430,130,30,w,(HMENU)302,0,0);
  CreateWindowA("BUTTON","Start normal",WS_VISIBLE|WS_CHILD,20,480,140,35,w,(HMENU)303,0,0);
  CreateWindowA("BUTTON","SKILL HIGH",WS_VISIBLE|WS_CHILD,170,480,120,35,w,(HMENU)304,0,0);
  CreateWindowA("BUTTON","SKILL MID",WS_VISIBLE|WS_CHILD,300,480,120,35,w,(HMENU)305,0,0);
  CreateWindowA("BUTTON","SKILL LOW",WS_VISIBLE|WS_CHILD,430,480,120,35,w,(HMENU)306,0,0);
  CreateWindowA("BUTTON","Reset simulation",WS_VISIBLE|WS_CHILD,565,480,150,35,w,(HMENU)307,0,0);
  ttg_app_init(&app);last=GetTickCount();SetTimer(w,1,20,NULL);return 0;
 }
 if(msg==WM_TIMER){advance();InvalidateRect(w,NULL,FALSE);return 0;}
 if(msg==WM_COMMAND){unsigned id=LOWORD(wp);if(id>=101&&id<=120){advance();ttg_app_key(&app,id-100);ttg_app_frame(&app,&frame);}else if(id==302){char s[64];GetWindowTextA(entry,s,sizeof(s));command(s);}else if(id==303)command("KEY 19");else if(id==304)command("SKILL HIGH");else if(id==305)command("SKILL MID");else if(id==306)command("SKILL LOW");else if(id==307){ttg_app_init(&app);last=GetTickCount();ttg_app_frame(&app,&frame);}InvalidateRect(w,NULL,FALSE);return 0;}
 if(msg==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);uint8_t bits[1024];RECT r;HBRUSH bg=CreateSolidBrush(RGB(240,242,237)),lcd=CreateSolidBrush(RGB(201,218,175)),ink=CreateSolidBrush(RGB(22,45,30));char status[180];
  GetClientRect(w,&r);FillRect(dc,&r,bg);SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);text(dc,20,15,"TIME TO GO - PC SIMULATION (not connected to the board)");
  r=(RECT){20,50,532,306};FillRect(dc,&r,lcd);ttg_render(&frame,bits);
  for(i=0;i<8192;i++){unsigned x=i%128,y=i/128;if(bits[(y/8)*128+x]&(1u<<(y%8))){r=(RECT){20+(int)x*4,50+(int)y*4,24+(int)x*4,54+(int)y*4};FillRect(dc,&r,ink);}}
  r=(RECT){20,320,532,375};FillRect(dc,&r,lcd);text(dc,28,324,frame.lcd[0]);text(dc,28,348,frame.lcd[1]);
  snprintf(status,sizeof(status),"Queue %u/10 | Skill %u%% | Done %lu | %s",frame.count,frame.skill,(unsigned long)frame.completed,frame.risk==2?"DANGER":frame.risk==1?"WARNING":"NORMAL");text(dc,20,387,status);text(dc,555,300,frame.alarm?"LED / BUZZER ON":"LED / BUZZER OFF");text(dc,555,335,app.message);
  text(dc,20,535,"Commands: SKILL HIGH/MID/LOW. S6 confirms. 10 total orders.");text(dc,20,562,"1 virtual minute = 10 real seconds. Default skill LOW (130%).");
  DeleteObject(bg);DeleteObject(lcd);DeleteObject(ink);EndPaint(w,&ps);return 0;
 }
 if(msg==WM_DESTROY){KillTimer(w,1);DeleteObject(font);PostQuitMessage(0);return 0;}
 return DefWindowProc(w,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR args,int show){WNDCLASSA wc={0};HWND w;MSG msg;(void)prev;(void)args;wc.lpfnWndProc=proc;wc.hInstance=h;wc.lpszClassName="TimeToGoDemo";wc.hCursor=LoadCursor(NULL,IDC_ARROW);RegisterClassA(&wc);w=CreateWindowA(wc.lpszClassName,"TIME TO GO | PC Simulation",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,100,100,930,640,NULL,NULL,h,NULL);if(!w)return 1;ShowWindow(w,show);while(GetMessage(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}return 0;}
