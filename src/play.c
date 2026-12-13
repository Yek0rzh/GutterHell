/* GUTTER HELL - player update, world simulation, level flow */
static int mouse_wx(void){ return (int)(g.camx+in.mx); }
static int mouse_wy(void){ return (int)(g.camy+in.my); }
static void player_update(float dt){
  if(!P.alive){ P.deadt+=dt; return; }
  P.firecd-=dt; P.dash_cd-=dt; P.inv-=dt; P.kick_cd-=dt; P.kick_t-=dt; P.abil_cd-=dt; P.hurt-=dt; P.muzzle-=dt; P.recoil=fmaxf(0,P.recoil-dt*2.5f);
  if(P.abil_t>0){ P.abil_t-=dt; } if(P.ar_buff>0) P.ar_buff-=dt;
  if(P.reload_t>0){ P.reload_t-=dt; if(P.reload_t<=0){ P.reload_t=0; finish_reload(); } }
  float ix=(float)((in.down[K_D]||in.down[K_RIGHT])-(in.down[K_A]||in.down[K_LEFT])), iy=(float)((in.down[K_S]||in.down[K_DOWN])-(in.down[K_W]||in.down[K_UP]));
  float il=sqrtf(ix*ix+iy*iy); if(il>0){ ix/=il; iy/=il; }
  P.ang=atan2f(mouse_wy()-P.y,mouse_wx()-P.x);
  if(set_aim){ float cone=set_aim==1?0.10f:0.21f, md=dist(P.x,P.y,mouse_wx(),mouse_wy()), best=cone, ba=P.ang; /* aim assist: snap to the foe nearest the aim line, within 6/12 degrees */
    for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float d=dist(P.x,P.y,e->x,e->y); if(d>fmaxf(md+40,90)||d>300) continue;
      float a=atan2f(e->y-P.y,e->x-P.x), da=fabsf(remainderf(a-P.ang,6.2831853f)); if(da<best && los(P.x,P.y,e->x,e->y)){ best=da; ba=a; } }
    P.ang+=remainderf(ba-P.ang,6.2831853f)*(set_aim==1?0.5f:1.0f); }
  int firing=in.mb[1];
  float spd=P.speed*P.m_speed; if(PMECH==2&&P.abil_t>0) spd*=1.15f; if(P.cur==W_MINIGUN&&firing) spd*=0.62f; if(P.cur==W_CHAINSAW&&firing) spd*=0.85f;
  if(tile_at(P.x,P.y)==T_SLUDGE) spd*=0.6f;
  /* Rosa: blade dance */
  if(PMECH==1 && P.abil_t>0){ P.abil_tick-=dt; P.inv=0.2f;
    if(P.abil_tick<=0){ P.abil_tick=0.2f; int t=nearest_enemy(P.x,P.y,170);
      if(t>=0){ Ent*e=&ents[t]; float a=atan2f(e->y-P.y,e->x-P.x); for(int k=0;k<6;k++){ Part*q=pnew(PT_GHOST); q->x=lerpf(P.x,e->x,k/6.f); q->y=lerpf(P.y,e->y,k/6.f); q->ang=a; q->col=cd[P.ch].shirt; q->life=q->max=0.3f; }
        P.x=e->x-cosf(a)*(e->r+6); P.y=e->y-sinf(a)*(e->r+6); if(circle_blocked(P.x,P.y,5,0)){ P.x=e->x; P.y=e->y; }
        hurt_enemy(e,80,cosf(a),sinf(a),300,DK_SAW); snd(S_SAW,0.7f,0,1.6f); add_beam(P.x-cosf(a+1)*10,P.y-sinf(a+1)*10,P.x+cosf(a+1)*10+cosf(a)*12,P.y+sinf(a+1)*10+sinf(a)*12,0.15f,2,0xFF80A0); g.hitstop=0.03f; }
      else P.abil_t=0; } }
  if(P.dash_t>0){ P.dash_t-=dt; P.vx=P.dashx*350; P.vy=P.dashy*350; if(irnd(2)){ Part*q=pnew(PT_GHOST); q->x=P.x; q->y=P.y; q->ang=P.ang; q->col=cd[P.ch].shirt; q->life=q->max=0.25f; } }
  else { float acc=fminf(1,dt*14); P.vx+=(ix*spd-P.vx)*acc; P.vy+=(iy*spd-P.vy)*acc; }
  move_ent(&P.x,&P.y,P.vx*dt,P.vy*dt,5,0);
  if(il>0||P.dash_t>0) P.anim+=sqrtf(P.vx*P.vx+P.vy*P.vy)*dt*0.22f;
  if((in.pressed[K_SPACE]||in.pressed[K_SHIFT]) && P.dash_cd<=0){ float dx=ix, dy=iy; if(il==0){ dx=cosf(P.ang); dy=sinf(P.ang); }
    P.dashx=dx; P.dashy=dy; P.pdash=0; P.dash_t=0.16f*P.m_dashlen; { float dcd=fmaxf(0.6f*P.m_dash,0.32f); P.dash_cd=dcd; P.inv=fmaxf(P.inv,fminf(0.22f*P.m_dashlen,dcd*0.55f)); } /* i-frames never cover more than 55% of the cooldown: dash spam can't make you immortal */ snd(S_DASH,0.6f,0,1); }
  if(in.wheel) cycle_weapon(in.wheel>0?-1:1);
  if(in.pressed[K_Q]) cycle_weapon(-1); if(in.pressed[K_E]) cycle_weapon(1);
  if(in.pressed[K_TAB]) switch_weapon(P.lastw);
  for(int k=0;k<9;k++) if(in.pressed[K_1+k]) switch_weapon(k);
  if(in.pressed[K_0]){ int st=P.cur>=9?P.cur:8; for(int j=1;j<=4;j++){ int w=9+((st-9+j)%4+4)%4; if(P.have[w]){ switch_weapon(w); break; } } }
  if(in.pressed[K_R]) player_reload();
  if(in.pressed[K_LBR]) cycle_variant(-1); if(in.pressed[K_RBR]) cycle_variant(1);
  if(P.cur!=W_MINIGUN||!firing) P.spin=fmaxf(0,P.spin-dt*2);
  if(firing) player_fire(dt);
  if((in.mpress[3]||in.pressed[K_V]||in.pressed[K_C]) && P.kick_cd<=0) player_kick();
  if(in.pressed[K_G] && P.grenades>0){ P.grenades--; float d=fminf(dist(P.x,P.y,mouse_wx(),mouse_wy()),220); Proj*p=fire_proj(PR_FRAG,0,P.x,P.y,P.ang,d/0.62f,110); if(p) p->dmg=110; snd(S_THROW,0.7f,0,1); }
  if(in.pressed[K_F] && P.abil_cd<=0) player_ability();
  int tt=tile_at(P.x,P.y);
  if(tt==T_LAVA){ if(g.act==0){ hurt_player(28*dt,P.x,P.y,DK_FIRE); if(irnd(3)==0) spawn_fire(P.x,P.y,1,8); } else { hurt_player(16*dt,P.x,P.y,DK_ACID); if(irnd(4)==0) spawn_mist(P.x,P.y,1,B_GREEN); } }
  P.heartbeat-=dt; if(P.hp<P.maxhp*0.3f && P.heartbeat<=0){ P.heartbeat=0.85f; snd(S_HEART,0.8f,0,1); }
  for(int i=0;i<MAXPK;i++){ Pickup*k=&pks[i]; if(!k->alive) continue;
    if(P.m_magnet>1){ float d=dist(k->x,k->y,P.x,P.y); if(d<45*P.m_magnet && d>1 && k->type!=PK_WEAPON){ k->x+=(P.x-k->x)/d*160*dt; k->y+=(P.y-k->y)/d*160*dt; } }
    if(sqr(k->x-P.x)+sqr(k->y-P.y)>14*14) continue;
    switch(k->type){
      case PK_HEALTH: case PK_BIGHEALTH: if(P.hp>=P.maxhp) continue; P.hp=fminf(P.maxhp,P.hp+(k->type==PK_BIGHEALTH?60:25)*P.m_heal*DF->heal); add_ftext(k->x,k->y,"+HEALTH",0xFF6060); snd(S_PICKUP,0.7f,0,1); break;
      case PK_ARMOR: if(P.armor>=100) continue; P.armor=fminf(100,P.armor+50); add_ftext(k->x,k->y,"+ARMOR",0x60A0FF); snd(S_PICKUP,0.7f,0,0.9f); break;
      case PK_AMMO: for(int w=1;w<NW;w++) if(P.have[w]) P.ammo[w]=clampi(P.ammo[w]+(int)(maxammo(w)*(w==P.cur?0.35f:0.2f)),0,maxammo(w)); add_ftext(k->x,k->y,"+AMMO",0xFFD060); snd(S_PICKUP,0.7f,0,1.1f); break;
      case PK_GRENADE: if(P.grenades>=6) continue; P.grenades=clampi(P.grenades+2,0,6); add_ftext(k->x,k->y,"+GRENADES",0x80FF40); snd(S_PICKUP,0.7f,0,1.2f); break;
      case PK_WEAPON: give_weapon_v(k->sub,k->var,k->paint,1); add_ftext(k->x,k->y,wvars[k->sub][k->var].name,0xFFE080); snd(S_WPICKUP,0.8f,0,1); break; }
    k->alive=0; }
}
static int player_in_light(void){ /* act III stealth: lamps, fires, static lights or your own gunfire give you away */
  if(P.firecd>-0.6f) return 1;
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(p->alive && ((p->type==PP_LAMP && p->var>=0 && dist(p->x,p->y,P.x,P.y)<70)||(p->type==PP_FIREBARREL && dist(p->x,p->y,P.x,P.y)<60))) return 1; }
  for(int i=0;i<MAXHZ;i++){ Hazard*h=&hzs[i]; if(h->alive && h->type==HZ_FIRE && dist(h->x,h->y,P.x,P.y)<h->r*2+16) return 1; }
  for(int i=0;i<nsls;i++) if(dist(sls[i].x,sls[i].y,P.x,P.y)<sls[i].r*0.6f) return 1;
  return 0; }
static void hazards_update(float dt){
  for(int i=0;i<MAXHZ;i++){ Hazard*h=&hzs[i]; if(!h->alive) continue; h->t+=dt;
    if(h->t>=h->life){
      if(h->type==HZ_METEOR){ explosion(h->x,h->y,h->r+6,h->dmg,1); add_hazard(HZ_FIRE,h->x,h->y,12,2,6,1); }
      if(h->type==HZ_TNT) explosion(h->x,h->y,h->r,h->dmg,2);
      if(h->type==HZ_ROCK){ spawn_debris(h->x,h->y,16,0x4A4038); spawn_smoke(h->x,h->y,6,0x302820); g.shake+=2; snd_at(S_KICK,h->x,h->y,0.5f); blend_circle(&floorS,h->x,h->y,h->r*0.8f,0x2A2420,200);
        for(int k=0;k<MAXE;k++){ Ent*e=&ents[k]; if(e->alive && e->spawn<=0 && dist(e->x,e->y,h->x,h->y)<h->r+e->r) hurt_enemy(e,h->dmg,e->x-h->x,e->y-h->y,120,DK_MELEE); }
        if(P.alive && dist(P.x,P.y,h->x,h->y)<h->r+4) hurt_player(h->dmg*0.6f,h->x,h->y,DK_MELEE); }
      if(h->type==HZ_TENTACLE){ snd_at(S_SPLAT2,h->x,h->y,0.8f); spawn_gibs(h->x,h->y,0,0,B_DARK,LK_SPIDER,60,0,0x8A3A4A,0); g.shake+=3;
        if(dist(h->x,h->y,P.x,P.y)<h->r+5) hurt_player(h->dmg,h->x,h->y,DK_MELEE); }
      h->alive=0; continue; }
    switch(h->type){
      case HZ_FIRE: { if(frnd()<dt*h->r*1.2f) spawn_fire(h->x+frange(-h->r,h->r)*0.7f,h->y+frange(-h->r,h->r)*0.7f,1,6);
        h->tick-=dt; if(h->tick<=0){ h->tick=0.25f; fire_spread(h->x,h->y,h->r+5,0.22f);
          for(int k=0;k<MAXE;k++){ Ent*e=&ents[k]; if(e->alive && dist(e->x,e->y,h->x,h->y)<h->r+e->r && !fire_immune(e)){ hurt_enemy(e,h->dmg,0,0,0,DK_FIRE); if(e->alive) e->burn=fmaxf(e->burn,1.5f); } }
          if(h->owner!=0 && dist(P.x,P.y,h->x,h->y)<h->r+4) hurt_player(h->dmg*0.6f,h->x,h->y,DK_FIRE); }
        if(irnd(8)==0 && tile_at(h->x,h->y)==T_FLOOR) decal_scorch(h->x+frange(-h->r,h->r)*0.5f,h->y+frange(-h->r,h->r)*0.5f,3); break; }
      case HZ_ACID: h->tick-=dt; if(h->tick<=0){ h->tick=0.3f;
          if(h->owner!=0 && dist(P.x,P.y,h->x,h->y)<h->r+4) hurt_player(h->dmg*0.6f,h->x,h->y,DK_ACID);
          if(h->owner==0) for(int k=0;k<MAXE;k++){ Ent*e=&ents[k]; if(e->alive && dist(e->x,e->y,h->x,h->y)<h->r+e->r) hurt_enemy(e,h->dmg,0,0,0,DK_ACID); } } break;
      case HZ_POOL: h->tick-=dt; if(h->tick<=0){ h->tick=0.12f; float r=h->r*sqrtf(h->t/h->life); blend_circle(&floorS,h->x,h->y,r,blood_col(h->bt),28); } break;
      case HZ_WAVE: { float r=h->r*h->t/h->life; if(!h->bt && fabsf(dist(P.x,P.y,h->x,h->y)-r)<8){ hurt_player(h->dmg,h->x,h->y,DK_MELEE); h->bt=1; }
        if(irnd(2)){ float a=frnd()*TAU; spawn_debris(h->x+cosf(a)*r,h->y+sinf(a)*r,1,0x504030); } break; }
      default: break; }
  }
}
static void props_update(float dt){
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive) continue; p->t+=dt;
    if(p->type==PP_FIREBARREL && frnd()<dt*14 && dist(p->x,p->y,g.camx+SW/2,g.camy+SH/2)<400){ spawn_fire(p->x,p->y-2,1,5); if(irnd(5)==0) spawn_embers(p->x,p->y,1); }
    if(p->type==PP_WRECK && p->hp>99000 && p->t<6 && frnd()<dt*8) spawn_fire(p->x+frange(-p->hw,p->hw),p->y+frange(-p->hh,p->hh),1,6);
    if(p->type==PP_CANDLES && frnd()<dt*3) spawn_embers(p->x,p->y,1); }
}
static void separate_enemies(void){
  for(int i=0;i<MAXE;i++){ Ent*a=&ents[i]; if(!a->alive||a->z>0) continue;
    for(int j=i+1;j<MAXE;j++){ Ent*b=&ents[j]; if(!b->alive||b->z>0) continue; float rr=a->r+b->r; float dx=b->x-a->x, dy=b->y-a->y; if(fabsf(dx)>rr||fabsf(dy)>rr) continue;
      float d2=dx*dx+dy*dy; if(d2>=rr*rr||d2<0.0001f) continue; float d=sqrtf(d2), push=(rr-d)*0.5f; dx/=d; dy/=d;
      float wa=a->boss?0.1f:1, wb=b->boss?0.1f:1; move_ent(&a->x,&a->y,-dx*push*wa,-dy*push*wa,a->r,ed[a->type].look==LK_WRAITH&&!a->boss); move_ent(&b->x,&b->y,dx*push*wb,dy*push*wb,b->r,ed[b->type].look==LK_WRAITH&&!b->boss); } }
}

/* ---------- level flow ---------- */
static void save_hiscore(void){
  if(g.score<=g.hiscore) return; g.hiscore=g.score;
  char p[600]; data_path("hiscore",p,sizeof p); FILE*f=fopen(p,"w"); if(f){ fprintf(f,"%ld\n",g.hiscore); fclose(f); }
}
/* unlocks live in their own file, so they survive save format changes: 1 = YOU'LL FUCKING REGRET THIS is open */
static int unlock4=0;
static void save_unlocks(void){ char p[600]; data_path("unlocks",p,sizeof p); FILE*f=fopen(p,"w"); if(f){ fprintf(f,"%d\n",unlock4); fclose(f); } }
static void load_unlocks(void){ char p[600]; data_path("unlocks",p,sizeof p); FILE*f=fopen(p,"r"); if(f){ if(fscanf(f,"%d",&unlock4)!=1) unlock4=0; fclose(f); } }
static void load_hiscore(void){ char p[600]; data_path("hiscore",p,sizeof p); FILE*f=fopen(p,"r"); if(f){ if(fscanf(f,"%ld",&g.hiscore)!=1) g.hiscore=0; fclose(f); } load_unlocks(); }
static void clear_world(void){
  memset(ents,0,sizeof ents); memset(prj,0,sizeof prj); memset(pts,0,sizeof pts); memset(pks,0,sizeof pks); memset(hzs,0,sizeof hzs); memset(fts,0,sizeof fts); memset(beams,0,sizeof beams); memset(sbl,0,sizeof sbl); memset(&dyer,0,sizeof dyer);
}
/* checkpoints: a snapshot of the run is taken every 4 levels (levels 1, 5, 9, 13, ...) */
#define CHECKPOINT_EVERY 4
static Game ck_g; static Player ck_P; static u32 ck_rng; static int ck_valid=0, continues=0;
static int can_continue(void){ return DF->cont<0 || continues<DF->cont; }
static int abs_level(void){ return g.loop*27+g.act*9+g.level; }
static int is_checkpoint(void){ if(DF->ckact) return g.level==1; return (abs_level()-1)%CHECKPOINT_EVERY==0 || g.level==1; }
static void start_level(void);
/* save slots: snapshot of the current level's start + the active checkpoint */
static Game lv_g; static Player lv_P; static u32 lv_rng; static int lv_valid=0;
#define SAVE_MAGIC 0x47484C31u
#define SAVE_VERSION 3
typedef struct { u32 magic, version, size_g, size_p; int ch, level, loop, act; long score; long long when; } SaveHdr;
static void slot_path(int slot,char*out,int n){ char f[32]; snprintf(f,sizeof f,"slot%d.sav",slot+1); data_path(f,out,n); }
static int slot_info(int slot,SaveHdr*hd){
  char p[600]; slot_path(slot,p,sizeof p); FILE*f=fopen(p,"rb"); if(!f) return 0;
  int ok=fread(hd,sizeof *hd,1,f)==1 && hd->magic==SAVE_MAGIC && hd->version==SAVE_VERSION && hd->size_g==sizeof(Game) && hd->size_p==sizeof(Player); fclose(f); return ok;
}
static int save_slot(int slot){
  if(!lv_valid) return 0;
  char p[600], tmp[620]; slot_path(slot,p,sizeof p); snprintf(tmp,sizeof tmp,"%s.tmp",p);
  FILE*f=fopen(tmp,"wb"); if(!f) return 0;
  SaveHdr hd={SAVE_MAGIC,SAVE_VERSION,sizeof(Game),sizeof(Player),lv_P.ch,lv_g.level,lv_g.loop,lv_g.act,lv_g.score,(long long)time(NULL)};
  Game a=lv_g, b=ck_g; a.lname=NULL; b.lname=NULL;
  int ok=fwrite(&hd,sizeof hd,1,f)==1 && fwrite(&a,sizeof a,1,f)==1 && fwrite(&lv_P,sizeof lv_P,1,f)==1 && fwrite(&lv_rng,4,1,f)==1
      && fwrite(&b,sizeof b,1,f)==1 && fwrite(&ck_P,sizeof ck_P,1,f)==1 && fwrite(&ck_rng,4,1,f)==1 && fwrite(&ck_valid,sizeof ck_valid,1,f)==1;
  if(fclose(f)!=0) ok=0; if(ok) ok=rename(tmp,p)==0; else remove(tmp);
  return ok;
}
static int load_slot(int slot){
  SaveHdr hd; if(!slot_info(slot,&hd)) return 0;
  char p[600]; slot_path(slot,p,sizeof p); FILE*f=fopen(p,"rb"); if(!f) return 0;
  Game a,b; Player pa,pb; u32 ra,rb; int cv=0;
  int ok=fread(&hd,sizeof hd,1,f)==1 && fread(&a,sizeof a,1,f)==1 && fread(&pa,sizeof pa,1,f)==1 && fread(&ra,4,1,f)==1
      && fread(&b,sizeof b,1,f)==1 && fread(&pb,sizeof pb,1,f)==1 && fread(&rb,4,1,f)==1 && fread(&cv,sizeof cv,1,f)==1;
  fclose(f); if(!ok || a.level<1 || a.level>9 || a.act<0 || a.act>=NACT || pa.ch<0 || pa.ch>=NCH) return 0;
  long hs=g.hiscore; int crt=g.crt, mo=g.musicoff;
  ck_g=b; ck_P=pb; ck_rng=rb; ck_valid=cv;
  g=a; P=pa; if(g.diff<0||g.diff>=NDIFF) g.diff=1; g.hiscore=hs; g.crt=crt; g.musicoff=mo; g.lastch=P.ch; rng_s=ra; if(!rng_s) rng_s=1;
  P.alive=1; continues=0; music_set(MUS_SILENT,0);
  start_level(); g.state=ST_PLAY; set_msg("GAME LOADED");
  return 1;
}
static void start_level(void){
  lv_g=g; lv_P=P; lv_rng=rng_s; lv_valid=1;
  int newck=0; if(is_checkpoint() && !(ck_valid && ck_g.loop==g.loop && ck_g.act==g.act && ck_g.level==g.level)) newck=abs_level()>1;
  if(is_checkpoint()){ ck_g=g; ck_P=P; ck_rng=rng_s; ck_valid=1; }
  clear_world();
  int L=g.level>9?9:g.level; if(L<1) L=1;
  level_generate();
  g.lname=level_names[g.act][L-1];
  P.x=g.startx; P.y=g.starty; P.vx=P.vy=0; P.inv=1.5f; P.dash_t=0; P.abil_t=0; P.reload_t=0;
  int n=26+L*6+g.loop*10; if(n>110) n=110; n=(int)(n*DF->ecount); int sp=0, guard=0;
  while(sp<n && guard++<500){ int tx,ty; if(!rand_floor(&tx,&ty,13)) break; int type=pick_enemy_type(L);
    int lk=ed[type].look; int gs= (lk==LK_DOG||lk==LK_ZOMBIE||lk==LK_SKULL||lk==LK_CRAWLER||lk==LK_BUG||lk==LK_CHUD)?2+irnd(3):(lk==LK_DEMON||lk==LK_EYE||lk==LK_BRUTE||lk==LK_BEAST||lk==LK_HOG?1:1+irnd(3));
    for(int k=0;k<gs && sp<n;k++){ int ox=tx+irnd(3)-1, oy=ty+irnd(3)-1; if(is_wall(ox,oy)||tile[oy][ox]==T_LAVA){ ox=tx; oy=ty; }
      if(spawn_enemy(type,ox*TS+8.f+frange(-3,3),oy*TS+8.f+frange(-3,3),0)>=0) sp++; } }
  g.etotal=sp; g.kneed=(int)(sp*DF->kneed); g.kills=0; g.lvkills=0; g.exit_open=0; g.bossdead=0; g.boss_spawned=0; g.lvtime=0;
  int tx,ty;
  for(int k=0;k<3+irnd(3);k++) if(rand_floor(&tx,&ty,5)) spawn_pickup(PK_HEALTH,0,tx*TS+8.f,ty*TS+8.f);
  for(int k=0;k<1+irnd(2);k++) if(rand_floor(&tx,&ty,5)) spawn_pickup(PK_ARMOR,0,tx*TS+8.f,ty*TS+8.f);
  for(int k=0;k<5+irnd(3);k++) if(rand_floor(&tx,&ty,5)) spawn_pickup(PK_AMMO,0,tx*TS+8.f,ty*TS+8.f);
  for(int k=0;k<2;k++) if(rand_floor(&tx,&ty,5)) spawn_pickup(PK_GRENADE,0,tx*TS+8.f,ty*TS+8.f);
  int nw=2+L/3; for(int k=0;k<nw;k++){ int w; int tries=0; do { w=1+irnd(NW-1); } while(wd[w].tier>1+(L+g.act*3)/2 && tries++<50);
    if(rand_floor(&tx,&ty,6)){ spawn_pickup(PK_WEAPON,w,tx*TS+8.f,ty*TS+8.f); for(int i=0;i<MAXPK;i++) if(pks[i].alive&&pks[i].type==PK_WEAPON&&pks[i].x==tx*TS+8.f&&pks[i].y==ty*TS+8.f){ pks[i].var=pick_loot_variant(w); pks[i].paint=irnd(NPAINT); } } }
  if(g.boss_level){ int slot=L/3; int cand[NBOSS], nc=0; for(int i=0;i<NBOSS;i++) if(boss_act[i]==g.act && boss_slot[i]==slot) cand[nc++]=i;
    g.boss_id=nc?cand[irnd(nc)]:4; g.lastboss=g.boss_id; }
  float h=g.hell;
  if(g.act==0){ g.ambr=lerpf(0.34f,0.46f,h); g.ambg=lerpf(0.34f,0.16f,h); g.ambb=lerpf(0.44f,0.12f,h); }
  else if(g.act==1){ g.ambr=lerpf(0.30f,0.30f,h); g.ambg=lerpf(0.32f,0.42f,h); g.ambb=lerpf(0.44f,0.24f,h); }
  else { if(g.gen==GEN_MINE){ g.ambr=0.15f; g.ambg=0.14f; g.ambb=0.15f; } else if(g.gen==GEN_CAVES){ g.ambr=0.12f; g.ambg=0.17f; g.ambb=0.21f; }
    else if(g.gen==GEN_DEEPCITY){ g.ambr=0.15f; g.ambg=0.25f; g.ambb=0.29f; } else { g.ambr=0.32f; g.ambg=0.33f; g.ambb=0.38f; } }
  g.card_t=2.8f; g.ambush_t=frange(DF->amb_lo+2,DF->amb_hi); music_set(MUS_LEVEL,g.act*9+g.level);
  flow_update(); g.camx=P.x-SW/2; g.camy=P.y-SH/2; g.slowmo=0; g.shake=0;
  char b[64]; snprintf(b,sizeof b,"KILL %d TO OPEN THE EXIT",g.kneed); if(g.boss_level) snprintf(b,sizeof b,"SOMETHING WAITS AT THE END..."); if(newck) snprintf(b,sizeof b,"CHECKPOINT REACHED"); set_msg(b); g.msg_t=4;
}
static void continue_level(void){
  if(!ck_valid || !can_continue()) return;
  long hs=g.hiscore; int crt=g.crt, mo=g.musicoff, lc=g.lastch;
  g=ck_g; P=ck_P; g.hiscore=hs; g.crt=crt; g.musicoff=mo; g.lastch=lc;
  P.alive=1; if(P.hp<P.maxhp*0.5f) P.hp=P.maxhp*0.5f;
  continues++; rng_s=ck_rng; music_set(MUS_SILENT,0);
  start_level(); g.state=ST_PLAY; set_msg("BACK AT THE CHECKPOINT");
}
/* start an act with a freshly chosen character: weapons and perks reset, score carries over */
static void start_act(int ch){
  g.level=1; g.gen=-1; g.lastch=ch; continues=0; player_init(ch); start_level(); g.state=ST_PLAY;
}
static void new_game(int ch){
  continues=0;
  g.level=1; g.loop=0; g.act=cd[ch].act; g.score=0; g.combo=0; g.best_combo=0; g.total_kills=0; g.gtime=0; g.shots=g.hits=0; memset(g.boss_used,0,sizeof g.boss_used); g.lastboss=-1; g.gen=-1;
  start_act(ch);
}
static void level_complete(void){
  snd(S_PORTAL,1,0,1); g.score+=(long)(1000*(g.act*9+g.level)*(1+g.loop)*DF->score);
  if(g.level>=9){ if(g.act<NACT-1){ g.state=ST_ACTCLEAR; g.card_t=0; } else { g.state=ST_WIN; if(g.diff>=2 && !unlock4){ unlock4=1; save_unlocks(); } } save_hiscore(); music_set(MUS_CALM,g.act*9+9); return; }
  int used[NPERK]={0}; for(int k=0;k<3;k++){ int p, t=0; do { p=irnd(NPERK); } while((used[p]||(p==12&&P.second_wind)) && t++<100); used[p]=1; g.perk_choices[k]=p; }
  g.sel=0; g.state=ST_PERK; music_set(MUS_CALM,g.level);
}
static void apply_perk(int p){
  P.perkc[p]++;
  switch(p){ case 0: P.maxhp+=30; P.hp=P.maxhp; break; case 1: P.m_rate*=1.15f; break; case 2: P.m_dmg*=1.18f; break; case 3: P.m_speed*=1.1f; break;
    case 4: P.m_ammo*=1.5f; for(int w=0;w<NW;w++) if(P.have[w]) P.ammo[w]=maxammo(w); break; case 5: P.vamp++; break; case 6: P.m_reload*=0.7f; break;
    case 7: P.combust=1; break; case 8: P.m_dash*=0.65f; break; case 9: P.m_combo*=1.6f; break;
    case 10: P.grenades+=2; P.m_blast*=1.3f; break; case 11: P.ricochet=1; break; case 12: P.second_wind=1; break;
    case 13: P.m_exec+=0.6f; break; case 14: P.adren++; break; case 15: P.m_scav*=1.5f; break; case 16: P.m_kick*=3; break; case 17: P.thorns++; break;
    case 18: P.m_luck=fminf(0.5f,P.m_luck+0.12f); break; case 19: P.m_magnet*=2.5f; break; case 20: P.m_mag*=1.3f; break; case 21: P.m_berserk+=0.4f; break;
    case 22: P.m_heal*=1.6f; break; case 23: P.m_spread*=0.65f; break; case 24: P.m_ignite+=0.12f; break; case 25: P.m_dashlen*=1.4f; break; }
}
static void play_update(float dt){
  if(in.pressed[K_ESC]||in.pressed[K_P]){ g.state=ST_PAUSE; snd(S_MENU,0.6f,0,1); return; }
  if(g.hitstop>0){ g.hitstop-=dt; return; }
  float ts=1; if(g.slowmo>0){ g.slowmo-=dt; ts=P.alive?0.35f:0.45f; }
  float wdt=dt*ts, pdt=(g.slowmo>0&&P.alive)?dt*0.75f:dt;
  g.t+=wdt; g.gtime+=dt; g.lvtime+=dt; noise_cd-=dt;
  p_sight=(g.act==2 && !player_in_light())?85:200;
  player_update(pdt);
  g.flowt-=dt; if(g.flowt<=0){ g.flowt=0.25f; flow_update();
    int px=(int)(P.x/TS), py=(int)(P.y/TS); for(int y=py-10;y<=py+10;y++) for(int x=px-14;x<=px+14;x++) if(x>=0&&y>=0&&x<MW&&y<MH) seen[y][x]=1; }
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive) continue; if(e->boss) boss_update(e,wdt); else enemy_update(e,wdt); }
  separate_enemies();
  sf_present=0; for(int i=0;i<MAXE;i++) if(ents[i].alive&&ents[i].faction==FAC_SF){ sf_present=1; break; }
  if(P.alive) for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->z>2||e->spawn>0) continue; float rr=e->r+5; float dx=e->x-P.x, dy=e->y-P.y; if(fabsf(dx)>rr||fabsf(dy)>rr) continue;
    float d2=dx*dx+dy*dy; if(d2>=rr*rr) continue; float d=sqrtf(d2); if(d<0.01f){ dx=-cosf(P.ang); dy=-sinf(P.ang); d=1; } float push=rr-d; dx/=d; dy/=d;
    int gh=!e->boss&&ed[e->type].look==LK_WRAITH; float ex=e->x, ey=e->y; float we=e->boss?0.15f:0.85f;
    move_ent(&e->x,&e->y,dx*push*we,dy*push*we,e->r,gh); float moved=sqrtf(sqr(e->x-ex)+sqr(e->y-ey));
    move_ent(&P.x,&P.y,-dx*(push-moved),-dy*(push-moved),5,0); }
  if(g.boss_level && !g.boss_spawned && P.x>g.ax0+8&&P.x<g.ax1-8&&P.y>g.ay0+8&&P.y<g.ay1-8){
    g.boss_spawned=1; float bx=(g.ax0+g.ax1)/2, by=(g.ay0+g.ay1)/2; if(dist(bx,by,P.x,P.y)<90){ bx=P.x<bx?g.ax1-50:g.ax0+50; }
    g.boss_idx=spawn_boss(g.boss_id,bx,by); snprintf(g.bossname,sizeof g.bossname,"%s",boss_names[g.boss_id]); snprintf(g.bosssub,sizeof g.bosssub,"%s",boss_subs[g.boss_id]);
    g.bosscard=3.0f; snd(S_ROAR,1,0,1); g.shake+=12; music_set(MUS_BOSS,g.act*9+g.level); spawn_ring(bx,by,120,0xFF2010,0.6f); spawn_smoke(bx,by,30,0x200808); }
  proj_update(wdt); part_update(wdt); hazards_update(wdt); props_update(wdt); dyer_update(wdt);
  for(int i=0;i<MAXPK;i++) if(pks[i].alive) pks[i].t+=dt;
  for(int i=0;i<MAXFT;i++) if(fts[i].alive){ fts[i].t-=dt; fts[i].y-=18*dt; if(fts[i].t<=0) fts[i].alive=0; }
  for(int i=0;i<48;i++) if(sbl[i].a>0){ sbl[i].a-=dt*0.25f; sbl[i].y+=dt*3; }
  if(g.combo_t>0){ g.combo_t-=dt; if(g.combo_t<=0) g.combo=0; }
  g.shake*=expf(-dt*9); if(g.shake>16) g.shake=16; g.redflash=fmaxf(0,g.redflash-dt*1.5f); g.msg_t-=dt; g.card_t-=dt; g.bosscard-=dt;
  if(!g.boss_level && !g.exit_open && g.kills>=g.kneed){ g.exit_open=1; set_msg("THE EXIT IS OPEN"); snd(S_PORTAL,0.9f,0,1); }
  if(!g.boss_level || g.bossdead){ g.ambush_t-=dt; if(g.ambush_t<=0 && P.alive){ g.ambush_t=frange(DF->amb_lo,DF->amb_hi); int n=2+irnd(3)+g.level/4; int type=pick_enemy_type(g.level);
      for(int t=0;t<200&&n>0;t++){ int tx=1+irnd(MW-2), ty=1+irnd(MH-2); if(tile[ty][tx]!=T_FLOOR) continue; float x=tx*TS+8.f, y=ty*TS+8.f; float d=dist(x,y,P.x,P.y); if(d<260||d>600) continue;
        if(spawn_enemy(type,x,y,1)>=0) n--; } } }
  if(g.exit_open && P.alive && dist(P.x,P.y,g.exitx,g.exity)<12){ level_complete(); return; }
  float tx=P.x+(in.mx-SW/2)*0.32f-SW/2, ty=P.y+(in.my-SH/2)*0.32f-SH/2; if(!P.alive){ tx=P.x-SW/2; ty=P.y-SH/2; }
  float k=fminf(1,dt*8); g.camx+=(tx-g.camx)*k; g.camy+=(ty-g.camy)*k;
  g.camx=clampf(g.camx,-40,MW*TS-SW+40); g.camy=clampf(g.camy,-40,MH*TS-SH+40);
  if(!P.alive && P.deadt>2.2f){ g.state=ST_DEAD; save_hiscore(); }
}
