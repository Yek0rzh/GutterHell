/* GUTTER HELL - entities, AI, bosses, player, combat */
static void set_msg(const char*s){ snprintf(g.msg,sizeof g.msg,"%s",s); g.msg_t=2.5f; }
static int los(float x0,float y0,float x1,float y1){
  float dx=x1-x0, dy=y1-y0, d=sqrtf(dx*dx+dy*dy); int n=(int)(d/6)+1; float sx=dx/n, sy=dy/n;
  for(int i=1;i<n;i++) if(wall_at(x0+sx*i,y0+sy*i)) return 0;
  return 1;
}
static int circle_blocked(float x,float y,float r,int ghost){
  if(ghost) return x<TS||y<TS||x>(MW-1)*TS||y>(MH-1)*TS;
  int tx0=(int)floorf((x-r)/TS), tx1=(int)floorf((x+r)/TS), ty0=(int)floorf((y-r)/TS), ty1=(int)floorf((y+r)/TS);
  for(int ty=ty0;ty<=ty1;ty++) for(int tx=tx0;tx<=tx1;tx++) if(is_wall(tx,ty)){
    float cx=clampf(x,(float)tx*TS,(float)tx*TS+TS), cy=clampf(y,(float)ty*TS,(float)ty*TS+TS); if(sqr(x-cx)+sqr(y-cy)<r*r) return 1; }
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive||!p->solid) continue; if(fabsf(x-p->x)>p->hw+r||fabsf(y-p->y)>p->hh+r) continue;
    float cx=clampf(x,p->x-p->hw,p->x+p->hw), cy=clampf(y,p->y-p->hh,p->y+p->hh); if(sqr(x-cx)+sqr(y-cy)<r*r) return 2; }
  return 0;
}
static int move_ent(float*x,float*y,float dx,float dy,float r,int ghost){
  int hit=0; float m=fmaxf(fabsf(dx),fabsf(dy)); int n=(int)(m/3)+1; float sx=dx/n, sy=dy/n;
  if(circle_blocked(*x,*y,r,ghost)){ *x+=dx; *y+=dy; if(wall_at(*x,*y)){ *x-=dx; *y-=dy; } return 0; }
  for(int i=0;i<n;i++){
    if(sx!=0){ if(!circle_blocked(*x+sx,*y,r,ghost)) *x+=sx; else { hit|=1; sx=0; } }
    if(sy!=0){ if(!circle_blocked(*x,*y+sy,r,ghost)) *y+=sy; else { hit|=2; sy=0; } } }
  return hit;
}

/* ---------- flow field toward player ---------- */
static void flow_update(void){
  for(int y=0;y<MH;y++) for(int x=0;x<MW;x++) flow[y][x]=32767;
  int px=(int)(P.x/TS), py=(int)(P.y/TS); if(is_wall(px,py)) return;
  int qh=0,qt=0; qbuf[qt++]=py*MAXMW+px; flow[py][px]=0;
  static const int d8[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
  while(qh<qt){ int c=qbuf[qh++], x=c%MAXMW, y=c/MAXMW; if(flow[y][x]>70) continue;
    for(int k=0;k<8;k++){ int nx=x+d8[k][0], ny=y+d8[k][1]; if(is_wall(nx,ny)||flow[ny][nx]!=32767) continue;
      if(k>=4 && (is_wall(x+d8[k][0],y)||is_wall(x,y+d8[k][1]))) continue;
      flow[ny][nx]=flow[y][x]+1; qbuf[qt++]=ny*MAXMW+nx; } }
}
static int flow_dir(float x,float y,float*dx,float*dy){
  int tx=(int)(x/TS), ty=(int)(y/TS); if(tx<0||ty<0||tx>=MW||ty>=MH) return 0;
  int best=flow[ty][tx], bx=tx, by=ty;
  static const int d8[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
  for(int k=0;k<8;k++){ int nx=tx+d8[k][0], ny=ty+d8[k][1]; if(is_wall(nx,ny)) continue; if(k>=4&&(is_wall(tx+d8[k][0],ty)||is_wall(tx,ty+d8[k][1]))) continue;
    if(flow[ny][nx]<best){ best=flow[ny][nx]; bx=nx; by=ny; } }
  if(best>=32767) return 0;
  float gx=bx*TS+8.f-x, gy=by*TS+8.f-y; float l=sqrtf(gx*gx+gy*gy); if(l<0.5f){ *dx=P.x-x; *dy=P.y-y; l=sqrtf(*dx**dx+*dy**dy)+0.01f; *dx/=l; *dy/=l; return 1; }
  *dx=gx/l; *dy=gy/l; return 1;
}

/* ---------- enemies ---------- */
static int boss_blood(int id){ return boss_bloodt[id]; }
static int fire_immune(Ent*e){ if(e->boss) return e->type==4; int lk=ed[e->type].look; return lk==LK_HOUND||lk==LK_IMP||lk==LK_DEMON||lk==LK_SKULL; }
static int pick_variant(int cls){ int n=nvars(cls); if(n<=1) return 0; if(frnd()<0.45f) return std_var(cls,g.act); return irnd(n); }
static int pick_loot_variant(int cls){ int n=nvars(cls); if(n<=1) return 0; if(P.have[cls] && frnd()<0.75f){ int c[NVAR],k=0; for(int i=0;i<n;i++) if(!(P.vhave[cls]&(1<<i))) c[k++]=i; if(k) return c[irnd(k)]; } return pick_variant(cls); }
static int spawn_enemy(int type,float x,float y,int alerted){
  for(int i=0;i<MAXE;i++) if(!ents[i].alive){ Ent*e=&ents[i]; memset(e,0,sizeof *e);
    const EnemyDef*d=&ed[type]; e->alive=1; e->type=type; e->x=x; e->y=y; e->r=d->r;
    float sc=1+g.loop*0.6f+fmaxf(0,g.level-d->lmin)*0.05f; e->hp=e->maxhp=d->hp*sc*DF->ehp;
    e->ang=frnd()*TAU; e->alerted=alerted; e->atkcd=frange(0.6f,1.6f)*d->cd; e->spawn=alerted?0.5f:0; e->think=frnd()*0.2f;
    e->dirx=cosf(e->ang); e->diry=sinf(e->ang); e->wander=0; e->alpha=1;
    e->vs=rnd(); e->faction=d->faction; e->target=-1; e->paint=irnd(NPAINT); e->dmgm=1; e->mw=-1;
    if(d->wcls>=0){ e->wv=pick_variant(d->wcls); if(d->wcls==W_AK && e->wv==V_SVD && d->atk!=A_SNIPER) e->wv=std_var(W_AK,g.act); e->dmgm=wvars[d->wcls][e->wv].dmg; if(e->dmgm>1.5f) e->dmgm=1.3f; } /* only snipers carry the SVD, and its x4 player damage is not given to enemies */
    if(d->melee>=0){ int n=0; while(n<8&&mpools[d->melee][n]>=0) n++; e->mw=mpools[d->melee][irnd(n)]; e->dmgm=mwd[e->mw].dmg; }
    return i; }
  return -1;
}
static int spawn_boss(int id,float x,float y){
  for(int i=0;i<MAXE;i++) if(!ents[i].alive){ Ent*e=&ents[i]; memset(e,0,sizeof *e);
    e->alive=1; e->boss=1; e->type=id; e->x=x; e->y=y; e->r=boss_r[id]; e->hp=e->maxhp=boss_hp[id]*(1+g.loop*0.7f)*(0.9f+g.act*0.1f)*DF->ehp; e->vs=rnd(); e->target=-1; e->faction=FAC_ENEMY;
    e->alerted=1; e->st=2.0f; e->spawn=0.8f; e->ang=atan2f(P.y-y,P.x-x); return i; }
  return -1;
}
static void alert_near(float x,float y,float r){
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(e->alive && !e->alerted && sqr(e->x-x)+sqr(e->y-y)<r*r) e->alerted=1; }
}
static float noise_cd=0;
static int dyer_try(Ent*e,float x,float y,float ang,int kind,int look,int bt,u32 skin,u32 shirt,u32 pants);
static void kill_enemy(Ent*e,float dx,float dy,int kind,float over);
static void hurt_enemy(Ent*e,float dmg,float dx,float dy,float knock,int kind){
  if(!e->alive||e->spawn>0.3f) return;
  int super_= e->boss? (e->type!=0&&e->type!=1&&e->type!=5&&e->type!=7&&e->type!=8) : ed[e->type].super_;
  float m=1; int mech=cd[P.ch].mech;
  if(dmg_src_player){ m=P.m_dmg; if(mech==2 && P.abil_t>0) m*=2.0f; if(mech==3 && super_) m*=1.4f; if(kind==DK_HOLY && super_) m*=1.5f;
    if(P.ar_buff>0) m*=1.2f; if(P.m_exec>0 && e->hp<e->maxhp*0.3f) m*=1+P.m_exec; if(P.m_berserk>0 && P.hp<P.maxhp*0.4f) m*=1+P.m_berserk; }
  if(kind==DK_FIRE && fire_immune(e)) return;
  if(!e->boss){ m*=ed[e->type].armor;
    if(ed[e->type].shield && (kind==DK_BULLET||kind==DK_PELLET) && e->stun<=0){ float l=sqrtf(dx*dx+dy*dy)+0.01f; if(-(dx*cosf(e->ang)+dy*sinf(e->ang))/l>0.45f){ m*=0.12f; spawn_sparks(e->x+cosf(e->ang)*6,e->y+sinf(e->ang)*6,-dx,-dy,4,0xFFFFFF); if(irnd(3)==0) snd_at(S_RICO,e->x,e->y,0.4f); } } }
  dmg*=m; e->hp-=dmg; e->flash=0.07f; e->alerted=1;
  float l=sqrtf(dx*dx+dy*dy);
  if(l>0.01f && knock>0){ float kb=knock/(e->boss?10.0f:fmaxf(1,e->r/6.0f)); e->vx+=dx/l*kb; e->vy+=dy/l*kb; }
  int bt=e->boss?boss_blood(e->type):ed[e->type].blood;
  if(kind!=DK_FIRE) spawn_blood(e->x,e->y,dx,dy,clampi(3+(int)(dmg/5),3,22),bt,110+knock*0.3f);
  if(kind==DK_SAW){ spawn_blood(e->x,e->y,0,0,6,bt,160); spawn_mist(e->x,e->y,2,bt); if(irnd(3)==0) spawn_gib(GIB_CHUNK,e->x,e->y,dx,dy,90,0,bt,0.8f); }
  if(irnd(3)==0 && kind!=DK_FIRE) snd_at(S_HIT,e->x,e->y,0.45f);
  if(e->hp<=0) kill_enemy(e,dx,dy,kind,-e->hp);
}
static void kill_enemy(Ent*e,float dx,float dy,int kind,float over){
  e->alive=0;
  const EnemyDef*d=e->boss?NULL:&ed[e->type];
  int bt=e->boss?boss_blood(e->type):d->blood; int look=e->boss?boss_look(e->type):d->look;
  int byp=dmg_src_player||e->boss;
  g.kills++; g.lvkills++;
  if(byp){ g.total_kills++; g.combo++; g.combo_t=3.0f*P.m_combo; if(g.combo>g.best_combo) g.best_combo=g.combo;
    int mult=1+g.combo/4; if(mult>10) mult=10; int sc=(int)((e->boss?8000:d->score)*mult*DF->score); g.score+=sc;
    char buf[28]; if(mult>1) snprintf(buf,sizeof buf,"+%d x%d",sc/mult,mult); else snprintf(buf,sizeof buf,"+%d",sc); add_ftext(e->x,e->y-10,buf,mult>4?0xFF4040:0xFFE080);
    if(P.adren) P.abil_cd-=1.0f*P.adren; }
  float l=sqrtf(dx*dx+dy*dy); if(l<0.01f){ dx=e->x-P.x; dy=e->y-P.y; l=sqrtf(dx*dx+dy*dy)+0.01f; }
  u32 skin=0x8A5A3A, shirt=d?d->c1:0x808080, pants=d?d->c2:0x404040;
  if(d && is_humanlook(look)){ Look L; make_look(d,e->vs,&L); skin=L.skin; shirt=L.shirt; pants=L.pants; }
  if(look==LK_ZOMBIE) skin=0x7A8A6A; if(look==LK_KINGPIN){ shirt=0xE8E4DC; pants=0xD8D4CC; } if(look==LK_BUTCHER){ skin=0xC89878; shirt=0xD8D0C0; }
  /* kill impact: close shotgun kills and high-caliber handgun kills throw the body back */
  float pd=dist(e->x,e->y,P.x,P.y); int sg=byp&&hit_weap>=0&&is_shotgun(hit_weap), hcal=byp&&!sg&&hit_weap>=0&&is_hical(hit_weap);
  int blast=(sg&&pd<80)||(hcal&&pd<220);
  if(blast){ g.hitstop=fmaxf(g.hitstop,0.045f); g.shake+=3; }
  int gib = kind==DK_EXPLO||kind==DK_SAW||kind==DK_RAIL||(kind==DK_PELLET&&over>12)||(sg&&pd<40)||over>35||look==LK_BLOATER||look==LK_SKULL||e->boss||frnd()<0.15f;
  if(e->boss){ for(int k=0;k<4;k++) spawn_gibs(e->x+frange(-8,8),e->y+frange(-8,8),dx,dy,bt,look,180,skin,shirt,pants);
    decal_blood(e->x,e->y,40,bt,200); g.slowmo=fmaxf(g.slowmo,2.0f); g.shake+=20; g.bossdead=1; g.exit_open=1; snd(S_ROAR,1,0,0.7f); snd(S_GIB,1,0,0.8f);
    set_msg("THE BEAST IS DEAD - FIND THE EXIT"); add_screen_blood(10);
    for(int k=0;k<4;k++) spawn_pickup(k<2?PK_BIGHEALTH:PK_AMMO,0,e->x+frange(-20,20),e->y+frange(-20,20)); spawn_pickup(PK_ARMOR,0,e->x,e->y+16);
    { int w=8+irnd(5); spawn_pickup(PK_WEAPON,w,e->x+20,e->y); for(int i=0;i<MAXPK;i++) if(pks[i].alive&&pks[i].type==PK_WEAPON&&pks[i].x==e->x+20&&pks[i].y==e->y) pks[i].var=pick_loot_variant(w);
      int cw=P.cur; spawn_pickup(PK_WEAPON,cw,e->x-20,e->y); for(int i=0;i<MAXPK;i++) if(pks[i].alive&&pks[i].type==PK_WEAPON&&pks[i].x==e->x-20&&pks[i].y==e->y){ pks[i].var=pick_loot_variant(cw); pks[i].paint=irnd(NPAINT); } }
    for(int i=0;i<MAXE;i++) if(ents[i].alive && dist(ents[i].x,ents[i].y,e->x,e->y)<300) hurt_enemy(&ents[i],9999,ents[i].x-e->x,ents[i].y-e->y,300,DK_EXPLO);
  } else if(gib){ spawn_gibs(e->x,e->y,dx,dy,bt,look,kind==DK_EXPLO?200:(sg?190:130),skin,shirt,pants); decal_blood(e->x,e->y,12,bt,30); snd_at(S_GIB,e->x,e->y,0.9f);
    if(g.hitstop<0.025f) g.hitstop=0.025f; if(dist(e->x,e->y,P.x,P.y)<45) add_screen_blood(2+irnd(3));
  } else { int headless= kind==DK_PELLET && frnd()<0.5f; float ang=atan2f(dy,dx)+PI;
    float bo=4; /* how far the body slides; blast kills drag a blood smear and splat on the wall they hit */
    if(blast){ float ux=dx/l, uy=dy/l, maxd=sg?48:30;
      for(bo=4;bo<maxd;bo+=3){ float bx=e->x+ux*bo, by=e->y+uy*bo; if(wall_at(bx+ux*5,by+uy*5)){ wall_splat(bx+ux*6,by+uy*6-4,bt,6,30); snd_at(S_SPLAT,bx,by,0.8f); break; } if(((int)bo)%6<3) decal_blood(bx,by,3,bt,6); } }
    decal_blood(e->x,e->y,6,bt,12);
    if(!headless && dyer_try(e,e->x+dx/l*bo,e->y+dy/l*bo,ang,kind,look,bt,skin,shirt,pants)){ /* still alive, barely: see dyer_update */ }
    else { draw_corpse(&floorS,e->type,e->x+dx/l*bo,e->y+dy/l*bo,ang,0,0,headless,e->vs,0.55f,0);
      Hazard*h=add_hazard(HZ_POOL,e->x+dx/l*bo,e->y+dy/l*bo,7+frnd()*7,3+frnd()*2,0,2); if(h) h->bt=bt; }
    if(headless){ spawn_gib(GIB_HEAD,e->x,e->y,dx,dy,140,skin,bt,1); spawn_blood(e->x,e->y,dx,dy,25,bt,200); }
    spawn_blood(e->x,e->y,dx,dy,14,bt,150); snd_at(irnd(2)?S_SPLAT:S_SPLAT2,e->x,e->y,0.8f); }
  if(!e->boss){
    int human = !d->super_ && look!=LK_DOG; float scav=byp?P.m_scav:1;
    if(human){ if(irnd(2)) snd_at(irnd(2)?S_SCREAM:S_SCREAM2,e->x,e->y,0.7f); } else if(look==LK_DOG) snd_at(S_BARK,e->x,e->y,0.6f); else snd_at(irnd(2)?S_GROWL:S_SCREECH,e->x,e->y,0.6f);
    if(look==LK_BLOATER){ explosion(e->x,e->y,46,36,1); for(int k=0;k<5;k++){ Hazard*h=add_hazard(HZ_ACID,e->x+frange(-26,26),e->y+frange(-26,26),12,5,8,1); (void)h; } decal_blood(e->x,e->y,30,B_GREEN,80); }
    if(look==LK_SKULL) explosion(e->x,e->y,28,d->dmg,1);
    if(d->wcls>=0 && frnd()<0.24f*scav){ Pickup*k=NULL; spawn_pickup(PK_WEAPON,d->wcls,e->x,e->y); for(int i=0;i<MAXPK;i++) if(pks[i].alive&&pks[i].type==PK_WEAPON&&pks[i].x==e->x&&pks[i].y==e->y) k=&pks[i]; if(k){ k->var=e->wv; k->paint=e->paint; } }
    else if(d->super_ && frnd()<0.05f*scav){ int w=1+irnd(NW-1); spawn_pickup(PK_WEAPON,w,e->x,e->y); for(int i=0;i<MAXPK;i++) if(pks[i].alive&&pks[i].type==PK_WEAPON&&pks[i].x==e->x&&pks[i].y==e->y){ pks[i].var=pick_loot_variant(w); pks[i].paint=irnd(NPAINT); } }
    else { float r=frnd()/scav; if(r<0.06f) spawn_pickup(PK_HEALTH,0,e->x,e->y); else if(r<0.09f) spawn_pickup(PK_ARMOR,0,e->x,e->y); else if(r<0.16f) spawn_pickup(PK_AMMO,0,e->x,e->y); else if(r<0.18f) spawn_pickup(PK_GRENADE,0,e->x,e->y); }
    if(byp && P.combust && frnd()<0.15f && look!=LK_BLOATER) explosion(e->x,e->y,40,50,0);
  }
  if(byp && P.vamp && P.alive){ P.hp=fminf(P.maxhp,P.hp+2*P.vamp); }
  /* resource loop: chainsaw kills spill ammo, fire kills give armor shards (executions give health, see try_execute) */
  if(byp && !e->boss && P.alive){
    if(hit_weap==W_CHAINSAW) for(int k=0;k<2;k++) spawn_pickup(PK_AMMO,0,e->x+frange(-8,8),e->y+frange(-8,8));
    if(kind==DK_FIRE && P.armor<100){ P.armor=fminf(100,P.armor+5); add_ftext(e->x,e->y-4,"+5 ARMOR",0x60A0FF); } }
  g.shake+=1.2f;
}

/* ---------- the dying: 20% of kills that leave the body whole, at most once per level ----------
   mode 0 = crawls away from you on its belly in jerks, mode 1 = rolls and thrashes on the spot. It can be finished off. */
static int dyer_try(Ent*e,float x,float y,float ang,int kind,int look,int bt,u32 skin,u32 shirt,u32 pants){
  if(dyer.used || e->boss || frnd()>=dyer_chance) return 0;
  if(circle_blocked(x,y,3,0)) return 0;
  if(look==LK_EYE||look==LK_SKULL||look==LK_WRAITH||look==LK_BLOATER||look==LK_SPORE) return 0; /* floaters and poppers have nothing to crawl with */
  int human=is_humanlook(look)||look==LK_ZOMBIE;
  memset(&dyer,0,sizeof dyer); dyer.alive=1; dyer.used=1; dyer.type=e->type; dyer.vs=e->vs; dyer.x=x; dyer.y=y; dyer.bt=bt; dyer.look=look;
  dyer.skin=skin; dyer.shirt=shirt; dyer.pants=pants; dyer.burn=kind==DK_FIRE;
  dyer.mode= human?(irnd(2)):(look==LK_CRAWLER||look==LK_ZOMBIE||look==LK_GHOUL||look==LK_UNDERLING||look==LK_SPIDER||look==LK_BUG?0:1);
  if(dyer.burn) dyer.mode=1; /* on fire: roll */
  dyer.life=frange(5.5f,9.0f); dyer.voice=frange(0.2f,0.6f); dyer.dir=irnd(2)?1:-1;
  dyer.ang= dyer.mode==0? atan2f(y-P.y,x-P.x)+frange(-0.6f,0.6f) : ang;
  return 1;
}
static void dyer_die(int quiet){
  if(!dyer.alive) return; dyer.alive=0;
  draw_corpse(&floorS,dyer.type,dyer.x,dyer.y,dyer.ang,0,0,0,dyer.vs,0.55f,0);
  Hazard*h=add_hazard(HZ_POOL,dyer.x,dyer.y,8+frnd()*6,3+frnd()*2,0,2); if(h) h->bt=dyer.bt;
  if(!quiet) snd_at(S_SPLAT2,dyer.x,dyer.y,0.5f);
}
/* a hit on the dying body: anything finishes it; heavy hits tear it apart */
static int dyer_hit(float x,float y,float r,float dx,float dy,int kind,float dmg){
  if(!dyer.alive || dist(x,y,dyer.x,dyer.y)>r+6) return 0;
  spawn_blood(dyer.x,dyer.y,dx,dy,14,dyer.bt,170);
  if(kind==DK_EXPLO||kind==DK_SAW||kind==DK_RAIL||dmg>=60){ dyer.alive=0; spawn_gibs(dyer.x,dyer.y,dx,dy,dyer.bt,dyer.look,170,dyer.skin,dyer.shirt,dyer.pants); decal_blood(dyer.x,dyer.y,12,dyer.bt,30); snd_at(S_GIB,dyer.x,dyer.y,0.9f); }
  else { decal_blood(dyer.x,dyer.y,8,dyer.bt,16); dyer_die(0); }
  add_ftext(dyer.x,dyer.y-10,"MERCY",0xC0C0C0);
  return 1;
}
static void dyer_update(float dt){
  if(!dyer.alive) return;
  dyer.t+=dt;
  float u=dyer.t/dyer.life, weak=1-u*u; /* fades out as it bleeds */
  float ox=dyer.x, oy=dyer.y;
  if(dyer.mode==0){ /* crawl: a pull every ~0.6 s, aiming away from the player, turning off walls */
    float pull=sinf(dyer.t*10.5f*(0.7f+0.3f*weak)); float sp=pull>0?pull*24*weak:0;
    float want=atan2f(dyer.y-P.y,dyer.x-P.x); if(dist(dyer.x,dyer.y,P.x,P.y)<140) dyer.ang=approach_ang(dyer.ang,want,0.5f*dt);
    float nx=dyer.x+cosf(dyer.ang)*sp*dt, ny=dyer.y+sinf(dyer.ang)*sp*dt;
    if(circle_blocked(nx,ny,4,0)||tile_at(nx,ny)==T_LAVA) dyer.ang+=dyer.dir*2.5f*dt; else { dyer.x=nx; dyer.y=ny; }
  } else { /* roll: thrash from side to side, drifting a little */
    float w=sinf(dyer.t*(4.5f+2*weak)); float spin=w*7*weak;
    dyer.ang+=spin*dt; float px=-sinf(dyer.ang), py=cosf(dyer.ang); float nx=dyer.x+px*spin*4.0f*dt, ny=dyer.y+py*spin*4.0f*dt;
    if(!circle_blocked(nx,ny,4,0) && tile_at(nx,ny)!=T_LAVA){ dyer.x=nx; dyer.y=ny; } }
  /* blood trail and drips */
  dyer.trail+=dist(ox,oy,dyer.x,dyer.y)+dt*2;
  if(dyer.trail>3){ dyer.trail=0; decal_blood(dyer.x+frange(-2,2),dyer.y+frange(-2,2),2.2f+frnd()*1.5f,dyer.bt,4); }
  if(irnd(14)==0) spawn_blood(dyer.x,dyer.y,frange(-1,1),frange(-1,1),2,dyer.bt,40);
  if(dyer.burn){ if(irnd(3)==0) spawn_fire(dyer.x+frange(-4,4),dyer.y+frange(-4,4),1,4); if(dyer.t>2.5f) dyer.burn=0; }
  /* cries: humans scream and gurgle, beasts growl; weaker and further apart as it fades */
  dyer.voice-=dt; if(dyer.voice<=0){ dyer.voice=frange(1.0f,2.2f)/(0.5f+0.5f*weak);
    int human=(dyer.type>=0&&dyer.type<NE)&&!ed[dyer.type].super_&&dyer.look!=LK_DOG;
    float v=0.25f+0.3f*weak;
    if(human){ snd_dist(irnd(3)==0?S_SCREAM2:S_SCREAM,dyer.x,dyer.y,v,frange(0.72f,0.9f)); }
    else if(dyer.look==LK_DOG) snd_dist(S_BARK,dyer.x,dyer.y,v,frange(0.6f,0.75f));
    else snd_dist(irnd(2)?S_GROWL:S_SCREECH,dyer.x,dyer.y,v,frange(0.6f,0.8f)); }
  if(dyer.t>=dyer.life) dyer_die(0);
}

/* enemy weapons */
static void e_shoot(Ent*e,int type,float ang,float speed,float dmg,u32 col){
  Proj*p=fire_proj(type,1,e->x+cosf(ang)*(e->r+3),e->y+sinf(ang)*(e->r+3),ang,speed*DF->ebspd,dmg*e->dmgm); if(p){ p->col=col; p->fac=e->faction; p->src=(int)(e-ents); }
}
static void e_lob(Ent*e,int type,float tx,float ty,float dmg){
  float a=atan2f(ty-e->y,tx-e->x), d=fminf(dist(e->x,e->y,tx,ty),260); float T=type==PR_FRAG?0.62f:0.67f;
  Proj*p=fire_proj(type,1,e->x,e->y,a,d/T,dmg); if(p){ p->fac=e->faction; p->src=(int)(e-ents); }
}
static void e_muzzle(Ent*e,float ang){ spawn_flash(e->x+cosf(ang)*(e->r+5),e->y+sinf(ang)*(e->r+5),24,0xFFB060,0.06f); }
static int minions_alive(void){ int n=0; for(int i=0;i<MAXE;i++) if(ents[i].alive&&!ents[i].boss) n++; return n; }
static void spawn_minion(int type,float x,float y){
  for(int t=0;t<8;t++){ float a=frnd()*TAU, r=frange(20,50); float px=x+cosf(a)*r, py=y+sinf(a)*r; if(!circle_blocked(px,py,7,0)){ int i=spawn_enemy(type,px,py,1); if(i>=0){ spawn_smoke(px,py,6,0x301818); } return; } }
}
static void ranged_move(Ent*e,const EnemyDef*d,float dx,float dy,float dd,float*mx,float*my){
  float pref=d->range*0.6f; float ux=dx/dd, uy=dy/dd;
  if(dd>pref*1.3f){ *mx=ux; *my=uy; }
  else if(dd<pref*0.55f){ *mx=-ux; *my=-uy; }
  else { e->t2-=0.016f; if(e->t2<=0){ e->t2=frange(0.8f,2.0f); e->cnt=irnd(2)?1:-1; } *mx=-uy*e->cnt*0.8f; *my=ux*e->cnt*0.8f; }
}
static int sf_present=0;
static float p_sight=200; /* how far an unaware foe spots you; shrinks in the dark of act III (play.c) */
static void hit_target(Ent*e,float dmg,int kind){
  dmg*=e->dmgm;
  if(e->target>=0 && ents[e->target].alive){ Ent*t=&ents[e->target]; dmg_src_player=0; hurt_enemy(t,dmg,t->x-e->x,t->y-e->y,120,kind); dmg_src_player=1; if(t->alive){ t->target=(int)(e-ents); t->retarget=4; } return; }
  if(P.alive && P.inv<=0 && P.dash_t<=0 && P.thorns){ dmg_src_player=1; hurt_enemy(e,20.0f*P.thorns,e->x-P.x,e->y-P.y,200,DK_MELEE); }
  if(e->alive) hurt_player(dmg,e->x,e->y,kind);
}
static void choose_target(Ent*e){
  if(e->target>=0 && (!ents[e->target].alive || ents[e->target].spawn>0)) e->target=-1;
  if(!sf_present) { if(e->retarget<=0) e->target=-1; return; }
  if(e->faction==FAC_SF){ float best=P.alive?dist(e->x,e->y,P.x,P.y):1e9f; int bi=-1;
    for(int i=0;i<MAXE;i++){ Ent*o=&ents[i]; if(!o->alive||o->boss||o->faction==FAC_SF||o->spawn>0) continue; float d=dist(e->x,e->y,o->x,o->y)*(ed[o->type].super_?0.85f:1.6f); if(d<best && d<300 && los(e->x,e->y,o->x,o->y)){ best=d; bi=i; } }
    e->target=bi; if(bi>=0) e->alerted=1; }
  else if(e->retarget<=0){ e->target=-1; if(e->boss) return; /* mutants turn on soldiers that are much closer than you */
    float best=P.alive?dist(e->x,e->y,P.x,P.y)*0.6f:1e9f; for(int i=0;i<MAXE;i++){ Ent*o=&ents[i]; if(!o->alive||o->faction!=FAC_SF||o->spawn>0) continue; float d=dist(e->x,e->y,o->x,o->y); if(d<best && d<220 && los(e->x,e->y,o->x,o->y)){ best=d; e->target=i; } }
    if(e->target>=0) e->alerted=1; }
}
static void enemy_update(Ent*e,float dt){
  const EnemyDef*d=&ed[e->type];
  e->retarget-=dt;
  if(e->spawn>0){ e->spawn-=dt*2; if(e->spawn<0) e->spawn=0; return; }
  e->flash-=dt; if(e->stun>0) e->stun-=dt; e->atkcd-=dt*DF->erate; e->st-=dt;
  if(e->burn>0 && fire_immune(e)){ e->burn=0; e->heat=0; } /* fire-proof demons no longer take burn ticks */
  if(e->heat>0) e->heat=fmaxf(0,e->heat-0.8f*dt);
  if(e->burn>0){ e->burn-=dt; if(irnd(3)==0||frnd()<e->heat*0.15f) spawn_fire(e->x,e->y,1+(int)(e->heat*0.5f),8); e->hp-=(14+7*e->heat)*dt; /* burn stacks: 14/s, up to 56/s at 6 heat */
    if(e->heat>=4 && frnd()<dt*2) for(int j=0;j<MAXE;j++){ Ent*o=&ents[j]; if(o==e||!o->alive||o->boss||fire_immune(o)) continue; if(dist(o->x,o->y,e->x,e->y)<e->r+o->r+8){ o->heat=fminf(6,o->heat+1); o->burn=fmaxf(o->burn,1.5f+0.4f*o->heat); } }
    if(e->hp<=0){ kill_enemy(e,0,0,DK_FIRE,0); return; } }
  int ghost = d->look==LK_WRAITH;
  e->think-=dt;
  if(e->think<=0) choose_target(e);
  int tent = e->target>=0 && ents[e->target].alive; float TX=tent?ents[e->target].x:P.x, TY=tent?ents[e->target].y:P.y; int talive=tent||P.alive;
  float dx=TX-e->x, dy=TY-e->y, dd=sqrtf(dx*dx+dy*dy)+0.001f;
  if(e->think<=0){ e->think=frange(0.1f,0.22f);
    e->hasLOS = talive && dd<430 && (ghost?dd<260:los(e->x,e->y,TX,TY));
    if(!e->alerted && P.alive && ((e->hasLOS && dd<p_sight) || dd<(p_sight<200?32:50) || (ghost&&dd<260))){ e->alerted=1; alert_near(e->x,e->y,100);
      if(d->look==LK_DOG||d->look==LK_HOUND) snd_at(S_BARK,e->x,e->y,0.5f); else if(d->super_ && irnd(2)) snd_at(S_GROWL,e->x,e->y,0.5f); }
    if(e->hasLOS){ e->lx=TX; e->ly=TY; } }
  float speed=d->speed; if(tile_at(e->x,e->y)==T_SLUDGE) speed*=0.6f;
  float mx=0,my=0; float ux=dx/dd, uy=dy/dd; int face_player=0;
  #define CHASE() do{ if((e->hasLOS&&dd<300)||tent){ mx=ux; my=uy; } else if(!flow_dir(e->x,e->y,&mx,&my)){ mx=ux; my=uy; } }while(0)
  if(!talive){ e->alerted=0; }
  if(e->stun>0){ }
  else if(e->heat>=4 && e->burn>0){ e->t3-=dt; if(e->t3<=0){ e->t3=frange(0.3f,0.6f); float a=frnd()*TAU; e->dirx=cosf(a); e->diry=sinf(a); } mx=e->dirx; my=e->diry; speed*=1.25f; } /* engulfed: panics, runs around, spreads the fire */
  else if(!e->alerted){ e->wander=(int)(e->wander)-0; e->t3-=dt; if(e->t3<=0){ e->t3=frange(1.5f,4); float a=frnd()*TAU; e->dirx=cosf(a); e->diry=sinf(a); if(irnd(3)==0){ e->dirx=e->diry=0; } }
    mx=e->dirx*0.35f; my=e->diry*0.35f; }
  else switch(d->atk){
    case A_MELEE:
      if(e->state==2){ mx=-ux; my=-uy; speed*=0.8f; if(e->st<=0) e->state=0; face_player=1; break; }
      if(ghost){ mx=ux; my=uy; } else CHASE();
      if(dd<d->range+e->r+1 && e->hasLOS){ mx=-uy*0.25f*(e->cnt?1:-1); my=ux*0.25f*(e->cnt?1:-1); }
      if(d->look==LK_GHOUL && e->hasLOS && dd<90 && e->state==0 && e->atkcd<0.2f){ e->state=1; e->st=0.3f; }
      if(e->state==1){ speed*=2.3f; if(e->st<=0) e->state=0; }
      if(dd<d->range+e->r+5 && e->atkcd<=0){ hit_target(e,d->dmg,DK_MELEE); if(!e->alive) return; e->atkcd=d->cd; snd_at(d->look==LK_DOG?S_BARK:S_KICK,e->x,e->y,0.5f);
        if(d->look==LK_DOG||d->look==LK_GHOUL||d->look==LK_HOUND){ e->state=2; e->st=frange(0.25f,0.45f); } e->cnt=irnd(2); }
      face_player=e->hasLOS; break;
    case A_PISTOL: case A_SHOTGUN: case A_SMG: case A_FIREBALL:
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1;
        if(e->burst>0 && e->st<=0){ float a=atan2f(dy,dx)+frange(-0.14f,0.14f); e_shoot(e,PR_EBULLET,a,250,d->dmg,0); e_muzzle(e,a); snd_at(S_ESHOT,e->x,e->y,0.45f); e->burst--; e->st=0.085f; }
        else if(e->atkcd<=0 && dd<d->range*1.15f){ e->atkcd=d->cd*frange(0.8f,1.25f); float a=atan2f(dy,dx);
          if(d->atk==A_PISTOL){ a+=frange(-0.08f,0.08f)*(d->wcls>=0?wvars[d->wcls][e->wv].spread:1); e_shoot(e,PR_EBULLET,a,260,d->dmg,0); e_muzzle(e,a); snd_at(S_ESHOT,e->x,e->y,0.6f); }
          else if(d->atk==A_SHOTGUN){ int n=d->look==LK_BRUTE?7:5; for(int k=0;k<n;k++) e_shoot(e,PR_EBULLET,a+frange(-0.32f,0.32f),frange(210,260),d->dmg,0); e_muzzle(e,a); snd_at(S_SHOTGUN,e->x,e->y,0.55f); }
          else if(d->atk==A_SMG){ e->burst=d->wcls==W_MINIGUN?14:6; e->st=0; }
          else { e_shoot(e,PR_FIREBALL,a,125,d->dmg,0); snd_at(S_FIREBALL,e->x,e->y,0.6f); } } }
      else CHASE();
      break;
    case A_MOLOTOV:
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1;
        if(e->atkcd<=0 && dd<d->range){ e->atkcd=d->cd*frange(0.8f,1.2f); e_lob(e,PR_MOLOTOV,TX+(tent?0:P.vx*0.4f),TY+(tent?0:P.vy*0.4f),d->dmg); snd_at(S_THROW,e->x,e->y,0.6f); } }
      else CHASE(); break;
    case A_GRENADE:
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1;
        if(e->atkcd<=0 && dd<d->range){ e->atkcd=d->cd*frange(0.8f,1.2f); float a=atan2f(dy,dx), dl=fminf(dd,240);
          Proj*p=fire_proj(PR_FRAG,1,e->x,e->y,a,dl/0.62f,d->dmg); if(p){ p->fac=e->faction; p->src=(int)(e-ents); if(d->wcls<0) p->col=0xB02010; } snd_at(d->wcls>=0?S_GLAUNCH:S_THROW,e->x,e->y,0.6f); } }
      else CHASE(); break;
    case A_SPEAR:
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1;
        if(dd<d->range*0.3f && e->atkcd<=0){ hit_target(e,d->dmg,DK_MELEE); if(!e->alive) return; e->atkcd=d->cd*0.6f; }
        else if(e->atkcd<=0 && dd<d->range){ e->atkcd=d->cd*frange(0.8f,1.2f); e_shoot(e,PR_SPEAR,atan2f(dy,dx)+frange(-0.05f,0.05f),240,d->dmg,0); snd_at(S_THROW,e->x,e->y,0.7f); } }
      else CHASE(); break;
    case A_SNIPER:
      if(e->state==1){ face_player=1; if(!e->hasLOS){ e->state=0; break; } if(e->st<=0){ float a=atan2f(dy,dx); e_shoot(e,PR_EBULLET,a,700,d->dmg,0); e_muzzle(e,a); snd_at(S_RIFLE,e->x,e->y,0.8f); e->state=0; e->atkcd=d->cd; } break; }
      if(e->hasLOS && dd<d->range){ face_player=1; if(dd<120){ mx=-ux; my=-uy; } if(e->atkcd<=0){ e->state=1; e->st=1.1f; } }
      else CHASE(); break;
    case A_LEAP:
      if(e->state==1){ e->z+=e->vz*dt; e->vz-=500*dt; if(dd<e->r+8 && e->cnt==0){ hit_target(e,d->dmg,DK_MELEE); if(!e->alive) return; e->cnt=1; }
        move_ent(&e->x,&e->y,e->dirx*300*dt,e->diry*300*dt,e->r,0); if(e->z<=0){ e->z=0; e->state=0; e->atkcd=d->cd; } e->anim+=dt*20; return; }
      CHASE(); face_player=e->hasLOS;
      if(e->hasLOS && dd<d->range+30 && e->atkcd<=0){ e->state=1; e->vz=150; e->z=0.1f; e->dirx=ux; e->diry=uy; e->cnt=0; snd_at(S_SCREECH,e->x,e->y,0.4f); }
      break;
    case A_EXPLODE:
      if(e->state==1){ speed*=0.2f; mx=ux; my=uy; if(e->st<=0){ kill_enemy(e,0,0,DK_EXPLO,99); return; } break; }
      CHASE(); if(dd<d->range+e->r){ e->state=1; e->st=0.7f; snd_at(S_GROWL,e->x,e->y,0.8f); } break;
    case A_BREATH:
      if(e->state==1){ face_player=1; speed*=0.3f; mx=ux; my=uy; e->t2-=dt; if(e->t2<=0){ e->t2=0.04f; float a=e->ang+frange(-0.25f,0.25f); e_shoot(e,PR_EFLAME,a,200,d->dmg,0); }
        if(e->st<=0){ e->state=0; e->atkcd=d->cd; } break; }
      CHASE(); face_player=e->hasLOS; if(e->hasLOS && dd<d->range+10 && e->atkcd<=0){ e->state=1; e->st=0.8f; snd_at(S_FIREBALL,e->x,e->y,0.7f); } break;
    case A_TELEFIRE:
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1; }
      else CHASE();
      if(e->atkcd<=0 && dd<d->range*1.2f){ e->atkcd=d->cd*frange(0.8f,1.2f);
        if(frnd()<0.4f || !e->hasLOS){ for(int t=0;t<20;t++){ float a=frnd()*TAU, r=frange(70,150); float px=P.x+cosf(a)*r, py=P.y+sinf(a)*r;
            if(!circle_blocked(px,py,e->r,0) && los(px,py,P.x,P.y)){ spawn_smoke(e->x,e->y,10,0x401010); spawn_flash(e->x,e->y,30,0xFF6010,0.2f); e->x=px; e->y=py; spawn_smoke(px,py,10,0x401010); snd_at(S_SCREECH,px,py,0.5f); break; } } }
        else { float a=atan2f(dy,dx); for(int k=-1;k<=1;k+=2) e_shoot(e,PR_FIREBALL,a+k*0.18f,170,d->dmg,0); snd_at(S_FIREBALL,e->x,e->y,0.6f); } }
      break;
    case A_ACID:
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1;
        if(e->atkcd<=0 && dd<d->range){ e->atkcd=d->cd; for(int k=0;k<3;k++) e_lob(e,PR_ACID,P.x+frange(-22,22),P.y+frange(-22,22),d->dmg); snd_at(S_SPLAT2,e->x,e->y,0.5f); } }
      else CHASE(); break;
    case A_LASER:
      if(e->state==1){ face_player=1; if(e->st<=0){ e->state=2; e->st=0.9f; snd_at(S_LASER,e->x,e->y,0.9f); } break; }
      if(e->state==2){ e->ang=approach_ang(e->ang,atan2f(dy,dx),1.1f*dt);
        float ex=e->x, ey=e->y, ca=cosf(e->ang), sa=sinf(e->ang); float L=0; while(L<400 && !wall_at(ex+ca*L,ey+sa*L)) L+=4;
        e->tx=ex+ca*L; e->ty=ey+sa*L;
        float px=P.x-ex, py=P.y-ey; float t=px*ca+py*sa; if(t>0&&t<L){ float pd=fabsf(px*(-sa)+py*ca); if(pd<6) hurt_player(45*dt,ex,ey,DK_FIRE); }
        if(irnd(2)) spawn_sparks(e->tx,e->ty,-ca,-sa,1,0x80FF80);
        if(e->st<=0){ e->state=0; e->atkcd=d->cd; } return; }
      if(e->hasLOS && dd<d->range*1.3f){ ranged_move(e,d,dx,dy,dd,&mx,&my); face_player=1; if(e->atkcd<=0 && dd<d->range){ e->state=1; e->st=0.8f; } }
      else CHASE(); break;
    case A_CHARGE:
      if(e->state==1){ face_player=1; speed=0; if(e->st<=0){ e->state=2; e->st=0.9f; e->dirx=cosf(e->ang); e->diry=sinf(e->ang); } break; }
      if(e->state==2){ int hit=move_ent(&e->x,&e->y,e->dirx*340*dt,e->diry*340*dt,e->r,0); e->anim+=dt*24;
        if(dd<e->r+9 && e->cnt==0){ int tp=!tent; hit_target(e,d->dmg,DK_MELEE); if(!e->alive) return; if(tp){ P.vx+=e->dirx*300; P.vy+=e->diry*300; } e->cnt=1; }
        if(hit){ e->stun=1.0f; g.shake+=5; spawn_debris(e->x+e->dirx*e->r,e->y+e->diry*e->r,10,0x404040); snd_at(S_KICK,e->x,e->y,1); e->state=0; e->atkcd=d->cd; }
        if(e->st<=0){ e->state=0; e->atkcd=d->cd; } return; }
      CHASE(); face_player=e->hasLOS;
      if(dd<e->r+14 && e->t2<=0){ hit_target(e,18,DK_MELEE); if(!e->alive) return; e->t2=1.0f; } e->t2-=dt;
      if(e->hasLOS && dd<240 && dd>40 && e->atkcd<=0){ e->state=1; e->st=0.55f; e->cnt=0; snd_at(S_ROAR,e->x,e->y,0.6f); }
      break;
    case A_KAMIKAZE:
      CHASE(); face_player=1; if(dd<d->range+e->r){ kill_enemy(e,0,0,DK_EXPLO,99); return; }
      if(irnd(2)) spawn_fire(e->x-cosf(e->ang)*4,e->y-sinf(e->ang)*4,1,6); break;
  }
  #undef CHASE
  float tvx=mx*speed, tvy=my*speed; float acc=e->stun>0?3:9;
  if(e->kickt>0){ e->kickt-=dt; acc=1.2f; }
  e->vx+=(tvx-e->vx)*fminf(1,acc*dt); e->vy+=(tvy-e->vy)*fminf(1,acc*dt);
  float kvx=e->vx, kvy=e->vy;
  int hitw=move_ent(&e->x,&e->y,e->vx*dt,e->vy*dt,e->r,ghost);
  if(e->kickt>0 && tile_at(e->x,e->y)==T_LAVA){ /* kicked into lava / toxic waste / ichor: dead on the spot */
    static const char*lw[3]={"TOASTED! +100","MELTED! +100","DROWNED! +100"}; int a=clampi(g.act,0,2);
    if(a==0){ spawn_fire(e->x,e->y,14,10); spawn_smoke(e->x,e->y,8,0x302018); } else spawn_mist(e->x,e->y,12,a==1?B_GREEN:B_DARK);
    snd_at(S_FLAME,e->x,e->y,0.9f); snd_at(S_SCREAM2,e->x,e->y,0.8f); add_ftext(e->x,e->y-12,lw[a],0xFFA030); g.score+=100;
    hurt_enemy(e,e->hp+9999,0,0,0,a==0?DK_FIRE:DK_ACID); if(!e->alive) return; }
  if(e->kickt>0){ float ks=sqrtf(kvx*kvx+kvy*kvy);
    if(hitw && ks>140){ float ux2=kvx/ks, uy2=kvy/ks; wall_splat(e->x+ux2*e->r,e->y+uy2*e->r-4,ed[e->type].blood,6,30); spawn_blood(e->x,e->y,-ux2,-uy2,10,ed[e->type].blood,120);
      g.shake+=3; snd_at(S_SPLAT,e->x,e->y,0.8f); e->kickt=0; if(hitw&1) e->vx=-e->vx*0.3f; if(hitw&2) e->vy=-e->vy*0.3f; e->stun=fmaxf(e->stun,0.8f);
      hurt_enemy(e,25+ks*0.06f,-ux2,-uy2,0,DK_MELEE); if(!e->alive) return; }
    else if(ks>140) for(int j=0;j<MAXE;j++){ Ent*o=&ents[j]; if(o==e||!o->alive||o->spawn>0) continue; float rr=o->r+e->r; if(sqr(o->x-e->x)+sqr(o->y-e->y)>rr*rr) continue;
      hurt_enemy(o,18,kvx,kvy,260,DK_MELEE); if(o->alive) o->stun=fmaxf(o->stun,0.5f); hurt_enemy(e,10,-kvx,-kvy,0,DK_MELEE);
      if(o->alive && e->alive && (o->faction==FAC_SF)!=(e->faction==FAC_SF) && !o->boss){ o->target=(int)(e-ents); o->retarget=6; e->target=(int)(o-ents); e->retarget=6; add_ftext(o->x,o->y-14,"PROVOKED!",0xFFD040); g.score+=50; } /* kick a soldier into a mutant (or back): they settle it between themselves */ snd_at(S_KICK,e->x,e->y,0.8f); g.shake+=2; e->kickt=0; e->vx*=0.4f; e->vy*=0.4f; break; }
    if(!e->alive) return; }
  float vs=sqrtf(e->vx*e->vx+e->vy*e->vy);
  if(face_player) e->ang=approach_ang(e->ang,atan2f(dy,dx),10*dt); else if(vs>5) e->ang=approach_ang(e->ang,atan2f(e->vy,e->vx),8*dt);
  e->anim+=vs*dt*0.25f;
}

/* ---------- bosses ---------- */
static void boss_generic(Ent*e,float dt){
  const BossAI*b=&bai[e->type];
  e->flash-=dt; e->st-=dt; e->atkcd-=dt; e->t2-=dt;
  float dx=P.x-e->x, dy=P.y-e->y, dd=sqrtf(dx*dx+dy*dy)+0.01f, ux=dx/dd, uy=dy/dd, pa=atan2f(dy,dx);
  if(e->phase==0 && e->hp<e->maxhp*0.5f){ e->phase=1; set_msg("IT'S ANGRY"); snd(S_ROAR,1,0,0.85f); g.shake+=10; spawn_ring(e->x,e->y,80,0xFF3010,0.5f); }
  float rate=e->phase?1.35f:1.0f; float speed=b->speed*rate, mx=0, my=0;
  if(!P.alive) e->state=0;
  if(e->state==0 && e->st<=0 && P.alive){
    for(int tries=0;tries<4;tries++){ e->state=1+irnd(b->nat); int at=b->at[e->state-1]; if(at==BA_SUMMON && minions_alive()>8) continue; if(at==BA_SLAM && dd>110) continue; break; }
    e->cnt=0; e->t3=0; int at=b->at[e->state-1];
    static const float dur[14]={2.4f,1.0f,1.0f,9,1.4f,1.6f,1.2f,1.2f,0.5f,1.4f,0.9f,3.0f,1.4f,1.0f}; e->st=dur[at];
    if(at==BA_CHARGE){ e->cnt=2+e->phase; e->t3=0.45f; } }
  int at=e->state?b->at[e->state-1]:-1;
  if(b->pref>0){ if(dd>b->pref*1.3f){ mx=ux; my=uy; } else if(dd<b->pref*0.6f){ mx=-ux; my=-uy; } else { mx=-uy*0.7f; my=ux*0.7f; } } else { mx=ux; my=uy; }
  if(dd<e->r+12 && e->atkcd<=0){ hurt_player(b->melee,e->x,e->y,DK_MELEE); e->atkcd=1.0f; snd_at(S_KICK,e->x,e->y,1); P.vx+=ux*200; P.vy+=uy*200; }
  u32 dyn = (e->type==5||e->type==9)?0xB02010:0;
  switch(at){
    case BA_SPRAY: if(e->t3<=0){ e->t3=e->phase?0.045f:0.065f; float a=pa+sinf(g.t*4)*0.35f+frange(-0.06f,0.06f); e_shoot(e,PR_EBULLET,a,280,7,0); e_muzzle(e,a); snd_at(S_MINIGUN,e->x,e->y,0.5f); } e->t3-=dt; speed*=0.4f; break;
    case BA_LOB: if(e->cnt==0){ e->cnt=1; for(int k=0;k<3+e->phase*2;k++){ float tx=P.x+frange(-45,45), ty=P.y+frange(-45,45); float a=atan2f(ty-e->y,tx-e->x), dl=fminf(dist(e->x,e->y,tx,ty),260);
          Proj*p=fire_proj(b->lobtype,1,e->x,e->y,a,dl/(b->lobtype==PR_FRAG?0.62f:0.67f),b->lobtype==PR_FRAG?40:10); if(p){ p->col=dyn; p->fac=FAC_ENEMY; p->src=(int)(e-ents); } } snd_at(S_THROW,e->x,e->y,0.8f); } break;
    case BA_SUMMON: if(e->cnt==0){ e->cnt=1; static const char*shout[NBOSS]={0,0,0,0,0,"\"GET 'EM, BOYS!\"",0,"\"SQUAD, ENGAGE.\"","\"OMON, FORWARD!\"","\"BACK TO WORK!\"",0};
        if(shout[e->type]) set_msg(shout[e->type]); else snd_at(S_SCREECH,e->x,e->y,1); for(int k=0;k<3+e->phase;k++) spawn_minion(b->summon[irnd(3)],e->x,e->y); } break;
    case BA_CHARGE: speed=0;
      if(e->t3>0){ e->t3-=dt; e->ang=approach_ang(e->ang,pa,12*dt); e->dirx=cosf(e->ang); e->diry=sinf(e->ang); e->t2=0.7f; }
      else { int hit=move_ent(&e->x,&e->y,e->dirx*360*dt,e->diry*360*dt,e->r,0); e->anim+=dt*24; if(e->type==7) spawn_fire(e->x-e->dirx*8,e->y-e->diry*8,1,6);
        if(dd<e->r+9 && e->atkcd<=0){ hurt_player(b->melee+8,e->x,e->y,DK_MELEE); P.vx+=e->dirx*350; P.vy+=e->diry*350; e->atkcd=0.8f; }
        if(hit||e->t2<=0){ if(hit){ g.shake+=6; spawn_debris(e->x,e->y,14,0x404040); snd_at(S_KICK,e->x,e->y,1); } e->cnt--; e->t3=0.45f; if(e->cnt<=0){ e->state=0; e->st=0.9f; } } }
      if(e->cnt>0) e->st=1; break;
    case BA_FAN: if(e->cnt<2 && e->t3<=0){ e->t3=0.45f; e->cnt++; for(int k=0;k<7+e->phase*2;k++) e_shoot(e,PR_EBULLET,pa+frange(-0.35f,0.35f),frange(220,260),8,0); e_muzzle(e,pa); snd_at(S_SAWED,e->x,e->y,0.8f); } e->t3-=dt; break;
    case BA_RING: if(e->cnt<2+e->phase && e->t3<=0){ e->t3=0.5f; e->cnt++; for(int k=0;k<18;k++){ float a=k*TAU/18+e->cnt*0.17f; Proj*p=fire_proj(b->ringtype,1,e->x,e->y,a,b->ringtype==PR_ACID?150:120,10); if(p){ p->col=b->pcol; p->fac=FAC_ENEMY; p->src=(int)(e-ents); } }
        snd_at(b->ringtype==PR_ACID?S_SPLAT2:S_FIREBALL,e->x,e->y,1); } e->t3-=dt; speed*=0.3f; break;
    case BA_ARTY: if(e->cnt==0){ e->cnt=1; for(int k=0;k<8+e->phase*4;k++) add_hazard(HZ_METEOR,P.x+frange(-90,90)*(k>0),P.y+frange(-90,90)*(k>0),24,frange(1.0f,1.9f),28,1); set_msg(e->type==7?"\"FIRE MISSION, DANGER CLOSE!\"":"THE CEILING GIVES WAY"); } break;
    case BA_SPIKES: if(e->cnt==0){ e->cnt=1; for(int k=0;k<5+e->phase*3;k++) add_hazard(e->type==9?HZ_METEOR:HZ_TENTACLE,P.x+frange(-60,60)*(k>0),P.y+frange(-60,60)*(k>0),18,1.0f+k*0.08f,22,1); } break;
    case BA_TELEPORT: if(e->cnt==0){ e->cnt=1; for(int t=0;t<30;t++){ float px=frange(g.ax0+30,g.ax1-30), py=frange(g.ay0+30,g.ay1-30); if(dist(px,py,P.x,P.y)>110 && !circle_blocked(px,py,e->r,0)){
          spawn_flash(e->x,e->y,50,b->pcol?b->pcol:0xFF40C0,0.3f); spawn_smoke(e->x,e->y,10,0x102028); e->x=px; e->y=py; spawn_flash(px,py,50,b->pcol?b->pcol:0xFF40C0,0.3f); snd_at(S_PORTAL,px,py,0.6f); break; } } } break;
    case BA_BREATH: speed*=0.25f; if(e->t3<=0){ e->t3=0.11f; e_lob(e,PR_ACID,P.x+frange(-16,16),P.y+frange(-16,16),9); } e->t3-=dt; break;
    case BA_SLAM: if(e->cnt==0){ e->cnt=1; add_hazard(HZ_WAVE,e->x,e->y,130,0.8f,26,1); g.shake+=8; snd_at(S_EXPLO,e->x,e->y,0.7f); spawn_debris(e->x,e->y,20,0x404040); } break;
    case BA_SPIRAL: speed=0; if(e->t3<=0){ e->t3=0.08f; int n=e->phase?6:4; e->tx+=0.23f; for(int k=0;k<n;k++){ Proj*p=fire_proj(PR_ORB,1,e->x,e->y,e->tx+k*TAU/n,110,10); if(p){ p->col=b->pcol?b->pcol:0xFF40C0; p->fac=FAC_ENEMY; p->src=(int)(e-ents); } } } e->t3-=dt; break;
    case BA_ROCKETS: if(e->t3<=0 && e->cnt<3){ e->t3=0.4f; e->cnt++; Proj*p=fire_proj(PR_ROCKET,1,e->x,e->y,pa+frange(-0.15f,0.15f),150,40); if(p){ p->fac=FAC_ENEMY; p->src=(int)(e-ents); } snd_at(S_ROCKET,e->x,e->y,0.8f); } e->t3-=dt; break;
    case BA_GAS: if(e->cnt==0){ e->cnt=1; set_msg("\"GAS! GAS! GAS!\""); for(int k=0;k<6;k++) e_lob(e,PR_ACID,P.x+frange(-50,50),P.y+frange(-50,50),8); snd_at(S_THROW,e->x,e->y,1); } break;
  }
  if(e->state!=0 && e->st<=0 && at!=BA_CHARGE){ e->state=0; e->st=(e->phase?0.6f:1.0f)*frange(0.7f,1.2f); }
  float tvx=mx*speed, tvy=my*speed; e->vx+=(tvx-e->vx)*fminf(1,6*dt); e->vy+=(tvy-e->vy)*fminf(1,6*dt);
  move_ent(&e->x,&e->y,e->vx*dt,e->vy*dt,e->r,0);
  if(at!=BA_CHARGE) e->ang=approach_ang(e->ang,pa,5*dt);
  e->anim+=sqrtf(e->vx*e->vx+e->vy*e->vy)*dt*0.2f;
}
static void boss_update(Ent*e,float dt){
  if(e->spawn>0){ e->spawn-=dt; if(e->spawn<0) e->spawn=0; return; }
  if(e->type>=5){ boss_generic(e,dt); return; }
  e->flash-=dt; e->st-=dt; e->t2-=dt; e->atkcd-=dt;
  float dx=P.x-e->x, dy=P.y-e->y, dd=sqrtf(dx*dx+dy*dy)+0.01f, ux=dx/dd, uy=dy/dd, pa=atan2f(dy,dx);
  if(e->phase==0 && e->hp<e->maxhp*0.5f){ e->phase=1; set_msg("IT'S ANGRY"); snd(S_ROAR,1,0,0.85f); g.shake+=10; spawn_ring(e->x,e->y,80,0xFF3010,0.5f); }
  if(e->type==4 && e->phase==1 && e->hp<e->maxhp*0.2f){ e->phase=2; set_msg("BAAL UNLEASHES HELL"); snd(S_ROAR,1,0,0.6f); }
  float rate=e->phase?1.4f:1.0f; float speed=0, mx=0, my=0; int id=e->type;
  if(!P.alive){ e->state=0; }
  /* choose new attack */
  if(e->state==0 && e->st<=0 && P.alive){
    int r=irnd(id==4?5:4); e->state=1+r; e->cnt=0; e->t3=0;
    switch(id){
      case 0: e->st=(r==0?2.6f:(r==1?1.0f:(r==2?1.0f:1.6f))); if(r==3&&!e->phase) e->state=1; if(r==2&&minions_alive()>8) e->state=1; break;
      case 1: e->st=(r==0?2.2f:(r==1?0.8f:(r==2?0.6f:0.9f))); if(r==3&&dd>90) e->state=1; break;
      case 2: e->st=(r==0?0.9f:(r==1?1.2f:(r==2?1.4f:1.2f))); if(r==0&&minions_alive()>10) e->state=2; break;
      case 3: e->st=(r==0?3.0f:(r==1?1.2f:(r==2?0.9f:0.4f))); if(r==2&&minions_alive()>6) e->state=1; break;
      case 4: e->st=(r==0?1.8f:(r==1?1.4f:(r==2?1.6f:(r==3?1.0f:1.3f)))); if(r==3&&minions_alive()>9) e->state=2; break; }
    if(id==1&&e->state==1){ e->cnt=e->phase?4:3; e->t3=0.4f; }
  }
  int s=e->state;
  switch(id){
    case 0: /* DON MARROW */
      if(dd>170){ mx=ux; my=uy; } else if(dd<90){ mx=-ux; my=-uy; } else { mx=-uy*0.7f; my=ux*0.7f; } speed=40*rate;
      if(s==1){ if(e->t3<=0){ e->t3=e->phase?0.045f:0.065f; float a=pa+sinf(g.t*4)*0.35f+frange(-0.06f,0.06f); e_shoot(e,PR_EBULLET,a,280,7,0); e_muzzle(e,a); snd_at(S_MINIGUN,e->x,e->y,0.5f); } e->t3-=dt; speed*=0.4f; }
      if(s==2 && e->cnt==0){ e->cnt=1; for(int k=0;k<3+e->phase*2;k++) e_lob(e,PR_FRAG,P.x+frange(-40,40),P.y+frange(-40,40),40); snd_at(S_THROW,e->x,e->y,0.8f); }
      if(s==3 && e->cnt==0){ e->cnt=1; set_msg("\"GET HIM, BOYS!\""); for(int k=0;k<3+e->phase;k++) spawn_minion(irnd(3)?irnd(2):3,e->x,e->y); }
      if(s==4){ if(e->t3<=0 && e->cnt<3){ e->t3=0.4f; e->cnt++; Proj*p=fire_proj(PR_ROCKET,1,e->x,e->y,pa+frange(-0.15f,0.15f),150,45); (void)p; snd_at(S_ROCKET,e->x,e->y,0.8f); } e->t3-=dt; }
      break;
    case 1: /* BUTCHER */
      speed=(e->phase?100:72); mx=ux; my=uy;
      if(dd<e->r+12 && e->atkcd<=0){ hurt_player(24,e->x,e->y,DK_MELEE); e->atkcd=1.0f; snd_at(S_KICK,e->x,e->y,1); }
      if(s==1){ if(e->t3>0){ e->t3-=dt; speed=0; e->ang=approach_ang(e->ang,pa,12*dt); e->dirx=cosf(e->ang); e->diry=sinf(e->ang); e->t2=0.65f; }
        else { int hit=move_ent(&e->x,&e->y,e->dirx*380*dt,e->diry*380*dt,e->r,0); speed=0; e->anim+=dt*24; decal_blood(e->x,e->y,6,B_RED,2);
          if(dd<e->r+9 && e->atkcd<=0){ hurt_player(30,e->x,e->y,DK_MELEE); P.vx+=e->dirx*350; P.vy+=e->diry*350; e->atkcd=0.8f; }
          if(hit||e->t2<=0){ if(hit){ g.shake+=6; spawn_debris(e->x,e->y,14,0x404040); snd_at(S_KICK,e->x,e->y,1); } e->cnt--; e->t3=0.45f; if(e->cnt<=0){ e->state=0; e->st=0.9f; } } }
        e->st=1; }
      if(s==2 && e->cnt==0){ e->cnt=1; int n=e->phase?7:5; for(int k=0;k<n;k++) e_shoot(e,PR_CLEAVER,pa+(k-(n-1)/2.0f)*0.22f,210,18,0); snd_at(S_THROW,e->x,e->y,1); }
      if(s==3 && e->cnt==0){ e->cnt=1; Proj*p=fire_proj(PR_HOOK,1,e->x,e->y,pa,420,8); if(p) p->ang=pa; snd_at(S_THROW,e->x,e->y,1); }
      if(s==4 && e->cnt==0){ e->cnt=1; Hazard*h=add_hazard(HZ_WAVE,e->x,e->y,130,0.8f,26,1); (void)h; g.shake+=8; snd_at(S_EXPLO,e->x,e->y,0.7f); spawn_debris(e->x,e->y,20,0x404040); }
      break;
    case 2: /* MOTHER */
      speed=22*rate; mx=ux; my=uy;
      if(dd<e->r+10 && e->atkcd<=0){ hurt_player(20,e->x,e->y,DK_MELEE); e->atkcd=0.8f; }
      if(s==1 && e->cnt==0){ e->cnt=1; snd_at(S_SCREECH,e->x,e->y,1); for(int k=0;k<3+e->phase;k++) spawn_minion(e->phase&&k==0?11:10,e->x,e->y); decal_blood(e->x,e->y,30,B_GREEN,40); }
      if(s==2){ if(e->cnt<(e->phase?2:1) && e->t3<=0){ e->t3=0.55f; e->cnt++; for(int k=0;k<18;k++){ float a=k*TAU/18+e->cnt*0.17f; Proj*p=fire_proj(PR_ACID,1,e->x,e->y,a,150,10); (void)p; } snd_at(S_SPLAT2,e->x,e->y,1); } e->t3-=dt; }
      if(s==3 && e->cnt==0){ e->cnt=1; for(int k=0;k<5+e->phase*3;k++){ Hazard*h=add_hazard(HZ_TENTACLE,P.x+frange(-60,60)*(k>0),P.y+frange(-60,60)*(k>0),18,1.0f+k*0.08f,22,1); (void)h; } }
      if(s==4){ if(e->t3<=0){ e->t3=0.1f; e_lob(e,PR_ACID,P.x+frange(-14,14),P.y+frange(-14,14),9); } e->t3-=dt; }
      break;
    case 3: /* PREACHER */
      speed=30; if(dd<100){ mx=-ux; my=-uy; } else { mx=-uy*0.6f; my=ux*0.6f; }
      if(e->phase && dd<44) hurt_player(15*dt,e->x,e->y,DK_FIRE);
      if(s==1){ if(e->t3<=0){ e->t3=0.07f; int n=e->phase?6:4; e->t2+=0.23f; for(int k=0;k<n;k++){ Proj*p=fire_proj(PR_ORB,1,e->x,e->y,e->t2+k*TAU/n,110,10); if(p) p->col=0xFF40C0; } if(irnd(3)==0) snd_at(S_LASER,e->x,e->y,0.25f); } e->t3-=dt; speed=0; }
      if(s==2){ if(e->t3<=0 && e->cnt<3){ e->t3=0.35f; e->cnt++; for(int k=0;k<7;k++){ Proj*p=fire_proj(PR_ORB,1,e->x,e->y,pa+(k-3)*0.13f,160,11); if(p) p->col=0xFF40C0; } snd_at(S_FIREBALL,e->x,e->y,0.7f); } e->t3-=dt; }
      if(s==3 && e->cnt==0){ e->cnt=1; set_msg("\"RISE, MY FLOCK\""); for(int k=0;k<3;k++) spawn_minion(9,e->x,e->y); }
      if(s==4 && e->cnt==0){ e->cnt=1; for(int t=0;t<30;t++){ float px=frange(g.ax0+30,g.ax1-30), py=frange(g.ay0+30,g.ay1-30); if(dist(px,py,P.x,P.y)>110 && !circle_blocked(px,py,e->r,0)){ spawn_flash(e->x,e->y,50,0xFF40C0,0.3f); spawn_smoke(e->x,e->y,10,0x200820); e->x=px; e->y=py; spawn_flash(px,py,50,0xFF40C0,0.3f); snd_at(S_PORTAL,px,py,0.6f); break; } } }
      break;
    case 4: /* BAAL */
      speed=48*rate; mx=ux; my=uy; if(dd<70){ mx=-uy; my=ux; }
      if(dd<e->r+10 && e->atkcd<=0){ hurt_player(28,e->x,e->y,DK_MELEE); e->atkcd=0.9f; P.vx+=ux*300; P.vy+=uy*300; }
      if(e->phase==2){ e->lastseen-=dt; if(e->lastseen<=0){ e->lastseen=4; spawn_minion(19,e->x,e->y); } }
      if(s==1){ if(e->cnt<3 && e->t3<=0){ e->t3=0.5f; e->cnt++; for(int k=0;k<24;k++){ Proj*p=fire_proj(PR_ORB,1,e->x,e->y,k*TAU/24+e->cnt*0.13f,120,12); if(p) p->col=0xFF6010; } snd_at(S_FIREBALL,e->x,e->y,1); } e->t3-=dt; speed*=0.3f; }
      if(s==2 && e->cnt==0){ e->cnt=1; for(int k=0;k<10+e->phase*5;k++){ Hazard*h=add_hazard(HZ_METEOR,P.x+frange(-90,90)*(k>0),P.y+frange(-90,90)*(k>0),26,frange(1.0f,1.9f),30,1); (void)h; } snd(S_ROAR,0.8f,0,1.2f); }
      if(s==3){ if(e->cnt==0){ e->cnt=1; e->t3=0.5f; e->dirx=ux; e->diry=uy; } if(e->t3>0){ e->t3-=dt; speed=0; } else { int hit=move_ent(&e->x,&e->y,e->dirx*320*dt,e->diry*320*dt,e->r,0); speed=0; spawn_fire(e->x,e->y,2,10);
          if(dd<e->r+9 && e->atkcd<=0){ hurt_player(32,e->x,e->y,DK_MELEE); e->atkcd=0.8f; } if(hit){ g.shake+=8; e->state=0; e->st=1.0f; } } }
      if(s==4 && e->cnt==0){ e->cnt=1; for(int k=0;k<3;k++) spawn_minion(irnd(2)?14:19,e->x,e->y); }
      if(s==5){ speed*=0.2f; if(e->t3<=0){ e->t3=0.035f; float a=e->ang+frange(-0.3f,0.3f); e_shoot(e,PR_EFLAME,a,230,6,0); } e->t3-=dt; e->ang=approach_ang(e->ang,pa,1.5f*dt); }
      break;
  }
  if(e->state!=0 && e->st<=0 && !(id==1&&e->state==1)){ e->state=0; e->st=(e->phase?0.6f:1.0f)*frange(0.7f,1.2f); }
  float tvx=mx*speed, tvy=my*speed; e->vx+=(tvx-e->vx)*fminf(1,6*dt); e->vy+=(tvy-e->vy)*fminf(1,6*dt);
  move_ent(&e->x,&e->y,e->vx*dt,e->vy*dt,e->r,0);
  if(!(id==4&&s==5)) e->ang=approach_ang(e->ang,pa,5*dt);
  e->anim+=sqrtf(e->vx*e->vx+e->vy*e->vy)*dt*0.2f;
}

/* ---------- player ---------- */
#define PMECH (cd[P.ch].mech)
static const WVar*pvar(int w){ return &wvars[w][P.vcur[w]]; }
static int maxammo(int w){ return (int)(wd[w].maxammo*P.m_ammo); }
static int pmag(int w){ int m=(int)lrintf(wd[w].mag*pvar(w)->mag*(w==W_CHAINSAW?1:P.m_mag)); return m<1?1:m; }
static float preload(int w){ return wd[w].reload*pvar(w)->reload*P.m_reload*(PMECH==0?0.85f:1.0f); }
static void give_weapon_v(int w,int var,int paint,int announce){
  if(var<0||var>=nvars(w)) var=0;
  if(!P.have[w]){ P.have[w]=1; P.vhave[w]=1<<var; P.vcur[w]=var; P.vpaint[w]=paint; P.mag[w]=pmag(w); P.ammo[w]=maxammo(w)/2; P.lastw=P.cur; P.cur=w; P.reload_t=0;
    if(announce) wcard_until=g.rt+1.4f; }
  else if(!(P.vhave[w]&(1<<var))){ P.vhave[w]|=1<<var; P.ammo[w]=clampi(P.ammo[w]+(int)(maxammo(w)*0.4f),0,maxammo(w));
    if(announce){ char b[64]; snprintf(b,sizeof b,"NEW VARIANT: %s  [ ]",wvars[w][var].name); set_msg(b); } }
  else { P.ammo[w]=clampi(P.ammo[w]+(int)(maxammo(w)*0.4f),0,maxammo(w)); }
}
static void give_weapon(int w,int announce){ give_weapon_v(w,std_var(w,g.act),0,announce); }
static void cycle_variant(int d){
  int w=P.cur, n=nvars(w); int cnt=0; for(int i=0;i<n;i++) if(P.vhave[w]&(1<<i)) cnt++;
  if(cnt<2){ snd(S_EMPTY,0.4f,0,0.6f); char b[64]; if(n<2) snprintf(b,sizeof b,"%s HAS NO VARIANTS",wd[w].name); else snprintf(b,sizeof b,"1 OF %d %s VARIANTS - FIND MORE",n,wd[w].name); set_msg(b); g.msg_t=1.6f; return; }
  int v=P.vcur[w]; for(int k=1;k<=n;k++){ int nv=((v+d*k)%n+n)%n; if(P.vhave[w]&(1<<nv)){ v=nv; break; } }
  P.vcur[w]=v; int m=pmag(w); if(P.mag[w]>m){ P.ammo[w]+=P.mag[w]-m; P.mag[w]=m; } P.reload_t=0; P.firecd=fmaxf(P.firecd,0.2f);
  snd(S_RELOAD,0.5f,0,1.2f); wcard_until=g.rt+1.4f;
}
static void player_init(int ch){
  memset(&P,0,sizeof P); const CharDef*c=&cd[ch]; P.ch=ch; P.alive=1; P.maxhp=P.hp=c->hp; P.speed=c->speed; P.armor=0; P.grenades=3;
  P.m_dmg=P.m_rate=P.m_speed=P.m_reload=P.m_ammo=P.m_dash=P.m_combo=P.m_blast=1; P.m_kick=1; P.m_magnet=1; P.m_mag=1; P.m_heal=1; P.m_spread=1; P.m_dashlen=1; P.m_scav=1;
  if(c->mech==1) P.m_dash=0.6f;
  give_weapon(W_PISTOL,0); give_weapon(c->w1,0); give_weapon(c->w2,0); P.cur=c->w2;
  for(int w=0;w<NW;w++) if(P.have[w]) P.ammo[w]=maxammo(w)*2/3;
}
static void player_die(void){
  P.alive=0; P.deadt=0; spawn_gibs(P.x,P.y,P.vx,P.vy,B_RED,LK_HUMAN,170,cd[P.ch].skin,cd[P.ch].shirt,cd[P.ch].pants);
  decal_blood(P.x,P.y,24,B_RED,80); snd(S_GIB,1,0,0.8f); snd(S_SCREAM,1,0,0.7f); g.slowmo=2.5f; g.shake+=12; add_screen_blood(12);
  music_set(MUS_DEAD,g.level);
}
static void hurt_player(float dmg,float sx,float sy,int kind){
  if(!P.alive||g.state!=ST_PLAY) return;
  int dot = kind==DK_FIRE||kind==DK_ACID;
  if(!dot && P.inv>0) return;
  if(PMECH==1 && P.abil_t>0) return;
  if(PMECH==2 && P.abil_t>0) dmg*=0.4f;
  if(!dot && P.m_luck>0 && frnd()<P.m_luck){ add_ftext(P.x,P.y-10,"LUCKY!",0x80FF80); P.inv=0.3f; return; }
  dmg*=(1+g.loop*0.25f)*DF->dmg_in;
  float a=fminf(P.armor,dmg*0.6f); P.armor-=a; dmg-=a;
  P.hp-=dmg; P.hurt=fmaxf(P.hurt,dot?0.12f:0.35f); g.redflash=fmaxf(g.redflash,dot?0.15f:0.4f);
  if(!dot){ P.inv=0.4f; float dx=P.x-sx, dy=P.y-sy, l=sqrtf(dx*dx+dy*dy)+0.01f; P.vx+=dx/l*120; P.vy+=dy/l*120; snd(S_HURT,0.8f,0,frange(0.9f,1.1f)); g.shake+=3+dmg*0.15f;
    spawn_blood(P.x,P.y,dx,dy,8+(int)dmg/3,B_RED,140); if(dmg>15) add_screen_blood(1); g.combo=g.combo>2?g.combo/2:g.combo; }
  if(P.hp<=0){ if(P.second_wind){ P.second_wind=0; P.hp=P.maxhp*0.5f; P.inv=2.0f; set_msg("SECOND WIND!"); spawn_ring(P.x,P.y,120,0xFFFFFF,0.5f); snd(S_ABILITY,1,0,1.2f);
      for(int i=0;i<MAXE;i++) if(ents[i].alive && dist(ents[i].x,ents[i].y,P.x,P.y)<120) hurt_enemy(&ents[i],80,ents[i].x-P.x,ents[i].y-P.y,400,DK_HOLY); return; }
    P.hp=0; player_die(); }
}
static void finish_reload(void){
  int w=P.cur, need=pmag(w)-P.mag[w]; if(w==W_PISTOL){ P.mag[w]=pmag(w); return; }
  int take=need<P.ammo[w]?need:P.ammo[w]; P.mag[w]+=take; P.ammo[w]-=take;
}
/* active reload: tap R again while the bar is in the green zone - instant reload and +20% damage for 4s. miss it and the gun jams */
#define AR_LO 0.45f
#define AR_HI 0.62f
static void active_reload(void){
  if(P.ar_tried) return; P.ar_tried=1;
  float tot=preload(P.cur), prog=1-P.reload_t/tot;
  if(prog>=AR_LO && prog<=AR_HI){ P.reload_t=0; finish_reload(); P.ar_buff=4.0f; snd(S_RELOAD,0.9f,0,1.5f); add_ftext(P.x,P.y-12,"PERFECT RELOAD",0x60FF60); spawn_ring(P.x,P.y,16,0x60FF60,0.2f); }
  else { P.reload_t=fminf(tot,P.reload_t+tot*0.35f); snd(S_EMPTY,0.8f,0,0.6f); add_ftext(P.x,P.y-12,"JAMMED",0xFF4040); }
}
static void player_reload(void){
  int w=P.cur; if(w==W_CHAINSAW) return; if(P.reload_t>0){ active_reload(); return; } if(P.mag[w]>=pmag(w)) return; if(w!=W_PISTOL && P.ammo[w]<=0) return;
  P.reload_t=preload(w); P.ar_tried=0; snd(S_RELOAD,0.6f,0,1);
}
static void switch_weapon(int w){ if(w<0||w>=NW||!P.have[w]||w==P.cur) return; P.lastw=P.cur; P.cur=w; wcard_until=g.rt+1.4f; P.reload_t=0; P.spin=0; P.firecd=fmaxf(P.firecd,0.12f); snd(S_EMPTY,0.6f,0,0.8f); }
static void cycle_weapon(int d){ for(int k=1;k<=NW;k++){ int w=((P.cur+d*k)%NW+NW)%NW; if(P.have[w] && (P.mag[w]>0||P.ammo[w]>0||w==W_PISTOL)){ switch_weapon(w); return; } } }
static void player_fire(float dt){
  int w=P.cur; const WeapDef*W=&wd[w]; const WVar*V=pvar(w); float VD=W->dmg*V->dmg; int sniper=w==W_AK&&P.vcur[W_AK]==V_SVD;
  float ca=cosf(P.ang), sa=sinf(P.ang); float mx=P.x+ca*11, my=P.y+sa*11;
  if(w==W_CHAINSAW){
    if(P.mag[w]<=0){ if(P.firecd<=0){ snd(S_EMPTY,0.5f,0,1); P.firecd=0.3f; cycle_weapon(1);} return; }
    P.sawsnd-=dt; if(P.sawsnd<=0){ P.sawsnd=0.18f; snd(S_SAW,0.55f,0,frange(0.95f,1.05f)); P.mag[w]-=1; }
    if(P.firecd>0) return; P.firecd=0.05f; g.shake+=0.6f;
    for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float dx=e->x-P.x, dy=e->y-P.y, d=sqrtf(dx*dx+dy*dy); if(d>24+e->r) continue;
      if(fabsf(wrapang(atan2f(dy,dx)-P.ang))>1.0f && d>e->r+4) continue;
      hit_weap=W_CHAINSAW; hurt_enemy(e,VD,dx,dy,W->knock,DK_SAW); hit_weap=-1; e->stun=fmaxf(e->stun,0.15f); g.hits++; spawn_sparks(mx,my,ca,sa,2,0xFFE0A0); if(g.hitstop<0.01f) g.hitstop=0.012f; }
    Prop*pp=prop_hit(mx+ca*6,my+sa*6,2); if(pp) damage_prop(pp,6,ca,sa);
    if(noise_cd<=0){ alert_near(P.x,P.y,150); noise_cd=0.3f; }
    return; }
  if(w==W_MINIGUN){ P.spin=fminf(P.spin+dt*2.6f,1.2f); if(P.spin<1){ if(P.sawsnd<=0){ P.sawsnd=0.1f; snd(S_EMPTY,0.3f,0,0.5f+P.spin); } P.sawsnd-=dt; return; } }
  if(P.firecd>0||P.reload_t>0) return;
  if(P.mag[w]<=0){ if(w==W_PISTOL||P.ammo[w]>0) player_reload(); else { snd(S_EMPTY,0.6f,0,1); P.firecd=0.25f; cycle_weapon(1); } return; }
  P.firecd=1.0f/(W->rate*V->rate*P.m_rate); P.mag[w]--; g.shots++;
  if(W->proj==PR_RAIL){
    float L=0; while(L<520 && !wall_at(mx+ca*L,my+sa*L)) L+=2;
    float ex=mx+ca*L, ey=my+sa*L;
    for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float px=e->x-mx, py=e->y-my; float t=px*ca+py*sa; if(t<0||t>L) continue; if(fabsf(-px*sa+py*ca)<e->r+3){ hurt_enemy(e,VD,ca,sa,W->knock,DK_RAIL); g.hits++; } }
    for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive) continue; float px=p->x-mx, py=p->y-my; float t=px*ca+py*sa; if(t<0||t>L) continue; if(fabsf(-px*sa+py*ca)<fmaxf(p->hw,p->hh)) damage_prop(p,VD,ca,sa); }
    add_beam(mx,my,ex,ey,0.35f,3,0x4080FF); spawn_sparks(ex,ey,-ca,-sa,20,0x80C0FF); wall_hole(ex,ey); spawn_flash(ex,ey,30,0x4080FF,0.2f);
  } else {
    float spr=W->spread*V->spread*P.m_spread;
    for(int k=0;k<W->pellets;k++){ float a=P.ang+frange(-spr,spr)*(W->pellets>1?1.0f:(is_hical(w)?0.5f:0.6f+P.recoil*0.4f)); /* heavy handguns: recoil never widens the cone */
      float sp=W->speed*(W->pellets>1?frange(0.85f,1.1f):1.0f)*(P.m_spread<1&&(W->proj==PR_BULLET||W->proj==PR_PELLET)?1.25f:1.0f)*(w==W_PISTOL&&is_hical(w)?1.2f:(sniper?1.6f:1.0f));
      Proj*p=fire_proj(W->proj,0,mx,my,a,sp,VD); if(!p) continue; p->knock=W->knock; p->pierce=W->pierce+(sniper?2:0); p->weap=w; if(W->life>0 && (W->proj==PR_BULLET||W->proj==PR_PELLET)) p->life=W->life;
      if(W->proj==PR_FLAME){ p->vx+=P.vx*0.5f; p->vy+=P.vy*0.5f; } }
  }
  if(W->proj==PR_BULLET) spawn_shell(P.x+ca*4,P.y+sa*4,P.ang,0); else if(W->proj==PR_PELLET && irnd(2)) spawn_shell(P.x,P.y,P.ang,1);
  if(W->proj==PR_FLAME){ P.flamesnd-=1; if(P.flamesnd<=0){ P.flamesnd=8; snd(S_FLAME,0.5f,0,frange(0.9f,1.1f)); } }
  else if(sniper) snd(S_SNIPER,0.85f,0,frange(0.97f,1.03f));
  else if(w==W_PISTOL && is_hical(w)) snd(S_MAGNUM,0.8f,0,frange(1.08f,1.16f)); /* COLT 1911 / SNUB: heavy report, a touch higher than the revolvers */
  else snd(W->snd,0.75f,0,frange(0.94f,1.06f));
  g.shake+=W->shake*0.55f; P.recoil=fminf(1,P.recoil+0.15f); P.vx-=ca*W->knock*0.25f; P.vy-=sa*W->knock*0.25f;
  if(W->proj!=PR_FLAME){ P.muzzle=0.05f; spawn_flash(mx+ca*3,my+sa*3,W->proj==PR_PELLET?50:34,0xFFC070,0.06f); }
  if(noise_cd<=0){ alert_near(P.x,P.y,(W->proj==PR_FLAME?140:280)*(V->supp?0.45f:1.0f)); noise_cd=0.3f; }
}
/* executions: a stunned enemy below 35% health dies to a kick - brutal finish, brief invulnerability, heals you */
static int can_execute(Ent*e){ return e->alive && !e->boss && e->spawn<=0 && e->stun>0 && e->hp<e->maxhp*0.35f; }
static int try_execute(void){
  int best=-1; float bd=1e9f;
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!can_execute(e)) continue; float d=dist(e->x,e->y,P.x,P.y); if(d<=e->r+18 && d<bd){ bd=d; best=i; } }
  if(best<0) return 0;
  Ent*e=&ents[best]; float dx=e->x-P.x, dy=e->y-P.y;
  P.kick_t=0.15f; P.kick_cd=0.25f; P.inv=fmaxf(P.inv,0.35f); P.hp=fminf(P.maxhp,P.hp+15*DF->heal*P.m_heal);
  spawn_ring(e->x,e->y,26,0xFF2020,0.25f); hurt_enemy(e,99999,dx,dy,400,DK_SAW);
  g.hitstop=fmaxf(g.hitstop,0.12f); g.slowmo=fmaxf(g.slowmo,0.3f); g.shake+=8; add_screen_blood(3);
  snd(S_GIB,1,0,0.7f); snd(S_KICK,1,0,0.6f); add_ftext(P.x,P.y-14,"EXECUTED! +HP",0xFF4040);
  return 1;
}
static void player_kick(void){
  if(try_execute()) return;
  P.kick_t=0.15f; P.kick_cd=0.45f*(P.m_kick>1?0.7f:1.0f); snd(S_DASH,0.4f,0,1.5f);
  float dmg=((PMECH==2&&P.abil_t>0)?70:20)*P.m_kick; int hitany=0, perfany=0; spawn_ring(P.x+cosf(P.ang)*12,P.y+sinf(P.ang)*12,14,0xFFFFFF,0.15f);
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float dx=e->x-P.x, dy=e->y-P.y, d=sqrtf(dx*dx+dy*dy); if(d>20+e->r) continue;
    if(d>e->r+6 && fabsf(wrapang(atan2f(dy,dx)-P.ang))>1.1f) continue;
    if(d<e->r+6){ dx=cosf(P.ang); dy=sinf(P.ang); }
    if(!e->alerted && !e->boss && fabsf(wrapang(atan2f(P.y-e->y,P.x-e->x)-e->ang))>1.9f){ /* unaware and facing away: one silent kick */
      add_ftext(e->x,e->y-14,"BACKSTAB! +150",0xC0FF60); g.score+=150; snd(S_GIB,0.8f,0,1.2f); hurt_enemy(e,e->hp+9999,dx,dy,0,DK_MELEE); hitany=1; continue; }
    hurt_enemy(e,dmg,dx,dy,0,DK_MELEE); hitany=1;
    if(e->alive){ float l=sqrtf(dx*dx+dy*dy)+0.01f; float pw=e->boss?60:(460*6/fmaxf(6,e->r)); e->vx=dx/l*pw; e->vy=dy/l*pw; e->stun=fmaxf(e->stun,e->boss?0.1f:0.9f); if(!e->boss) e->kickt=0.45f; e->state=0; e->z=0; } }
  if(dyer.alive && dist(dyer.x,dyer.y,P.x+cosf(P.ang)*10,P.y+sinf(P.ang)*10)<14){ dyer_hit(dyer.x,dyer.y,0,cosf(P.ang),sinf(P.ang),DK_MELEE,dmg); snd(S_KICK,0.9f,0,0.8f); hitany=1; }
  for(int i=0;i<MAXPR;i++){ Proj*p=&prj[i]; if(!p->alive||p->owner!=1) continue; float dx=p->x-P.x, dy=p->y-P.y, d=sqrtf(dx*dx+dy*dy); if(d>30) continue;
    if(fabsf(wrapang(atan2f(dy,dx)-P.ang))>1.2f) continue;
    /* perfect parry: the shot was nearly touching you - it goes exactly where you aim, hits much harder and refunds kick + dash */
    int perf=d<16; float pa=perf?P.ang:P.ang+frange(-0.35f,0.35f);
    float sp=sqrtf(p->vx*p->vx+p->vy*p->vy)*(perf?2.0f:1.4f)+80; p->vx=cosf(pa)*sp; p->vy=sinf(pa)*sp; p->owner=0; p->dmg*=perf?5.0f:2.5f; p->pierce=perf?2:0;
    if(p->type==PR_EBULLET){ p->type=PR_BULLET; p->weap=W_MAGNUM; } if(p->type==PR_EFLAME) p->type=PR_FLAME; spawn_sparks(p->x,p->y,cosf(pa),sinf(pa),perf?14:6,perf?0xFFE060:0xFFFFFF); hitany=1;
    if(perf){ if(!perfany){ add_ftext(p->x,p->y-6,"PERFECT!",0xFFD040); snd(S_RICO,1,0,0.7f); spawn_ring(p->x,p->y,22,0xFFE060,0.2f); } perfany=1; }
    else add_ftext(p->x,p->y-6,"PARRY!",0x80E0FF); }
  if(perfany){ P.kick_cd=0; P.dash_cd=0; g.hitstop=fmaxf(g.hitstop,0.08f); g.slowmo=fmaxf(g.slowmo,0.25f); g.combo_t=fmaxf(g.combo_t,3.0f*P.m_combo); }
  Prop*pp=prop_hit(P.x+cosf(P.ang)*12,P.y+sinf(P.ang)*12,3); if(pp){ damage_prop(pp,30,cosf(P.ang),sinf(P.ang)); hitany=1; }
  if(hitany){ snd(S_KICK,0.9f,0,1); g.shake+=3; g.hitstop=fmaxf(g.hitstop,0.04f); }
}
static void player_ability(void){
  const CharDef*c=&cd[P.ch]; P.abil_cd=c->abil_cd; snd(S_ABILITY,1,0,1); set_msg(c->abil);
  switch(c->mech){
    case 0: g.slowmo=5.0f; P.abil_t=5.0f; break;
    case 1: P.abil_t=1.2f; P.abil_tick=0; P.inv=1.3f; break;
    case 2: P.abil_t=7.0f; g.shake+=6; spawn_ring(P.x,P.y,60,0xFF2010,0.4f); break;
    case 3: spawn_ring(P.x,P.y,135,0xFFF0C0,0.45f); spawn_flash(P.x,P.y,200,0xFFE0A0,0.3f); P.hp=fminf(P.maxhp,P.hp+15);
      for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive) continue; float d=dist(e->x,e->y,P.x,P.y); if(d<135+e->r){ hurt_enemy(e,75,e->x-P.x,e->y-P.y,420,DK_HOLY); if(e->alive&&!fire_immune(e)) e->burn=3; } }
      for(int i=0;i<MAXPR;i++) if(prj[i].alive&&prj[i].owner==1&&dist(prj[i].x,prj[i].y,P.x,P.y)<135){ spawn_flash(prj[i].x,prj[i].y,10,0xFFF0C0,0.15f); prj[i].alive=0; }
      g.shake+=6; break;
  }
}
