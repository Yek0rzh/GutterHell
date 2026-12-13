/* GUTTER HELL - procedural levels: ghetto -> hell, holler -> toxic camp, soviet blocks -> mines -> deep city */
enum { F_ASPHALT,F_SIDEWALK,F_LINO,F_WOOD,F_DIRT,F_CARPET,F_CONCRETE,F_SEWER,F_FLESH,F_ASH,F_OBSIDIAN,F_BONE,
       F_GRASS,F_ROAD,F_CROP,F_BARN,F_TOXIC,F_MUD,F_SLAB,F_PARQUET,F_SOVLINO,F_ROCK,F_MINE,F_FUNGUS,F_DEEPSTONE,F_DEEPTILE };
enum { W_BRICK,W_CONCRETE,W_METAL,W_FENCE,W_WINDOW,W_WINDOWD,W_CRATE,W_SEWER,W_FLESH,W_OBSIDIAN,W_BONE,
       W_PLANK,W_CORN,W_TREE,W_HAY,W_SANDBAG,W_PANEL,W_PANELWIN,W_SOVFENCE,W_ROCK,W_TIMBER,W_DEEPSTONE,W_CRYSTAL,W_PIPE,W_TRAILER };
enum { GEN_STREETS,GEN_TENEMENT,GEN_WAREHOUSE,GEN_SEWER,GEN_HELL, GEN_FARM,GEN_WOODS,GEN_SWAMP,GEN_CAMP, GEN_BLOCKS,GEN_FACTORY,GEN_MINE,GEN_CAVES,GEN_DEEPCITY };

static u32 lvseed;
typedef struct { int x,y,w,h; } Rect;
static Rect streets[96]; static int nstreets;
static Rect blocks[96]; static int nblocks;
static int distmap[MAXMH][MAXMW];
static int inb(int x,int y){ return x>=1&&y>=1&&x<MW-1&&y<MH-1; }
static void set_floor(int x,int y,int fs){ if(!inb(x,y)) return; tile[y][x]=T_FLOOR; fst[y][x]=(u8)fs; }
static void set_wall(int x,int y,int ws){ if(x<0||y<0||x>=MW||y>=MH) return; tile[y][x]=T_WALL; wst[y][x]=(u8)ws; }
static void map_fill_walls(int ws,int fs){ for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ tile[y][x]=T_WALL; wst[y][x]=(u8)ws; fst[y][x]=(u8)fs; } }
static void map_border(int ws){ for(int x=0;x<MW;x++){ set_wall(x,0,ws); set_wall(x,MH-1,ws);} for(int y=0;y<MH;y++){ set_wall(0,y,ws); set_wall(MW-1,y,ws);} }

/* ---------- props ---------- */
static int nprops;
static int prop_fits(float x,float y,float hw,float hh){
  for(int ty=(int)((y-hh)/TS);ty<=(int)((y+hh)/TS);ty++) for(int tx=(int)((x-hw)/TS);tx<=(int)((x+hw)/TS);tx++) if(is_wall(tx,ty)||tile[ty][tx]==T_LAVA) return 0;
  for(int i=0;i<nprops;i++) if(props[i].alive && fabsf(props[i].x-x)<props[i].hw+hw+3 && fabsf(props[i].y-y)<props[i].hh+hh+3) return 0;
  if(dist(x,y,g.startx,g.starty)<48) return 0;
  return 1;
}
static Prop *add_prop(int type,float x,float y,int horiz){
  if(nprops>=MAXPROP) return NULL;
  float hw=5,hh=5,hp=20; int solid=1;
  switch(type){ case PP_BARREL: hp=16; break; case PP_FIREBARREL: hp=40; break;
    case PP_CAR: hw=horiz?15:8; hh=horiz?8:15; hp=220; break; case PP_WRECK: hw=horiz?15:8; hh=horiz?8:15; hp=99999; break;
    case PP_CRATE: hw=hh=7; hp=24; break; case PP_DUMPSTER: hw=horiz?12:7; hh=horiz?7:12; hp=99999; break;
    case PP_LAMP: hw=hh=2; hp=3; break; case PP_TNT: hw=hh=5; hp=6; break; case PP_PILLAR: hw=hh=6; hp=99999; break;
    case PP_CANDLES: hw=hh=4; hp=99999; solid=0; break; case PP_CAGE: hw=hh=5; hp=60; break;
    case PP_TOTEM: hw=hh=6; hp=120; break; case PP_SOFA: hw=horiz?11:6; hh=horiz?6:11; hp=50; break;
    case PP_HAYBALE: hw=hh=7; hp=30; break; case PP_TRACTOR: hw=horiz?13:8; hh=horiz?8:13; hp=99999; break; case PP_TOXBARREL: hp=16; break;
    case PP_MILTRUCK: hw=horiz?18:9; hh=horiz?9:18; hp=99999; break; case PP_LADA: hw=horiz?14:7; hh=horiz?7:14; hp=200; break;
    case PP_KIOSK: hw=hh=8; hp=99999; break; case PP_BENCH: hw=horiz?7:3; hh=horiz?3:7; hp=40; break; case PP_MINECART: hw=horiz?8:6; hh=horiz?6:8; hp=99999; break;
    case PP_CRYSTAL: hw=hh=4; hp=99999; break; case PP_FUNGUS: hw=hh=4; hp=99999; solid=0; break; case PP_SUPPORT: hw=hh=3; hp=99999; break; case PP_STUMP: hw=hh=5; hp=99999; break; }
  if(!prop_fits(x,y,hw,hh)) return NULL;
  Prop*p=&props[nprops++]; memset(p,0,sizeof *p);
  p->alive=1; p->type=type; p->x=x; p->y=y; p->hw=hw; p->hh=hh; p->hp=hp; p->solid=solid; p->var=(int)(rnd()&0xFFFF); p->t=frnd()*10;
  return p;
}
static void add_slight(float x,float y,float r,float cr,float cg,float cb,int flick){
  if(nsls<MAXSL){ SLight L={x,y,r,cr,cg,cb,flick}; sls[nsls++]=L; } }

/* ---------- generators ---------- */
static void room_split(int x0,int y0,int x1,int y1,int ws,int depth){
  int w=x1-x0+1, h=y1-y0+1;
  if((w<9&&h<9)||depth>4) return; if(w*h<80 && irnd(3)==0) return;
  if(w>=h && w>=9){
    for(int tries=0;tries<8;tries++){ int cx=x0+3+irnd(w-6);
      if(!is_wall(cx,y0-1)||!is_wall(cx,y1+1)) continue;
      int fs=fst[y0][x0]; for(int y=y0;y<=y1;y++) set_wall(cx,y,ws);
      int dy=y0+irnd(h-1); set_floor(cx,dy,fs); set_floor(cx,dy+1,fs);
      room_split(x0,y0,cx-1,y1,ws,depth+1); room_split(cx+1,y0,x1,y1,ws,depth+1); return; }
  } else if(h>=9){
    for(int tries=0;tries<8;tries++){ int cy=y0+3+irnd(h-6);
      if(!is_wall(x0-1,cy)||!is_wall(x1+1,cy)) continue;
      int fs=fst[y0][x0]; for(int x=x0;x<=x1;x++) set_wall(x,cy,ws);
      int dx=x0+irnd(w-1); set_floor(dx,cy,fs); set_floor(dx+1,cy,fs);
      room_split(x0,y0,x1,cy-1,ws,depth+1); room_split(x0,cy+1,x1,y1,ws,depth+1); return; }
  }
}
static const int indoor_floors[4]={F_LINO,F_WOOD,F_CARPET,F_CONCRETE};
static void building(int x,int y,int w,int h){
  int ws=irnd(3)==0?W_CONCRETE:W_BRICK, fs=indoor_floors[irnd(4)];
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++){ if(i==x||j==y||i==x+w-1||j==y+h-1) set_wall(i,j,ws); else set_floor(i,j,fs); }
  for(int i=x+1;i<x+w-1;i++){ int j=y+h-1; if(irnd(100)<22) wst[j][i]=irnd(3)?W_WINDOW:W_WINDOWD; }
  room_split(x+1,y+1,x+w-2,y+h-2,ws,0);
  int nd=2+irnd(2);
  for(int k=0;k<nd;k++){ int side=irnd(4);
    if(side<2){ int i=x+1+irnd(w-3); int j=side==0?y:y+h-1; set_floor(i,j,fs); set_floor(i+1,j,fs); }
    else { int j=y+1+irnd(h-3); int i=side==2?x:x+w-1; set_floor(i,j,fs); set_floor(i,j+1,fs); } }
  /* furniture */
  int nf=(w*h)/40; for(int k=0;k<nf;k++){ float px=(x+1+irnd(w-2))*TS+8.f, py=(y+1+irnd(h-2))*TS+8.f; int r=irnd(10);
    if(r<3) add_prop(PP_SOFA,px,py,irnd(2)); else if(r<6) add_prop(PP_CRATE,px,py,0); else if(r<8) add_prop(PP_BARREL,px,py,0); }
}
static void lot(int x,int y,int w,int h){
  int fs=irnd(2)?F_DIRT:F_CONCRETE;
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) set_floor(i,j,fs);
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) if((i==x||j==y||i==x+w-1||j==y+h-1) && irnd(100)<72) set_wall(i,j,W_FENCE);
  for(int k=0;k<3;k++){ int i=x+1+irnd(w-3); set_floor(i,y,fs); set_floor(i+1,y,fs); int j=y+1+irnd(h-3); set_floor(x,j,fs); set_floor(x,j+1,fs); }
  int nc=1+irnd(3); for(int k=0;k<nc;k++) add_prop(irnd(3)?PP_WRECK:PP_CAR,(x+2+irnd(w-3))*TS+0.f,(y+2+irnd(h-3))*TS+0.f,irnd(2));
  add_prop(PP_FIREBARREL,(x+1+irnd(w-2))*TS+8.f,(y+1+irnd(h-2))*TS+8.f,0);
  for(int k=0;k<3;k++) add_prop(irnd(2)?PP_BARREL:PP_CRATE,(x+1+irnd(w-2))*TS+8.f,(y+1+irnd(h-2))*TS+8.f,0);
}
static void ruins(int x,int y,int w,int h){
  int fs=irnd(2)?F_DIRT:F_CONCRETE;
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) set_floor(i,j,fs);
  int n=(w*h)/14; for(int k=0;k<n;k++){ int i=x+irnd(w), j=y+irnd(h), len=2+irnd(5), hor=irnd(2);
    for(int l=0;l<len;l++){ int a=hor?i+l:i, b=hor?j:j+l; if(a<x+w&&b<y+h && irnd(10)) set_wall(a,b,W_BRICK); } }
  add_prop(PP_FIREBARREL,(x+irnd(w))*TS+8.f,(y+irnd(h))*TS+8.f,0);
}
static void city_block(int x,int y,int w,int h){
  if(nblocks<96){ Rect r={x,y,w,h}; blocks[nblocks++]=r; }
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) set_floor(i,j,F_SIDEWALK);
  int bx=x+1,by=y+1,bw=w-2,bh=h-2; if(bw<4||bh<4) return;
  int r=irnd(100);
  if(r<60 && bw>=6 && bh>=6) building(bx,by,bw,bh); else if(r<82) lot(bx,by,bw,bh); else ruins(bx,by,bw,bh);
  float lc[4][2]={{x,y},{x+w-1,y},{x,y+h-1},{x+w-1,y+h-1}};
  for(int k=0;k<4;k++) if(irnd(100)<55){ Prop*p=add_prop(PP_LAMP,lc[k][0]*TS+8,lc[k][1]*TS+8,0); if(p) p->var=irnd(100); }
}
static void split_city(int x,int y,int w,int h,int depth){
  if((w<24 && h<24) || depth>6 || (w<34&&h<34&&irnd(3)==0)){ city_block(x,y,w,h); return; }
  int sw=3+irnd(2);
  if(w>=h){ int cut=x+w/3+irnd(w/3); if(nstreets<96){ Rect r={cut,y,sw,h}; streets[nstreets++]=r; }
    for(int j=y;j<y+h;j++) for(int i=cut;i<cut+sw;i++) set_floor(i,j,F_ASPHALT);
    split_city(x,y,cut-x,h,depth+1); split_city(cut+sw,y,x+w-cut-sw,h,depth+1); }
  else { int cut=y+h/3+irnd(h/3); if(nstreets<96){ Rect r={x,cut,w,sw}; streets[nstreets++]=r; }
    for(int j=cut;j<cut+sw;j++) for(int i=x;i<x+w;i++) set_floor(i,j,F_ASPHALT);
    split_city(x,y,w,cut-y,depth+1); split_city(x,cut+sw,w,y+h-cut-sw,depth+1); }
}
static void gen_streets(void){
  map_fill_walls(W_BRICK,F_ASPHALT);
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) set_floor(x,y,F_ASPHALT);
  nstreets=nblocks=0; split_city(2,2,MW-4,MH-4,0);
  map_border(W_BRICK);
}
static void carve_rect(int x,int y,int w,int h,int fs){ for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) set_floor(i,j,fs); }
static void corridor(int ax,int ay,int bx,int by,int wdt,int fs){
  int x=ax, y=ay;
  while(x!=bx){ for(int k=0;k<wdt;k++) if(inb(x,y+k)&&tile[y+k][x]==T_WALL) set_floor(x,y+k,fs); x+=bx>x?1:-1; }
  while(y!=by){ for(int k=0;k<wdt;k++) if(inb(x+k,y)&&tile[y][x+k]==T_WALL) set_floor(x+k,y,fs); y+=by>y?1:-1; }
}
static void bsp_rooms(int x,int y,int w,int h,int depth,int*cx,int*cy){
  if(depth>=5 || (w<16&&h<16)){
    int rw=5+irnd(w>11?w-10:1), rh=5+irnd(h>11?h-10:1); if(rw>w-2) rw=w-2; if(rh>h-2) rh=h-2; if(rw<3) rw=3; if(rh<3) rh=3;
    int rx=x+1+irnd(w-rw-1>0?w-rw-1:1), ry=y+1+irnd(h-rh-1>0?h-rh-1:1);
    int fs=indoor_floors[irnd(4)]; carve_rect(rx,ry,rw,rh,fs);
    float ppx=(rx+irnd(rw))*TS+8.f, ppy=(ry+irnd(rh))*TS+8.f; int r=irnd(6);
    if(r==0) add_prop(PP_SOFA,ppx,ppy,irnd(2)); else if(r==1) add_prop(PP_FIREBARREL,ppx,ppy,0); else if(r<4) add_prop(PP_CRATE,ppx,ppy,0); else add_prop(PP_BARREL,ppx,ppy,0);
    *cx=rx+rw/2; *cy=ry+rh/2; return; }
  int ax,ay,bx,by;
  if(w>=h){ int s=w*(35+irnd(30))/100; bsp_rooms(x,y,s,h,depth+1,&ax,&ay); bsp_rooms(x+s,y,w-s,h,depth+1,&bx,&by); }
  else { int s=h*(35+irnd(30))/100; bsp_rooms(x,y,w,s,depth+1,&ax,&ay); bsp_rooms(x,y+s,w,h-s,depth+1,&bx,&by); }
  corridor(ax,ay,bx,by,2,F_CONCRETE);
  if(irnd(2)){ *cx=ax; *cy=ay; } else { *cx=bx; *cy=by; }
}
static void gen_tenement(void){
  map_fill_walls(irnd(2)?W_CONCRETE:W_BRICK,F_CONCRETE);
  int cx,cy; bsp_rooms(1,1,MW-2,MH-2,0,&cx,&cy);
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) if(tile[y][x]==T_WALL && !is_wall(x,y+1) && irnd(100)<6) wst[y][x]=irnd(2)?W_WINDOW:W_WINDOWD;
  map_border(W_CONCRETE);
}
static void gen_warehouse(void){
  map_fill_walls(W_METAL,F_CONCRETE);
  int n=5+irnd(3), px=-1, py=-1;
  for(int k=0;k<n;k++){ int w=14+irnd(13), h=12+irnd(9); if(w>MW-4) w=MW-4; if(h>MH-4) h=MH-4;
    int x=2+irnd(MW-w-3), y=2+irnd(MH-h-3); carve_rect(x,y,w,h,F_CONCRETE);
    for(int j=y+3;j<y+h-3;j+=6) for(int i=x+3;i<x+w-3;i+=6){ int r=irnd(10);
      if(r<3){ set_wall(i,j,W_CONCRETE); }
      else if(r<6){ int cw=1+irnd(2), ch=1+irnd(2); for(int b=0;b<ch;b++) for(int a=0;a<cw;a++) set_wall(i+a,j+b,W_CRATE); }
      else if(r<8) add_prop(PP_CRATE,i*TS+8.f,j*TS+8.f,0); else add_prop(irnd(3)?PP_BARREL:PP_FIREBARREL,i*TS+8.f,j*TS+8.f,0); }
    int cx=x+w/2, cy=y+h/2; if(px>=0) corridor(px,py,cx,cy,3,F_CONCRETE); px=cx; py=cy; }
  map_border(W_METAL);
}
static void river(int tt,int wdt){
  float x=(float)(irnd(2)?1:MW-2), y=(float)(2+irnd(MH-4)); float a=x<2?0:PI; if(irnd(2)){ x=(float)(2+irnd(MW-4)); y=(float)(irnd(2)?1:MH-2); a=y<2?PI/2:-PI/2; }
  for(int s=0;s<MW*2;s++){ a+=frange(-0.35f,0.35f);
    for(int j=-wdt;j<=wdt;j++) for(int i=-wdt;i<=wdt;i++) if(i*i+j*j<=wdt*wdt){ int tx=(int)x+i, ty=(int)y+j;
      if(inb(tx,ty)){ if(tile[ty][tx]==T_WALL) fst[ty][tx]=fst[ty][tx]; tile[ty][tx]=(u8)tt; } }
    for(int j=-wdt-1;j<=wdt+1;j++) for(int i=-wdt-1;i<=wdt+1;i++){ int tx=(int)x+i, ty=(int)y+j; if(inb(tx,ty)&&tile[ty][tx]==T_WALL) tile[ty][tx]=T_FLOOR; }
    x+=cosf(a); y+=sinf(a); if(x<1||y<1||x>=MW-1||y>=MH-1) break; }
}
static void cave_ca(float p,int iters){
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) tile[y][x]=(!inb(x,y)||frnd()<p)?T_WALL:T_FLOOR;
  static u8 tmp[MAXMH][MAXMW];
  for(int it=0;it<iters;it++){
    for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ int c=0; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) c+=is_wall(x+i,y+j);
      tmp[y][x]=(!inb(x,y)||c>=5||(it<2&&c<=1))?T_WALL:T_FLOOR; }
    for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) tile[y][x]=tmp[y][x]; }
}
static void gen_sewer(void){
  map_fill_walls(W_SEWER,F_SEWER); cave_ca(0.46f,5);
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ wst[y][x]=W_SEWER; fst[y][x]=F_SEWER; }
  int nr=2+irnd(2); for(int k=0;k<nr;k++) river(g.hell>0.55f&&irnd(2)?T_LAVA:T_SLUDGE,1+irnd(2));
  for(int k=0;k<4;k++){ int w=8+irnd(8), h=6+irnd(6), x=2+irnd(MW-w-3), y=2+irnd(MH-h-3);
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++){ if(i==x||j==y||i==x+w-1||j==y+h-1){ if(irnd(100)<60) set_wall(i,j,W_BRICK);} else set_floor(i,j,F_CONCRETE); } }
  for(int k=0;k<14;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(!is_wall(x,y)) add_prop(irnd(3)?PP_BARREL:PP_FIREBARREL,x*TS+8.f,y*TS+8.f,0); }
  if(g.hell>0.3f) for(int k=0;k<8;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(!is_wall(x,y)) add_prop(PP_CANDLES,x*TS+8.f,y*TS+8.f,0); }
  map_border(W_SEWER);
}
static void gen_hell(void){
  map_fill_walls(W_OBSIDIAN,F_ASH); cave_ca(0.40f,4);
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ wst[y][x]=fbm(x*0.09f,y*0.09f,lvseed+21)>0.55f?W_FLESH:W_OBSIDIAN; float n=fbm(x*0.08f,y*0.08f,lvseed+22); fst[y][x]=n>0.58f?F_FLESH:(n<0.32f?F_OBSIDIAN:F_ASH); }
  int nr=6+irnd(5);
  for(int k=0;k<nr;k++){ int w=7+irnd(10), h=6+irnd(8), x=2+irnd(MW-w-3), y=2+irnd(MH-h-3); int fs=irnd(2)?F_FLESH:F_CONCRETE;
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++){ if(i==x||j==y||i==x+w-1||j==y+h-1){ if(irnd(100)<55) set_wall(i,j,irnd(2)?W_BRICK:W_BONE); else set_floor(i,j,fs);} else set_floor(i,j,fs); } }
  int nl=2+irnd(2); for(int k=0;k<nl;k++) river(T_LAVA,irnd(3)?1:2);
  for(int k=0;k<22;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(is_wall(x,y)) continue; int r=irnd(10);
    add_prop(r<3?PP_PILLAR:(r<5?PP_CAGE:(r<7?PP_TOTEM:(r<9?PP_CANDLES:PP_FIREBARREL))),x*TS+8.f,y*TS+8.f,0); }
  map_border(W_OBSIDIAN);
}


/* ===================== ACT II: the holler ===================== */
static Rect rails[128]; static int nrails;
static void house(int x,int y,int w,int h,int ws,int winws,int winprob,const int*fl,int nf){
  int fs=fl[irnd(nf)];
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++){ if(i==x||j==y||i==x+w-1||j==y+h-1) set_wall(i,j,ws); else set_floor(i,j,fs); }
  for(int i=x+1;i<x+w-1;i++) if(irnd(100)<winprob) wst[y+h-1][i]=(u8)winws;
  room_split(x+1,y+1,x+w-2,y+h-2,ws,0);
  int nd=2+irnd(2);
  for(int k=0;k<nd;k++){ int side=irnd(4);
    if(side<2){ int i=x+1+irnd(w-3); int j=side==0?y:y+h-1; set_floor(i,j,fs); set_floor(i+1,j,fs); }
    else { int j=y+1+irnd(h-3); int i=side==2?x:x+w-1; set_floor(i,j,fs); set_floor(i,j+1,fs); } }
}
static void rect_rand(int w,int h,int*x,int*y){ *x=2+irnd(MW-w-4>1?MW-w-4:1); *y=2+irnd(MH-h-4>1?MH-h-4:1); }
static void tree_cluster(int cx,int cy,int n){ for(int k=0;k<n;k++){ int x=cx+irnd(5)-2, y=cy+irnd(5)-2; if(inb(x,y) && tile[y][x]==T_FLOOR) set_wall(x,y,W_TREE); } }
static void road(int fs,int wdt){
  int x=irnd(2)?1:MW-2, y=3+irnd(MH-6); int dx=x<2?1:-1, dy=0; if(irnd(2)){ x=3+irnd(MW-6); y=irnd(2)?1:MH-2; dx=0; dy=y<2?1:-1; }
  for(int st=0;st<MW*3;st++){ for(int j=0;j<wdt;j++) for(int i=0;i<wdt;i++) set_floor(x+i,y+j,fs);
    x+=dx; y+=dy; if(x<1||y<1||x>=MW-1||y>=MH-1) break;
    if(irnd(28)==0){ if(dx){ dx=0; dy=irnd(2)?1:-1; } else { dy=0; dx=irnd(2)?1:-1; } } }
}
static void corn_field(int x,int y,int w,int h){
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++){ set_floor(i,j,F_CROP); if(j>y&&j<y+h-1&&i>x&&i<x+w-1 && (j-y)%3!=0 && irnd(100)>10) set_wall(i,j,W_CORN); }
}
static const int farm_floors[3]={F_BARN,F_WOOD,F_CARPET};
static void gen_farm(void){
  map_fill_walls(W_TREE,F_GRASS);
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) set_floor(x,y,vnoise(x*0.1f,y*0.1f,lvseed+5)>0.62f?F_MUD:F_GRASS);
  for(int k=0;k<2+irnd(2);k++) road(F_ROAD,2+irnd(2));
  int nf=3+irnd(3); for(int k=0;k<nf;k++){ int w=10+irnd(14), h=8+irnd(10), x,y; rect_rand(w,h,&x,&y); corn_field(x,y,w,h); }
  int nh=1+irnd(2); for(int k=0;k<nh;k++){ int w=9+irnd(6), h=7+irnd(4), x,y; rect_rand(w,h,&x,&y); house(x,y,w,h,W_PLANK,W_PLANK,0,farm_floors,3);
    for(int i=x+1;i<x+w-1;i+=3) if(irnd(3)==0) add_slight(i*TS+8.f,(y+h)*TS+6.f,44,0.55f,0.42f,0.2f,irnd(10)==0); }
  { int w=12+irnd(6), h=9+irnd(4), x,y; rect_rand(w,h,&x,&y);
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++){ if(i==x||j==y||i==x+w-1||j==y+h-1) set_wall(i,j,W_PLANK); else set_floor(i,j,F_BARN); }
    for(int k=0;k<3;k++) set_floor(x+w/2-1+k,y+h-1,F_BARN); for(int k=0;k<3;k++) set_floor(x,y+h/2-1+k,F_BARN);
    for(int k=0;k<5;k++) add_prop(PP_HAYBALE,(x+2+irnd(w-4))*TS+8.f,(y+2+irnd(h-4))*TS+8.f,0); }
  for(int k=0;k<1+irnd(3);k++){ int w=6, h=3, x,y; rect_rand(w,h,&x,&y); for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) set_wall(i,j,W_TRAILER); }
  for(int k=0;k<6+irnd(6);k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4), len=6+irnd(10), hor=irnd(2); for(int l=0;l<len;l++){ int a=hor?x+l:x, b=hor?y:y+l; if(inb(a,b)&&tile[b][a]==T_FLOOR&&fst[b][a]!=F_ROAD&&irnd(8)) set_wall(a,b,W_FENCE); } }
  for(int k=0;k<MW*MH/120;k++) tree_cluster(2+irnd(MW-4),2+irnd(MH-4),2+irnd(5));
  for(int k=0;k<MW*MH/220;k++){ float px=(2+irnd(MW-4))*TS+8.f, py=(2+irnd(MH-4))*TS+8.f; int r=irnd(12);
    add_prop(r<3?PP_HAYBALE:(r<4?PP_TRACTOR:(r<6?PP_STUMP:(r<8?PP_BARREL:(r<9?PP_WRECK:(r<10?PP_CAR:(g.hell>0.3f?PP_TOXBARREL:PP_CRATE)))))),px,py,irnd(2)); }
  map_border(W_TREE);
}
static void gen_woods(void){
  map_fill_walls(W_TREE,F_GRASS); cave_ca(0.42f,4);
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ wst[y][x]=W_TREE; fst[y][x]=vnoise(x*0.12f,y*0.12f,lvseed+6)>0.6f?F_MUD:F_GRASS; }
  for(int k=0;k<4;k++){ int cx=4+irnd(MW-8), cy=4+irnd(MH-8), r=3+irnd(4); for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) if(i*i+j*j<=r*r) set_floor(cx+i,cy+j,F_GRASS); }
  for(int k=0;k<2+irnd(2);k++){ int w=7+irnd(4), h=6+irnd(3), x,y; rect_rand(w,h,&x,&y); house(x,y,w,h,W_PLANK,W_PLANK,0,farm_floors,3); add_slight((x+w/2)*TS+8.f,(y+h)*TS+8.f,50,0.6f,0.45f,0.2f,1); }
  river(T_SLUDGE,1); road(F_ROAD,2);
  for(int k=0;k<MW*MH/200;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]!=T_FLOOR) continue; int r=irnd(8); add_prop(r<3?PP_STUMP:(r<5?PP_BARREL:(r<6?PP_WRECK:(r<7?PP_FIREBARREL:(g.hell>0.3f?PP_TOXBARREL:PP_CRATE)))),x*TS+8.f,y*TS+8.f,irnd(2)); }
  map_border(W_TREE);
}
static void gen_swamp(void){
  map_fill_walls(W_TREE,F_MUD); cave_ca(0.36f,3);
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ wst[y][x]=W_TREE; fst[y][x]=vnoise(x*0.1f,y*0.1f,lvseed+7)>0.5f?F_MUD:F_GRASS;
    if(tile[y][x]==T_FLOOR && inb(x,y) && vnoise(x*0.09f,y*0.09f,lvseed+8)>0.66f) tile[y][x]=T_SLUDGE; }
  for(int k=0;k<3+irnd(2);k++){ int w=6+irnd(3), h=5+irnd(2), x,y; rect_rand(w,h,&x,&y); house(x,y,w,h,W_PLANK,W_PLANK,0,farm_floors,3); }
  for(int k=0;k<MW*MH/160;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]!=T_FLOOR) continue; int r=irnd(6); add_prop(r<2?PP_STUMP:(r<4?PP_TOXBARREL:(r<5?PP_FIREBARREL:PP_BARREL)),x*TS+8.f,y*TS+8.f,0); }
  map_border(W_TREE);
}
static void gen_camp(void){
  map_fill_walls(W_FENCE,F_MUD);
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) set_floor(x,y,vnoise(x*0.08f,y*0.08f,lvseed+9)>0.55f?F_MUD:F_GRASS);
  for(int k=0;k<2;k++) road(F_ROAD,3);
  for(int k=0;k<10+irnd(6);k++){ int x=3+irnd(MW-6), y=3+irnd(MH-6), a=3+irnd(7), b=2+irnd(5);
    for(int l=0;l<a;l++) if(inb(x+l,y)) set_wall(x+l,y,W_SANDBAG); for(int l=0;l<b;l++) if(inb(x,y+l)) set_wall(x,y+l,W_SANDBAG); }
  for(int k=0;k<4+irnd(4);k++){ int w=6+irnd(2), h=3, x,y; rect_rand(w,h,&x,&y); for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) set_wall(i,j,W_TRAILER); }
  { int w=12+irnd(4), h=8+irnd(3), x,y; static const int cf[1]={F_CONCRETE}; rect_rand(w,h,&x,&y); house(x,y,w,h,W_METAL,W_METAL,0,cf,1); }
  for(int k=0;k<MW*MH/120;k++) tree_cluster(2+irnd(MW-4),2+irnd(MH-4),1+irnd(3));
  for(int k=0;k<MW*MH/150;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]!=T_FLOOR) continue; int r=irnd(10);
    Prop*p=add_prop(r<2?PP_MILTRUCK:(r<5?PP_CRATE:(r<7?PP_TOXBARREL:(r<8?PP_LAMP:(r<9?PP_BARREL:PP_FIREBARREL)))),x*TS+8.f,y*TS+8.f,irnd(2)); if(p&&p->type==PP_LAMP) p->var=50+irnd(50); }
  map_border(W_FENCE);
}

/* ===================== ACT III: the deep ===================== */
static const int sov_floors[2]={F_SOVLINO,F_PARQUET};
static void gen_blocks(void){
  map_fill_walls(W_SOVFENCE,F_SLAB);
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) set_floor(x,y,F_SLAB);
  int nb=4+irnd(4);
  for(int k=0;k<nb;k++){ int hor=irnd(3)>0; int w=hor?16+irnd(12):7+irnd(3), h=hor?7+irnd(3):14+irnd(10), x,y; rect_rand(w,h,&x,&y); house(x,y,w,h,W_PANEL,W_PANELWIN,70,sov_floors,2);
    for(int i=x+1;i<x+w-1;i++) if(wst[y+h-1][i]==W_PANELWIN && hashf(i,y+h-1,lvseed+72)>0.55f && irnd(2)) add_slight(i*TS+8.f,(y+h)*TS+6.f,44,0.6f,0.48f,0.24f,irnd(12)==0); }
  for(int k=0;k<1+irnd(2);k++){ int n=4+irnd(5), x,y; rect_rand(n*3+1,4,&x,&y);
    for(int u=0;u<n;u++){ int gx=x+u*3; for(int j=y;j<y+4;j++) for(int i=gx;i<gx+4;i++) if(i==gx||i==gx+3||j==y||j==y+3) set_wall(i,j,W_METAL); else set_floor(i,j,F_CONCRETE);
      if(irnd(3)) { set_floor(gx+1,y+3,F_CONCRETE); set_floor(gx+2,y+3,F_CONCRETE); } } }
  for(int k=0;k<6+irnd(6);k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4), len=5+irnd(10), hor=irnd(2); for(int l=0;l<len;l++){ int a=hor?x+l:x, b=hor?y:y+l; if(inb(a,b)&&tile[b][a]==T_FLOOR&&irnd(9)) set_wall(a,b,W_SOVFENCE); } }
  for(int k=0;k<MW*MH/200;k++) tree_cluster(2+irnd(MW-4),2+irnd(MH-4),1+irnd(3));
  for(int k=0;k<MW*MH/110;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]!=T_FLOOR) continue; int r=irnd(12);
    Prop*p=add_prop(r<3?PP_LADA:(r<4?PP_KIOSK:(r<6?PP_BENCH:(r<8?PP_LAMP:(r<9?PP_DUMPSTER:(r<10?PP_FIREBARREL:(r<11?PP_WRECK:PP_BARREL)))))),x*TS+8.f,y*TS+8.f,irnd(2)); if(p&&p->type==PP_LAMP) p->var=irnd(100); }
  map_border(W_SOVFENCE);
}
static void gen_factory(void){
  map_fill_walls(W_PIPE,F_SLAB);
  int n=5+irnd(3), px=-1, py=-1;
  for(int k=0;k<n;k++){ int w=14+irnd(13), h=12+irnd(9); if(w>MW-4) w=MW-4; if(h>MH-4) h=MH-4;
    int x=2+irnd(MW-w-3), y=2+irnd(MH-h-3); carve_rect(x,y,w,h,irnd(2)?F_SLAB:F_CONCRETE);
    for(int j=y+3;j<y+h-3;j+=5) for(int i=x+3;i<x+w-3;i+=6){ int r=irnd(10);
      if(r<3) set_wall(i,j,W_CONCRETE); else if(r<5){ for(int b=0;b<2;b++) for(int a=0;a<3;a++) set_wall(i+a,j+b,W_METAL); }
      else if(r<7) add_prop(PP_CRATE,i*TS+8.f,j*TS+8.f,0); else if(r<8){ Prop*p=add_prop(PP_LAMP,i*TS+8.f,j*TS+8.f,0); if(p) p->var=40+irnd(60); } else add_prop(irnd(2)?PP_BARREL:PP_FIREBARREL,i*TS+8.f,j*TS+8.f,0); }
    int cx=x+w/2, cy=y+h/2; if(px>=0) corridor(px,py,cx,cy,3,F_CONCRETE); px=cx; py=cy; }
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) if(tile[y][x]==T_WALL && irnd(4)==0) wst[y][x]=W_CONCRETE;
  map_border(W_PIPE);
}
static void mine_corridor(int x,int y,int dir,int len,int wdt){
  int dx=dir==0?1:(dir==1?-1:0), dy=dir==2?1:(dir==3?-1:0);
  int x0=x,y0=y;
  for(int l=0;l<len;l++){ for(int k=0;k<wdt;k++){ int a=x+(dx?0:k), b=y+(dy?0:k); if(inb(a,b)){ tile[b][a]=T_FLOOR; fst[b][a]=F_MINE; } } x+=dx; y+=dy; if(!inb(x,y)) break; }
  if(wdt>=2 && nrails<128){ Rect r={x0<x?x0:x, y0<y?y0:y, abs(x-x0)+(dx?0:wdt), abs(y-y0)+(dy?0:wdt)}; rails[nrails++]=r; }
}
static void gen_mine(void){
  map_fill_walls(W_ROCK,F_MINE); nrails=0;
  int cx=MW/2, cy=MH/2;
  static int px[64], py[64]; int np=0; px[np]=cx; py[np++]=cy;
  for(int k=0;k<34;k++){ int b=irnd(np); int x=px[b], y=py[b]; int dir=irnd(4); int len=6+irnd(16), w=irnd(4)?2:3;
    mine_corridor(x,y,dir,len,w); int dx=dir==0?1:(dir==1?-1:0), dy=dir==2?1:(dir==3?-1:0); int ex=clampi(x+dx*len,2,MW-3), ey=clampi(y+dy*len,2,MH-3);
    if(np<64){ px[np]=ex; py[np]=ey; np++; }
    if(irnd(4)==0){ int w2=5+irnd(6), h2=4+irnd(5); carve_rect(ex-w2/2,ey-h2/2,w2,h2,F_MINE); for(int i=0;i<2;i++) add_prop(PP_SUPPORT,(ex-w2/2+1+irnd(w2-2))*TS+8.f,(ey-h2/2+1+irnd(h2-2))*TS+8.f,0); if(irnd(2)) add_prop(PP_TNT,(ex-w2/2+1+irnd(w2-2))*TS+8.f,(ey-h2/2+1+irnd(h2-2))*TS+8.f,0); } }
  if(g.level>=5){ for(int k=0;k<3;k++){ int x=4+irnd(MW-8), y=4+irnd(MH-8), r=3+irnd(3); for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) if(i*i+j*j<=r*r+irnd(3)) set_floor(x+i,y+j,F_ROCK); } }
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) if(tile[y][x]==T_WALL && !is_wall(x,y+1) && (x%6)==0) wst[y][x]=W_TIMBER;
  for(int k=0;k<nrails;k++){ Rect*r=&rails[k]; int hor=r->w>r->h; for(int i=2;i<(hor?r->w:r->h)-2;i+=7+irnd(6)){ float x=hor?(r->x+i)*TS+8.f:(r->x)*TS+16.f, y=hor?(r->y)*TS+16.f:(r->y+i)*TS+8.f;
      int t=irnd(5); if(t==4 && irnd(2)) add_prop(PP_TNT,x,y,0); else if(t==0) add_prop(PP_MINECART,x,y,hor); else if(t<3){ Prop*p=add_prop(PP_LAMP,hor?x:x+(irnd(2)?-9:9),hor?y+(irnd(2)?-9:9):y,0); if(p) p->var=30+irnd(70); } else if(t==3) add_prop(PP_CRATE,x,y,0); } }
  for(int k=0;k<10;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]==T_FLOOR) add_prop(irnd(3)?PP_BARREL:PP_FIREBARREL,x*TS+8.f,y*TS+8.f,0); }
  map_border(W_ROCK);
}
static void gen_caves(void){
  map_fill_walls(W_ROCK,F_ROCK); cave_ca(0.45f,5);
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ wst[y][x]=W_ROCK; fst[y][x]=vnoise(x*0.09f,y*0.09f,lvseed+10)>0.5f?F_FUNGUS:F_ROCK; }
  river(T_SLUDGE,1+irnd(2)); river(T_LAVA,1);
  for(int y=1;y<MH-1;y++) for(int x=1;x<MW-1;x++) if(tile[y][x]==T_WALL && !is_wall(x,y+1) && vnoise(x*0.2f,y*0.2f,lvseed+11)>0.68f){ wst[y][x]=W_CRYSTAL; if(irnd(3)==0) add_slight(x*TS+8.f,(y+1)*TS+6.f,46,0.15f,0.5f,0.6f,0); }
  for(int k=0;k<MW*MH/90;k++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]!=T_FLOOR) continue; add_prop(irnd(2)?PP_FUNGUS:PP_CRYSTAL,x*TS+8.f,y*TS+8.f,0); }
  map_border(W_ROCK);
}
static void gen_deepcity(void){
  map_fill_walls(W_ROCK,F_DEEPSTONE);
  for(int y=3;y<MH-3;y++) for(int x=3;x<MW-3;x++) set_floor(x,y,F_DEEPSTONE);
  int cell=13+irnd(4);
  for(int gy=4;gy+cell<MH-3;gy+=cell) for(int gx=4;gx+cell<MW-3;gx+=cell){ int r=irnd(10); int bw=cell-3-irnd(3), bh=cell-3-irnd(3); int x=gx+1, y=gy+1;
    if(r<5){ static const int df[1]={F_DEEPTILE}; house(x,y,bw,bh,W_DEEPSTONE,W_DEEPSTONE,0,df,1); }
    else if(r<7){ int cx=x+bw/2, cy=y+bh/2, rr=bw/2-1; for(int j=-rr-1;j<=rr+1;j++) for(int i=-rr-1;i<=rr+1;i++){ float d=sqrtf((float)(i*i+j*j)); if(d<=rr+0.5f&&d>rr-0.6f && abs(i)>1 && abs(j)>1) set_wall(cx+i,cy+j,W_DEEPSTONE); else if(d<=rr-0.6f) set_floor(cx+i,cy+j,F_DEEPTILE); }
      tile[cy][cx]=T_LAVA; add_slight(cx*TS+8.f,cy*TS+8.f,70,0.1f,0.5f,0.55f,0); }
    else if(r<9){ carve_rect(x,y,bw,bh,F_DEEPTILE); for(int k=0;k<3;k++) add_prop(irnd(2)?PP_CRYSTAL:PP_PILLAR,(x+1+irnd(bw-2))*TS+8.f,(y+1+irnd(bh-2))*TS+8.f,0); }
    else { for(int j=y;j<y+bh;j++) for(int i=x;i<x+bw;i++) if(irnd(3)==0) set_wall(i,j,W_CRYSTAL); } }
  for(int k=0;k<1+irnd(2);k++){ int hor=irnd(2); int c=hor?6+irnd(MH-12):6+irnd(MW-12);
    for(int l=4;l<(hor?MW-4:MH-4);l++){ int x=hor?l:c, y=hor?c:l; if(tile[y][x]==T_WALL) continue; if(l%11<9) tile[y][x]=T_LAVA; } }
  for(int k=0;k<MW*MH/120;k++){ int x=4+irnd(MW-8), y=4+irnd(MH-8); if(tile[y][x]==T_FLOOR) add_prop(irnd(3)?PP_FUNGUS:PP_CRYSTAL,x*TS+8.f,y*TS+8.f,0); }
  map_border(W_ROCK);
}

/* ---------- connectivity ---------- */
static int comp[MAXMH][MAXMW];
static int qbuf[MAXMW*MAXMH];
static int flood_comp(int sx,int sy,int id){
  int qh=0,qt=0,n=0; qbuf[qt++]=sy*MAXMW+sx; comp[sy][sx]=id;
  while(qh<qt){ int c=qbuf[qh++], x=c%MAXMW, y=c/MAXMW; n++;
    static const int d4[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    for(int k=0;k<4;k++){ int nx=x+d4[k][0], ny=y+d4[k][1]; if(nx<0||ny<0||nx>=MW||ny>=MH) continue; if(tile[ny][nx]==T_WALL||comp[ny][nx]) continue; comp[ny][nx]=id; qbuf[qt++]=ny*MAXMW+nx; } }
  return n;
}
static void keep_largest(void){
  memset(comp,0,sizeof comp); int best=0,bestn=0,id=0;
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) if(tile[y][x]!=T_WALL && !comp[y][x]){ int n=flood_comp(x,y,++id); if(n>bestn){bestn=n;best=id;} }
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) if(tile[y][x]!=T_WALL && comp[y][x]!=best){ tile[y][x]=T_WALL; if(wst[y][x]==W_FENCE) wst[y][x]=W_BRICK; }
}
static void bfs_dist(int sx,int sy){
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) distmap[y][x]=-1;
  int qh=0,qt=0; qbuf[qt++]=sy*MAXMW+sx; distmap[sy][sx]=0;
  while(qh<qt){ int c=qbuf[qh++], x=c%MAXMW, y=c/MAXMW;
    static const int d4[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    for(int k=0;k<4;k++){ int nx=x+d4[k][0], ny=y+d4[k][1]; if(is_wall(nx,ny)||distmap[ny][nx]>=0) continue; distmap[ny][nx]=distmap[y][x]+1; qbuf[qt++]=ny*MAXMW+nx; } }
}

/* ---------- textures ---------- */
static u32 floor_px(int st,int x,int y,u32 s){
  float n=hashf(x,y,s), m=vnoise(x*0.07f,y*0.07f,s+5);
  switch(st){
    case F_ASPHALT:{ int v=28+(int)(m*14)+(int)(n*9); float cr=fabsf(vnoise(x*0.05f,y*0.05f,s+9)-0.5f); if(cr<0.012f) return RGB(14,14,16); return RGB(v,v,v+4); }
    case F_SIDEWALK:{ int v=60+(int)(m*16)+(int)(n*8); if((x&15)==0||(y&15)==0) v-=22; return RGB(v,v-2,v-5); }
    case F_LINO:{ int ch=((x>>3)+(y>>3))&1; int v=ch?80:44; v+=(int)(n*8)-(int)(m*22); return ch?RGB(v,v-4,v-18):RGB(v,v-2,v-6); }
    case F_WOOD:{ int pl=y/5; float pv=hashf(pl,(x+pl*7)/40,s+3); int v=46+(int)(pv*22); if(y%5==0) v-=18; if(((x+pl*13)%40)==0) v-=14; v+=(int)(n*6); return rgbc(v+14,(int)(v*0.66f),(int)(v*0.4f)); }
    case F_DIRT:{ int v=42+(int)(m*18)+(int)(n*14); return RGB(v,v-7,v-18); }
    case F_CARPET:{ int v=36+(int)(m*25)+(int)(n*8); int pat=((x/4+y/4)%3==0); return RGB(v+20+pat*6,v/3,v/3+4); }
    case F_CONCRETE:{ int v=54+(int)(m*18)+(int)(n*9); if(((x/32)+(y/32))&1) v-=3; return RGB(v,v,v+2); }
    case F_SEWER:{ int v=28+(int)(m*14)+(int)(n*10); if((y%8==0)||((x+(y/8)*4)%16==0)) v-=10; return rgbc(v-4,v+4,v-2); }
    case F_FLESH:{ float vein=fabsf(vnoise(x*0.09f,y*0.09f,s+11)-0.5f); int v=(int)(m*40)+(int)(n*16); if(vein<0.03f) return RGB(55,8,28); if(vein<0.06f) return RGB(130,40,52); return RGB(90+v,20+v/3,26+v/3); }
    case F_ASH:{ int v=24+(int)(m*16)+(int)(n*10); if(n>0.997f) return RGB(255,120,30); return RGB(v+4,v,v-2); }
    case F_OBSIDIAN:{ int v=14+(int)(m*16)+(int)(n*6); float cr=fabsf(vnoise(x*0.09f,y*0.09f,s+41)-0.5f), cr2=fabsf(vnoise(x*0.05f+7,y*0.05f,s+43)-0.5f); if(cr<0.018f||cr2<0.012f) return RGB(150+(int)(m*100),30+(int)(n*20),6); return RGB(v+3,v-3,v+1); }
    case F_BONE:{ int v=118+(int)(m*40)+(int)(n*20); return RGB(v,v-10,v-30); }
    case F_GRASS:{ int v=(int)(m*22)+(int)(n*14); if(n>0.92f) return RGB(20,40+v,18); return RGB(22+v/2,38+v,22+v/3); }
    case F_ROAD:{ int v=46+(int)(m*18)+(int)(n*12); float tr=fabsf(vnoise(x*0.02f,y*0.02f,s+50)-0.5f); if(tr<0.02f) v-=14; return RGB(v,v-8,v-20); }
    case F_CROP:{ int v=34+(int)(m*12)+(int)(n*10); if((y%6)<2) v-=12; if(n>0.95f) return RGB(70,90,30); return RGB(v+6,v-2,v-12); }
    case F_BARN:{ int pl=x/7; float pv=hashf(pl,y/48,s+7); int v=40+(int)(pv*20)+(int)(n*6); if(x%7==0) v-=14; return RGB(v+8,v,v-6); }
    case F_TOXIC:{ float vein=fabsf(vnoise(x*0.07f,y*0.07f,s+60)-0.5f); int v=(int)(m*30)+(int)(n*16); if(vein<0.025f) return RGB(150,230,60); return RGB(50+v/2,80+v,24+v/3); }
    case F_MUD:{ int v=26+(int)(m*16)+(int)(n*8); float pd=vnoise(x*0.05f,y*0.05f,s+61); if(pd>0.72f) return RGB(18,22,26+(int)(n*20)); return RGB(v+8,v+2,v-4); }
    case F_SLAB:{ int v=58+(int)(m*14)+(int)(n*8); if((x%32)<1||(y%32)<1) v-=20; float cr=fabsf(vnoise(x*0.06f,y*0.06f,s+62)-0.5f); if(cr<0.012f) v-=22; if(vnoise(x*0.03f,y*0.03f,s+63)>0.78f) v-=16; return RGB(v,v,v+3); }
    case F_PARQUET:{ int bx=x/8, by=y/8; int hor=(bx+by)&1; int v=50+(int)(hashf(bx,by,s+64)*18)+(int)(n*6); if(hor?(y%8==0):(x%8==0)) v-=16; return RGB(v+22,(int)(v*0.7f),(int)(v*0.42f)); }
    case F_SOVLINO:{ int v=44+(int)(m*14)+(int)(n*6); int pat=((x/6)+(y/6))%4==0; return RGB(v+12+pat*6,v+2,v-10); }
    case F_ROCK:{ int v=34+(int)(m*20)+(int)(n*12); return RGB(v+4,v,v-4); }
    case F_MINE:{ int v=26+(int)(m*16)+(int)(n*14); if(n>0.985f) return RGB(90,80,60); return RGB(v+6,v+2,v-2); }
    case F_FUNGUS:{ float f=vnoise(x*0.08f,y*0.08f,s+65); int v=18+(int)(m*12)+(int)(n*8); if(f>0.68f) return RGB(40+(int)(n*30),70+(int)(f*60),90+(int)(f*60)); if(f<0.25f) return RGB(60+(int)(n*20),30,70); return RGB(v,v,v+6); }
    case F_DEEPSTONE:{ int cx=x/12, cy=(y+((x/12)&1)*6)/12; int v=40+(int)(hashf(cx,cy,s+66)*16)+(int)(n*6); if(x%12==0||(y+((x/12)&1)*6)%12==0) return RGB(18,24,30); return RGB(v-6,v+2,v+10); }
    case F_DEEPTILE:{ int v=48+(int)(m*14)+(int)(n*6); int gx=x%24, gy=y%24; if(gx==0||gy==0) v-=22; if((gx==12&&gy>6&&gy<18)||(gy==12&&gx>6&&gx<18)) return RGB(30,120,130); return RGB(v-8,v,v+8); }
  }
  return 0;
}
static u32 wall_front(int ws,int x,int row,int y,u32 s){
  float n=hashf(x,y,s);
  switch(ws){
    case W_BRICK: case W_WINDOW: case W_WINDOWD:{
      if(ws!=W_BRICK){ int lx=x&15; if(lx>=3&&lx<=12&&row>=1&&row<=6){ if(lx==3||lx==12||row==1||row==6||lx==7) return RGB(30,24,20);
          if(ws==W_WINDOW){ int v=(int)(n*30); return RGB(200+v/2,150+v,60+v/2); } return (n>0.7f)?RGB(60,70,80):RGB(12,14,18); } }
      int br=row/3, off=(br&1)*4; if(row%3==2||((x+off)&7)==7) return RGB(38,32,30);
      float bv=hashf((x+off)>>3,br+(y>>4)*7,s+1); int v=(int)(bv*40)+(int)(n*10); return RGB(88+v,34+v/3,26+v/4); }
    case W_CONCRETE:{ int v=72+(int)(n*14)+(int)(vnoise(x*0.2f,y*0.2f,s)*16); if(row==4) v-=14; return RGB(v,v,v+3); }
    case W_METAL:{ int v=50+(((x&3)<2)?16:0)+(int)(n*8); float rust=vnoise(x*0.15f,y*0.2f,s+3); if(rust>0.65f) return RGB(v+30,v-5,v-20); return RGB(v,v+2,v+6); }
    case W_FENCE:{ if(((x+row)&3)==0||((x-row)&3)==0) return RGB(110,110,115); return RGB(14,14,16); }
    case W_CRATE:{ int v=70+(int)(n*14); if(row==0||row==WH-1||(x&15)==0||(x&15)==15||((x+row)&15)==0) v-=30; return RGB(v+20,(int)(v*0.7f),(int)(v*0.4f)); }
    case W_SEWER:{ int br=row/3, off=(br&1)*5; int v=40+(int)(n*14); if(row%3==2||((x+off)%10)==9) v-=16; float sl=vnoise(x*0.3f,y*0.1f,s+4); if(sl>0.7f && row>4) return RGB(40,90,30); return RGB(v-4,v+6,v); }
    case W_FLESH:{ float vein=fabsf(vnoise(x*0.18f,(y+row)*0.18f,s+12)-0.5f); int v=(int)(n*30); if(hashf(x>>3,y>>4,s+40)>0.93f && (x&7)>=2&&(x&7)<=5&&row>=3&&row<=6){ int ex=(x&7); return (ex==3||ex==4)&&row>=4&&row<=5?RGB(20,0,0):RGB(230,220,200);} if(vein<0.04f) return RGB(70,10,30); return RGB(140+v,40+v/2,50+v/2); }
    case W_OBSIDIAN:{ float cr=fabsf(vnoise(x*0.12f,(y+row)*0.2f,s+13)-0.5f); int v=12+(int)(n*10); if(cr<0.025f) return RGB(255,90+(int)(n*60),20); return RGB(v+4,v,v+4); }
    case W_BONE:{ int v=150+(int)(n*40); int sk=((x%8)>=2&&(x%8)<=5&&row>=2&&row<=5); if(sk && ((x%8==2||x%8==5)&&(row==3))) return RGB(20,10,10); return RGB(v,v-12,v-36); }
    case W_PLANK:{ int pl=x/4; float pv=hashf(pl,y>>4,s+70); int v=50+(int)(pv*26)+(int)(n*8); if(x%4==0) v-=20; return (y>>4)%3==0?RGB(v+50,v/2,v/2-4):RGB(v+14,v+4,v-6); }
    case W_CORN:{ int st=(x%3==0); int v=40+(int)(n*30); return st?RGB(v+40,v+30,10):RGB(20,30+(int)(n*20),10); }
    case W_TREE:{ int tr=((x&15)>=6&&(x&15)<=9); int v=30+(int)(n*16); if(tr) return RGB(v+14,v,v-8); return RGB(10,14+(int)(n*10),10); }
    case W_HAY:{ int v=120+(int)(n*40); if(row%4==3) v-=40; return RGB(v,v-20,v/3); }
    case W_SANDBAG:{ int br=row/3, off=(br&1)*4; int v=110+(int)(n*20); if(row%3==2||((x+off)&7)==7) v-=40; return RGB(v,v-12,v-40); }
    case W_PANEL: case W_PANELWIN:{ int v=96+(int)(n*14)+(int)(vnoise(x*0.1f,y*0.1f,s+71)*12); if((x&15)==0) v-=26;
      if(ws==W_PANELWIN){ int lx=x&15; if(lx>=4&&lx<=11&&row>=1&&row<=6){ if(lx==4||lx==11||row==1||row==6||lx==8) return RGB(50,50,54); int lit=hashf(x>>4,y>>4,s+72)>0.55f;
          return lit?RGB(210+(int)(n*30),170+(int)(n*30),90):RGB(16,20,26); } }
      if(vnoise(x*0.2f,y*0.3f,s+73)>0.8f) v-=24; return RGB(v,v,v+4); }
    case W_SOVFENCE:{ int v=100+(int)(n*16); int lx=x&15; int d1=abs(lx-8)+abs(row-4); if(d1==3||d1==4) v-=24; if(lx==0) v-=30; return RGB(v,v,v+2); }
    case W_ROCK: case W_TIMBER:{ int v=40+(int)(n*22)+(int)(vnoise(x*0.25f,(y+row)*0.25f,s+74)*20); if(ws==W_TIMBER && ((x&31)<4)) return RGB(80+(int)(n*20),55,30); return RGB(v+4,v,v-4); }
    case W_DEEPSTONE:{ int bx=x/10; int v=50+(int)(hashf(bx,y>>4,s+75)*16)+(int)(n*6); if(x%10==0||row==0) v-=26; if(hashf(bx,y>>4,s+76)>0.85f && row>=3&&row<=5&&(x%10)>2&&(x%10)<8) return RGB(60,230,220); return RGB(v-10,v,v+12); }
    case W_CRYSTAL:{ float c=fabsf(vnoise(x*0.3f,(y+row)*0.3f,s+77)-0.5f); if(c<0.12f) return RGB(90+(int)(n*60),220,255); return RGB(30,40+(int)(n*20),60); }
    case W_PIPE:{ int v=56+(int)(n*12); if(row>=1&&row<=3) return RGB(110+(int)(n*20),70,40); if(row>=5&&row<=6) return RGB(70,80,90); return RGB(v,v,v+4); }
    case W_TRAILER:{ int v=150+(int)(n*20); if(row==4||row==5) return RGB(120,40,30); if((x&7)==0) v-=30; return RGB(v,v,v-6); }
  }
  return RGB(80,80,80);
}
static u32 wall_top(int ws,int x,int y,u32 s){
  float n=hashf(x,y,s), m=vnoise(x*0.1f,y*0.1f,s+2);
  switch(ws){
    case W_BRICK: case W_WINDOW: case W_WINDOWD: { int v=50+(int)(m*18)+(int)(n*8); return RGB(v+18,v-6,v-10); }
    case W_CONCRETE:{ int v=86+(int)(m*16)+(int)(n*8); return RGB(v,v,v+2); }
    case W_METAL:{ int v=62+(int)(n*10)+(((y&7)==0)?-12:0); return RGB(v,v+2,v+6); }
    case W_FENCE:{ return RGB(70,70,74); }
    case W_CRATE:{ int v=88+(int)(n*14); if((x&15)==0||(y&15)==0||((x+y)&15)==0) v-=30; return RGB(v+20,(int)(v*0.72f),(int)(v*0.42f)); }
    case W_SEWER:{ int v=46+(int)(m*14)+(int)(n*8); return RGB(v-4,v+6,v); }
    case W_FLESH:{ int v=(int)(m*40)+(int)(n*14); float vein=fabsf(vnoise(x*0.15f,y*0.15f,s+14)-0.5f); if(vein<0.04f) return RGB(80,14,36); return RGB(150+v,50+v/2,60+v/2); }
    case W_OBSIDIAN:{ int v=20+(int)(m*14)+(int)(n*6); float cr=fabsf(vnoise(x*0.1f,y*0.1f,s+15)-0.5f); if(cr<0.02f) return RGB(200,60,10); return RGB(v+6,v,v+6); }
    case W_BONE:{ int v=170+(int)(m*30)+(int)(n*20); return RGB(v,v-12,v-36); }
    case W_PLANK:{ int v=56+(int)(m*16)+(int)(n*8); if((y&7)==0) v-=14; return RGB(v+30,v/2+6,v/2); }
    case W_CORN:{ float l=vnoise(x*0.4f,y*0.4f,s+80); int v=(int)(l*60); return l>0.55f?RGB(70+v/2,90+v/2,20):RGB(30,50+v/2,14); }
    case W_TREE:{ float l=vnoise(x*0.25f,y*0.25f,s+81); int v=(int)(l*40)+(int)(n*12); return RGB(14+v/3,32+v,16+v/3); }
    case W_HAY:{ int v=130+(int)(m*30)+(int)(n*20); return RGB(v,v-20,v/3); }
    case W_SANDBAG:{ int v=120+(int)(m*20)+(int)(n*14); if((x&7)==0||(y&5)==0) v-=30; return RGB(v,v-14,v-44); }
    case W_PANEL: case W_PANELWIN:{ int v=80+(int)(m*12)+(int)(n*8); if((x&31)==0||(y&31)==0) v-=16; return RGB(v,v,v+4); }
    case W_SOVFENCE:{ int v=110+(int)(n*10); return RGB(v,v,v+2); }
    case W_ROCK: case W_TIMBER:{ int v=26+(int)(m*22)+(int)(n*10); return RGB(v+4,v+2,v); }
    case W_DEEPSTONE:{ int v=40+(int)(m*14)+(int)(n*6); if((x%10)==0) v-=14; return RGB(v-8,v,v+10); }
    case W_CRYSTAL:{ float c=vnoise(x*0.3f,y*0.3f,s+82); return c>0.6f?RGB(120,230,255):RGB(30,50,70); }
    case W_PIPE:{ int v=60+(int)(n*10); if((y&7)<3) return RGB(100,70,50); return RGB(v,v,v+4); }
    case W_TRAILER:{ int v=170+(int)(n*14); if((x&7)==0) v-=20; return RGB(v,v,v-4); }
  }
  return RGB(90,90,90);
}
static int is_front_px(int x,int y){ int tx=x/TS, ty=y/TS; if(x<0||y<0) return 0; return (y%TS)>=TS-WH && is_wall(tx,ty) && !is_wall(tx,ty+1) && ty<MH-1; }

/* ---------- decals ---------- */
static u32 blood_col(int bt){
  switch(bt){ case B_RED: return RGB(100+irnd(60),irnd(10),5+irnd(12));
    case B_DARK: return RGB(60+irnd(30),8+irnd(10),6+irnd(8));
    case B_GREEN: return RGB(60+irnd(40),110+irnd(50),10+irnd(20));
    case B_BLACK: return RGB(10+irnd(10),6+irnd(8),20+irnd(14));
    case B_ORANGE: return RGB(170+irnd(60),50+irnd(40),5+irnd(10));
    case B_BONE: return irnd(3)?RGB(150+irnd(40),140+irnd(30),120+irnd(30)):RGB(110,10,10); }
  return RGB(120,0,0);
}
static void decal_blood(float x,float y,float r,int bt,int amount){
  for(int k=0;k<amount;k++){ float a=frnd()*TAU, d=r*sqrtf(frnd()); float bx=x+cosf(a)*d, by=y+sinf(a)*d; float br=0.6f+frnd()*fmaxf(1.0f,r*0.32f);
    blend_circle(&floorS,bx,by,br,blood_col(bt),110+irnd(120)); }
}
static void decal_scorch(float x,float y,float r){
  for(int j=(int)-r;j<=(int)r;j++) for(int i=(int)-r;i<=(int)r;i++){ float d=sqrtf((float)(i*i+j*j))/r; if(d>1) continue; float k=(1-d)*0.75f*(0.6f+0.4f*frnd());
    pblend(&floorS,(int)x+i,(int)y+j,RGB(8,6,6),(int)(k*256)); }
}
static void wall_splat(float x,float y,int bt,float r,int amount){
  for(int k=0;k<amount;k++){ float a=frnd()*TAU, d=r*sqrtf(frnd()); int px=(int)(x+cosf(a)*d), py=(int)(y+sinf(a)*d*0.7f);
    if(px<0||py<0||px>=wallS.w||py>=wallS.h) continue; u32*p=&wallS.px[py*wallS.w+px]; if(!(*p>>24)) continue;
    u32 c=blood_col(bt); pblend(&wallS,px,py,c,150+irnd(100));
    if(irnd(4)==0) for(int dy=1;dy<2+irnd(5);dy++){ if(py+dy>=wallS.h || !(wallS.px[(py+dy)*wallS.w+px]>>24)) break; pblend(&wallS,px,py+dy,c,140); } }
}
static void wall_hole(float x,float y){
  int px=(int)x, py=(int)y; if(px<1||py<1||px>=wallS.w-1||py>=wallS.h-1) return;
  if(wallS.px[py*wallS.w+px]>>24){ pblend(&wallS,px,py,0x080808,220); pblend(&wallS,px+1,py,0x080808,80); pblend(&wallS,px,py+1,0x080808,80); }
}

/* ---------- floor decor ---------- */
static void decor_pentagram(float cx,float cy,float r){
  u32 c=RGB(120,10,10); ring(&floorS,cx,cy,r,1.0f,c,200,0);
  for(int k=0;k<5;k++){ float a0=-PI/2+k*TAU/5, a1=-PI/2+((k+2)%5)*TAU/5; bline(&floorS,cx+cosf(a0)*r,cy+sinf(a0)*r,cx+cosf(a1)*r,cy+sinf(a1)*r,c,200); }
}
static void decor_trash(float x,float y){
  int r=irnd(8);
  if(r==0) ellipse_rot(&floorS,x,y,5,4,frnd()*PI,RGB(18,18,20),220);
  else if(r==1){ ellipse_rot(&floorS,x,y,4,3,frnd()*PI,RGB(140,135,120),180); }
  else if(r==2){ ring(&floorS,x,y,4,1.5f,RGB(15,15,15),230,0); }
  else if(r==3){ ellipse_rot(&floorS,x,y,10+frnd()*8,5+frnd()*4,frnd()*PI,RGB(16,20,30),150); ellipse_rot(&floorS,x-2,y-1,4,1,0.2f,RGB(60,70,90),90); }
  else if(r==4){ line(&floorS,x,y,x+3,y+1,RGB(160,160,170)); pset(&floorS,(int)x+4,(int)y+1,RGB(200,40,40)); }
  else if(r==5){ ellipse_rot(&floorS,x,y,9,5,frnd()*PI,RGB(110,100,70),200); ellipse_rot(&floorS,x+1,y,3,2,0,RGB(90,50,30),150); }
  else if(r==6){ for(int k=0;k<6;k++) pset(&floorS,(int)(x+frange(-5,5)),(int)(y+frange(-5,5)),RGB(170,150,60)); }
  else { blend_circle(&floorS,x,y,3+frnd()*5,RGB(10,10,10),120); }
}
/* one wall tile into wallS: its top and, if open to the south, its front face; lights only on the first bake */
static void bake_wall_tile(int tx,int ty,u32 s,int lights){ if(tile[ty][tx]!=T_WALL) return; int ws=wst[ty][tx];
  { int open=0; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(!is_wall(tx+i,ty+j)) open=1;
    if(!open){ for(int py=0;py<TS;py++){ int y=ty*TS-WH+py; if(y<0) continue; for(int px=0;px<TS;px++){ int x=tx*TS+px; wallS.px[y*wallS.w+x]=0xFF000000u|RGB(5,4,6); } } return; } }
  int nN=is_wall(tx,ty-1), nS=is_wall(tx,ty+1), nE=is_wall(tx+1,ty), nWw=is_wall(tx-1,ty);
  for(int py=0;py<TS;py++){ int y=ty*TS-WH+py; if(y<0) continue;
    for(int px=0;px<TS;px++){ int x=tx*TS+px; u32 c=wall_top(ws==W_WINDOW||ws==W_WINDOWD?W_BRICK:ws,x,y,s);
      if((!nN&&py==0)||(!nWw&&px==0)||(!nE&&px==TS-1)||(!nS&&py==TS-1)) c=RGB(12,10,12);
      else if((!nN&&py==1)) c=mulc(c,1.25f);
      wallS.px[y*wallS.w+x]=0xFF000000u|c; } }
  if(!nS && ty<MH-1) for(int row=0;row<WH;row++){ int y=ty*TS+TS-WH+row; for(int px=0;px<TS;px++){ int x=tx*TS+px; u32 c=wall_front(ws,x,row,y,s);
      float sh=0.75f+0.25f*(1.0f-(float)row/WH); if(row==WH-1) sh*=0.6f; c=mulc(c,sh);
      wallS.px[y*wallS.w+x]=0xFF000000u|c; } }
  if(lights && ws==W_WINDOW && !nS) add_slight(tx*TS+8.f,ty*TS+TS+6.f,46,0.55f,0.42f,0.2f,irnd(12)==0);
  if(lights && ws==W_OBSIDIAN && !nS && irnd(10)==0) add_slight(tx*TS+8.f,ty*TS+TS+4.f,40,0.6f,0.15f,0.03f,0);
  if(lights && ws==W_DEEPSTONE && !nS && irnd(14)==0) add_slight(tx*TS+8.f,ty*TS+TS+4.f,36,0.1f,0.45f,0.45f,0);
}
/* a wall tile burnt or blown away: becomes floor, wallS around it is redrawn (decals on those walls are lost) */
static void unwall_tile(int tx,int ty){ if(!inb(tx,ty)||tile[ty][tx]!=T_WALL) return; tile[ty][tx]=T_FLOOR;
  for(int y=ty*TS-WH;y<ty*TS+TS;y++){ if(y<0) continue; for(int x=tx*TS;x<tx*TS+TS;x++) wallS.px[y*wallS.w+x]=0; }
  for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(inb(tx+i,ty+j)) bake_wall_tile(tx+i,ty+j,lvseed,0);
  decal_scorch(tx*TS+8.f,ty*TS+8.f,9); }
static void bake(void){
  u32 s=lvseed;
  floorS.w=MW*TS; floorS.h=MH*TS; wallS.w=MW*TS; wallS.h=MH*TS;
  for(int ty=0;ty<MH;ty++) for(int tx=0;tx<MW;tx++){
    int st=fst[ty][tx]; int cor=corrupt[ty][tx];
    int nW=is_wall(tx,ty-1), nS=is_wall(tx,ty+1), nE=is_wall(tx+1,ty), nWw=is_wall(tx-1,ty);
    int cNW=is_wall(tx-1,ty-1), cNE=is_wall(tx+1,ty-1), cSW=is_wall(tx-1,ty+1), cSE=is_wall(tx+1,ty+1);
    for(int py=0;py<TS;py++) for(int px=0;px<TS;px++){ int x=tx*TS+px, y=ty*TS+py; u32 c;
      if(tile[ty][tx]==T_WALL){ c=RGB(10,10,10); }
      else { c=floor_px(st,x,y,s);
        if(cor){ float k=vnoise(x*0.06f,y*0.06f,s+70); int cs=g.act==1?F_TOXIC:(g.hell>0.6f?F_FLESH:F_ASH); if(k>0.35f) c=mixc(c,floor_px(cs,x,y,s),clampf((k-0.35f)*3,0,1)); }
        float d=99; if(nW) d=fminf(d,(float)py); if(nS) d=fminf(d,(float)(TS-1-py)); if(nE) d=fminf(d,(float)(TS-1-px)); if(nWw) d=fminf(d,(float)px);
        if(cNW) d=fminf(d,sqrtf((float)(px*px+py*py))); if(cNE) d=fminf(d,sqrtf((float)((TS-1-px)*(TS-1-px)+py*py)));
        if(cSW) d=fminf(d,sqrtf((float)(px*px+(TS-1-py)*(TS-1-py)))); if(cSE) d=fminf(d,sqrtf((float)((TS-1-px)*(TS-1-px)+(TS-1-py)*(TS-1-py))));
        if(nW && py<12) d=fminf(d,(float)py*0.5f);
        float f=0.45f+0.55f*clampf(d/7.0f,0,1); c=mulc(c,f); }
      floorS.px[y*floorS.w+x]=c; } }
  /* street markings */
  for(int k=0;k<nstreets;k++){ Rect*r=&streets[k]; int hor=r->w>r->h;
    if(hor){ int y=(r->y*TS)+(r->h*TS)/2; for(int x=r->x*TS;x<(r->x+r->w)*TS;x++) if((x%18)<10) for(int j=0;j<2;j++) if(hashf(x,y+j,s+99)>0.25f) pblend(&floorS,x,y+j,RGB(150,125,40),150); }
    else { int x=(r->x*TS)+(r->w*TS)/2; for(int y=r->y*TS;y<(r->y+r->h)*TS;y++) if((y%18)<10) for(int j=0;j<2;j++) if(hashf(x+j,y,s+99)>0.25f) pblend(&floorS,x+j,y,RGB(150,125,40),150); } }
  /* rails in the mines */
  for(int k=0;k<nrails;k++){ Rect*r=&rails[k]; int hor=r->w>r->h;
    if(hor){ int y0=r->y*TS+TS-4, y1=r->y*TS+TS+3; for(int x=r->x*TS;x<(r->x+r->w)*TS;x++){ if(x%7<2) for(int y=y0-2;y<=y1+2;y++) pset(&floorS,x,y,RGB(52,38,24)); pset(&floorS,x,y0,RGB(110,100,90)); pset(&floorS,x,y1,RGB(110,100,90)); } }
    else { int x0=r->x*TS+TS-4, x1=r->x*TS+TS+3; for(int y=r->y*TS;y<(r->y+r->h)*TS;y++){ if(y%7<2) for(int x=x0-2;x<=x1+2;x++) pset(&floorS,x,y,RGB(52,38,24)); pset(&floorS,x0,y,RGB(110,100,90)); pset(&floorS,x1,y,RGB(110,100,90)); } } }
  /* decor */
  int area=MW*MH; int urban = g.act==0 || g.gen==GEN_BLOCKS || g.gen==GEN_FACTORY; int deep = g.gen==GEN_MINE||g.gen==GEN_CAVES||g.gen==GEN_DEEPCITY;
  for(int k=0;k<area/9;k++){ int tx=1+irnd(MW-2), ty=1+irnd(MH-2); if(tile[ty][tx]!=T_FLOOR) continue; float x=tx*TS+frnd()*TS, y=ty*TS+frnd()*TS;
    if(urban) decor_trash(x,y);
    else if(deep){ int r=irnd(6); if(r<2) fill_circle(&floorS,x,y,1+frnd()*2,RGB(60,56,52)); else if(r==2) draw_gib(&floorS,GIB_BONE,x,y,frnd()*TAU,0,B_BONE,0.8f); else if(r==3&&g.gen!=GEN_MINE) blend_circle(&floorS,x,y,2+frnd()*3,RGB(40,160,170),70); }
    else { int r=irnd(7); if(r<3){ for(int i=0;i<4;i++) line(&floorS,x+i,y,x+i+frange(-1,1),y-2-irnd(3),RGB(30,60+irnd(30),24)); } else if(r==3) fill_circle(&floorS,x,y,1+frnd()*2,RGB(80,76,70));
      else if(r==4){ ring(&floorS,x,y,4,1.5f,RGB(15,15,15),230,0); } else if(r==5&&g.hell>0.3f) blend_circle(&floorS,x,y,3+frnd()*6,RGB(110,200,40),110); else pset(&floorS,(int)x,(int)y,RGB(150,150,160)); } }
  for(int k=0;k<area/(g.hell>0.5f?20:60);k++){ int tx=1+irnd(MW-2), ty=1+irnd(MH-2); if(tile[ty][tx]!=T_FLOOR) continue; decal_blood(tx*TS+8.f,ty*TS+8.f,4+frnd()*10,g.hell>0.5f?B_RED:B_DARK,6+irnd(20)); }
  if(urban) for(int k=0;k<area/400;k++){ int tx=2+irnd(MW-4), ty=2+irnd(MH-4); if(tile[ty][tx]!=T_FLOOR) continue; float x=tx*TS+8.f,y=ty*TS+8.f;
    ring(&floorS,x,y,6,1.0f,RGB(40,40,44),240,0); fill_circle(&floorS,x,y,5,RGB(34,34,38)); for(int j=-3;j<=3;j+=2) line(&floorS,x-4,y+j,x+4,y+j,RGB(22,22,24)); }
  int ncorp=(int)(area/700*(0.3f+g.hell*3));
  for(int k=0;k<ncorp;k++){ int tx=2+irnd(MW-4), ty=2+irnd(MH-4); if(tile[ty][tx]!=T_FLOOR) continue; float x=tx*TS+8.f,y=ty*TS+8.f;
    int ct = g.act==0?irnd(g.hell>0.6f?9:4):(g.act==1?20+irnd(g.hell>0.6f?7:6):(deep?40+irnd(2):35+irnd(3)));
    decal_blood(x,y,10,B_DARK,30); draw_corpse(&floorS,ct,x,y,frnd()*TAU,0,0,irnd(3)==0,rnd(),0.55f,0); }
  if(g.act==0 && g.hell>0.25f) for(int k=0;k<(int)(area/500*g.hell*2);k++){ int tx=3+irnd(MW-6), ty=3+irnd(MH-6); if(tile[ty][tx]!=T_FLOOR) continue; decor_pentagram(tx*TS+8.f,ty*TS+8.f,10+frnd()*10); }
  if((g.act==0&&g.hell>0.3f)||g.gen==GEN_DEEPCITY) for(int k=0;k<area/30;k++){ int tx=1+irnd(MW-2), ty=1+irnd(MH-2); if(tile[ty][tx]!=T_FLOOR) continue;
    float x=tx*TS+frnd()*TS, y=ty*TS+frnd()*TS; if(irnd(2)) draw_gib(&floorS,GIB_BONE,x,y,frnd()*TAU,0,B_BONE,1); else draw_gib(&floorS,GIB_SKULL,x,y,frnd()*TAU,0,B_BONE,1); }
  /* walls */
  for(int i=0;i<wallS.w*wallS.h;i++) wallS.px[i]=0;
  for(int ty=0;ty<MH;ty++) for(int tx=0;tx<MW;tx++) bake_wall_tile(tx,ty,s,1);
  /* graffiti and neon */
  const char **gl=g.hell>0.45f?graffiti_late:graffiti_early; int gn=g.hell>0.45f?15:19;
  if(g.act==1){ gl=graffiti_rural; gn=14; } if(g.act==2){ gl=graffiti_soviet; gn=14; }
  int ngraf = (g.gen==GEN_CAVES||g.gen==GEN_DEEPCITY||g.gen==GEN_WOODS||g.gen==GEN_SWAMP)?0:area/70;
  for(int k=0;k<ngraf;k++){ int tx=1+irnd(MW-4), ty=1+irnd(MH-3); if(!(is_wall(tx,ty)&&!is_wall(tx,ty+1))) continue;
    const char*w=gl[irnd(gn)]; int len=(int)strlen(w)*5; int ok=1; for(int i=0;i<len;i+=4) if(!is_front_px(tx*TS+2+i,ty*TS+TS-WH+1)) ok=0; if(!ok) continue;
    static const u32 spray[]={0xE02020,0xF0F0F0,0x20C0F0,0xF0D020,0xC020C0,0x30E040,0xFF6010};
    u32 col=(g.act==0&&g.hell>0.45f)?(irnd(3)?0xA00808:0xE0E0D0):spray[irnd(7)]; if(g.act==1&&irnd(2)) col=0xE0E0D0; if(g.act==1&&g.hell>0.4f&&irnd(2)) col=0xC0FF40;
    int bx=tx*TS+2, by=ty*TS+TS-WH+1;
    for(int ci=0;w[ci];ci++){ int ch=(unsigned char)w[ci]-32; if(ch<0||ch>94) continue;
      for(int gy=0;gy<fsm.h&&gy<7;gy++) for(int gx=0;gx<fsm.w;gx++) if(fsm.bm[ch][gy][gx]){ int x=bx+ci*fsm.w+gx, y=by+gy; if(!is_front_px(x,y)) continue;
        pblend(&wallS,x,y,col,200+irnd(56)); if(irnd(9)==0) for(int d=1;d<3;d++) if(is_front_px(x,y+d)) pblend(&wallS,x,y+d,col,150); } } }
  if(g.gen==GEN_STREETS || g.gen==GEN_TENEMENT || g.gen==GEN_BLOCKS) for(int k=0;k<area/260;k++){ int tx=1+irnd(MW-6), ty=1+irnd(MH-3); if(!(is_wall(tx,ty)&&!is_wall(tx,ty+1))) continue;
    const char*w=g.act==2?neon_soviet[irnd(8)]:neon_words[irnd(10)]; int len=(int)strlen(w)*5; int ok=1; for(int i=0;i<len+2;i+=3) if(!is_front_px(tx*TS+1+i,ty*TS+TS-WH+1)) ok=0; if(!ok) continue;
    static const u32 neon[]={0xFF2080,0x20F0FF,0xFF3020,0x80FF40,0xFFD020,0xC040FF}; int ni=irnd(6); u32 col=neon[ni];
    int bx=tx*TS+2, by=ty*TS+TS-WH+1;
    for(int y=by-1;y<by+8;y++) for(int x=bx-1;x<bx+len+1;x++) if(is_front_px(x,y)) pset(&wallS,x,y,RGB(14,10,14));
    for(int ci=0;w[ci];ci++){ int ch=(unsigned char)w[ci]-32; for(int gy=0;gy<fsm.h&&gy<7;gy++) for(int gx=0;gx<fsm.w;gx++) if(fsm.bm[ch][gy][gx]){ int x=bx+ci*fsm.w+gx, y=by+gy; if(is_front_px(x,y)) pset(&wallS,x,y,col); } }
    add_slight(bx+len/2.f,by+14.f,70,CR(col)/255.f*1.0f,CG(col)/255.f*1.0f,CB(col)/255.f*1.0f,irnd(4)==0?2:0);
  }
}

/* ---------- top level ---------- */
static int pick_enemy_type(int L){
  float w[NE], tot=0; if(L<1) L=1; if(L>9) L=9;
  for(int i=0;i<NE;i++){ w[i]=0; if(ed[i].act!=g.act || L<ed[i].lmin || L>ed[i].lmax) continue;
    float z=(L-ed[i].peak)/ed[i].spread; w[i]=ed[i].rar*expf(-z*z); tot+=w[i]; }
  if(tot<=0){ for(int i=0;i<NE;i++) if(ed[i].act==g.act) return i; return 0; }
  float r=frnd()*tot; for(int i=0;i<NE;i++){ r-=w[i]; if(r<=0&&w[i]>0) return i; }
  for(int i=NE-1;i>=0;i--) if(w[i]>0) return i; return 0;
}
static int rand_floor(int *tx,int *ty,int mindist){
  for(int tries=0;tries<4000;tries++){ int x=1+irnd(MW-2), y=1+irnd(MH-2); if(tile[y][x]!=T_FLOOR) continue; if(distmap[y][x]<mindist) continue;
    if(g.boss_level && x*TS>=g.ax0-16&&x*TS<=g.ax1+16&&y*TS>=g.ay0-16&&y*TS<=g.ay1+16) continue;
    *tx=x; *ty=y; return 1; }
  return 0;
}
static void level_generate(void){
  int L=g.level; float h=clampf((L-1)/8.0f,0,1); g.hell=h;
  lvseed=rnd(); nprops=0; nsls=0; nstreets=0; nrails=0; memset(props,0,sizeof props); memset(corrupt,0,sizeof corrupt); memset(seen,0,sizeof seen);
  int gens[5], ng=0;
  if(g.act==0){
    if(L<=3){ gens[ng++]=GEN_STREETS; gens[ng++]=GEN_TENEMENT; gens[ng++]=GEN_WAREHOUSE; if(L==1) gens[ng++]=GEN_STREETS; }
    else if(L<=5){ gens[ng++]=GEN_STREETS; gens[ng++]=GEN_TENEMENT; gens[ng++]=GEN_WAREHOUSE; gens[ng++]=GEN_SEWER; }
    else if(L<=7){ gens[ng++]=GEN_SEWER; gens[ng++]=GEN_HELL; gens[ng++]=GEN_STREETS; }
    else { gens[ng++]=GEN_HELL; gens[ng++]=GEN_HELL; gens[ng++]=GEN_SEWER; } }
  else if(g.act==1){
    if(L<=3){ gens[ng++]=GEN_FARM; gens[ng++]=GEN_WOODS; gens[ng++]=GEN_FARM; }
    else if(L<=6){ gens[ng++]=GEN_FARM; gens[ng++]=GEN_SWAMP; gens[ng++]=GEN_WOODS; }
    else { gens[ng++]=GEN_CAMP; gens[ng++]=GEN_CAMP; gens[ng++]=GEN_SWAMP; gens[ng++]=GEN_FARM; } }
  else {
    if(L<=3){ gens[ng++]=GEN_BLOCKS; gens[ng++]=GEN_FACTORY; gens[ng++]=GEN_BLOCKS; }
    else if(L<=5){ gens[ng++]=GEN_MINE; }
    else if(L==6){ gens[ng++]=GEN_CAVES; }
    else { gens[ng++]=GEN_DEEPCITY; } }
  int gen=gens[irnd(ng)]; if(gen==g.gen && ng>1 && irnd(3)) gen=gens[irnd(ng)]; g.gen=gen;
  int base=60+L*3; MW=clampi(base+irnd(16),56,MAXMW-2); MH=clampi(base-6+irnd(14),50,MAXMH-2);
  if(gen==GEN_STREETS||gen==GEN_FARM||gen==GEN_BLOCKS){ MW=clampi(MW+12,56,MAXMW-2); MH=clampi(MH+10,50,MAXMH-2); }
  g.startx=-999; g.starty=-999;
  switch(gen){ case GEN_STREETS: gen_streets(); break; case GEN_TENEMENT: gen_tenement(); break; case GEN_WAREHOUSE: gen_warehouse(); break; case GEN_SEWER: gen_sewer(); break;
    case GEN_FARM: gen_farm(); break; case GEN_WOODS: gen_woods(); break; case GEN_SWAMP: gen_swamp(); break; case GEN_CAMP: gen_camp(); break;
    case GEN_BLOCKS: gen_blocks(); break; case GEN_FACTORY: gen_factory(); break; case GEN_MINE: gen_mine(); break; case GEN_CAVES: gen_caves(); break; case GEN_DEEPCITY: gen_deepcity(); break;
    default: gen_hell(); }
  keep_largest();
  /* corruption: hell bleeds into the ghetto (act I) / toxic runoff spreads through the holler (act II) */
  if(h>0 && g.act<2){ float ch = g.act==0?h:h*0.85f; for(int y=0;y<MH;y++) for(int x=0;x<MW;x++){ float n=fbm(x*0.07f,y*0.07f,lvseed+3); if(n < ch*1.05f-0.08f){ corrupt[y][x]=1;
        if(g.act==0){ if(tile[y][x]==T_WALL){ int w=wst[y][x]; if(w!=W_FENCE && w!=W_CRATE) wst[y][x]= h>0.7f?(irnd(3)?W_OBSIDIAN:W_FLESH):(irnd(2)?W_FLESH:w); }
          else if(tile[y][x]==T_FLOOR && h>0.5f && irnd(100)<3) tile[y][x]=T_LAVA; }
        else { if((tile[y][x]==T_FLOOR||tile[y][x]==T_SLUDGE) && h>0.3f && n<ch*0.6f && irnd(100)<30) tile[y][x]=T_LAVA; } } } }
  /* start */
  int sx=0,sy=0; for(int tries=0;tries<5000;tries++){ int x=2+irnd(MW-4), y=2+irnd(MH-4); if(tile[y][x]!=T_FLOOR) continue;
    int open=0; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) open+=tile[y+j][x+i]==T_FLOOR; if(open<9) continue; sx=x; sy=y; break; }
  bfs_dist(sx,sy);
  int ex=sx,ey=sy,best=-1; for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) if(distmap[y][x]>best && tile[y][x]==T_FLOOR){ best=distmap[y][x]; ex=x; ey=y; }
  g.boss_level = (L%3==0);
  if(g.boss_level){
    int aw=24, ah=17; int ax=clampi(ex-aw/2,1,MW-aw-1), ay=clampi(ey-ah/2,1,MH-ah-1);
    static const int afl[3][3]={{F_CONCRETE,F_FLESH,F_OBSIDIAN},{F_ROAD,F_TOXIC,F_SLAB},{F_SLAB,F_ROCK,F_DEEPTILE}};
    static const int awl[3][3]={{W_CONCRETE,W_FLESH,W_OBSIDIAN},{W_PLANK,W_TREE,W_SANDBAG},{W_PANEL,W_ROCK,W_DEEPSTONE}};
    static const int apl[3][3]={{W_CONCRETE,W_BONE,W_OBSIDIAN},{W_HAY,W_TREE,W_SANDBAG},{W_CONCRETE,W_TIMBER,W_CRYSTAL}};
    int sl=clampi(L/3-1,0,2); int afs=afl[g.act][sl];
    for(int j=ay;j<ay+ah;j++) for(int i=ax;i<ax+aw;i++){ set_floor(i,j,afs); corrupt[j][i]=0; }
    for(int j=ay-1;j<=ay+ah;j++) for(int i=ax-1;i<=ax+aw;i++) if((i==ax-1||j==ay-1||i==ax+aw||j==ay+ah) && inb(i,j) && tile[j][i]==T_WALL) wst[j][i]=(u8)awl[g.act][sl];
    int pil[4][2]={{ax+5,ay+4},{ax+aw-7,ay+4},{ax+5,ay+ah-6},{ax+aw-7,ay+ah-6}};
    for(int k=0;k<4;k++) for(int j=0;j<2;j++) for(int i=0;i<2;i++) set_wall(pil[k][0]+i,pil[k][1]+j,apl[g.act][sl]);
    g.ax0=ax*TS; g.ay0=ay*TS; g.ax1=(ax+aw)*TS; g.ay1=(ay+ah)*TS; ex=ax+aw/2; ey=ay+ah/2;
    keep_largest(); bfs_dist(sx,sy);
    for(int i=0;i<nprops;i++) if(props[i].x>g.ax0-8&&props[i].x<g.ax1+8&&props[i].y>g.ay0-8&&props[i].y<g.ay1+8) props[i].alive=0;
  }
  g.startx=sx*TS+8.f; g.starty=sy*TS+8.f; g.exitx=ex*TS+8.f; g.exity=ey*TS+8.f;
  for(int i=0;i<nprops;i++) if(props[i].alive && dist(props[i].x,props[i].y,g.startx,g.starty)<48) props[i].alive=0;
  /* extra props scattered */
  for(int k=0;k<(g.act==0?MW*MH/120:MW*MH/260);k++){ int tx,ty; if(!rand_floor(&tx,&ty,4)) break; int r=irnd(10);
    int tp = r<4?PP_BARREL:(r<6?PP_CRATE:(r<7?PP_FIREBARREL:(g.gen==GEN_STREETS?(r<9?PP_CAR:PP_DUMPSTER):PP_CRATE)));
    if(g.act==0 && g.hell>0.5f && r>=8) tp=irnd(2)?PP_CAGE:PP_PILLAR;
    if(g.act==1 && r<3 && g.hell>0.25f) tp=PP_TOXBARREL;
    if(g.act==2 && (g.gen==GEN_CAVES||g.gen==GEN_DEEPCITY)) tp=r<5?PP_CRYSTAL:(r<8?PP_FUNGUS:PP_PILLAR);
    add_prop(tp,tx*TS+8.f,ty*TS+8.f,irnd(2)); }
  if(g.gen==GEN_STREETS) for(int k=0;k<nstreets;k++){ Rect*r=&streets[k]; int hor=r->w>r->h; int len=hor?r->w:r->h;
    for(int i=2;i<len-2;i+=4+irnd(6)) if(irnd(100)<45){ float x=hor?(r->x+i)*TS:(r->x+(irnd(2)?0:r->w-1))*TS+8.f, y=hor?(r->y+(irnd(2)?0:r->h-1))*TS+8.f:(r->y+i)*TS;
      if(x>0&&y>0) add_prop(irnd(4)?PP_CAR:PP_WRECK,x,y,hor); } }
  bake();
}
