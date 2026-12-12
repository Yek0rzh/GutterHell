/* GUTTER HELL - software rasterizer, X11 core font glyphs, lighting, post fx */
static u32 scr_px[SW*SH];
static Surf scr = { scr_px, SW, SH };
static u8 emask[SW*SH];

static inline void pset(Surf*s,int x,int y,u32 c){
  if((unsigned)x<(unsigned)s->w && (unsigned)y<(unsigned)s->h){ u32*p=&s->px[y*s->w+x]; *p=(*p&0xFF000000u)|(c&0xFFFFFFu); }
}
static inline void pblend(Surf*s,int x,int y,u32 c,int a){
  if((unsigned)x>=(unsigned)s->w || (unsigned)y>=(unsigned)s->h || a<=0) return;
  u32*p=&s->px[y*s->w+x]; u32 d=*p;
  if(a>=256){ *p=(d&0xFF000000u)|(c&0xFFFFFFu); return; }
  int r=CR(d)+(((CR(c))-CR(d))*a>>8), gg=CG(d)+(((CG(c))-CG(d))*a>>8), b=CB(d)+(((CB(c))-CB(d))*a>>8);
  *p=(d&0xFF000000u)|RGB(r,gg,b);
}
static inline void padd(Surf*s,int x,int y,u32 c,int a){
  if((unsigned)x>=(unsigned)s->w || (unsigned)y>=(unsigned)s->h || a<=0) return;
  u32*p=&s->px[y*s->w+x]; u32 d=*p;
  int r=CR(d)+(CR(c)*a>>8), gg=CG(d)+(CG(c)*a>>8), b=CB(d)+(CB(c)*a>>8);
  if(r>255)r=255; if(gg>255)gg=255; if(b>255)b=255;
  *p=(d&0xFF000000u)|RGB(r,gg,b);
}
static void fill_rect(Surf*s,int x,int y,int w,int h,u32 c){
  int x0=x<0?0:x, y0=y<0?0:y, x1=x+w>s->w?s->w:x+w, y1=y+h>s->h?s->h:y+h;
  for(int j=y0;j<y1;j++){ u32*p=&s->px[j*s->w]; for(int i=x0;i<x1;i++) p[i]=(p[i]&0xFF000000u)|c; }
}
static void blend_rect(Surf*s,int x,int y,int w,int h,u32 c,int a){ for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) pblend(s,i,j,c,a); }
static void rect_line(Surf*s,int x,int y,int w,int h,u32 c){
  for(int i=x;i<x+w;i++){ pset(s,i,y,c); pset(s,i,y+h-1,c); }
  for(int j=y;j<y+h;j++){ pset(s,x,j,c); pset(s,x+w-1,j,c); }
}
static void fill_circle(Surf*s,float cx,float cy,float r,u32 c){
  int y0=(int)floorf(cy-r), y1=(int)ceilf(cy+r);
  for(int y=y0;y<=y1;y++){ float dy=y+0.5f-cy, d=r*r-dy*dy; if(d<0) continue; float w=sqrtf(d);
    int x0=(int)ceilf(cx-w-0.5f), x1=(int)floorf(cx+w-0.5f); for(int x=x0;x<=x1;x++) pset(s,x,y,c); }
}
static void blend_circle(Surf*s,float cx,float cy,float r,u32 c,int a){
  int y0=(int)floorf(cy-r), y1=(int)ceilf(cy+r);
  for(int y=y0;y<=y1;y++){ float dy=y+0.5f-cy, d=r*r-dy*dy; if(d<0) continue; float w=sqrtf(d);
    int x0=(int)ceilf(cx-w-0.5f), x1=(int)floorf(cx+w-0.5f); for(int x=x0;x<=x1;x++) pblend(s,x,y,c,a); }
}
static void glow(Surf*s,float cx,float cy,float r,u32 c,float inten){
  if(r<0.5f) return;
  int x0=(int)(cx-r), x1=(int)(cx+r)+1, y0=(int)(cy-r), y1=(int)(cy+r)+1; float ir=1.0f/r;
  if(x1<0||y1<0||x0>=s->w||y0>=s->h) return;
  for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++){ float d=sqrtf(sqr(x+0.5f-cx)+sqr(y+0.5f-cy))*ir; if(d>=1) continue; float f=(1-d); f*=f; padd(s,x,y,c,(int)(f*inten*256)); }
}
static void ring(Surf*s,float cx,float cy,float r,float w,u32 c,int a,int additive){
  int R=(int)(r+w+1);
  for(int y=-R;y<=R;y++) for(int x=-R;x<=R;x++){ float d=sqrtf((float)(x*x+y*y)); float k=1-fabsf(d-r)/w; if(k<=0) continue;
    if(additive) padd(s,(int)cx+x,(int)cy+y,c,(int)(a*k)); else pblend(s,(int)cx+x,(int)cy+y,c,(int)(a*k)); }
}
static void line_fn(Surf*s,int x0,int y0,int x1,int y1,u32 c,int a,int mode){
  int dx=abs(x1-x0), sx=x0<x1?1:-1, dy=-abs(y1-y0), sy=y0<y1?1:-1, err=dx+dy, n=0;
  for(;;){ if(mode==0) pset(s,x0,y0,c); else if(mode==1) pblend(s,x0,y0,c,a); else padd(s,x0,y0,c,a);
    if((x0==x1&&y0==y1)||++n>2000) break; int e2=2*err; if(e2>=dy){err+=dy;x0+=sx;} if(e2<=dx){err+=dx;y0+=sy;} }
}
static void line(Surf*s,float x0,float y0,float x1,float y1,u32 c){ line_fn(s,(int)floorf(x0),(int)floorf(y0),(int)floorf(x1),(int)floorf(y1),c,256,0); }
static void bline(Surf*s,float x0,float y0,float x1,float y1,u32 c,int a){ line_fn(s,(int)floorf(x0),(int)floorf(y0),(int)floorf(x1),(int)floorf(y1),c,a,1); }
static void aline(Surf*s,float x0,float y0,float x1,float y1,u32 c,int a){ line_fn(s,(int)floorf(x0),(int)floorf(y0),(int)floorf(x1),(int)floorf(y1),c,a,2); }

static void ellipse_rot(Surf*s,float cx,float cy,float a,float b,float ang,u32 c,int alpha){
  if(a<0.3f||b<0.3f) return;
  float R=fmaxf(a,b)+1; float ca=cosf(ang), sa=sinf(ang), ia=1/(a*a), ib=1/(b*b);
  int x0=(int)floorf(cx-R), x1=(int)ceilf(cx+R), y0=(int)floorf(cy-R), y1=(int)ceilf(cy+R);
  if(x1<0||y1<0||x0>=s->w||y0>=s->h) return;
  for(int y=y0;y<=y1;y++){ float dy=y+0.5f-cy; for(int x=x0;x<=x1;x++){ float dx=x+0.5f-cx;
    float lx=dx*ca+dy*sa, ly=-dx*sa+dy*ca; if(lx*lx*ia+ly*ly*ib<=1.0f){ if(alpha>=256) pset(s,x,y,c); else pblend(s,x,y,c,alpha);} } }
}
static void capsule(Surf*s,float x0,float y0,float x1,float y1,float rad,u32 c,int alpha){
  float minx=fminf(x0,x1)-rad-1, maxx=fmaxf(x0,x1)+rad+1, miny=fminf(y0,y1)-rad-1, maxy=fmaxf(y0,y1)+rad+1;
  if(maxx<0||maxy<0||minx>=s->w||miny>=s->h) return;
  float bx=x1-x0, by=y1-y0, bb=bx*bx+by*by; if(bb<1e-4f) bb=1e-4f; float r2=rad*rad;
  for(int y=(int)floorf(miny);y<=(int)ceilf(maxy);y++) for(int x=(int)floorf(minx);x<=(int)ceilf(maxx);x++){
    float px=x+0.5f-x0, py=y+0.5f-y0; float t=clampf((px*bx+py*by)/bb,0,1); float dx=px-bx*t, dy=py-by*t;
    if(dx*dx+dy*dy<=r2){ if(alpha>=256) pset(s,x,y,c); else pblend(s,x,y,c,alpha);} }
}

/* ---------- fonts: glyphs rasterized by the X server (1987 misc-fixed) ---------- */
typedef struct { int w,h,ok; u8 bm[96][24][16]; } BFont;
static BFont fsm, fmd, fbg;
static BFont*tfont(BFont*f){ return (f==&fsm && set_bigtext)?&fmd:f; } /* LARGE TEXT setting */
static void text(Surf*s,BFont*f,int x,int y,const char*str,u32 c,int sc){ f=tfont(f);
  for(;*str;str++){ int ch=(unsigned char)*str; if(ch<32||ch>126) ch='?'; ch-=32;
    for(int gy=0;gy<f->h;gy++) for(int gx=0;gx<f->w;gx++) if(f->bm[ch][gy][gx]){
      if(sc==1) pset(s,x+gx,y+gy,c); else fill_rect(s,x+gx*sc,y+gy*sc,sc,sc,c); }
    x+=f->w*sc; }
}
static int text_w(BFont*f,const char*s,int sc){ f=tfont(f); return (int)strlen(s)*f->w*sc; }
static void text_o(Surf*s,BFont*f,int x,int y,const char*str,u32 c,u32 oc,int sc){
  static const int o[8][2]={{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,1},{-1,1},{1,-1}};
  for(int i=0;i<8;i++) text(s,f,x+o[i][0],y+o[i][1],str,oc,sc);
  text(s,f,x,y,str,c,sc);
}
static void text_c(Surf*s,BFont*f,int cx,int y,const char*str,u32 c,u32 oc,int sc){ text_o(s,f,cx-text_w(f,str,sc)/2,y,str,c,oc,sc); }

/* ---------- lighting ---------- */
#define LW (SW/2+2)
#define LH (SH/2+2)
static int lmr[LW*LH], lmg[LW*LH], lmb[LW*LH];
typedef struct { float x,y,r,cr,cg,cb; int sh; float dir, cone; } Light;
#define MAXLT 160
static Light lts[MAXLT]; static int nlts;
static void light_add(float x,float y,float r,float cr,float cg,float cb,int sh){
  if(nlts<MAXLT){ Light L={x,y,fminf(r,300),cr,cg,cb,sh,0,0}; lts[nlts++]=L; } }
static void light_cone(float x,float y,float r,float cr,float cg,float cb,float dir,float cone){
  if(nlts<MAXLT){ Light L={x,y,fminf(r,300),cr,cg,cb,1,dir,cone}; lts[nlts++]=L; } }
static float visbuf[44*44];
static int light_trace(float x0,float y0,float x1,float y1,int ttx,int tty){
  float dx=x1-x0, dy=y1-y0, d=sqrtf(dx*dx+dy*dy); int n=(int)(d/4); if(n<1) return 1;
  float sx=dx/n, sy=dy/n, x=x0, y=y0; int started=0;
  for(int i=0;i<n;i++){ int tx=(int)floorf(x/TS), ty=(int)floorf(y/TS);
    if(tx==ttx&&ty==tty) return 1;
    if(is_wall(tx,ty)){ if(started) return 0; } else started=1;
    x+=sx; y+=sy; }
  return 1;
}
static void light_compute(float camx,float camy){
  int ar=(int)(g.ambr*256), ag=(int)(g.ambg*256), ab=(int)(g.ambb*256);
  for(int i=0;i<LW*LH;i++){ lmr[i]=ar; lmg[i]=ag; lmb[i]=ab; }
  for(int li=0;li<nlts;li++){ Light*L=&lts[li];
    float lx=L->x-camx, ly=L->y-camy;
    if(lx+L->r<0||lx-L->r>SW||ly+L->r<0||ly-L->r>SH) continue;
    int tx0=(int)floorf((L->x-L->r)/TS)-1, ty0=(int)floorf((L->y-L->r)/TS)-1, nw=0, nh=0;
    if(L->sh){ nw=(int)(2*L->r/TS)+3; nh=nw; if(nw>44) nw=nh=44;
      for(int j=0;j<nh;j++) for(int i=0;i<nw;i++){ int tx=tx0+i, ty=ty0+j;
        visbuf[j*nw+i]=(float)light_trace(L->x,L->y,tx*TS+8.f,ty*TS+8.f,tx,ty); } }
    int px0=(int)((lx-L->r)/2), px1=(int)((lx+L->r)/2)+1, py0=(int)((ly-L->r)/2), py1=(int)((ly+L->r)/2)+1;
    if(px0<0)px0=0; if(py0<0)py0=0; if(px1>LW-1)px1=LW-1; if(py1>LH-1)py1=LH-1;
    float r2=L->r*L->r, ir=1.0f/L->r; float cdx=cosf(L->dir), cdy=sinf(L->dir);
    int CRr=(int)(L->cr*256), CGg=(int)(L->cg*256), CBb=(int)(L->cb*256);
    for(int py=py0;py<=py1;py++){ float wy=camy+py*2+1; float dy=wy-L->y;
      for(int px=px0;px<=px1;px++){ float wx=camx+px*2+1; float dx=wx-L->x; float d2=dx*dx+dy*dy; if(d2>=r2) continue;
        float d=sqrtf(d2); float f=1-d*ir; f*=f;
        if(L->cone>0){ float dd=d>0.01f?(dx*cdx+dy*cdy)/d:1; float c=(dd-cosf(L->cone))/(1-cosf(L->cone)); if(c<=0) continue; if(c<1) f*=c*(2-c); }
        if(L->sh){ float gx=(wx-8)/TS-tx0, gy=(wy-8)/TS-ty0; int i0=(int)floorf(gx), j0=(int)floorf(gy); float fx=gx-i0, fy=gy-j0;
          int i1=i0+1, j1=j0+1; i0=clampi(i0,0,nw-1); i1=clampi(i1,0,nw-1); j0=clampi(j0,0,nh-1); j1=clampi(j1,0,nh-1);
          float v=lerpf(lerpf(visbuf[j0*nw+i0],visbuf[j0*nw+i1],fx),lerpf(visbuf[j1*nw+i0],visbuf[j1*nw+i1],fx),fy);
          f*=v; if(f<=0.002f) continue; }
        int k=py*LW+px; lmr[k]+=(int)(f*CRr); lmg[k]+=(int)(f*CGg); lmb[k]+=(int)(f*CBb); } }
  }
}
static void light_apply(void){
  for(int y=0;y<SH;y++){ int ly=y>>1, oy=y&1; for(int x=0;x<SW;x++){ int lx=x>>1, ox=x&1; int k=ly*LW+lx;
      int r=lmr[k], gg=lmg[k], b=lmb[k];
      if(ox){ r=(r+lmr[k+1])>>1; gg=(gg+lmg[k+1])>>1; b=(b+lmb[k+1])>>1; }
      if(oy){ int k2=k+LW; int r2=lmr[k2],g2=lmg[k2],b2=lmb[k2]; if(ox){ r2=(r2+lmr[k2+1])>>1; g2=(g2+lmg[k2+1])>>1; b2=(b2+lmb[k2+1])>>1; } r=(r+r2)>>1; gg=(gg+g2)>>1; b=(b+b2)>>1; }
      int i=y*SW+x; if(emask[i]){ if(r<256)r=256; if(gg<256)gg=256; if(b<256)b=256; }
      u32 c=scr_px[i]; int cr=(CR(c)*r)>>8, cg=(CG(c)*gg)>>8, cb=(CB(c)*b)>>8;
      /* soft overbright rolloff */
      if(cr>255)cr=255; if(cg>255)cg=255; if(cb>255)cb=255;
      scr_px[i]=RGB(cr,cg,cb); } }
}

/* ---------- post fx ---------- */
static u8 vig[SW*SH];
static void post_init(void){
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++){ float dx=(x-SW/2.f)/(SW/2.f), dy=(y-SH/2.f)/(SH/2.f); float d=sqrtf(dx*dx*0.8f+dy*dy);
    float v=1-0.62f*powf(clampf(d/1.25f,0,1),2.0f); vig[y*SW+x]=(u8)(v*255); }
}
static u32 grain_s=12345;
static void post_fx(float t,float hurt,float lowhp,float heat,float slowmo,float chroma,float rage){
  static u32 row[SW];
  if(heat>0.01f) for(int y=0;y<SH;y++){ int off=(int)lrintf(sinf(y*0.11f+t*4.f)*heat*1.6f); if(!off) continue;
    memcpy(row,&scr_px[y*SW],sizeof row); for(int x=0;x<SW;x++){ int sx=clampi(x+off,0,SW-1); scr_px[y*SW+x]=row[sx]; } }
  int ch=(int)chroma;
  if(ch>0) for(int y=0;y<SH;y++){ memcpy(row,&scr_px[y*SW],sizeof row);
    for(int x=0;x<SW;x++){ u32 a=row[clampi(x+ch,0,SW-1)], b=row[clampi(x-ch,0,SW-1)], c=row[x]; scr_px[y*SW+x]=RGB(CR(a),CG(c),CB(b)); } }
  float pulse=0.5f+0.5f*sinf(t*7);
  int hr=(int)(hurt*110), desat=(int)(lowhp*pulse*150+slowmo*120), rg=(int)(rage*60);
  for(int i=0;i<SW*SH;i++){ u32 c=scr_px[i]; int r=CR(c), gg=CG(c), b=CB(c);
    if(desat){ int l=(r*3+gg*6+b)/10; r+=(l-r)*desat>>8; gg+=(l-gg)*desat>>8; b+=(l-b)*desat>>8; if(slowmo>0){ b+=(int)(slowmo*18); } }
    if(hr){ r+=hr*(255-r)>>8; gg-=hr*gg>>9; b-=hr*b>>9; }
    if(rg){ r+=rg; gg-=rg>>1; }
    int v=vig[i]; r=r*v>>8; gg=gg*v>>8; b=b*v>>8;
    grain_s=grain_s*1664525u+1013904223u; int n=((int)((grain_s>>24)&15)-8)*set_grain/5; r+=n; gg+=n; b+=n;
    scr_px[i]=rgbc(r,gg,b); }
}
