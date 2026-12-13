/* GUTTER HELL - X11 platform layer.
   Libraries: Xlib (X11R1 1987), X core bitmap fonts (misc-fixed, 1987), MIT-SHM extension (X11R4, 1989, loaded via dlopen). */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <dlfcn.h>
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

typedef struct { unsigned long shmseg; int shmid; char *shmaddr; Bool readOnly; } XShmSegmentInfo_;
static Bool (*pXShmQueryExtension)(Display*);
static XImage *(*pXShmCreateImage)(Display*,Visual*,unsigned int,int,char*,XShmSegmentInfo_*,unsigned int,unsigned int);
static Bool (*pXShmAttach)(Display*,XShmSegmentInfo_*);
static Bool (*pXShmDetach)(Display*,XShmSegmentInfo_*);
static Bool (*pXShmPutImage)(Display*,Drawable,GC,XImage*,int,int,int,int,unsigned int,unsigned int,Bool);

static Display *dpy; static Window win; static GC gc; static Visual *vis; static int depth;
static XImage *img; static XShmSegmentInfo_ shm; static int use_shm=0, shm_avail=0;
static int winw=SW*3, winh=SH*3, scale=3, offx=0, offy=0; static Atom wm_delete;
static int shm_err=0;
static int xerr_handler(Display*d,XErrorEvent*e){ (void)d; (void)e; shm_err=1; return 0; }

static void load_font(BFont*f,const char*const*names){
  XFontStruct*fs=NULL; for(int i=0;names[i]&&!fs;i++) fs=XLoadQueryFont(dpy,names[i]);
  if(!fs){ fprintf(stderr,"[font] none of the X fonts found\n"); return; }
  int w=fs->max_bounds.width, h=fs->ascent+fs->descent; if(w>16) w=16; if(h>24) h=24; f->w=w; f->h=h; f->ok=1;
  Pixmap pm=XCreatePixmap(dpy,win,w*96,h,depth); GC g2=XCreateGC(dpy,pm,0,NULL);
  XSetForeground(dpy,g2,0); XFillRectangle(dpy,pm,g2,0,0,w*96,h); XSetForeground(dpy,g2,0xFFFFFF); XSetFont(dpy,g2,fs->fid);
  for(int c=32;c<127;c++){ char ch=(char)c; XDrawString(dpy,pm,g2,(c-32)*w,fs->ascent,&ch,1); }
  XImage*im=XGetImage(dpy,pm,0,0,w*96,h,AllPlanes,ZPixmap);
  if(im){ for(int c=0;c<95;c++) for(int y=0;y<h;y++) for(int x=0;x<w;x++) f->bm[c][y][x]=XGetPixel(im,c*w+x,y)!=0; XDestroyImage(im); }
  XFreeGC(dpy,g2); XFreePixmap(dpy,pm); XFreeFont(dpy,fs);
}
static void destroy_image(void){
  if(!img) return;
  if(use_shm){ pXShmDetach(dpy,&shm); XSync(dpy,False); img->data=NULL; XDestroyImage(img); shmdt(shm.shmaddr); shmctl(shm.shmid,IPC_RMID,0); }
  else XDestroyImage(img);
  img=NULL;
}
static void create_image(void){
  destroy_image(); use_shm=0;
  if(shm_avail){
    img=pXShmCreateImage(dpy,vis,depth,ZPixmap,NULL,&shm,winw,winh);
    if(img){ shm.shmid=shmget(IPC_PRIVATE,img->bytes_per_line*img->height,IPC_CREAT|0600);
      if(shm.shmid>=0){ shm.shmaddr=img->data=shmat(shm.shmid,0,0); shm.readOnly=False;
        XErrorHandler old=XSetErrorHandler(xerr_handler); shm_err=0; pXShmAttach(dpy,&shm); XSync(dpy,False); XSetErrorHandler(old);
        if(!shm_err){ use_shm=1; } else { shmdt(shm.shmaddr); shmctl(shm.shmid,IPC_RMID,0); img->data=NULL; XDestroyImage(img); img=NULL; } }
      else { XDestroyImage(img); img=NULL; } } }
  if(!img){ char*data=malloc((size_t)winw*winh*4); img=XCreateImage(dpy,vis,depth,ZPixmap,0,data,winw,winh,32,0); }
  memset(img->data,0,(size_t)img->bytes_per_line*img->height);
  scale=winw/SW<winh/SH?winw/SW:winh/SH; if(scale<1) scale=1; offx=(winw-SW*scale)/2; offy=(winh-SH*scale)/2;
  if(offx<0) offx=0; if(offy<0) offy=0;
}
static void present(void){
  int bpl=img->bytes_per_line/4; u32*dst=(u32*)img->data;
  if(bpl>=SW*scale && winh>=SH*scale) screen_blit(dst,bpl,scale,offx,offy); /* window smaller than 480x270: draw nothing */
  if(use_shm) pXShmPutImage(dpy,win,gc,img,0,0,0,0,winw,winh,False); else XPutImage(dpy,win,gc,img,0,0,0,0,winw,winh);
  XSync(dpy,False);
}
static int map_key(KeySym k){ /* X keysym -> key code (Windows virtual-key numbers, see KC_* in core.h) */
  if(k>=XK_a&&k<=XK_z) return 'A'+(int)(k-XK_a); if(k>=XK_A&&k<=XK_Z) return 'A'+(int)(k-XK_A); if(k>=XK_0&&k<=XK_9) return '0'+(int)(k-XK_0); if(k>=XK_F1&&k<=XK_F12) return KC_F1+(int)(k-XK_F1);
  switch(k){ case XK_space: return KC_SPACE; case XK_Shift_L: case XK_Shift_R: return KC_SHIFT; case XK_Control_L: case XK_Control_R: return KC_CTRL; case XK_Alt_L: case XK_Alt_R: return KC_ALT;
    case XK_Tab: return KC_TAB; case XK_Return: case XK_KP_Enter: return KC_ENTER; case XK_Escape: return KC_ESC; case XK_BackSpace: return KC_BACK;
    case XK_Left: return KC_LEFT; case XK_Right: return KC_RIGHT; case XK_Up: return KC_UP; case XK_Down: return KC_DOWN;
    case XK_bracketleft: case XK_Cyrillic_ha: case XK_Cyrillic_HA: return KC_LBR; case XK_bracketright: case XK_Cyrillic_hardsign: case XK_Cyrillic_HARDSIGN: case XK_Ukrainian_yi: case XK_Ukrainian_YI: return KC_RBR;
    case XK_semicolon: return 0xBA; case XK_equal: return 0xBB; case XK_comma: return 0xBC; case XK_minus: return 0xBD; case XK_period: return 0xBE; case XK_slash: return 0xBF; case XK_grave: return 0xC0; case XK_backslash: return 0xDC; case XK_apostrophe: return 0xDE; }
  return 0;
}
static void plat_winmode(int m){ /* X11: borderless and fullscreen are both the WM fullscreen state */
  Atom st=XInternAtom(dpy,"_NET_WM_STATE",False), fs=XInternAtom(dpy,"_NET_WM_STATE_FULLSCREEN",False);
  XEvent e; memset(&e,0,sizeof e); e.type=ClientMessage; e.xclient.window=win; e.xclient.message_type=st; e.xclient.format=32; e.xclient.data.l[0]=m?1:0; e.xclient.data.l[1]=(long)fs; e.xclient.data.l[3]=1;
  XSendEvent(dpy,DefaultRootWindow(dpy),False,SubstructureRedirectMask|SubstructureNotifyMask,&e);
}
static unsigned kc_lbr=0, kc_rbr=0;
static double now(void){ struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts); return ts.tv_sec+ts.tv_nsec*1e-9; }

int main(int argc,char**argv){
  int bench=0; for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--bench")) bench=1;
  rng_s=(u32)time(NULL)^0xA5F00Du; if(!rng_s) rng_s=1;
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--voxdump")){ /* the MC voice phrases as WAV files in GH_SHOT (or .) */
    vox_init(); const char*dir=getenv("GH_SHOT")?getenv("GH_SHOT"):".";
    for(int v=0;v<NVOX;v++) for(int w=0;w<2;w++){ char fn[600]; snprintf(fn,sizeof fn,"%s/vox%02d%s.wav",dir,v,w?"w":""); FILE*f=fopen(fn,"wb"); if(!f) continue;
      int nb=vox[v][w].n*2; unsigned hd[11]={0x46464952u,(unsigned)(36+nb),0x45564157u,0x20746d66u,16,0x00010001u,SR,SR*2,0x00100002u,0x61746164u,(unsigned)nb}; fwrite(hd,4,11,f);
      for(int k=0;k<vox[v][w].n;k++){ short q=(short)(vox[v][w].d[k]*30000); fwrite(&q,2,1,f); } fclose(f); }
    for(int st=0;st<NSTY;st++){ /* and 60 s of each techno style, to hear the vocals in the mix */
      elec_build(st==NSTY-1?MUS_BOSS:MUS_LEVEL,5,st); char fn[600]; snprintf(fn,sizeof fn,"%s/mus%d.wav",dir,st); FILE*f=fopen(fn,"wb"); if(!f) continue;
      int ns=SR*60, nb=ns*4; unsigned hd[11]={0x46464952u,(unsigned)(36+nb),0x45564157u,0x20746d66u,16,0x00020001u,SR,SR*4,0x00100004u,0x61746164u,(unsigned)nb}; fwrite(hd,4,11,f);
      for(int k=0;k<ns;k+=512){ float L[512]={0},R[512]={0}; music_render(L,R,512); for(int j=0;j<512;j++){ short q[2]={(short)(tanhf(L[j]*0.9f)*30000),(short)(tanhf(R[j]*0.9f)*30000)}; fwrite(q,2,2,f); } } fclose(f);
#ifdef MUSIC_DEBUG
      printf("style %d: %d vocal cues, vocal/mix energy %.3f\n",st,dbg_mc,dbg_mce/(dbg_alle+1e-9)); dbg_mc=0; dbg_mce=dbg_alle=0;
#endif
    }
    printf("wrote %d phrases to %s\n",NVOX,dir); return 0; }
  dpy=XOpenDisplay(NULL); if(!dpy){ fprintf(stderr,"Cannot open X display\n"); return 1; }
  int scrn=DefaultScreen(dpy); vis=DefaultVisual(dpy,scrn); depth=DefaultDepth(dpy,scrn);
  if(depth<24){ fprintf(stderr,"Need a 24/32-bit TrueColor display\n"); return 1; }
  int sw=DisplayWidth(dpy,scrn), sh=DisplayHeight(dpy,scrn); int s=3; while(s>1 && (SW*s>sw-40||SH*s>sh-80)) s--; winw=SW*s; winh=SH*s;
  win=XCreateSimpleWindow(dpy,RootWindow(dpy,scrn),0,0,winw,winh,0,0,0);
  XStoreName(dpy,win,"GUTTER HELL");
  XSelectInput(dpy,win,KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|StructureNotifyMask|ExposureMask|FocusChangeMask);
  wm_delete=XInternAtom(dpy,"WM_DELETE_WINDOW",False); XSetWMProtocols(dpy,win,&wm_delete,1);
  XClassHint ch={ "gutterhell","GutterHell" }; XSetClassHint(dpy,win,&ch);
  gc=XCreateGC(dpy,win,0,NULL);
  Bool det; XkbSetDetectableAutoRepeat(dpy,True,&det);
  kc_lbr=XKeysymToKeycode(dpy,XK_bracketleft); kc_rbr=XKeysymToKeycode(dpy,XK_bracketright); if(!kc_lbr) kc_lbr=34; if(!kc_rbr) kc_rbr=35;
  static char nob[1]={0}; Pixmap bm=XCreateBitmapFromData(dpy,win,nob,1,1); XColor black={0}; Cursor cur=XCreatePixmapCursor(dpy,bm,bm,&black,&black,0,0); XDefineCursor(dpy,win,cur);
  void*xext=dlopen("libXext.so.6",RTLD_NOW);
  if(xext){ pXShmQueryExtension=dlsym(xext,"XShmQueryExtension"); pXShmCreateImage=dlsym(xext,"XShmCreateImage"); pXShmAttach=dlsym(xext,"XShmAttach"); pXShmDetach=dlsym(xext,"XShmDetach"); pXShmPutImage=dlsym(xext,"XShmPutImage");
    if(pXShmQueryExtension&&pXShmCreateImage&&pXShmAttach&&pXShmDetach&&pXShmPutImage && pXShmQueryExtension(dpy)) shm_avail=1; }
  XMapWindow(dpy,win);
  { const char*a[]={"5x7","5x8","6x10","fixed",NULL}; load_font(&fsm,a); }
  { const char*a[]={"6x13bold","7x13bold","6x13","fixed",NULL}; load_font(&fmd,a); }
  { const char*a[]={"9x15bold","8x13bold","9x15","fixed",NULL}; load_font(&fbg,a); }
  create_image();
  fprintf(stderr,"[gutterhell] %dx%d scale %d, MIT-SHM %s\n",winw,winh,scale,use_shm?"on":"off");
  floorS.px=calloc((size_t)MAXMW*TS*MAXMH*TS,4); wallS.px=calloc((size_t)MAXMW*TS*MAXMH*TS,4);
  post_init(); audio_init(); load_hiscore(); g.crt=1; g.lastch=0;
  title_enter();
  double last=now(), fpsT=last; int frames=0; int bench_frames=0;
  if(bench){ new_game(0); }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--dumpfonts")){
    FILE*f=fopen("src/fontdata.h","w"); if(!f) return 1; BFont*fs[3]={&fsm,&fmd,&fbg}; const char*nm[3]={"fsm","fmd","fbg"};
    fprintf(f,"/* X11 misc-fixed bitmap fonts (5x7, 6x13bold, 9x15bold; public domain), rasterized by the X server - generated by ./gutterhell --dumpfonts */\n");
    for(int k=0;k<3;k++){ fprintf(f,"static const int %s_w=%d, %s_h=%d;\nstatic const unsigned short %s_rows[95][%d]={\n",nm[k],fs[k]->w,nm[k],fs[k]->h,nm[k],fs[k]->h);
      for(int c=0;c<95;c++){ fprintf(f," {"); for(int y=0;y<fs[k]->h;y++){ unsigned v=0; for(int x=0;x<fs[k]->w;x++) if(fs[k]->bm[c][y][x]) v|=1u<<x; fprintf(f,"%u%s",v,y<fs[k]->h-1?",":""); } fprintf(f,"},\n"); }
      fprintf(f,"};\n"); }
    fclose(f); printf("wrote src/fontdata.h\n"); return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--vartest")){
    new_game(0); int w=P.cur; printf("start: %s owned=%x cur=%d\n",wvars[w][P.vcur[w]].name,P.vhave[w],P.vcur[w]);
    in.pressed[K_RBR]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); printf("after ] with 1 variant: cur=%d msg=%s\n",P.vcur[w],g.msg);
    give_weapon_v(w,2,3,1); printf("picked up: owned=%x msg=%s\n",P.vhave[w],g.msg);
    for(int k=0;k<20;k++) game_update(1/60.f);
    in.pressed[K_RBR]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); printf("after ]: %s\n",wvars[w][P.vcur[w]].name);
    in.pressed[K_LBR]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); printf("after [: %s\n",wvars[w][P.vcur[w]].name);
    return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--savetest")){
    new_game(2); for(int l=0;l<2;l++){ level_complete(); in.pressed[K_ENTER]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); if(g.state==ST_LOADOUT) loadout_start(); }
    unsigned h1=0; for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) h1=h1*31+tile[y][x]; int lv=g.level, pk=0; for(int k=0;k<NPERK;k++) pk+=P.perkc[k]; float mh=P.maxhp; long sc=g.score;
    printf("save: %d\n",save_slot(2)); SaveHdr hd; printf("info: %d ch=%d level=%d score=%ld\n",slot_info(2,&hd),hd.ch,hd.level,hd.score);
    new_game(0); printf("after new game: level %d ch %d\n",g.level,P.ch);
    printf("load: %d\n",load_slot(2));
    unsigned h2=0; for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) h2=h2*31+tile[y][x]; int pk2=0; for(int k=0;k<NPERK;k++) pk2+=P.perkc[k];
    printf("level %d->%d ch=%d layout %s perks %d->%d maxhp %.0f->%.0f score %ld->%ld lname=%s state=%d\n",lv,g.level,P.ch,h1==h2?"SAME":"DIFF",pk,pk2,mh,P.maxhp,sc,g.score,g.lname,g.state);
    return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--conttest")){
    new_game(1); for(int l=0;l<5;l++){ level_complete(); in.pressed[K_ENTER]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); if(g.state==ST_LOADOUT) loadout_start(); }
    P.have[W_RAIL]=1; /* picked up mid-level: should NOT survive the retry */
    unsigned h1=0; for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) h1=h1*31+tile[y][x]; int e1=g.etotal, lv=g.level, perks=0; for(int k=0;k<NPERK;k++) perks+=P.perkc[k]; long sc=ck_g.score;
    g.score+=5000; P.hp=1; P.inv=0; P.dash_t=0; hurt_player(99,P.x+3,P.y,DK_MELEE); for(int f=0;f<300&&g.state!=ST_DEAD;f++){ game_update(1/60.f); }
    printf("state after death: %s (alive=%d deadt=%.2f hitstop=%.2f slowmo=%.2f st=%d hp=%.0f)\n",g.state==ST_DEAD?"DEAD":"??",P.alive,P.deadt,g.hitstop,g.slowmo,g.state,P.hp);
    in.pressed[K_C]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed);
    unsigned h2=0; for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) h2=h2*31+tile[y][x]; 
    int perks2=0; for(int k=0;k<NPERK;k++) perks2+=P.perkc[k];
    printf("level %d->%d  layout %s  enemies %d->%d  perks %d->%d  score %ld (ck %ld)  railgun kept: %d  hp %.0f/%.0f  state=%d\n",lv,g.level,h1==h2?"SAME":"DIFF",e1,g.etotal,perks,perks2,g.score,sc,P.have[W_RAIL],P.hp,P.maxhp,g.state);
    return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--dogtest")){
    new_game(0); for(int k=0;k<MAXE;k++) ents[k].alive=0;
    for(int k=0;k<6;k++){ float a=k*TAU/6; spawn_enemy(4,P.x+cosf(a)*40,P.y+sinf(a)*40,1); }
    for(int k=0;k<MAXE;k++) ents[k].spawn=0;
    int over=0,tot=0; float worst=99;
    for(int f=0;f<900;f++){ P.hp=P.maxhp; P.inv=0; in.down[K_D]=(f/120)%2; in.down[K_A]=!in.down[K_D]; game_update(1/60.f);
      for(int k=0;k<MAXE;k++){ Ent*e=&ents[k]; if(!e->alive) continue; float d=dist(e->x,e->y,P.x,P.y); tot++; if(d<e->r+5-1.0f) over++; if(d<worst) worst=d; } }
    printf("dog overlap frames: %d / %d  (min dist %.2f, needed %.1f)\n",over,tot,worst,ed[4].r+5);
    for(int k=0;k<MAXE;k++) ents[k].alive=0; memset(&in,0,sizeof in);
    int t=spawn_enemy(0,P.x+12,P.y,1); ents[t].spawn=0; ents[t].hp=ents[t].maxhp=999; in.mx=SW/2+100; in.my=SH/2; g.camx=P.x-SW/2; g.camy=P.y-SH/2; P.ang=0; P.kick_cd=0;
    float x0=ents[t].x; in.pressed[K_V]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); for(int f=0;f<40;f++) game_update(1/60.f);
    printf("kick with V: thug moved %.1f px, hp %.0f/999\n",ents[t].x-x0,ents[t].hp);
    int d2=spawn_enemy(4,P.x+0.5f,P.y+0.3f,1); ents[d2].spawn=0; ents[d2].hp=ents[d2].maxhp=999; P.kick_cd=0; float y0=ents[d2].x; player_kick(); for(int f=0;f<30;f++) game_update(1/60.f);
    printf("point-blank kick on overlapping dog: moved %.1f px, hp %.0f/999\n",dist(ents[d2].x,0,y0,0),ents[d2].hp);
    return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--dyingtest")){ /* dying enemy: forced, frames to GH_SHOT; then checks the once-per-level limit */
    int types[3]={0,4,atoi(i+1<argc?argv[i+1]:"0")};
    for(int r=0;r<3;r++){ new_game(0); for(int k=0;k<MAXE;k++) ents[k].alive=0; dyer_chance=1; memset(&in,0,sizeof in);
      float sa=0; for(;sa<TAU;sa+=0.3f) if(!circle_blocked(P.x+cosf(sa)*40,P.y+sinf(sa)*40,8,0)) break; int t=spawn_enemy(types[r],P.x+cosf(sa)*40,P.y+sinf(sa)*40,1); if(t<0){ printf("type %d: no room to spawn\n",types[r]); continue; } ents[t].spawn=0; g.camx=P.x-SW/2; g.camy=P.y-SH/2;
      hurt_enemy(&ents[t],ents[t].hp+1,1,0,0,DK_BULLET);
      printf("type %d (%s): dying=%d mode=%d life=%.1f scr %.0f,%.0f\n",types[r],ed[types[r]].name,dyer.alive,dyer.mode,dyer.life,dyer.x-g.camx,dyer.y-g.camy);
      float x0=dyer.x,y0=dyer.y; int f=0;
      for(;f<700&&dyer.alive;f++){ P.hp=P.maxhp; in.mx=SW/2; in.my=SH/2; g.card_t=0; game_update(1/60.f);
        if(getenv("GH_SHOT") && f%20==0 && f<200){ game_render(); char fn[256]; snprintf(fn,sizeof fn,"%s/dying%d_%03d.ppm",getenv("GH_SHOT"),r,f); FILE*fp=fopen(fn,"wb"); if(fp){ fprintf(fp,"P6 %d %d 255\n",SW,SH); for(int q=0;q<SW*SH;q++){ unsigned char c3[3]={(unsigned char)CR(scr_px[q]),(unsigned char)CG(scr_px[q]),(unsigned char)CB(scr_px[q])}; fwrite(c3,1,3,fp); } fclose(fp); } } }
      printf("  died after %.2fs, moved %.1f px\n",f/60.f,dist(x0,y0,dyer.x,dyer.y));
      int t2=spawn_enemy(types[r],P.x+40,P.y,1); ents[t2].spawn=0; hurt_enemy(&ents[t2],ents[t2].hp+1,1,0,0,DK_BULLET); printf("  second kill same level: dying=%d (want 0)\n",dyer.alive); }
    new_game(0); dyer_chance=1; for(int k=0;k<MAXE;k++) ents[k].alive=0; int t=spawn_enemy(0,P.x+60,P.y,1); ents[t].spawn=0; hurt_enemy(&ents[t],ents[t].hp+1,1,0,0,DK_BULLET);
    P.ang=0; P.cur=0; P.mag[0]=10;
    Proj*pp=fire_proj(PR_BULLET,0,P.x+10,P.y,atan2f(dyer.y-P.y,dyer.x-P.x),500,20); (void)pp; for(int f=0;f<60;f++) game_update(1/60.f); printf("shot the dying body: alive=%d\n",dyer.alive);
    level_complete(); in.pressed[K_ENTER]=1; game_update(1/60.f); memset(in.pressed,0,sizeof in.pressed); if(g.state==ST_LOADOUT) loadout_start(); printf("next level: used=%d (want 0)\n",dyer.used);
    return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--screens")){
    int sts[6]={ST_TITLE,ST_CHARSEL,ST_PERK,ST_DEAD,ST_HELP,ST_LOADOUT};
    for(int k=0;k<6;k++){ if(k==2){ new_game(3); level_complete(); }
      if(k==5){ new_game(0); give_weapon_v(W_AK,5,2,0); give_weapon_v(W_AK,1,2,0); give_weapon_v(W_PUMP,0,1,0); level_complete(); apply_perk(2); g.level++; loadout_open(); for(int j=0;j<lo_n;j++) if(lo_list[j]==W_AK) lo_sel=j; } if(k==3){ g.state=ST_PLAY; P.hp=1; hurt_player(50,P.x+5,P.y,DK_MELEE); for(int f=0;f<60;f++) game_update(1/30.f); }
      g.state=sts[k]; in.mx=SW/2; in.my=SH/2; for(int f=0;f<30;f++){ game_update(1/30.f); memset(in.pressed,0,sizeof in.pressed); } game_render();
      char fn[256]; snprintf(fn,sizeof fn,"%s/screen%d.ppm",getenv("GH_SHOT"),k); FILE*f=fopen(fn,"wb"); if(f){ fprintf(f,"P6 %d %d 255\n",SW,SH); for(int q=0;q<SW*SH;q++){ unsigned char c3[3]={(unsigned char)CR(scr_px[q]),(unsigned char)CG(scr_px[q]),(unsigned char)CB(scr_px[q])}; fwrite(c3,1,3,f);} fclose(f);} }
    return 0; }
  for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--gallery")){
    for(int page=0;page<4;page++){
      for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) scr_px[y*SW+x]=floor_px(F_CONCRETE,x,y,7);
      if(page<2){ for(int k=0;k<25;k++){ int t=page*25+k; Ent e; memset(&e,0,sizeof e); e.alive=1; e.type=t; e.r=ed[t].r; e.ang=0.4f; e.anim=1; e.vs=hash3(t,k,5); e.paint=k%NPAINT;
          e.wv=ed[t].wcls>=0?k%nvars(ed[t].wcls):0; if(ed[t].melee>=0){ int n=0; while(n<8&&mpools[ed[t].melee][n]>=0) n++; e.mw=mpools[ed[t].melee][k%n]; } else e.mw=-1;
          float x=24+(k%5)*94, y=24+(k/5)*52; draw_actor(&scr,&e,x,y,0); draw_actor(&scr,&e,x,y,1); text(&scr,&fsm,(int)x-20,(int)y+18,ed[t].name,0xFFFFFF,1);
          e.vs=hash3(t,k,99); e.wv=ed[t].wcls>=0?(k+1)%nvars(ed[t].wcls):0; e.paint=(k+3)%NPAINT; draw_actor(&scr,&e,x+40,y,0); draw_actor(&scr,&e,x+40,y,1); } }
      else if(page==2){ for(int b=0;b<NBOSS;b++){ Ent e; memset(&e,0,sizeof e); e.alive=1; e.boss=1; e.type=b; e.ang=0.3f; e.anim=1; e.vs=77; float x=40+(b%4)*120, y=40+(b/4)*90; draw_actor(&scr,&e,x,y,0); draw_actor(&scr,&e,x,y,1); text(&scr,&fsm,(int)x-30,(int)y+30,boss_names[b],0xFF8080,1); } }
      else { for(int c=0;c<NCH;c++){ float x=30+(c%6)*76, y=40+(c/6)*110; draw_player_sprite(&scr,c,x,y,0.3f,1.0f,cd[c].w2,std_var(cd[c].w2,cd[c].act),0,0,256,2.2f); text(&scr,&fsm,(int)x-25,(int)y+30,cd[c].name,0xFFFFFF,1); }
        for(int w=0;w<NW;w++) for(int v=0;v<nvars(w);v++){ sp_begin(14+v*80,250-(NW-w)*0+0,0,1); } }
      char fn[256]; snprintf(fn,sizeof fn,"%s/gallery%d.ppm",getenv("GH_SHOT")?getenv("GH_SHOT"):".",page); FILE*f=fopen(fn,"wb"); if(f){ fprintf(f,"P6 %d %d 255\n",SW,SH); for(int q=0;q<SW*SH;q++){ unsigned char c3[3]={(unsigned char)CR(scr_px[q]),(unsigned char)CG(scr_px[q]),(unsigned char)CB(scr_px[q])}; fwrite(c3,1,3,f);} fclose(f);} }
    return 0; }
  while(!in.quit){
    while(XPending(dpy)){ XEvent ev; XNextEvent(dpy,&ev);
      switch(ev.type){
        case KeyPress: case KeyRelease: { int kc=map_key(XLookupKeysym(&ev.xkey,0)); if(ev.xkey.keycode==kc_lbr) kc=KC_LBR; if(ev.xkey.keycode==kc_rbr) kc=KC_RBR; if(kc) key_event(kc,ev.type==KeyPress); break; }
        case ButtonPress: if(ev.xbutton.button<=3){ in.mb[ev.xbutton.button]=1; in.mpress[ev.xbutton.button]=1; } else if(ev.xbutton.button==4) in.wheel++; else if(ev.xbutton.button==5) in.wheel--; break;
        case ButtonRelease: if(ev.xbutton.button<=3) in.mb[ev.xbutton.button]=0; break;
        case MotionNotify: in.mx=clampi((ev.xmotion.x-offx)/scale,0,SW-1); in.my=clampi((ev.xmotion.y-offy)/scale,0,SH-1); break;
        case ConfigureNotify: if(ev.xconfigure.width!=winw||ev.xconfigure.height!=winh){ winw=ev.xconfigure.width; winh=ev.xconfigure.height; create_image(); } break;
        case FocusOut: if(bench) break; memset(in.down,0,sizeof in.down); memset(in.mb,0,sizeof in.mb); if(g.state==ST_PLAY && set_focuspause) g.state=ST_PAUSE; break;
        case ClientMessage: if((Atom)ev.xclient.data.l[0]==wm_delete) in.quit=1; break; } }
    double t=now(); float dt=(float)(t-last); last=t; if(dt>0.05f) dt=0.05f;
    if(bench){ in.mb[1]=(bench_frames/30)%2; in.down[K_D]=(bench_frames/90)%2; in.down[K_S]=(bench_frames/70)%2; in.mx=SW/2+80; in.my=SH/2; if(bench_frames%120==0) in.pressed[K_F]=1; if(bench_frames%50==0) in.pressed[K_SPACE]=1; if(bench_frames%200==0) in.pressed[K_E]=1;
      if(g.state==ST_DEAD){ new_game(irnd(4)); } if(g.state==ST_PERK) in.pressed[K_ENTER]=1; if(g.state==ST_LOADOUT) loadout_start(); if(bench_frames==600){ g.kills=g.kneed; } if(bench_frames==700){ P.x=g.exitx; P.y=g.exity; }
      if(bench_frames>=600 && bench_frames%150==0 && (bench_frames-600)/150<27){ int k=(bench_frames-600)/150; g.state=ST_PLAY; g.act=k/9; g.level=k%9+1; P.ch=g.act*4+(k%4); start_level(); P.alive=1; }
      if(bench_frames>=600+27*150 && (bench_frames-(600+27*150))%300==0){ int b=(bench_frames-(600+27*150))/300; if(b<NBOSS){ g.state=ST_PLAY; g.act=boss_act[b]; g.level=boss_slot[b]*3; start_level(); g.boss_id=b; P.x=(g.ax0+g.ax1)/2; P.y=g.ay1-30; P.alive=1; } }
      if(bench_frames>600){ int wsel=(bench_frames/60)%NW; P.have[wsel]=1; P.vhave[wsel]|=1; if(P.mag[wsel]<=0) P.mag[wsel]=wd[wsel].mag; if(P.cur!=wsel) P.cur=wsel; if(bench_frames%37==0) in.pressed[K_RBR]=1; if(g.boss_idx>=0&&ents[g.boss_idx].alive&&g.boss_spawned){ in.mx=(int)(ents[g.boss_idx].x-g.camx); in.my=(int)(ents[g.boss_idx].y-g.camy); } }
      P.hp=fmaxf(P.hp,30); bench_frames++; if(bench_frames>600+27*150+NBOSS*300) in.quit=1; }
    game_update(dt);
    memset(in.pressed,0,sizeof in.pressed); memset(in.mpress,0,sizeof in.mpress); in.wheel=0;
    game_render();
    if(bench && getenv("GH_SHOT") && (bench_frames>=600&&bench_frames<600+27*150?(bench_frames-600)%150==140:bench_frames%300==250)){ char fn[256]; snprintf(fn,sizeof fn,"%s/shot%04d.ppm",getenv("GH_SHOT"),bench_frames); FILE*f=fopen(fn,"wb"); if(f){ fprintf(f,"P6 %d %d 255\n",SW,SH); for(int i=0;i<SW*SH;i++){ unsigned char c[3]={(unsigned char)CR(scr_px[i]),(unsigned char)CG(scr_px[i]),(unsigned char)CB(scr_px[i])}; fwrite(c,1,3,f);} fclose(f);} }
    present();
    frames++; if(t-fpsT>=5){ if(bench) fprintf(stderr,"[fps] %.1f  state=%d level=%d ents=%d\n",frames/(t-fpsT),g.state,g.level,minions_alive()); frames=0; fpsT=t; }
    double el=now()-t; double target=fps_target(); if(el<target){ struct timespec ts={0,(long)((target-el)*1e9)}; nanosleep(&ts,NULL); }
  }
  save_hiscore(); audio_shutdown(); destroy_image(); XCloseDisplay(dpy);
  return 0;
}
