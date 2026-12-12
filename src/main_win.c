/* GUTTER HELL - Win32 platform layer.
   Libraries: Win32 USER/GDI (Windows 1.0, 1985) for the window and blits, MMSYSTEM waveOut for audio.
   The X11 misc-fixed fonts from the Linux build are embedded in fontdata.h. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "core.h"
#include "gfx.c"
#include "audio.c"
#include "defs.c"
#include "level.c"
#include "sprites.c"
#include "fx.c"
#include "game.c"
#include "play.c"
#include "ui.c"
#include "fontdata.h"

static HWND hwnd; static int winw=SW*3, winh=SH*3, scale=3, offx=0, offy=0;
static u32 *fb=NULL; static int fbw=0, fbh=0; static int fullscreen=0; static WINDOWPLACEMENT prevpl={sizeof(WINDOWPLACEMENT)};
static int clear_borders=1;

static void fonts_init(void){
  fsm.w=fsm_w; fsm.h=fsm_h; fmd.w=fmd_w; fmd.h=fmd_h; fbg.w=fbg_w; fbg.h=fbg_h; fsm.ok=fmd.ok=fbg.ok=1;
  for(int c=0;c<95;c++){
    for(int y=0;y<fsm_h;y++) for(int x=0;x<fsm_w;x++) fsm.bm[c][y][x]=(fsm_rows[c][y]>>x)&1;
    for(int y=0;y<fmd_h;y++) for(int x=0;x<fmd_w;x++) fmd.bm[c][y][x]=(fmd_rows[c][y]>>x)&1;
    for(int y=0;y<fbg_h;y++) for(int x=0;x<fbg_w;x++) fbg.bm[c][y][x]=(fbg_rows[c][y]>>x)&1; }
}
static void resize_fb(int w,int h){
  if(w<1) w=1; if(h<1) h=1; winw=w; winh=h;
  free(fb); fb=calloc((size_t)w*h,4); fbw=w; fbh=h;
  scale=w/SW<h/SH?w/SW:h/SH; if(scale<1) scale=1; offx=(w-SW*scale)/2; offy=(h-SH*scale)/2; if(offx<0) offx=0; if(offy<0) offy=0;
  clear_borders=1;
}
static void present(HDC dc){
  if(fbw>=SW*scale && fbh>=SH*scale) screen_blit(fb,fbw,scale,offx,offy); /* window smaller than 480x270: draw nothing */
  BITMAPINFO bi; memset(&bi,0,sizeof bi); bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth=fbw; bi.bmiHeader.biHeight=-fbh; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB;
  SetDIBitsToDevice(dc,0,0,fbw,fbh,0,0,0,fbh,fb,&bi,DIB_RGB_COLORS); clear_borders=0;
}
/* 0 windowed, 1 borderless (popup over the monitor at desktop res), 2 fullscreen (exclusive: the primary display
   switches to the biggest mode that is an exact multiple of 480x270, e.g. 1920x1080 - crisp pixels, no black bars) */
static DEVMODE fsdm; static int fsdm_ok=0;
static void fs_pick_mode(void){
  DEVMODE cur; memset(&cur,0,sizeof cur); cur.dmSize=sizeof cur; EnumDisplaySettings(NULL,ENUM_CURRENT_SETTINGS,&cur); fsdm_ok=0;
  DEVMODE dm; memset(&dm,0,sizeof dm); dm.dmSize=sizeof dm;
  for(DWORD i=0;EnumDisplaySettings(NULL,i,&dm);i++){ if(dm.dmBitsPerPel!=32||dm.dmPelsWidth%SW||dm.dmPelsHeight!=dm.dmPelsWidth/SW*SH||dm.dmPelsWidth>cur.dmPelsWidth||dm.dmPelsHeight>cur.dmPelsHeight) continue;
    if(!fsdm_ok||dm.dmPelsWidth>fsdm.dmPelsWidth||(dm.dmPelsWidth==fsdm.dmPelsWidth&&dm.dmDisplayFrequency==cur.dmDisplayFrequency)){ fsdm=dm; fsdm_ok=1; } }
  if(fsdm_ok){ fsdm.dmFields=DM_BITSPERPEL|DM_PELSWIDTH|DM_PELSHEIGHT|DM_DISPLAYFREQUENCY; if(fsdm.dmPelsWidth==cur.dmPelsWidth&&fsdm.dmPelsHeight==cur.dmPelsHeight) fsdm_ok=0; } /* already native: no switch needed */
}
static void cover_monitor(int top){ MONITORINFO mi={sizeof mi};
  HMONITOR mon=fullscreen==2?MonitorFromPoint((POINT){0,0},MONITOR_DEFAULTTOPRIMARY):MonitorFromWindow(hwnd,MONITOR_DEFAULTTOPRIMARY);
  if(GetMonitorInfo(mon,&mi)) SetWindowPos(hwnd,top?HWND_TOPMOST:HWND_NOTOPMOST,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_NOOWNERZORDER|SWP_FRAMECHANGED|SWP_SHOWWINDOW); }
static void plat_winmode(int m){
  if(m==fullscreen) return;
  if(fullscreen==2 && fsdm_ok) ChangeDisplaySettings(NULL,0);
  if(fullscreen==0) GetWindowPlacement(hwnd,&prevpl);
  fullscreen=m;
  if(m==0){ SetWindowLong(hwnd,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE); SetWindowPlacement(hwnd,&prevpl);
    SetWindowPos(hwnd,HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER|SWP_FRAMECHANGED); return; }
  SetWindowLong(hwnd,GWL_STYLE,WS_POPUP|WS_VISIBLE);
  if(m==2){ fs_pick_mode(); if(fsdm_ok && ChangeDisplaySettings(&fsdm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL) fsdm_ok=0; }
  cover_monitor(m==2);
}
static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
    case WM_CLOSE: in.quit=1; return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SIZE: if(LOWORD(l)>0&&HIWORD(l)>0) resize_fb(LOWORD(l),HIWORD(l)); return 0;
    case WM_SETCURSOR: if(LOWORD(l)==HTCLIENT){ SetCursor(NULL); return TRUE; } break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: { int kc=(int)w, sc=(l>>16)&0xFF; if(sc==0x1A) kc=KC_LBR; if(sc==0x1B) kc=KC_RBR; /* [ ] by position on any layout */
      key_event(kc,m==WM_KEYDOWN||m==WM_SYSKEYDOWN); if(w==VK_F10) return 0; break; }
    case WM_MOUSEMOVE: in.mx=clampi(((short)LOWORD(l)-offx)/scale,0,SW-1); in.my=clampi(((short)HIWORD(l)-offy)/scale,0,SH-1); return 0;
    case WM_LBUTTONDOWN: in.mb[1]=1; in.mpress[1]=1; SetCapture(h); return 0;
    case WM_LBUTTONUP: in.mb[1]=0; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: in.mb[3]=1; in.mpress[3]=1; SetCapture(h); return 0;
    case WM_RBUTTONUP: in.mb[3]=0; ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: in.mb[2]=1; in.mpress[2]=1; return 0;
    case WM_MBUTTONUP: in.mb[2]=0; return 0;
    case WM_MOUSEWHEEL: in.wheel+=(short)HIWORD(w)>0?1:-1; return 0;
    case WM_KILLFOCUS: memset(in.down,0,sizeof in.down); memset(in.mb,0,sizeof in.mb); if(g.state==ST_PLAY && set_focuspause) g.state=ST_PAUSE; return 0;
    case WM_ACTIVATEAPP: if(fullscreen==2 && fsdm_ok){ if(w){ ChangeDisplaySettings(&fsdm,CDS_FULLSCREEN); ShowWindow(h,SW_RESTORE); cover_monitor(1); } else { ChangeDisplaySettings(NULL,0); ShowWindow(h,SW_MINIMIZE); } } break; /* exclusive mode: give the desktop back on alt-tab */
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc=BeginPaint(h,&ps); clear_borders=1; present(dc); EndPaint(h,&ps); return 0; }
  }
  return DefWindowProc(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show){
  (void)hp; (void)cmd;
  rng_s=(u32)time(NULL)^(u32)GetTickCount()^0xA5F00Du; if(!rng_s) rng_s=1;
  timeBeginPeriod(1);
  WNDCLASS wc; memset(&wc,0,sizeof wc); wc.style=CS_HREDRAW|CS_VREDRAW|CS_OWNDC; wc.lpfnWndProc=wndproc; wc.hInstance=hi; wc.hIcon=LoadIcon(NULL,IDI_APPLICATION);
  wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName="GutterHell"; RegisterClass(&wc);
  int sw=GetSystemMetrics(SM_CXSCREEN), sh=GetSystemMetrics(SM_CYSCREEN); int s=3; while(s>1 && (SW*s>sw-40||SH*s>sh-100)) s--;
  RECT r={0,0,SW*s,SH*s}; AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
  hwnd=CreateWindow("GutterHell","GUTTER HELL",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,hi,NULL);
  if(!hwnd) return 1;
  resize_fb(SW*s,SH*s);
  fonts_init();
  floorS.px=calloc((size_t)MAXMW*TS*MAXMH*TS,4); wallS.px=calloc((size_t)MAXMW*TS*MAXMH*TS,4);
  post_init(); audio_init(); load_hiscore(); g.crt=1; g.lastch=0;
  title_enter();
  ShowWindow(hwnd,show); UpdateWindow(hwnd);
  HDC dc=GetDC(hwnd);
  LARGE_INTEGER freq, t0; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&t0); double last=(double)t0.QuadPart/freq.QuadPart;
  while(!in.quit){
    MSG msg; while(PeekMessage(&msg,NULL,0,0,PM_REMOVE)){ if(msg.message==WM_QUIT) in.quit=1; TranslateMessage(&msg); DispatchMessage(&msg); }
    LARGE_INTEGER tn; QueryPerformanceCounter(&tn); double t=(double)tn.QuadPart/freq.QuadPart; float dt=(float)(t-last); last=t; if(dt>0.05f) dt=0.05f;
    if(getenv("GH_TEST")){ static double t_start=0; static int stage=0; if(t_start==0) t_start=t; double e=t-t_start;
      if(stage==0&&e>3){ stage=1; FILE*f=fopen("win_title.ppm","wb"); if(f){ fprintf(f,"P6 %d %d 255\n",SW,SH); for(int q=0;q<SW*SH;q++){ unsigned char c3[3]={(unsigned char)CR(scr_px[q]),(unsigned char)CG(scr_px[q]),(unsigned char)CB(scr_px[q])}; fwrite(c3,1,3,f);} fclose(f);} in.pressed[K_ENTER]=1; }
      if(stage==1&&e>4){ stage=2; in.pressed[K_ENTER]=1; }
      if(stage>=2&&stage<3){ in.mb[1]=1; in.down[K_D]=((int)e)&1; in.mx=SW/2+60; in.my=SH/2; }
      if(stage==2&&e>9){ stage=3; FILE*f=fopen("win_play.ppm","wb"); if(f){ fprintf(f,"P6 %d %d 255\n",SW,SH); for(int q=0;q<SW*SH;q++){ unsigned char c3[3]={(unsigned char)CR(scr_px[q]),(unsigned char)CG(scr_px[q]),(unsigned char)CB(scr_px[q])}; fwrite(c3,1,3,f);} fclose(f);} }
      if(stage==3&&e>10){ char p[600]; data_path("wintest.txt",p,sizeof p); FILE*f=fopen(p,"w"); if(f){ fprintf(f,"audio_ok=%d\n",audio_ok); fclose(f);} in.quit=1; } }
    game_update(dt);
    memset(in.pressed,0,sizeof in.pressed); memset(in.mpress,0,sizeof in.mpress); in.wheel=0;
    game_render(); present(dc);
    QueryPerformanceCounter(&tn); double el=(double)tn.QuadPart/freq.QuadPart-t; double target=fps_target(); if(el<target) Sleep((DWORD)((target-el)*1000));
  }
  save_hiscore(); audio_shutdown(); if(fullscreen==2 && fsdm_ok) ChangeDisplaySettings(NULL,0); ReleaseDC(hwnd,dc); timeEndPeriod(1);
  return 0;
}
