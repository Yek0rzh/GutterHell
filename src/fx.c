/* GUTTER HELL - particles, gore, projectiles, hazards, explosions */
typedef struct { float x0,y0,x1,y1,t,max,w; u32 col; } Beam;
static Beam beams[48];
static void add_beam(float x0,float y0,float x1,float y1,float life,float w,u32 col){
  for(int i=0;i<48;i++) if(beams[i].t<=0){ Beam b={x0,y0,x1,y1,life,life,w,col}; beams[i]=b; return; } }

static int pt_next=0;
static Part *pnew(int type){
  for(int k=0;k<96;k++){ pt_next=(pt_next+1)%MAXPT; if(!pts[pt_next].alive) break; }
  Part*p=&pts[pt_next]; memset(p,0,sizeof *p); p->alive=1; p->type=(u8)type; return p;
}
static void spawn_blood(float x,float y,float dx,float dy,int n,int bt,float spd){
  float base=atan2f(dy,dx); int any=(dx!=0||dy!=0);
  for(int i=0;i<n;i++){ Part*p=pnew(PT_BLOOD); float a=any?base+frange(-0.6f,0.6f):frnd()*TAU; float s=spd*frange(0.2f,1.2f);
    p->x=x; p->y=y; p->z=frange(3,9); p->vx=cosf(a)*s; p->vy=sinf(a)*s; p->vz=frange(10,110); p->size=frange(0.5f,1.6f); p->col=blood_col(bt); p->bt=(u8)bt; p->life=3; }
}
static void spawn_mist(float x,float y,int n,int bt){
  for(int i=0;i<n;i++){ Part*p=pnew(PT_MIST); float a=frnd()*TAU, s=frange(5,40); p->x=x; p->y=y; p->vx=cosf(a)*s; p->vy=sinf(a)*s; p->size=frange(2,5); p->col=blood_col(bt); p->life=p->max=frange(0.3f,0.8f); }
}
static void spawn_gib(int sub,float x,float y,float dx,float dy,float pw,u32 col,int bt,float sz){
  Part*p=pnew(PT_GIB); float a=atan2f(dy,dx)+frange(-1.0f,1.0f); if(dx==0&&dy==0) a=frnd()*TAU; float s=pw*frange(0.4f,1.3f);
  p->x=x; p->y=y; p->z=frange(4,10); p->vx=cosf(a)*s; p->vy=sinf(a)*s; p->vz=frange(40,170); p->sub=(u8)sub; p->col=col; p->bt=(u8)bt; p->ang=frnd()*TAU; p->va=frange(-15,15); p->life=6; p->size=sz; p->trail=2;
}
static void spawn_gibs(float x,float y,float dx,float dy,int bt,int look,float pw,u32 skin,u32 shirt,u32 pants){
  float l=sqrtf(dx*dx+dy*dy); if(l>0){ dx/=l; dy/=l; }
  int human = look==LK_HUMAN||look==LK_ZOMBIE||look==LK_BRUTE||look==LK_GHOUL||look==LK_CULTIST||look==LK_KINGPIN||look==LK_BUTCHER||look==LK_PREACHER;
  float sz = look==LK_BRUTE?1.4f:(look>=LK_KINGPIN?2.0f:1.0f);
  if(look==LK_SKULL){ for(int i=0;i<6;i++) spawn_gib(GIB_BONE,x,y,dx,dy,pw,0,B_BONE,0.6f); spawn_gib(GIB_SKULL,x,y,dx,dy,pw*0.6f,0,B_BONE,1); return; }
  if(human){ spawn_gib(GIB_HEAD,x,y,dx,dy,pw*0.8f,skin,bt,sz); spawn_gib(GIB_ARM,x,y,dx,dy,pw,shirt,bt,sz); spawn_gib(GIB_ARM,x,y,dx,dy,pw,shirt,bt,sz);
    spawn_gib(GIB_LEG,x,y,dx,dy,pw*0.7f,pants,bt,sz); spawn_gib(GIB_LEG,x,y,dx,dy,pw*0.7f,pants,bt,sz); }
  else { for(int i=0;i<3;i++) spawn_gib(GIB_LEG,x,y,dx,dy,pw*0.8f,mulc(shirt,0.8f),bt,sz*0.8f); if(look==LK_DEMON||look==LK_IMP||look==LK_BAAL) { spawn_gib(GIB_HORN,x,y,dx,dy,pw,0,bt,sz); spawn_gib(GIB_HORN,x,y,dx,dy,pw,0,bt,sz); }
    if(look==LK_EYE) for(int i=0;i<3;i++) spawn_gib(GIB_EYE,x,y,dx,dy,pw,0,bt,2.5f); }
  int nc=(int)(8*sz); for(int i=0;i<nc;i++) spawn_gib(GIB_CHUNK,x,y,dx,dy,pw*1.2f,0,bt,frange(0.7f,1.4f)*sz);
  for(int i=0;i<2;i++) spawn_gib(GIB_GUTS,x,y,dx,dy,pw*0.6f,0,bt,sz);
  spawn_gib(GIB_EYE,x,y,dx,dy,pw,0,bt,1); spawn_gib(GIB_BONE,x,y,dx,dy,pw,0,bt,0.8f); spawn_gib(GIB_BONE,x,y,dx,dy,pw,0,bt,0.8f);
  spawn_blood(x,y,dx,dy,(int)(50*sz),bt,pw*1.4f); spawn_blood(x,y,0,0,(int)(30*sz),bt,pw*0.8f); spawn_mist(x,y,(int)(12*sz),bt);
}
static void spawn_sparks(float x,float y,float dx,float dy,int n,u32 col){
  float base=atan2f(dy,dx); int any=(dx!=0||dy!=0);
  for(int i=0;i<n;i++){ Part*p=pnew(PT_SPARK); float a=any?base+frange(-0.9f,0.9f):frnd()*TAU, s=frange(60,260); p->x=x; p->y=y; p->vx=cosf(a)*s; p->vy=sinf(a)*s; p->col=col; p->life=p->max=frange(0.08f,0.3f); }
}
static void spawn_smoke(float x,float y,int n,u32 col){
  for(int i=0;i<n;i++){ Part*p=pnew(PT_SMOKE); float a=frnd()*TAU, s=frange(3,30); p->x=x+frange(-3,3); p->y=y+frange(-3,3); p->vx=cosf(a)*s; p->vy=sinf(a)*s-8; p->size=frange(2,5); p->col=col; p->life=p->max=frange(0.8f,2.2f); }
}
static void spawn_fire(float x,float y,int n,float spread){
  for(int i=0;i<n;i++){ Part*p=pnew(PT_FIRE); float a=frnd()*TAU, s=frange(2,spread); p->x=x+frange(-2,2); p->y=y+frange(-2,2); p->vx=cosf(a)*s; p->vy=sinf(a)*s-12; p->size=frange(2,4.5f); p->life=p->max=frange(0.25f,0.7f); }
}
static void spawn_embers(float x,float y,int n){
  for(int i=0;i<n;i++){ Part*p=pnew(PT_EMBER); p->x=x+frange(-4,4); p->y=y+frange(-4,4); p->vx=frange(-10,10); p->vy=frange(-30,-5); p->life=p->max=frange(0.6f,1.8f); p->col=irnd(2)?0xFF8020:0xFFD040; }
}
static void spawn_debris(float x,float y,int n,u32 col){
  for(int i=0;i<n;i++){ Part*p=pnew(PT_DEBRIS); float a=frnd()*TAU, s=frange(20,120); p->x=x; p->y=y; p->z=frange(2,8); p->vx=cosf(a)*s; p->vy=sinf(a)*s; p->vz=frange(30,120); p->col=jit(col,15); p->life=3; p->size=frange(0.6f,1.4f); }
}
static void spawn_flash(float x,float y,float r,u32 col,float life){ Part*p=pnew(PT_FLASH); p->x=x; p->y=y; p->size=r; p->col=col; p->life=p->max=life; }
static void spawn_ring(float x,float y,float r,u32 col,float life){ Part*p=pnew(PT_RING); p->x=x; p->y=y; p->size=r; p->col=col; p->life=p->max=life; }
static void spawn_shell(float x,float y,float ang,int big){
  Part*p=pnew(PT_SHELL); float a=ang+PI/2+frange(-0.4f,0.4f), s=frange(40,90); p->x=x; p->y=y; p->z=6; p->vx=cosf(a)*s; p->vy=sinf(a)*s; p->vz=frange(40,80); p->col=big?0xB02010:0xD0A040; p->life=4; p->size=(float)big; p->ang=frnd()*TAU; p->va=frange(-20,20); }
static void add_screen_blood(int n){
  for(int k=0;k<n;k++) for(int i=0;i<48;i++) if(sbl[i].a<=0){ sbl[i].x=frange(20,SW-20); sbl[i].y=frange(10,SH-30); sbl[i].r=frange(4,16); sbl[i].a=frange(0.6f,1.0f); break; }
}
static void stamp_blood_drop(float x,float y,float sz,u32 col,float vx,float vy){
  blend_circle(&floorS,x,y,sz,col,200);
  float l=sqrtf(vx*vx+vy*vy); if(l>40){ float ux=vx/l, uy=vy/l; for(int i=1;i<(int)(l/30)+2;i++) pblend(&floorS,(int)(x+ux*i),(int)(y+uy*i),col,160); }
}
static int shell_sounds=0;
static void part_update(float dt){
  shell_sounds=0;
  for(int i=0;i<MAXPT;i++){ Part*p=&pts[i]; if(!p->alive) continue;
    p->life-=dt;
    switch(p->type){
      case PT_BLOOD: p->vz-=420*dt; p->z+=p->vz*dt; p->x+=p->vx*dt; p->y+=p->vy*dt;
        if(wall_at(p->x,p->y)){ wall_splat(p->x,p->y-p->z,p->bt,2.5f,3); p->alive=0; }
        else if(p->z<=0){ if(tile_at(p->x,p->y)==T_FLOOR||tile_at(p->x,p->y)==T_SLUDGE) stamp_blood_drop(p->x,p->y,p->size,p->col,p->vx,p->vy); p->alive=0; }
        break;
      case PT_GIB: case PT_SHELL: case PT_DEBRIS: {
        p->vz-=420*dt; p->z+=p->vz*dt; float nx=p->x+p->vx*dt, ny=p->y+p->vy*dt;
        if(wall_at(nx,p->y)){ p->vx=-p->vx*0.4f; if(p->type==PT_GIB) wall_splat(nx,p->y-p->z,p->bt,4,10); } else p->x=nx;
        if(wall_at(p->x,ny)){ p->vy=-p->vy*0.4f; if(p->type==PT_GIB) wall_splat(p->x,ny-p->z,p->bt,4,10); } else p->y=ny;
        if(p->z<=0){ p->z=0; if(p->vz<-50){ p->vz=-p->vz*0.35f; if(p->type==PT_GIB) decal_blood(p->x,p->y,3,p->bt,4); if(p->type==PT_SHELL && shell_sounds<2){ shell_sounds++; snd_at(S_SHELL,p->x,p->y,0.25f);} } else p->vz=0;
          float fr=1-6*dt; p->vx*=fr; p->vy*=fr; p->va*=fr; }
        p->ang+=p->va*dt;
        float sp=sqrtf(p->vx*p->vx+p->vy*p->vy);
        if(p->type==PT_GIB && p->sub!=GIB_BONE){ p->trail-=sp*dt; if(p->trail<=0){ p->trail=2.5f; if(tile_at(p->x,p->y)!=T_LAVA) blend_circle(&floorS,p->x,p->y,0.8f+0.6f*frnd(),blood_col(p->bt),150); } }
        if((p->z<=0&&sp<6&&fabsf(p->vz)<1)||p->life<=0){
          if(tile_at(p->x,p->y)==T_FLOOR || tile_at(p->x,p->y)==T_SLUDGE){
            if(p->type==PT_GIB){ if(p->sub==GIB_CHUNK||p->sub==GIB_GUTS) decal_blood(p->x,p->y,2.5f,p->bt,4); draw_gib(&floorS,p->sub,p->x,p->y,p->ang,p->col,p->bt,p->size); }
            else if(p->type==PT_SHELL){ float c=cosf(p->ang), s=sinf(p->ang); pset(&floorS,(int)p->x,(int)p->y,p->col); pset(&floorS,(int)(p->x+c),(int)(p->y+s),mulc(p->col,0.7f)); if(p->size>0) pset(&floorS,(int)(p->x+2*c),(int)(p->y+2*s),mulc(p->col,0.7f)); }
            else pset(&floorS,(int)p->x,(int)p->y,p->col); }
          p->alive=0; }
        break; }
      case PT_SPARK: p->x+=p->vx*dt; p->y+=p->vy*dt; p->vx*=1-3*dt; p->vy*=1-3*dt; if(wall_at(p->x,p->y)) p->life=0; break;
      case PT_SMOKE: p->x+=p->vx*dt; p->y+=p->vy*dt; p->vx*=1-1.5f*dt; p->vy=p->vy*(1-1.5f*dt)-6*dt; p->size+=6*dt; break;
      case PT_FIRE: p->x+=p->vx*dt; p->y+=p->vy*dt; p->size*=1-1.2f*dt; break;
      case PT_EMBER: p->x+=p->vx*dt+sinf(p->life*9+i)*0.3f; p->y+=p->vy*dt; break;
      case PT_MIST: p->x+=p->vx*dt; p->y+=p->vy*dt; p->vx*=1-3*dt; p->vy*=1-3*dt; p->size+=5*dt; break;
      case PT_SOUL: p->x+=p->vx*dt+sinf(p->life*7+i)*0.4f; p->y+=p->vy*dt; break;
      case PT_RAIN: p->x+=p->vx*dt; p->y+=p->vy*dt; break;
      default: break;
    }
    if(p->life<=0) p->alive=0;
  }
}
static void part_draw(Surf*s,float ox,float oy,int pass){
  for(int i=0;i<MAXPT;i++){ Part*p=&pts[i]; if(!p->alive) continue; float x=p->x-ox, y=p->y-oy;
    if(x<-30||y<-30||x>SW+30||y>SH+30) continue; float k=p->max>0?p->life/p->max:1;
    if(pass==0){ switch(p->type){
      case PT_BLOOD: fill_circle(s,x,y-p->z,p->size*0.7f,p->col); break;
      case PT_GIB: draw_gib(s,p->sub,x,y-p->z,p->ang,p->col,p->bt,p->size); break;
      case PT_SHELL: pset(s,(int)x,(int)(y-p->z),p->col); pset(s,(int)(x+cosf(p->ang)),(int)(y-p->z+sinf(p->ang)),p->col); break;
      case PT_DEBRIS: pset(s,(int)x,(int)(y-p->z),p->col); break;
      case PT_MIST: blend_circle(s,x,y,p->size,p->col,(int)(140*k)); break;
      case PT_GHOST: ellipse_rot(s,x,y,4,6,p->ang,p->col,(int)(110*k)); break;
      default: break; } }
    else if(pass==1){ switch(p->type){
      case PT_SPARK: aline(s,x,y,x-p->vx*0.03f,y-p->vy*0.03f,p->col,(int)(255*k)); break;
      case PT_FIRE: { u32 c=k>0.6f?0xFFE080:(k>0.3f?0xFF8020:0xC02008); glow(s,x,y,p->size*2.2f,c,0.9f*k+0.2f); pset(s,(int)x,(int)y,0xFFFFC0); emask[clampi((int)y,0,SH-1)*SW+clampi((int)x,0,SW-1)]=1; break; }
      case PT_EMBER: padd(s,(int)x,(int)y,p->col,(int)(255*k)); break;
      case PT_FLASH: glow(s,x,y,p->size,p->col,1.6f*k*set_flash/10.f); break;
      case PT_SOUL: glow(s,x,y,4,0x60FF80,1.2f*k); break;
      case PT_RING: ring(s,x,y,p->size*(1-k)+2,2.5f,p->col,(int)(255*k),1); break;
      case PT_RAIN: aline(s,x,y,x-p->vx*0.02f,y-p->vy*0.02f,0x8090A0,90); break;
      default: break; } }
    else { if(p->type==PT_SMOKE){ int a=(int)(110*k); blend_circle(s,x,y,p->size,p->col,a); } }
  }
}

/* ---------- pickups / floating text ---------- */
static void spawn_pickup(int type,int sub,float x,float y){
  for(int i=0;i<MAXPK;i++) if(!pks[i].alive){ pks[i].alive=1; pks[i].type=type; pks[i].sub=sub; pks[i].x=x; pks[i].y=y; pks[i].t=frnd()*6; return; }
}
static void add_ftext(float x,float y,const char*s,u32 col){
  int best=0; float bt=1e9f; for(int i=0;i<MAXFT;i++){ if(!fts[i].alive){ best=i; break; } if(fts[i].t<bt){ bt=fts[i].t; best=i; } }
  FText*f=&fts[best]; f->alive=1; f->x=x; f->y=y; f->t=1.2f; f->col=col; snprintf(f->s,sizeof f->s,"%s",s);
}

/* ---------- hazards ---------- */
static Hazard *add_hazard(int type,float x,float y,float r,float life,float dmg,int owner){
  for(int i=0;i<MAXHZ;i++) if(!hzs[i].alive){ Hazard*h=&hzs[i]; memset(h,0,sizeof *h); h->alive=1; h->type=type; h->x=x; h->y=y; h->r=r; h->life=life; h->dmg=dmg; h->owner=owner; return h; }
  return NULL;
}

/* ---------- props ---------- */
static void damage_prop(Prop*p,float dmg,float dx,float dy){
  if(!p->alive) return;
  if(p->hp>5000){ return; }
  p->hp-=dmg; p->t=0.08f;
  if(p->hp>0) return;
  float x=p->x, y=p->y; (void)dx; (void)dy;
  switch(p->type){
    case PP_BARREL: p->alive=0; explosion(x,y,54,95,2); add_hazard(HZ_FIRE,x,y,18,3,10,2); break;
    case PP_FIREBARREL: p->alive=0; explosion(x,y,40,60,2); add_hazard(HZ_FIRE,x,y,22,5,10,2); break;
    case PP_CAR: p->type=PP_WRECK; p->hp=99999; explosion(x,y,72,120,2); add_hazard(HZ_FIRE,x,y,20,7,10,2); spawn_debris(x,y,30,0x303030); break;
    case PP_CRATE: p->alive=0; spawn_debris(x,y,22,0x8A6232); snd_at(S_KICK,x,y,0.6f);
      if(irnd(100)<40){ int r=irnd(10); spawn_pickup(r<4?PK_AMMO:(r<7?PK_HEALTH:(r<8?PK_ARMOR:PK_GRENADE)),0,x,y); } break;
    case PP_CAGE: p->alive=0; spawn_gibs(x,y,0,0,B_DARK,LK_HUMAN,90,0x6A5A4A,0x3A2A20,0x2A2018); snd_at(S_GIB,x,y,0.8f); spawn_debris(x,y,12,0x303034); break;
    case PP_TOTEM: p->alive=0; explosion(x,y,40,40,2); for(int k=0;k<12;k++){ Part*q=pnew(PT_SOUL); q->x=x; q->y=y; q->vx=frange(-20,20); q->vy=frange(-50,-10); q->life=q->max=1.5f; } spawn_pickup(PK_BIGHEALTH,0,x,y); break;
    case PP_SOFA: p->alive=0; spawn_debris(x,y,25,0x4A3A22); spawn_debris(x,y,10,0xE0E0D0); break;
    case PP_TOXBARREL: p->alive=0; explosion(x,y,44,60,2); for(int k=0;k<4;k++) add_hazard(HZ_ACID,x+frange(-18,18),y+frange(-18,18),14,6,8,2); decal_blood(x,y,22,B_GREEN,60); break;
    case PP_HAYBALE: p->alive=0; spawn_debris(x,y,30,0xC0A050); add_hazard(HZ_FIRE,x,y,14,3,6,2); break;
    case PP_LAMP: p->hp=99999; p->var=-1; spawn_sparks(x,y,0,0,8,0xFFF0C0); spawn_debris(x,y,5,0xC0D0E0); snd_at(S_RICO,x,y,0.5f); break; /* var -1 = broken, no light */
    case PP_TNT: p->alive=0; spawn_sparks(x,y,0,0,10,0xFFD060); add_hazard(HZ_TNT,x,y,62,0.22f,140,2); break; /* short fuse: chains go off one after another */
    case PP_LADA: p->type=PP_WRECK; p->hp=99999; explosion(x,y,66,110,2); add_hazard(HZ_FIRE,x,y,18,6,10,2); spawn_debris(x,y,26,0x303030); break;
    case PP_BENCH: p->alive=0; spawn_debris(x,y,14,0x5A4028); break;
    default: p->alive=0;
  }
}
static Prop *prop_hit(float x,float y,float pad){
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive||!p->solid) continue; if(fabsf(x-p->x)<p->hw+pad && fabsf(y-p->y)<p->hh+pad) return p; }
  return NULL;
}

/* ---------- explosion ---------- */
/* ---------- wildfire (act II fields): corn burns away tile by tile, hay bales go up, the fire keeps walking ---------- */
static void ignite_corn(int tx,int ty){ if(!inb(tx,ty)||tile[ty][tx]!=T_WALL||wst[ty][tx]!=W_CORN) return;
  unwall_tile(tx,ty); float x=tx*TS+8.f, y=ty*TS+8.f; add_hazard(HZ_FIRE,x,y,11,2.2f+frnd()*1.5f,6,2); spawn_fire(x,y,6,8); spawn_embers(x,y,4); if(irnd(3)==0) snd_at(S_FLAME,x,y,0.35f); }
static void fire_spread(float x,float y,float r,float chance){
  for(int ty=(int)((y-r)/TS);ty<=(int)((y+r)/TS);ty++) for(int tx=(int)((x-r)/TS);tx<=(int)((x+r)/TS);tx++)
    if(inb(tx,ty) && wst[ty][tx]==W_CORN && tile[ty][tx]==T_WALL && dist(x,y,tx*TS+8.f,ty*TS+8.f)<r+8 && frnd()<chance) ignite_corn(tx,ty);
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(p->alive && p->type==PP_HAYBALE && dist(x,y,p->x,p->y)<r+8 && frnd()<chance*1.5f) damage_prop(p,999,0,0); }
}
static int dyer_hit(float x,float y,float r,float dx,float dy,int kind,float dmg);
static void explosion(float x,float y,float r,float dmg,int owner){
  r*= (owner==0)?P.m_blast:1.0f;
  snd_at(S_EXPLO,x,y,1.0f); g.shake+=7*(r/50); if(g.hitstop<0.03f) g.hitstop=0.03f;
  spawn_flash(x,y,r*2.2f,0xFFA040,0.25f); spawn_flash(x,y,r*0.9f,0xFFFFE0,0.1f); spawn_ring(x,y,r,0xFFC080,0.3f);
  spawn_fire(x,y,(int)(r*0.6f),r*1.2f); spawn_smoke(x,y,(int)(r*0.35f),0x202020); spawn_sparks(x,y,0,0,(int)(r*0.6f),0xFFC060); spawn_debris(x,y,12,0x302820); spawn_embers(x,y,10);
  decal_scorch(x,y,r*0.55f); fire_spread(x,y,r*0.8f,1.0f);
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float d=dist(x,y,e->x,e->y); if(d>r+e->r) continue;
    if(owner==1 && !e->boss && ed[e->type].look==LK_SKULL) continue;
    float f=1-0.6f*d/(r+e->r); float dx=e->x-x, dy=e->y-y; int prev=dmg_src_player; dmg_src_player=(owner!=1); hurt_enemy(e,dmg*f*(owner==1?0.5f:1.0f),dx,dy,320*f,DK_EXPLO); dmg_src_player=prev; }
  dyer_hit(x,y,r,dyer.x-x,dyer.y-y,DK_EXPLO,dmg);
  float d=dist(x,y,P.x,P.y); if(P.alive && d<r+5){ float f=1-0.6f*d/(r+5); hurt_player(dmg*f*(owner==0?0.3f:(owner==2?0.55f:0.6f)),x,y,DK_EXPLO); }
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive) continue; if(dist(x,y,p->x,p->y)<r+fmaxf(p->hw,p->hh)) damage_prop(p,dmg*0.8f,p->x-x,p->y-y); }
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive||p->type!=PP_SUPPORT||dist(x,y,p->x,p->y)>r+20) continue; /* blast a mine support: the roof comes down */
    p->alive=0; spawn_debris(p->x,p->y,20,0x5A4028); add_ftext(p->x,p->y-16,"CAVE-IN!",0xD0B080); g.shake+=6;
    for(int k=0;k<9;k++) add_hazard(HZ_ROCK,p->x+frange(-56,56),p->y+frange(-56,56),9+frnd()*5,0.55f+frnd()*0.9f,45,2); }
  for(int i=0;i<MAXPT;i++){ Part*p=&pts[i]; if(!p->alive||(p->type!=PT_GIB&&p->type!=PT_SHELL&&p->type!=PT_DEBRIS)) continue; float dd=dist(x,y,p->x,p->y); if(dd<r*1.3f&&dd>0.1f){ float k=(1-dd/(r*1.3f))*200; p->vx+=(p->x-x)/dd*k; p->vy+=(p->y-y)/dd*k; p->vz+=k*0.6f; } }
}

/* ---------- projectiles ---------- */
static Proj *pr_new(void){ for(int i=0;i<MAXPR;i++) if(!prj[i].alive){ Proj*p=&prj[i]; memset(p,0,sizeof *p); p->alive=1; p->lasthit=-1; p->target=-1; return p; } return NULL; }
static Proj *fire_proj(int type,int owner,float x,float y,float ang,float speed,float dmg){
  Proj*p=pr_new(); if(!p) return NULL; p->type=type; p->owner=owner; p->x=x; p->y=y; p->ang=ang; p->vx=cosf(ang)*speed; p->vy=sinf(ang)*speed; p->dmg=dmg; p->life=2; p->r=2;
  switch(type){ case PR_FLAME: case PR_EFLAME: p->life=0.5f; p->r=3; p->pierce=99; break; case PR_GRENADE: p->life=0.95f; p->r=3; p->bounce=9; break;
    case PR_FRAG: p->life=1.15f; p->r=3; p->z=6; p->vz=110; p->bounce=9; break; case PR_MOLOTOV: case PR_ACID: p->life=3; p->r=3; p->z=6; p->vz=120; break;
    case PR_ROCKET: p->life=3; p->r=3; break; case PR_SKULL: p->life=2.4f; p->r=4; break; case PR_FIREBALL: p->life=4; p->r=4; break; case PR_ORB: p->life=5; p->r=3; break;
    case PR_CLEAVER: p->life=2.5f; p->r=4; break; case PR_EBULLET: p->life=2.2f; p->r=2; break; case PR_HOOK: p->life=0.8f; p->r=4; break; case PR_SPEAR: p->life=2.5f; p->r=3; break; }
  return p;
}
static void proj_impact(Proj*p,float x,float y){
  switch(p->type){
    case PR_GRENADE: case PR_FRAG: explosion(x,y,p->type==PR_FRAG?58:50,p->dmg,p->owner); break;
    case PR_ROCKET: explosion(x,y,60,p->dmg,p->owner); break;
    case PR_FIREBALL: explosion(x,y,22,p->dmg,1); add_hazard(HZ_FIRE,x,y,10,1.5f,6,1); break;
    case PR_MOLOTOV: snd_at(S_FIREBALL,x,y,0.8f); add_hazard(HZ_FIRE,x,y,26,4.5f,9,p->owner); spawn_fire(x,y,20,40); spawn_debris(x,y,8,0x2A6A2A); break;
    case PR_ACID: snd_at(S_SPLAT2,x,y,0.6f); add_hazard(HZ_ACID,x,y,16,4,7,p->owner); decal_blood(x,y,10,B_GREEN,20); break;
    case PR_SKULL: spawn_flash(x,y,24,0x60FF80,0.2f); for(int k=0;k<6;k++){ Part*q=pnew(PT_SOUL); q->x=x; q->y=y; q->vx=frange(-30,30); q->vy=frange(-40,0); q->life=q->max=0.8f; } break;
    case PR_ORB: spawn_flash(x,y,14,0xFF60C0,0.15f); break;
    case PR_CLEAVER: spawn_sparks(x,y,-p->vx,-p->vy,6,0xFFFFFF); break;
    case PR_SPEAR: spawn_debris(x,y,6,0xD8D0B8); break;
    default: break;
  }
}
static int fac_hostile(int pf,Ent*e){ return (pf==FAC_SF) != (e->faction==FAC_SF); }
static int nearest_enemy(float x,float y,float maxd){
  int best=-1; float bd=maxd; for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float d=dist(x,y,e->x,e->y); if(d<bd){ bd=d; best=i; } } return best;
}
static int is_shotgun(int w){ return w==W_PUMP||w==W_SAWED; }
/* high-caliber handguns: every revolver, plus the COLT 1911 and SNUB REVOLVER pistol variants */
static int is_hical(int w){ return w==W_MAGNUM || (w==W_PISTOL && (P.vcur[W_PISTOL]==1||P.vcur[W_PISTOL]==5)) || (w==W_AK && P.vcur[W_AK]==V_SVD); } /* + the SVD: same heavy-round impact */
static void proj_update(float dt){
  for(int i=0;i<MAXPR;i++){ Proj*p=&prj[i]; if(!p->alive) continue;
    p->life-=dt; p->t+=dt;
    int ztype = p->type==PR_FRAG||p->type==PR_MOLOTOV||p->type==PR_ACID;
    switch(p->type){
      case PR_SKULL: { if(p->target<0||!ents[p->target].alive) p->target=nearest_enemy(p->x,p->y,260);
        if(p->target>=0){ Ent*e=&ents[p->target]; float a=atan2f(e->y-p->y,e->x-p->x); float ca=atan2f(p->vy,p->vx); ca=approach_ang(ca,a,7*dt); float sp=sqrtf(p->vx*p->vx+p->vy*p->vy); p->vx=cosf(ca)*sp; p->vy=sinf(ca)*sp; }
        if(irnd(2)){ Part*q=pnew(PT_SOUL); q->x=p->x; q->y=p->y; q->vx=frange(-10,10); q->vy=frange(-20,0); q->life=q->max=0.5f; } break; }
      case PR_FIREBALL: { if(P.alive){ float a=atan2f(P.y-p->y,P.x-p->x); float ca=atan2f(p->vy,p->vx); ca=approach_ang(ca,a,1.3f*dt); float sp=sqrtf(p->vx*p->vx+p->vy*p->vy); p->vx=cosf(ca)*sp; p->vy=sinf(ca)*sp; }
        if(irnd(3)==0) spawn_fire(p->x,p->y,1,5); break; }
      case PR_ROCKET: { float sp=sqrtf(p->vx*p->vx+p->vy*p->vy); float ns=fminf(sp+900*dt,620); p->vx*=ns/sp; p->vy*=ns/sp; spawn_smoke(p->x,p->y,1,0x404040); if(irnd(2)) spawn_fire(p->x,p->y,1,4); break; }
      case PR_FLAME: case PR_EFLAME: p->vx*=1-2.5f*dt; p->vy*=1-2.5f*dt; p->r+=14*dt; break;
      case PR_CLEAVER: p->ang+=20*dt; break;
      case PR_GRENADE: p->vx*=1-1.2f*dt; p->vy*=1-1.2f*dt; break;
      default: break;
    }
    if(ztype){ p->vz-=360*dt; p->z+=p->vz*dt;
      if(p->z<=0){ if(p->type==PR_FRAG){ p->z=0; p->vz=-p->vz*0.4f; p->vx*=0.6f; p->vy*=0.6f; if(p->vz<20) p->vz=0; }
        else { proj_impact(p,p->x,p->y); p->alive=0; continue; } } }
    float sp=sqrtf(p->vx*p->vx+p->vy*p->vy); int steps=(int)(sp*dt/3)+1; float sx=p->vx*dt/steps, sy=p->vy*dt/steps;
    int dead=0;
    for(int st=0;st<steps && !dead;st++){
      float nx=p->x+sx, ny=p->y+sy;
      if(wall_at(nx,ny) && !(ztype && p->z>14)){
        if(p->type==PR_GRENADE||p->type==PR_FRAG){ if(wall_at(nx,p->y)) { p->vx=-p->vx*0.6f; sx=-sx; } if(wall_at(p->x,ny)) { p->vy=-p->vy*0.6f; sy=-sy; } continue; }
        if((p->type==PR_BULLET||p->type==PR_PELLET) && p->owner==0 && P.ricochet && p->bounce==0){ p->bounce=1; if(wall_at(nx,p->y)){ p->vx=-p->vx; sx=-sx; } if(wall_at(p->x,ny)){ p->vy=-p->vy; sy=-sy; } spawn_sparks(nx,ny,-sx,-sy,4,0xFFE0A0); continue; }
        if(p->type==PR_BULLET||p->type==PR_PELLET||p->type==PR_EBULLET){ spawn_sparks(p->x,p->y,-sx,-sy,5,0xFFD080); spawn_debris(p->x,p->y,2,0x606060); wall_hole(nx,ny); if(irnd(6)==0) snd_at(S_RICO,nx,ny,0.35f); }
        if((p->type==PR_FLAME||p->type==PR_EFLAME||p->type==PR_FIREBALL) && irnd(4)==0) fire_spread(nx,ny,4,1.0f); /* flames lick the corn */
        proj_impact(p,p->x,p->y); dead=1; break; }
      Prop*pp=(ztype&&p->z>8)?NULL:prop_hit(nx,ny,1);
      if(pp && p->type!=PR_FLAME && p->type!=PR_EFLAME){
        if(p->type==PR_GRENADE||p->type==PR_FRAG){ p->vx=-p->vx*0.5f; p->vy=-p->vy*0.5f; sx=-sx; sy=-sy; continue; }
        if(p->type==PR_BULLET||p->type==PR_PELLET||p->type==PR_EBULLET) spawn_sparks(p->x,p->y,-sx,-sy,4,0xFFD080);
        damage_prop(pp,p->dmg,sx,sy); proj_impact(p,p->x,p->y); dead=1; break; }
      p->x=nx; p->y=ny;
      if(p->owner==0){
        for(int k=0;k<MAXE;k++){ Ent*e=&ents[k]; if(!e->alive||e->spawn>0||k==p->lasthit) continue; if(ztype&&p->z>12) continue;
          float rr=e->r+p->r; if(fabsf(e->x-p->x)>rr||fabsf(e->y-p->y)>rr) continue; if(sqr(e->x-p->x)+sqr(e->y-p->y)>rr*rr) continue;
          if(p->type==PR_GRENADE||p->type==PR_ROCKET||p->type==PR_FRAG){ proj_impact(p,p->x,p->y); dead=1; break; }
          int kind=p->type==PR_PELLET?DK_PELLET:(p->type==PR_FLAME?DK_FIRE:(p->type==PR_SKULL?DK_HOLY:DK_BULLET));
          if(p->type==PR_FLAME){ e->heat=fminf(6,e->heat+0.25f); e->burn=fmaxf(e->burn,1.5f+0.4f*e->heat); }
          if((p->type==PR_BULLET||p->type==PR_PELLET) && P.m_ignite>0 && frnd()<P.m_ignite) e->burn=fmaxf(e->burn,2.0f);
          int hc=p->type==PR_BULLET && is_hical(p->weap);
          hit_weap=p->weap; hurt_enemy(e,p->dmg,p->vx,p->vy,p->knock,kind); hit_weap=-1; g.hits++;
          if(hc){ /* heavy round: exit wound spray and a tiny freeze on every hit */
            float sl=sqrtf(p->vx*p->vx+p->vy*p->vy)+0.01f; spawn_blood(e->x+p->vx/sl*e->r,e->y+p->vy/sl*e->r,p->vx,p->vy,10,e->boss?boss_bloodt[e->type]:ed[e->type].blood,230);
            g.hitstop=fmaxf(g.hitstop,0.02f); }
          /* shotgun at close range: survivors get blown back like a kick, slamming into walls and each other */
          if(p->type==PR_PELLET && e->alive && !e->boss && is_shotgun(p->weap) && dist(P.x,P.y,e->x,e->y)<70) e->kickt=fmaxf(e->kickt,0.3f);
          p->lasthit=k;
          if(p->type==PR_SKULL){ proj_impact(p,p->x,p->y); dead=1; break; }
          if(--p->pierce<0){ dead=1; break; } }
        if(!dead && dyer.alive && !(ztype&&p->z>12) && p->type!=PR_FLAME && p->type!=PR_GRENADE && p->type!=PR_FRAG && p->type!=PR_ROCKET
           && dyer_hit(p->x,p->y,p->r,p->vx,p->vy,p->type==PR_PELLET?DK_PELLET:DK_BULLET,p->dmg)){ if(p->type==PR_SKULL) proj_impact(p,p->x,p->y); dead=1; }
      } else {
        if(p->fac && !(ztype&&p->z>10) && p->type!=PR_HOOK) for(int k=0;k<MAXE;k++){ Ent*e=&ents[k]; if(!e->alive||e->spawn>0||k==p->src||k==p->lasthit||!fac_hostile(p->fac,e)) continue;
          float rr=e->r+p->r; if(fabsf(e->x-p->x)>rr||fabsf(e->y-p->y)>rr) continue; if(sqr(e->x-p->x)+sqr(e->y-p->y)>rr*rr) continue;
          dmg_src_player=0; e->target=p->src; e->retarget=4;
          if(p->type==PR_FRAG||p->type==PR_ROCKET){ proj_impact(p,p->x,p->y); dmg_src_player=1; dead=1; break; }
          hurt_enemy(e,p->dmg,p->vx,p->vy,40,p->type==PR_ACID?DK_ACID:(p->type==PR_EFLAME?DK_FIRE:DK_BULLET)); dmg_src_player=1; p->lasthit=k;
          if(p->type!=PR_EFLAME){ proj_impact(p,p->x,p->y); dead=1; break; } }
        if(dead) break; }
      if(p->owner!=0 && P.alive && !(ztype&&p->z>10)){
        float rr=5+p->r, pd2=sqr(P.x-p->x)+sqr(P.y-p->y);
        /* close call: dash through a shot - dash refunded, brief slow-mo, combo kept alive */
        if(P.dash_t>0 && !P.pdash && pd2<(rr+5)*(rr+5) && p->type!=PR_HOOK){ P.pdash=1; P.dash_cd=0; g.slowmo=fmaxf(g.slowmo,0.3f); g.combo_t=fmaxf(g.combo_t,3.0f*P.m_combo);
          add_ftext(P.x,P.y-12,"CLOSE CALL!",0x80E0FF); snd(S_DASH,0.9f,0,0.6f); spawn_ring(P.x,P.y,18,0x80E0FF,0.2f); }
        if(pd2<rr*rr && P.inv<=0){
          if(p->type==PR_EFLAME){ hurt_player(p->dmg,p->x,p->y,DK_FIRE); dead=1; break; }
          if(p->type==PR_HOOK){ P.vx=(p->x-P.x)*0+cosf(p->ang+PI)*360; P.vy=sinf(p->ang+PI)*360; hurt_player(p->dmg,p->x,p->y,DK_MELEE); dead=1; break; }
          hurt_player(p->dmg,p->x,p->y,p->type==PR_ACID?DK_ACID:DK_BULLET); proj_impact(p,p->x,p->y); dead=1; break; } }
    }
    if(dead){ p->alive=0; continue; }
    if(p->life<=0){ if(p->type==PR_GRENADE||p->type==PR_FRAG||p->type==PR_ROCKET) proj_impact(p,p->x,p->y);
      if(p->type==PR_FLAME && irnd(8)==0 && tile_at(p->x,p->y)==T_FLOOR) add_hazard(HZ_FIRE,p->x,p->y,8,1.2f,5,0);
      p->alive=0; }
  }
}
static void proj_draw(Surf*s,float ox,float oy,int pass){
  for(int i=0;i<MAXPR;i++){ Proj*p=&prj[i]; if(!p->alive) continue; float x=p->x-ox, y=p->y-oy; if(x<-20||y<-20||x>SW+20||y>SH+20) continue;
    float vl=sqrtf(p->vx*p->vx+p->vy*p->vy)+0.01f, ux=p->vx/vl, uy=p->vy/vl;
    if(pass==0){ switch(p->type){
      case PR_GRENADE: case PR_FRAG: if(p->col==0xB02010){ capsule(s,x-2,y-p->z,x+2,y-p->z,1.4f,OUTLINE,256); capsule(s,x-2,y-p->z,x+2,y-p->z,0.9f,0xB02010,256); break; }
        fill_circle(s,x,y-p->z,2.6f,OUTLINE); fill_circle(s,x,y-p->z,1.8f,0x3A5A2A); break;
      case PR_MOLOTOV: fill_circle(s,x,y-p->z,2.2f,0x2A6A2A); break;
      case PR_ACID: fill_circle(s,x,y-p->z,2.4f,0x80C020); break;
      case PR_CLEAVER: { float c=cosf(p->ang)*5, sn=sinf(p->ang)*5; capsule(s,x-c,y-sn,x+c,y+sn,1.8f,OUTLINE,256); capsule(s,x-c,y-sn,x+c,y+sn,1.2f,0xC8C8D0,256); break; }
      case PR_HOOK: capsule(s,x,y,x-ux*6,y-uy*6,1.2f,0x606068,256); break;
      case PR_SPEAR: capsule(s,x,y,x-ux*11,y-uy*11,1.4f,OUTLINE,256); capsule(s,x,y,x-ux*11,y-uy*11,0.8f,0xD8D0B8,256); capsule(s,x,y,x-ux*2,y-uy*2,1.0f,0xE8E8F0,256); break;
      case PR_ROCKET: capsule(s,x,y,x-ux*5,y-uy*5,1.6f,0x4A5A3A,256); break;
      default: break; } }
    else { switch(p->type){
      case PR_BULLET: aline(s,x,y,x-ux*7,y-uy*7,wd[p->weap].col,255); padd(s,(int)x,(int)y,0xFFFFFF,255); break;
      case PR_PELLET: aline(s,x,y,x-ux*4,y-uy*4,0xFFC060,220); break;
      case PR_EBULLET: aline(s,x,y,x-ux*6,y-uy*6,0xFF5030,255); glow(s,x,y,3,0xFF4020,0.8f); break;
      case PR_FLAME: case PR_EFLAME: { float k=p->life/0.5f; u32 c=k>0.6f?0xFFE0A0:(k>0.3f?0xFF8020:0xA02008); glow(s,x,y,p->r*1.5f,c,0.9f); break; }
      case PR_ROCKET: glow(s,x-ux*6,y-uy*6,7,0xFFA040,1.2f); break;
      case PR_SKULL: glow(s,x,y,7,0x60FF80,1.2f); fill_circle(s,x,y,2.2f,0xE0FFE0); break;
      case PR_FIREBALL: glow(s,x,y,9,0xFF6010,1.4f); fill_circle(s,x,y,2.6f,0xFFE080); break;
      case PR_ORB: glow(s,x,y,6,0xFF40C0,1.4f); fill_circle(s,x,y,1.8f,0xFFE0FF); break;
      case PR_MOLOTOV: glow(s,x,y-p->z-2,4,0xFF8020,1.0f); break;
      case PR_FRAG: if(p->col==0xB02010) glow(s,x+2,y-p->z-1,2.5f,0xFFC040,1.6f); break;
      case PR_ACID: glow(s,x,y-p->z,5,0x80FF20,0.6f); break;
      default: break; } }
  }
}
static void beams_draw(Surf*s,float ox,float oy,float dt){
  for(int i=0;i<48;i++){ Beam*b=&beams[i]; if(b->t<=0) continue; float k=b->t/b->max;
    float x0=b->x0-ox,y0=b->y0-oy,x1=b->x1-ox,y1=b->y1-oy; float l=dist(x0,y0,x1,y1); int n=(int)(l/3)+1;
    for(int j=0;j<=n;j++){ float u=(float)j/n; glow(s,lerpf(x0,x1,u),lerpf(y0,y1,u),b->w*(0.6f+0.4f*k)*2,b->col,0.35f*k); }
    aline(s,x0,y0,x1,y1,0xFFFFFF,(int)(255*k));
    b->t-=dt; }
}
