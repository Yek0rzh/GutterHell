/* GUTTER HELL - world rendering, HUD, menus */
static void render_world(int with_player){
  float sk=g.shake*set_shake/10.f, shx=frange(-1,1)*sk, shy=frange(-1,1)*sk;
  int cx=(int)floorf(g.camx+shx), cy=(int)floorf(g.camy+shy); float ox=(float)cx, oy=(float)cy;
  memset(emask,0,sizeof emask);
  for(int y=0;y<SH;y++){ int wy=cy+y; u32*dst=&scr_px[y*SW];
    if(wy<0||wy>=floorS.h){ for(int x=0;x<SW;x++) dst[x]=0; continue; }
    u32*src=&floorS.px[wy*floorS.w];
    for(int x=0;x<SW;x++){ int wx=cx+x; dst[x]=(wx<0||wx>=floorS.w)?0:(src[wx]&0xFFFFFF); } }
  /* animated liquids */
  int tx0=cx/TS-1, ty0=cy/TS-1, tx1=(cx+SW)/TS+1, ty1=(cy+SH)/TS+1; float t=g.t+g.rt*0.2f;
  for(int ty=ty0;ty<=ty1;ty++) for(int tx=tx0;tx<=tx1;tx++){ if(tx<0||ty<0||tx>=MW||ty>=MH) continue; int tt=tile[ty][tx]; if(tt!=T_LAVA&&tt!=T_SLUDGE) continue;
    for(int py=0;py<TS;py++) for(int px=0;px<TS;px++){ int wx=tx*TS+px, wy=ty*TS+py, sx=wx-cx, sy=wy-cy; if(sx<0||sy<0||sx>=SW||sy>=SH) continue;
      float v=sinf(wx*0.31f+t*1.7f+2*sinf(wy*0.19f+t))*0.5f+sinf(wy*0.37f-t*1.3f+2*sinf(wx*0.17f-t*0.7f))*0.5f; v=v*0.5f+0.5f; v=v*v*(0.85f+0.3f*hashf(wx>>1,wy>>1,(u32)(t*3)));
      if(tt==T_LAVA){ float e=clampf(v,0,1); int edge=(!(tx>0&&tile[ty][tx-1]==T_LAVA)&&px<2)||(!(tx<MW-1&&tile[ty][tx+1]==T_LAVA)&&px>13)||(!(ty>0&&tile[ty-1][tx]==T_LAVA)&&py<2)||(!(ty<MH-1&&tile[ty+1][tx]==T_LAVA)&&py>13);
        u32 c=g.act==0?rgbc(120+(int)(e*135),20+(int)(e*e*190),5+(int)(e*e*e*110)):(g.act==1?rgbc(40+(int)(e*e*150),110+(int)(e*140),10+(int)(e*e*60)):rgbc(10+(int)(e*e*120),90+(int)(e*150),110+(int)(e*140)));
        if(edge) c=g.act==0?RGB(60,14,6):(g.act==1?RGB(20,40,8):RGB(8,30,40)); scr_px[sy*SW+sx]=c; if(!edge) emask[sy*SW+sx]=1; }
      else { u32 c= v>0.85f?RGB(90,120,50):RGB(36+(int)(v*20),52+(int)(v*30),24); scr_px[sy*SW+sx]=c; } } }
  for(int i=0;i<MAXHZ;i++){ Hazard*h=&hzs[i]; if(!h->alive) continue; float x=h->x-ox, y=h->y-oy;
    if(h->type==HZ_ACID){ float k=1-h->t/h->life; for(int j=0;j<4;j++) blend_circle(&scr,x+cosf(j*2.1f+i)*h->r*0.4f,y+sinf(j*1.7f+i)*h->r*0.3f,h->r*0.6f,0x60A010,(int)(140*k)); } }
  for(int i=0;i<MAXPK;i++) if(pks[i].alive) draw_pickup(&scr,&pks[i],ox,oy,0);
  part_draw(&scr,ox,oy,0);
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive) continue; float x=p->x-ox, y=p->y-oy; if(x<-40||y<-40||x>SW+40||y>SH+40) continue; draw_prop(&scr,p,ox,oy); }
  if(dyer.alive){ float x=dyer.x-ox, y=dyer.y-oy; if(x>-40&&y>-40&&x<SW+40&&y<SH+40){ /* the dying body: a twitch on top of its crawl/roll */
    float tw=sinf(g.t*23+dyer.x)*0.06f+(dyer.mode==0?sinf(dyer.t*10.5f)*0.12f:0);
    shadow(&scr,x,y,5,70); draw_corpse(&scr,dyer.type,x,y,dyer.ang+tw,0,0,0,dyer.vs,0.8f,0); } }
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive) continue; float x=e->x-ox, y=e->y-oy; if(x<-60||y<-60||x>SW+60||y>SH+60) continue;
    int fly=!e->boss&&(ed[e->type].look==LK_EYE||ed[e->type].look==LK_SKULL||ed[e->type].look==LK_WRAITH); shadow(&scr,x,y+(fly?6:0),e->r*0.9f,fly?50:90); }
  if(with_player && P.alive) shadow(&scr,P.x-ox,P.y-oy,5,100);
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive) continue; float x=e->x-ox, y=e->y-oy; if(x<-60||y<-60||x>SW+60||y>SH+60) continue; draw_actor(&scr,e,x,y,0); }
  if(with_player && P.alive){ int a=256; if(P.inv>0 && P.dash_t<=0 && ((int)(g.rt*20)&1)) a=140;
    draw_player_sprite(&scr,P.ch,P.x-ox,P.y-oy,P.ang+(P.kick_t>0?0.4f:0),P.anim,P.cur,P.vcur[P.cur],P.vpaint[P.cur],P.hurt>0.2f?0.6f:0,a,1.0f);
    if(P.kick_t>0){ float ka=P.ang; sp_begin(P.x-ox,P.y-oy,ka,1); K(0,2,10,1.5f,1.8f,cd[P.ch].pants); E(11,1.5f,2.2f,1.8f,0,0x101010); sp_flush(&scr,0,256,1,1); } }
  proj_draw(&scr,ox,oy,0);
  for(int y=0;y<SH;y++){ int wy=cy+y; if(wy<0||wy>=wallS.h) continue; u32*src=&wallS.px[wy*wallS.w]; u32*dst=&scr_px[y*SW];
    for(int x=0;x<SW;x++){ int wx=cx+x; if(wx<0||wx>=wallS.w) continue; u32 p=src[wx]; if(p>>24) dst[x]=p&0xFFFFFF; } }
  if(with_player && P.alive){ Look L; char_look(P.ch,&L); sp_begin(P.x-ox,P.y-oy,P.ang,1); build_human_l(&L,hold_for(P.cur),P.cur,P.vcur[P.cur],P.vpaint[P.cur],-1,P.anim,0); sp_flush(&scr,0,90,1,0); }
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->spawn>0) continue; float x=e->x-ox, y=e->y-oy; if(x<-60||y<-60||x>SW+60||y>SH+60) continue;
    if(is_wall((int)(e->x/TS),(int)((e->y+WH)/TS))){ sp_begin(x,y-e->z,e->ang,1); const EnemyDef*d=e->boss?NULL:&ed[e->type]; int lk=e->boss?boss_look(e->type):d->look;
      if(d && is_humanlook(lk)){ Look L; make_look(d,e->vs,&L); if(lk==LK_BRUTE) L.bulk=1.5f; build_human_l(&L,ent_hold(e,d),d->wcls,e->wv,e->paint,e->mw,e->anim,0); } else build_monster(lk,d,e->anim,g.t,e->state,e->vs);
      sp_flush(&scr,0,70,1,0); } }
  part_draw(&scr,ox,oy,2);
  /* lights */
  nlts=0;
  if(with_player && P.alive){ int fl=pvar(P.cur)->light || cd[P.ch].hat==H_MINER; light_add(P.x,P.y,110,0.6f,0.56f,0.5f,1);
    if(fl) light_cone(P.x,P.y,300,1.25f,1.2f,1.05f,P.ang,0.42f); else light_cone(P.x,P.y,260,1.0f,0.95f,0.8f,P.ang,0.55f);
    if(P.muzzle>0) light_add(P.x+cosf(P.ang)*12,P.y+sinf(P.ang)*12,130,1.1f,0.85f,0.5f,1);
    if(PMECH==2&&P.abil_t>0) light_add(P.x,P.y,60,0.8f,0.1f,0.05f,0); }
  else light_add(g.camx+SW/2,g.camy+SH/2,200,0.25f,0.22f,0.22f,0);
  if(g.exit_open){ float pu=0.8f+0.2f*sinf(g.rt*5); if(g.hell<0.5f) light_add(g.exitx,g.exity,90,0.2f*pu,0.9f*pu,0.4f*pu,1); else light_add(g.exitx,g.exity,100,1.0f*pu,0.2f*pu,0.1f*pu,1); }
  for(int i=0;i<nsls;i++){ SLight*L=&sls[i]; if(L->x<ox-L->r||L->x>ox+SW+L->r||L->y<oy-L->r||L->y>oy+SH+L->r) continue; float f=1;
    if(L->flick==1) f=(hashf((int)(g.rt*12),i,7)>0.3f)?1:0.15f; else if(L->flick==2) f=(hashf((int)(g.rt*20),i,9)>0.12f)?1:0.0f;
    light_add(L->x,L->y,L->r,L->cr*f,L->cg*f,L->cb*f,0); }
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive) continue; if(p->x<ox-120||p->x>ox+SW+120||p->y<oy-120||p->y>oy+SH+120) continue;
    if(p->type==PP_LAMP){ if(p->var<0) continue; if(p->var<12) { if(hashf((int)(g.rt*9),i,3)<0.5f) continue; } light_add(p->x,p->y,105,0.95f,0.78f,0.5f,1); }
    else if(p->type==PP_FIREBARREL){ float f=0.85f+0.15f*sinf(g.rt*17+i)+0.1f*frnd(); light_add(p->x,p->y,85,1.0f*f,0.5f*f,0.15f*f,1); }
    else if(p->type==PP_CANDLES) light_add(p->x,p->y,45,0.8f,0.45f,0.15f,0);
    else if(p->type==PP_WRECK && p->hp>99000 && p->t<6) light_add(p->x,p->y,70,0.9f,0.4f,0.1f,0); }
  int nl=0; for(int ty=ty0;ty<=ty1&&nl<24;ty++) for(int tx=tx0;tx<=tx1&&nl<24;tx++){ if(tx<0||ty<0||tx>=MW||ty>=MH) continue; if(tile[ty][tx]==T_LAVA && ((tx+ty*3)%4)==0){ if(g.act==0) light_add(tx*TS+8.f,ty*TS+8.f,44,0.7f,0.22f,0.05f,0); else if(g.act==1) light_add(tx*TS+8.f,ty*TS+8.f,44,0.25f,0.6f,0.1f,0); else light_add(tx*TS+8.f,ty*TS+8.f,44,0.08f,0.45f,0.55f,0); nl++; } }
  for(int i=0;i<MAXPT;i++){ Part*p=&pts[i]; if(!p->alive||p->type!=PT_FLASH) continue; float k=p->life/p->max; light_add(p->x,p->y,p->size*1.3f,CR(p->col)/255.f*1.4f*k,CG(p->col)/255.f*1.4f*k,CB(p->col)/255.f*1.4f*k,1); }
  for(int i=0;i<MAXHZ;i++){ Hazard*h=&hzs[i]; if(!h->alive) continue; if(h->type==HZ_FIRE) light_add(h->x,h->y,h->r*3+20,0.9f,0.45f,0.12f,0); if(h->type==HZ_METEOR) light_add(h->x,h->y,40,0.6f*h->t/h->life,0.1f,0.0f,0); }
  for(int i=0;i<MAXPR;i++){ Proj*p=&prj[i]; if(!p->alive) continue; if(p->x<ox-60||p->x>ox+SW+60||p->y<oy-60||p->y>oy+SH+60) continue;
    if(p->type==PR_FIREBALL||p->type==PR_ROCKET) light_add(p->x,p->y,60,0.9f,0.45f,0.1f,0); else if(p->type==PR_SKULL) light_add(p->x,p->y,50,0.2f,0.8f,0.3f,0);
    else if(p->type==PR_ORB && (i&1)) light_add(p->x,p->y,40,CR(p->col)/300.f,CG(p->col)/300.f,CB(p->col)/300.f,0); else if(p->type==PR_FLAME && (i%4)==0) light_add(p->x,p->y,50,0.8f,0.4f,0.1f,0); }
  for(int i=0;i<48;i++) if(beams[i].t>0) light_add((beams[i].x0+beams[i].x1)/2,(beams[i].y0+beams[i].y1)/2,fminf(260,dist(beams[i].x0,beams[i].y0,beams[i].x1,beams[i].y1)/2+40),0.3f,0.5f,1.0f,0);
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||e->boss) continue; if(e->x<ox-200||e->x>ox+SW+200||e->y<oy-200||e->y>oy+SH+200) continue; const EnemyDef*d=&ed[e->type];
    if(d->wcls>=0 && wvars[d->wcls][e->wv].light) light_cone(e->x,e->y,200,0.8f,0.78f,0.65f,e->ang,0.35f);
    else if(d->outfit==OF_MINER) light_cone(e->x,e->y,170,0.75f,0.65f,0.45f,e->ang,0.45f); }
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive) continue; if(e->boss && e->type==4) light_add(e->x,e->y,90,0.7f,0.2f,0.05f,0);
    if(e->boss && (e->type==9||e->type==10)) light_add(e->x,e->y,110,e->type==9?0.8f:0.1f,e->type==9?0.7f:0.5f,0.5f,1);
    if(!e->boss && ed[e->type].look==LK_SKULL) light_add(e->x,e->y,45,0.8f,0.35f,0.08f,0);
    if(!e->boss && ed[e->type].atk==A_LASER && e->state==2) light_add(e->tx,e->ty,50,0.2f,1.0f,0.3f,0); }
  light_compute(ox,oy); light_apply();
  /* emissive */
  if(g.exit_open){ float x=g.exitx-ox, y=g.exity-oy; u32 c=g.hell<0.5f?0x40FF80:0xFF3010;
    for(int k=0;k<3;k++) ring(&scr,x,y,5+k*3+fmodf(g.rt*8,3),1.2f,c,(int)(200-k*50),1); glow(&scr,x,y,16,c,0.8f);
    if(dist(P.x,P.y,g.exitx,g.exity)<200) text_c(&scr,&fsm,(int)x,(int)y-18,"EXIT",c,0,1); }
  for(int i=0;i<MAXPK;i++) if(pks[i].alive) draw_pickup(&scr,&pks[i],ox,oy,1);
  for(int i=0;i<MAXHZ;i++){ Hazard*h=&hzs[i]; if(!h->alive) continue; float x=h->x-ox, y=h->y-oy;
    if(h->type==HZ_FIRE){ glow(&scr,x,y,h->r*1.4f,0xFF6010,0.35f*(1-h->t/h->life)+0.1f); }
    else if(h->type==HZ_TNT){ glow(&scr,x,y-6,6,0xFFD060,1.2f+frnd()); }
    else if(h->type==HZ_ROCK){ float k=h->t/h->life; ring(&scr,x,y,h->r,1.0f,0xA08060,200,1); blend_circle(&scr,x,y,h->r*k,0x000000,120); if(k>0.6f){ float z=(1-k)/0.4f*80; fill_circle(&scr,x,y-z,h->r*0.6f,0x5A4A3A); } }
    else if(h->type==HZ_METEOR||h->type==HZ_TENTACLE){ float k=h->t/h->life; u32 c=h->type==HZ_METEOR?0xFF3010:0xC03060; ring(&scr,x,y,h->r,1.2f,c,220,1); blend_circle(&scr,x,y,h->r*k,c,90);
      if(h->type==HZ_METEOR && k>0.7f){ float z=(1-k)/0.3f*90; glow(&scr,x+z*0.4f,y-z,9,0xFFA040,1.6f); } }
    else if(h->type==HZ_WAVE){ float r=h->r*h->t/h->life; ring(&scr,x,y,r,3,0xFFA060,200,1); } }
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive) continue; float x=e->x-ox, y=e->y-oy; if(x<-60||y<-60||x>SW+60||y>SH+60) continue;
    draw_actor(&scr,e,x,y,1);
    if(!e->boss){ const EnemyDef*d=&ed[e->type];
      if(d->atk==A_SNIPER && e->state==1){ float a=atan2f(P.y-e->y,P.x-e->x); float L=0; while(L<400&&!wall_at(e->x+cosf(a)*L,e->y+sinf(a)*L)) L+=3; aline(&scr,x,y,x+cosf(a)*L,y+sinf(a)*L,0xFF2010,(int)(120+120*sinf(g.rt*30))); }
      if(d->atk==A_LASER && e->state==1){ float a=e->ang; aline(&scr,x,y,x+cosf(a)*300,y+sinf(a)*300,0x40FF60,90); glow(&scr,x+cosf(a)*6,y+sinf(a)*6,6+6*(1-e->st),0x40FF60,1.2f); }
      if(d->atk==A_LASER && e->state==2){ float bx=e->tx-ox, by=e->ty-oy; int n=(int)(dist(x,y,bx,by)/3)+1; for(int j=0;j<=n;j++) glow(&scr,lerpf(x,bx,(float)j/n),lerpf(y,by,(float)j/n),5,0x40FF60,0.5f); aline(&scr,x,y,bx,by,0xE0FFE0,255); }
      if(d->atk==A_MOLOTOV && e->alerted) glow(&scr,x+cosf(e->ang+1.2f)*8,y+sinf(e->ang+1.2f)*8,4,0xFF8020,1.0f);
      if(e->burn>0) glow(&scr,x,y,e->r*(1.6f+e->heat*0.2f),0xFF6010,0.5f+e->heat*0.08f);
      if(can_execute(e)){ float pu=0.5f+0.5f*sinf(g.rt*18); glow(&scr,x,y,e->r*2.2f,0xFF1010,0.4f+0.5f*pu); text_c(&scr,&fsm,(int)x,(int)(y-e->r-14),"!",0xFF3030,0,1); } /* executable: kick it */ } }
  for(int i=0;i<MAXPROP;i++){ Prop*p=&props[i]; if(!p->alive) continue; float x=p->x-ox, y=p->y-oy; if(x<-20||y<-20||x>SW+20||y>SH+20) continue;
    if(p->type==PP_LAMP && p->var>=0 && !(p->var<12 && hashf((int)(g.rt*9),i,3)<0.5f)) glow(&scr,x,y-1,5,0xFFE0A0,1.4f);
    if(p->type==PP_FIREBARREL) glow(&scr,x,y,5,0xFF9030,1.2f);
    if(p->type==PP_CANDLES) for(int k=0;k<5;k++){ float a=k*TAU/5+p->var; glow(&scr,x+cosf(a)*3.5f,y+sinf(a)*3.5f-1,2,0xFFC060,1.5f); } }
  part_draw(&scr,ox,oy,1);
  proj_draw(&scr,ox,oy,1);
  beams_draw(&scr,ox,oy,1.0f/60);
  if(with_player && P.alive && P.muzzle>0){ float mx=P.x-ox+cosf(P.ang)*13, my=P.y-oy+sinf(P.ang)*13; glow(&scr,mx,my,10,0xFFC060,1.6f); fill_circle(&scr,mx,my,2,0xFFFFE0); }
  for(int i=0;i<MAXFT;i++) if(fts[i].alive){ FText*f=&fts[i]; text_c(&scr,&fsm,(int)(f->x-ox),(int)(f->y-oy),f->s,f->t<0.3f?mulc(f->col,f->t/0.3f):f->col,0x000000,1); }
}

/* ---------- HUD ---------- */
static void bar(int x,int y,int w,int h,float f,u32 col,u32 back){ fill_rect(&scr,x-1,y-1,w+2,h+2,0x000000); fill_rect(&scr,x,y,w,h,back); fill_rect(&scr,x,y,(int)(w*clampf(f,0,1)),h,col); }
static void draw_screen_blood(void){
  for(int i=0;i<48;i++) if(sbl[i].a>0){ SBlood*b=&sbl[i]; int a=(int)(220*clampf(b->a,0,1)); blend_circle(&scr,b->x,b->y,b->r,0x700000,a); blend_circle(&scr,b->x-b->r*0.3f,b->y-b->r*0.3f,b->r*0.4f,0xA01010,a/2);
    for(int k=0;k<3;k++){ float dx=b->x+(k-1)*b->r*0.5f; fill_rect(&scr,(int)dx,(int)b->y,2,(int)(b->r*(1.2f+k*0.4f)*(1.1f-b->a)),0x600000); } }
}
static void hud(void){
  char buf[96];
  bar(8,8,96,7,P.hp/P.maxhp,P.hp<P.maxhp*0.3f?(((int)(g.rt*6)&1)?0xFF2020:0x901010):0xD01818,0x300808);
  snprintf(buf,sizeof buf,"%d",(int)ceilf(P.hp)); text_o(&scr,&fsm,108,8,buf,0xFF8080,0,1);
  if(P.armor>0){ bar(8,18,96,3,P.armor/100,0x3080FF,0x081830); }
  const CharDef*c=&cd[P.ch]; float af=P.abil_cd<=0?1:1-P.abil_cd/c->abil_cd;
  bar(8,25,96,3,af,P.abil_cd<=0?(((int)(g.rt*4)&1)?0xFFE040:0xFFA020):0x806020,0x201808);
  snprintf(buf,sizeof buf,"[F] %s%s",c->abil,P.abil_cd<=0?"":""); text_o(&scr,&fsm,8,31,buf,P.abil_cd<=0?0xFFE080:0x907040,0,1);
  { u32 kc=P.kick_cd<=0?0xE0E0E0:0x606060; text_o(&scr,&fsm,8,41,"[RMB/V] KICK",kc,0,1); if(P.kick_cd>0) bar(70,43,30,2,1-P.kick_cd/0.45f,0xC0C0C0,0x202020); }
  /* weapon */
  { int w=P.cur, n=nvars(w), cnt=0, idx=0; for(int i=0;i<n;i++) if(P.vhave[w]&(1<<i)){ cnt++; if(i<=P.vcur[w]) idx=cnt; }
    text_o(&scr,&fmd,8,SH-38,wvars[w][P.vcur[w]].name,0xFFE0A0,0,1);
    if(n>1){ snprintf(buf,sizeof buf,"[ ] %d/%d of %d",idx,cnt,n); text_o(&scr,&fsm,10+text_w(&fmd,wvars[w][P.vcur[w]].name,1),SH-35,buf,cnt>1?0xA0C0FF:0x606878,0,1); } }
  if(P.cur==W_PISTOL) snprintf(buf,sizeof buf,"%d / INF",P.mag[P.cur]); else if(P.cur==W_CHAINSAW) snprintf(buf,sizeof buf,"FUEL %d",P.mag[P.cur]); else snprintf(buf,sizeof buf,"%d / %d",P.mag[P.cur],P.ammo[P.cur]);
  text_o(&scr,&fmd,8,SH-24,buf,P.mag[P.cur]==0?0xFF4040:0xFFFFFF,0,1);
  if(P.reload_t>0){ float rt=preload(P.cur); bar(8,SH-10,70,3,1-P.reload_t/rt,0xFFFFFF,0x303030); blend_rect(&scr,8+(int)(AR_LO*70),SH-11,(int)((AR_HI-AR_LO)*70)+1,5,P.ar_tried?0x802020:0x40FF40,P.ar_tried?90:150); text_o(&scr,&fsm,82,SH-12,"RELOAD",0xFFFFFF,0,1); }
  else if(P.ar_buff>0) text_o(&scr,&fsm,82,SH-12,"+20% DMG",((int)(g.rt*8)&1)?0x60FF60:0x30A030,0,1);
  for(int i=0;i<P.grenades;i++){ fill_circle(&scr,100+i*7,SH-18,2.6f,0x000000); fill_circle(&scr,100+i*7,SH-18,2,0x5A8A3A); }
  int x=8; for(int w=0;w<NW;w++){ if(!P.have[w]) continue; u32 col=w==P.cur?0xFFE080:((P.mag[w]+P.ammo[w]>0||w==0)?0x807060:0x402020); char k[4]; snprintf(k,sizeof k,"%c",w<9?'1'+w:'0'); fill_rect(&scr,x,SH-50,9,9,0x000000); rect_line(&scr,x,SH-50,9,9,col); text(&scr,&fsm,x+2,SH-49,k,col,1); x+=11; }
  /* objective */
  { int a=g.act*9+g.level, nxt=((a-1)/4+1)*4+1; if(nxt>(g.act+1)*9) nxt=(g.act+1)*9+1; snprintf(buf,sizeof buf,"ACT %d-%d  %s   NEXT CHECKPOINT %d-%d",g.act+1,g.level,g.lname?g.lname:"",(nxt-1)/9+1,(nxt-1)%9+1); } text_c(&scr,&fsm,SW/2,6,buf,0xC0A0A0,0,1);
  if(g.boss_level && !g.bossdead) snprintf(buf,sizeof buf,g.boss_spawned?"KILL %s":"FIND THE ARENA",g.bossname);
  else if(!g.exit_open) snprintf(buf,sizeof buf,"KILLS %d / %d",g.kills,g.kneed); else snprintf(buf,sizeof buf,"EXIT OPEN");
  text_c(&scr,&fsm,SW/2,15,buf,g.exit_open?0x60FF80:0xFFFFFF,0,1);
  /* score/combo */
  snprintf(buf,sizeof buf,"%ld",g.score); text_o(&scr,&fmd,SW-8-text_w(&fmd,buf,1),6,buf,0xFFFFFF,0,1);
  if(g.combo>1){ int mult=1+g.combo/4; if(mult>10) mult=10; snprintf(buf,sizeof buf,"x%d  %d KILLS",mult,g.combo); u32 cc=mult>5?0xFF3030:(mult>2?0xFFA030:0xFFE080);
    int sc=mult>5?2:1; text_o(&scr,&fsm,SW-8-text_w(&fsm,buf,sc),22,buf,cc,0,sc); bar(SW-70,22+8*sc+2,62,2,g.combo_t/(3*P.m_combo),cc,0x202020); }
  /* minimap */
  int mw=72, mh=56, mx0=SW-mw-6, my0=SH-mh-6; blend_rect(&scr,mx0-1,my0-1,mw+2,mh+2,0x000000,170); int ptx=(int)(P.x/TS), pty=(int)(P.y/TS);
  for(int y=0;y<mh;y++) for(int xx=0;xx<mw;xx++){ int tx=ptx-mw/2+xx, ty=pty-mh/2+y; if(tx<0||ty<0||tx>=MW||ty>=MH||!seen[ty][tx]) continue; int tt=tile[ty][tx];
    u32 c=tt==T_WALL?0x6A6060:(tt==T_LAVA?0xC04010:(tt==T_SLUDGE?0x305020:0x202024)); pblend(&scr,mx0+xx,my0+y,c,200); }
  for(int i=0;i<MAXE;i++){ Ent*e=&ents[i]; if(!e->alive||!e->alerted) continue; int ex=(int)(e->x/TS)-ptx+mw/2, ey=(int)(e->y/TS)-pty+mh/2; if(ex<0||ey<0||ex>=mw||ey>=mh) continue; pset(&scr,mx0+ex,my0+ey,e->boss?0xFF00FF:0xFF3030); }
  if(g.exit_open){ int ex=(int)(g.exitx/TS)-ptx+mw/2, ey=(int)(g.exity/TS)-pty+mh/2; if(ex>=0&&ey>=0&&ex<mw&&ey<mh&&((int)(g.rt*4)&1)) fill_rect(&scr,mx0+ex-1,my0+ey-1,3,3,0x40FF80); }
  fill_rect(&scr,mx0+mw/2-1,my0+mh/2-1,2,2,0xFFFFFF);
  /* exit arrow */
  if(g.exit_open || (g.boss_level&&!g.boss_spawned)){ float tx=g.exit_open?g.exitx:(g.ax0+g.ax1)/2, ty=g.exit_open?g.exity:(g.ay0+g.ay1)/2; float sx=tx-g.camx, sy=ty-g.camy;
    if(sx<0||sy<0||sx>SW||sy>SH){ float a=atan2f(sy-SH/2,sx-SW/2); float ax=SW/2+cosf(a)*(SW/2-24), ay=SH/2+sinf(a)*(SH/2-24); u32 col=g.exit_open?0x40FF80:0xFF4040;
      for(int k=0;k<6;k++){ float r=6-k; fill_circle(&scr,ax-cosf(a)*k*1.5f,ay-sinf(a)*k*1.5f,r*0.6f,col); } } }
  /* boss bar */
  if(g.boss_spawned && !g.bossdead && g.boss_idx>=0 && ents[g.boss_idx].alive){ Ent*b=&ents[g.boss_idx]; bar(SW/2-110,SH-16,220,6,b->hp/b->maxhp,0xC01010,0x200404); text_c(&scr,&fsm,SW/2,SH-26,g.bossname,0xFF6060,0,1); }
  /* weapon card: name + ammo just below the player, so you never look away from the fight */
  if(wcard_until>g.rt && P.alive && g.state==ST_PLAY){ float k=clampf((wcard_until-g.rt)/0.4f,0,1); int y=SH/2+28; text_c(&scr,&fmd,SW/2,y,wvars[P.cur][P.vcur[P.cur]].name,mulc(0xFFE0A0,k),0,1);
    if(P.cur==W_PISTOL) snprintf(buf,sizeof buf,"%d / INF",P.mag[P.cur]); else if(P.cur==W_CHAINSAW) snprintf(buf,sizeof buf,"FUEL %d",P.mag[P.cur]); else snprintf(buf,sizeof buf,"%d / %d",P.mag[P.cur],P.ammo[P.cur]); text_c(&scr,&fsm,SW/2,y+14,buf,mulc(0xC0C0C0,k),0,1); }
  if(g.msg_t>0){ u32 c=g.msg_t<0.5f?mulc(0xFFE0C0,g.msg_t*2):0xFFE0C0; text_c(&scr,&fmd,SW/2,SH/2+60,g.msg,c,0,1); }
  if(g.card_t>0 && g.bosscard<=0){ float k=clampf(g.card_t>2.4f?(2.8f-g.card_t)*2.5f:g.card_t/0.6f,0,1); u32 c=mulc(0xD02020,k); snprintf(buf,sizeof buf,"ACT %d: %s  -  LEVEL %d",g.act+1,act_names[g.act],g.level);
    text_c(&scr,&fbg,SW/2,SH/2-50,buf,mulc(0xFFFFFF,k),0,1); text_c(&scr,&fbg,SW/2,SH/2-30,g.lname?g.lname:"",c,0,2); }
  if(g.bosscard>0){ float k=clampf(g.bosscard/0.6f,0,1); text_c(&scr,&fbg,SW/2,SH/2-60,g.bossname,mulc(0xFF2010,k),0,3); text_c(&scr,&fmd,SW/2,SH/2-8,g.bosssub,mulc(0xE0C0C0,k),0,1); }
  if(g.slowmo>0 && PMECH==0 && P.abil_t>0) text_c(&scr,&fsm,SW/2,26,"- BULLET TIME -",0x80C0FF,0,1);
}
static void crosshair(int reload){
  int x=in.mx, y=in.my; u32 c=reload?0xFF4040:0xFFFFFF; float sp=3+P.recoil*4;
  for(int k=0;k<4;k++){ float a=k*PI/2; int x0=(int)(x+cosf(a)*sp), y0=(int)(y+sinf(a)*sp), x1=(int)(x+cosf(a)*(sp+4)), y1=(int)(y+sinf(a)*(sp+4));
    line(&scr,x0+1,y0+1,x1+1,y1+1,0); line(&scr,x0,y0,x1,y1,c); }
  pset(&scr,x,y,0xFF2020);
}

/* ---------- menus ---------- */
static void slot_open(int save,int ret); static void settings_open(int ret); static void settings_load(void);
static int charsel_next;
static int title_sel=0; static float title_cam_t=0; static int title_ready=0;
static void title_enter(void){
  static int diff_init=0; if(!diff_init){ diff_init=1; g.diff=1; settings_load(); } /* default difficulty: GROWN-ASS MAN */
  g.state=ST_TITLE; g.level=1; g.loop=0; g.hell=0; P.alive=0; P.x=-9999; clear_world();
  g.act=irnd(NACT); g.level=1+irnd(9); level_generate(); g.lname=NULL; g.boss_level=0; g.exit_open=0;
  float h=g.hell; g.ambr=lerpf(0.36f,0.46f,h); g.ambg=lerpf(0.36f,0.16f,h); g.ambb=lerpf(0.46f,0.12f,h);
  music_set(MUS_TITLE,g.level); title_ready=1; title_cam_t=0;
}
static void wrap_text(int x,int y,int w,const char*s,u32 c){
  char line_[64]; int n=0; int cw=fsm.w; const char*p=s; int cy=y;
  while(*p){ const char*q=p; while(*q && *q!=' ') q++; int len=(int)(q-p);
    if((n+len+(n?1:0))*cw>w && n>0){ line_[n]=0; text(&scr,&fsm,x,cy,line_,c,1); cy+=fsm.h+2; n=0; }
    if(n) line_[n++]=' '; for(int i=0;i<len&&n<62;i++) line_[n++]=p[i]; p=q; while(*p==' ') p++; }
  if(n){ line_[n]=0; text(&scr,&fsm,x,cy,line_,c,1); }
}
static void title_update(float dt){
  title_cam_t+=dt*0.08f; g.t+=dt; g.rt+=0;
  g.camx=(MW*TS-SW)*(0.5f+0.4f*sinf(title_cam_t)); g.camy=(MH*TS-SH)*(0.5f+0.4f*sinf(title_cam_t*1.3f+1));
  for(int k=0;k<4;k++){ Part*p=pnew(PT_RAIN); p->x=g.camx+frange(-40,SW+40); p->y=g.camy-10+frange(0,SH); p->vx=-60; p->vy=380; p->life=p->max=0.5f; }
  if(frnd()<dt*0.5f){ Prop*pp=NULL; for(int t=0;t<20&&!pp;t++){ Prop*q=&props[irnd(MAXPROP)]; if(q->alive&&q->type==PP_FIREBARREL) pp=q; } }
  part_update(dt); props_update(dt);
  int items=5;
  if(in.pressed[K_W]||in.pressed[K_UP]){ title_sel=(title_sel+items-1)%items; snd(S_MENU,0.6f,0,1); }
  if(in.pressed[K_S]||in.pressed[K_DOWN]){ title_sel=(title_sel+1)%items; snd(S_MENU,0.6f,0,1); }
  for(int i=0;i<items;i++){ int y=160+i*15; if(in.my>=y-2&&in.my<y+13&&in.mx>SW/2-70&&in.mx<SW/2+70){ if(title_sel!=i){ title_sel=i; snd(S_MENU,0.5f,0,1);} if(in.mpress[1]) in.pressed[K_ENTER]=1; } }
  if(in.pressed[K_ENTER]||in.pressed[K_SPACE]){ snd(S_SELECT,0.8f,0,1);
    if(title_sel==0){ g.state=ST_DIFF; }
    else if(title_sel==1){ slot_open(0,ST_TITLE); }
    else if(title_sel==2){ settings_open(ST_TITLE); }
    else if(title_sel==3){ g.state=ST_HELP; }
    else in.quit=1; }
  if(in.pressed[K_ESC]) in.quit=1;
}
static void title_render(void){
  render_world(0); post_fx(g.rt,0,0,g.hell*0.6f,0,0,0);
  blend_rect(&scr,0,0,SW,SH,0x000000,90);
  const char*t1="GUTTER"; const char*t2="HELL";
  int y=40; float wob=sinf(g.rt*2)*1.5f;
  text_c(&scr,&fbg,SW/2+(int)wob,y,t1,0xE8E0D0,0x200000,4);
  text_c(&scr,&fbg,SW/2-(int)wob,y+52,t2,0xC01010,0x000000,4);
  for(int i=0;i<14;i++){ int x=SW/2-70+(int)(hashf(i,1,5)*140); float len=fmodf(g.rt*(6+hashf(i,2,5)*10)+hashf(i,3,5)*30,26); fill_rect(&scr,x,y+52+50,2,(int)len,0x900808); fill_circle(&scr,x+1,y+102+len,1.6f,0xB01010); }
  const char*items[5]={"DESCEND","LOAD GAME","SETTINGS","HOW TO PLAY","QUIT"};
  for(int i=0;i<5;i++){ u32 c=i==title_sel?0xFFE080:0x907060; text_c(&scr,&fmd,SW/2,160+i*15,items[i],c,0,1); if(i==title_sel){ text(&scr,&fmd,SW/2-80,160+i*15,">",0xFF3030,1); text(&scr,&fmd,SW/2+72,160+i*15,"<",0xFF3030,1); } }
  char buf[64]; snprintf(buf,sizeof buf,"HIGH SCORE  %ld",g.hiscore); text_c(&scr,&fsm,SW/2,SH-24,buf,0xA08080,0,1);
  #ifdef _WIN32
  text_c(&scr,&fsm,SW/2,SH-12,"Win32 GDI 1985  //  MMSYSTEM  //  X11 misc-fixed fonts  //  pure software",0x605050,0,1);
#else
  text_c(&scr,&fsm,SW/2,SH-12,"Xlib 1987  //  X11 core fonts  //  MIT-SHM  //  pure software",0x605050,0,1);
#endif
}
static void help_render(void){
  render_world(0); blend_rect(&scr,0,0,SW,SH,0x000000,200);
  text_c(&scr,&fbg,SW/2,14,"HOW TO SURVIVE",0xC01010,0,1);
  static const char*L[]={"WASD / ARROWS ........ MOVE","MOUSE ................ AIM","LEFT CLICK ........... FIRE","RIGHT CLICK / V / C .. KICK  (launch foes, parry shots: late = PERFECT)","SPACE / SHIFT ........ DASH  (dodge through a shot = CLOSE CALL)",
    "F .................... CHARACTER ABILITY","G .................... THROW GRENADE","R .................... RELOAD  (tap again in the green zone)","Q/E/WHEEL/1-0 WEAPON  [ ] or Z X  VARIANT  TAB LAST","ESC .................. PAUSE    M  mute music   F11  borderless",
    "","Kill 70% of the vermin to open the exit. Every second level ends in an arena -","something big lives there. Chain kills fast for score multipliers.","Kick a stunned, bloodied foe (!) to EXECUTE it: +HP. Saw: ammo. Fire: armor.","Between levels: pick one of three perks, then choose which weapon variants to equip."};
  for(int i=0;i<15;i++) text(&scr,&fsm,30,44+i*12,L[i],i<10?0xE0D0C0:0xA09080,1);
  text_c(&scr,&fsm,SW/2,SH-16,"PRESS ENTER / ESC",0xFFE080,0,1);
}
static int charsel_next=0; /* 0 = new run, 1 = next act / next loop */
/* ---------- settings: kept in their own file, separate from saves ---------- */
static int set_master=10, set_music=10, set_sfx=10, set_sel=0, set_ret=ST_TITLE, set_tab=0, set_winmode=0, set_bright=5, set_curve=1, set_chroma=1;
static int set_fps=1, set_bloom=0, set_flicker=0, set_focuspause=1, set_showfps=0, set_timer=0;
static void plat_winmode(int m); /* platform layer: 0 window, 1 borderless, 2 fullscreen */
/* rebindable actions; key codes are Windows virtual-key numbers on every platform (KC_* in core.h), two keys per action */
#define NBIND 15
static const int bind_k[NBIND]={K_W,K_S,K_A,K_D,K_SPACE,K_V,K_R,K_F,K_G,K_Q,K_E,K_TAB,K_LBR,K_RBR,K_M};
static const char*bind_names[NBIND]={"MOVE UP","MOVE DOWN","MOVE LEFT","MOVE RIGHT","DASH","KICK","RELOAD","ABILITY","GRENADE","PREV WEAPON","NEXT WEAPON","LAST WEAPON","PREV VARIANT","NEXT VARIANT","MUTE MUSIC"};
static const int bind_def[NBIND][2]={{'W'},{'S'},{'A'},{'D'},{KC_SPACE,KC_SHIFT},{'V','C'},{'R'},{'F'},{'G'},{'Q'},{'E'},{KC_TAB},{KC_LBR,'Z'},{KC_RBR,'X'},{'M'}};
static int binds[NBIND][2]; static int bind_wait=-1;
static void binds_reset(void){ memcpy(binds,bind_def,sizeof binds); }
static void settings_apply(void){ music_vol=g.musicoff?0:0.62f*set_music/10.f*set_master/10.f; sfx_vol=0.85f*set_sfx/10.f*set_master/10.f; }
/* file = these numbers in this order; new settings go at the end so older files still load */
static int *const set_save[]={&set_master,&set_music,&set_sfx,&g.musicoff,&g.crt,&set_winmode,&set_bright,&set_curve,&set_chroma,
  &set_shake,&set_flash,&set_fps,&set_grain,&set_bloom,&set_flicker,&set_aim,&set_bigtext,&set_focuspause,&set_showfps,&set_timer};
static const int set_save_max[]={10,10,10,1,1,2,10,1,1, 10,10,4,10,1,1,2,1,1,1,1};
#define NSAVE ((int)(sizeof set_save/sizeof set_save[0]))
static void settings_save(void){ char p[600]; data_path("settings",p,sizeof p); FILE*f=fopen(p,"w"); if(!f) return;
  for(int i=0;i<NSAVE;i++) fprintf(f,"%d ",*set_save[i]); for(int i=0;i<NBIND;i++) fprintf(f,"%d %d ",binds[i][0],binds[i][1]); fprintf(f,"\n"); fclose(f); }
static void settings_load(void){ char p[600]; data_path("settings",p,sizeof p); FILE*f=fopen(p,"r"); binds_reset();
  if(f){ int v; for(int i=0;i<NSAVE && fscanf(f,"%d",&v)==1;i++) *set_save[i]=clampi(v,0,set_save_max[i]);
    int b[NBIND][2], ok=1; for(int i=0;i<NBIND&&ok;i++) ok=fscanf(f,"%d %d",&b[i][0],&b[i][1])==2; if(ok){ for(int i=0;i<NBIND;i++) for(int s=0;s<2;s++) binds[i][s]=clampi(b[i][s],0,255); }
    fclose(f); }
  settings_apply(); if(set_winmode) plat_winmode(set_winmode); }
static void winmode_set(int m){ set_winmode=m; plat_winmode(m); settings_save(); }
static void winmode_f11(void){ winmode_set(set_winmode?0:1); } /* F11: window <-> borderless */
static const int fps_vals[5]={60,120,144,240,0};
static double fps_target(void){ return fps_vals[set_fps]?1.0/fps_vals[set_fps]:0; } /* platform frame limiter; 0 = unlimited */
static void settings_open(int ret){ set_ret=ret; set_sel=0; bind_wait=-1; g.state=ST_SETTINGS; }
/* ---------- keyboard: platforms send key codes here; menus see the fixed keys, gameplay sees the rebound ones ---------- */
static int raw_key(int kc){
  if(kc>='0'&&kc<='9') return kc=='0'?K_0:K_1+(kc-'1');
  switch(kc){ case 'W': return K_W; case 'A': return K_A; case 'S': return K_S; case 'D': return K_D; case KC_UP: return K_UP; case KC_DOWN: return K_DOWN; case KC_LEFT: return K_LEFT; case KC_RIGHT: return K_RIGHT;
    case KC_SPACE: return K_SPACE; case KC_SHIFT: return K_SHIFT; case KC_ESC: return K_ESC; case KC_ENTER: return K_ENTER; case 'R': return K_R; case 'Q': return K_Q; case 'E': return K_E; case 'F': return K_F; case 'G': return K_G;
    case 'O': return K_O; case KC_TAB: return K_TAB; case 'P': return K_P; case 'M': return K_M; case KC_F2: return K_F2; case KC_F11: return K_F11; case KC_LBR: case 'Z': return K_LBR; case KC_RBR: case 'X': return K_RBR; case 'V': return K_V; case 'C': return K_C; }
  return -1;
}
static int bindable(int k){ for(int i=0;i<NBIND;i++) if(bind_k[i]==k) return 1; return k==K_SHIFT||k==K_C; } /* SHIFT and C are the default second keys of DASH and KICK */
static void key_event(int kc,int down){
  int r=raw_key(kc);
  if(bind_wait>=0){ if(!down || (r>=0 && in.down[r])) return; /* ignore key-up and the autorepeat of the key that opened the prompt */
    if(kc!=KC_ESC && kc!=KC_F11){ for(int i=0;i<NBIND;i++) for(int s=0;s<2;s++) if(binds[i][s]==kc) binds[i][s]=0; binds[bind_wait][0]=kc; binds[bind_wait][1]=0; settings_save(); snd(S_PICKUP,0.8f,0,1); }
    bind_wait=-1; return; }
  if(!down){ if(r>=0) in.down[r]=0; for(int i=0;i<NBIND;i++) for(int s=0;s<2;s++) if(binds[i][s]==kc) in.down[bind_k[i]]=0; return; }
  int k=r;
  if(g.state==ST_PLAY){ k=-1; for(int i=0;i<NBIND&&k<0;i++) if(binds[i][0]==kc||binds[i][1]==kc) k=bind_k[i]; if(k<0 && r>=0 && !bindable(r)) k=r; }
  if(k<0) return;
  if(!in.down[k]){ in.pressed[k]=1; if(k==K_F11) winmode_f11(); } in.down[k]=1;
}
static void kc_name(int kc,char*b,int n){
  if((kc>='A'&&kc<='Z')||(kc>='0'&&kc<='9')){ snprintf(b,n,"%c",kc); return; }
  if(kc>=KC_F1&&kc<=KC_F1+11){ snprintf(b,n,"F%d",kc-KC_F1+1); return; }
  const char*s="?"; switch(kc){ case 0: s="-"; break; case KC_SPACE: s="SPACE"; break; case KC_SHIFT: s="SHIFT"; break; case KC_CTRL: s="CTRL"; break; case KC_ALT: s="ALT"; break; case KC_TAB: s="TAB"; break;
    case KC_ENTER: s="ENTER"; break; case KC_BACK: s="BACKSPACE"; break; case KC_UP: s="UP"; break; case KC_DOWN: s="DOWN"; break; case KC_LEFT: s="LEFT"; break; case KC_RIGHT: s="RIGHT"; break;
    case KC_LBR: s="["; break; case KC_RBR: s="]"; break; case 0xBA: s=";"; break; case 0xBB: s="="; break; case 0xBC: s=","; break; case 0xBD: s="-"; break; case 0xBE: s="."; break; case 0xBF: s="/"; break; case 0xC0: s="`"; break; case 0xDC: s="\\"; break; case 0xDE: s="'"; break; }
  snprintf(b,n,"%s",s);
}
/* ---------- settings screen: four tabs of table-driven items ---------- */
enum { SI_BAR, SI_TOG, SI_NTOG, SI_OPT, SI_BIND, SI_RESET, SI_BACK };
typedef struct { const char*name; int type; int *v; int n; const char*const*opt; } SItem;
static const char*const o_win[3]={"WINDOWED","BORDERLESS","FULLSCREEN"}, *const o_fps[5]={"60","120","144","240","UNLIMITED"}, *const o_aim[3]={"OFF","LOW","HIGH"};
static const SItem si_sound[]={{"MASTER VOLUME",SI_BAR,&set_master},{"MUSIC VOLUME",SI_BAR,&set_music},{"EFFECTS VOLUME",SI_BAR,&set_sfx},{"MUSIC",SI_NTOG,&g.musicoff},{"BACK",SI_BACK}};
static const SItem si_gfx[]={{"DISPLAY MODE",SI_OPT,&set_winmode,3,o_win},{"FPS LIMIT",SI_OPT,&set_fps,5,o_fps},{"BRIGHTNESS",SI_BAR,&set_bright},{"SCANLINES",SI_TOG,&g.crt},{"CRT CURVE",SI_TOG,&set_curve},
  {"CHROMATIC ABERRATION",SI_TOG,&set_chroma},{"FILM GRAIN",SI_BAR,&set_grain},{"BLOOM",SI_TOG,&set_bloom},{"SCREEN FLICKER",SI_TOG,&set_flicker},{"BACK",SI_BACK}};
static const SItem si_game[]={{"SCREEN SHAKE",SI_BAR,&set_shake},{"FLASHES",SI_BAR,&set_flash},{"AIM ASSIST",SI_OPT,&set_aim,3,o_aim},{"LARGE TEXT",SI_TOG,&set_bigtext},{"PAUSE ON FOCUS LOSS",SI_TOG,&set_focuspause},
  {"SHOW FPS",SI_TOG,&set_showfps},{"RUN TIMER",SI_TOG,&set_timer},{"BACK",SI_BACK}};
static SItem si_ctl[NBIND+2];
static const SItem*set_tabs[4]={si_sound,si_gfx,si_game,si_ctl}; static const int set_tabn[4]={5,10,8,NBIND+2};
static const char*set_tabname[4]={"SOUND","GRAPHICS","GAME","CONTROLS"};
static int tab_x(int t){ return SW/2+(t*2-3)*56; }
static void set_pos(int i,int*x,int*y){ /* label position of item i in the current tab */
  if(set_tab==3){ if(i<NBIND){ *x=i<8?36:264; *y=70+(i%8)*18; } else { *x=-1; *y=70+8*18+4+(i-NBIND)*18; } return; }
  int n=set_tabn[set_tab], st=n>8?17:22; *x=90; *y=70+i*st+(set_tabs[set_tab][i].type==SI_BACK?8:0); if(set_tabs[set_tab][i].type==SI_BACK) *x=-1; }
static void settings_update(float dt){
  if(set_ret==ST_TITLE){ g.t+=dt; part_update(dt); }
  if(!si_ctl[0].name){ for(int i=0;i<NBIND;i++) si_ctl[i]=(SItem){bind_names[i],SI_BIND,NULL,i}; si_ctl[NBIND]=(SItem){"RESET TO DEFAULTS",SI_RESET}; si_ctl[NBIND+1]=(SItem){"BACK",SI_BACK}; }
  if(bind_wait>=0) return; /* key_event takes the next key */
  int prev=set_sel, tab=set_tab;
  if(in.pressed[K_Q]||in.pressed[K_TAB]) set_tab=(set_tab+3)%4; if(in.pressed[K_E]) set_tab=(set_tab+1)%4;
  for(int t=0;t<4;t++){ int x=tab_x(t); if(in.my>=38&&in.my<58&&in.mx>x-48&&in.mx<x+48&&in.mpress[1]) set_tab=t; }
  if(set_tab!=tab){ set_sel=0; snd(S_MENU,0.6f,0,1); return; }
  int n=set_tabn[set_tab];
  if(in.pressed[K_W]||in.pressed[K_UP]) set_sel=(set_sel+n-1)%n;
  if(in.pressed[K_S]||in.pressed[K_DOWN]) set_sel=(set_sel+1)%n;
  for(int i=0;i<n;i++){ int x,y; set_pos(i,&x,&y); int x0=x<0?SW/2-70:x-14, x1=x<0?SW/2+70:(set_tab==3?x+200:SW-60);
    if(in.my>=y-3&&in.my<y+(set_tab==3?15:16)&&in.mx>=x0&&in.mx<x1){ set_sel=i; if(in.mpress[1]) in.pressed[K_ENTER]=1; } }
  if(set_sel!=prev) snd(S_MENU,0.5f,0,1);
  const SItem*it=&set_tabs[set_tab][set_sel];
  int d=(in.pressed[K_D]||in.pressed[K_RIGHT])-(in.pressed[K_A]||in.pressed[K_LEFT]); if(in.wheel && (it->type==SI_BAR||it->type==SI_OPT)) d=in.wheel>0?1:-1;
  if(in.pressed[K_ESC]){ snd(S_MENU,0.6f,0,1); g.state=set_ret; return; }
  int ch=0;
  switch(it->type){
    case SI_BAR: if(d){ *it->v=clampi(*it->v+d,0,10); ch=1; } break;
    case SI_TOG: case SI_NTOG: if(d||in.pressed[K_ENTER]){ *it->v=!*it->v; ch=1; } break;
    case SI_OPT: if(d||in.pressed[K_ENTER]){ *it->v=(*it->v+(d<0?it->n-1:1))%it->n; ch=1; if(it->v==&set_winmode) plat_winmode(set_winmode); } break;
    case SI_BIND: if(in.pressed[K_ENTER]){ bind_wait=it->n; snd(S_MENU,0.7f,0,1); } break;
    case SI_RESET: if(in.pressed[K_ENTER]){ binds_reset(); ch=1; } break;
    case SI_BACK: if(in.pressed[K_ENTER]){ snd(S_MENU,0.6f,0,1); g.state=set_ret; } break; }
  if(ch){ settings_apply(); settings_save(); snd(it->type==SI_BAR?S_PICKUP:S_MENU,0.7f,0,1); }
}
static void settings_render(void){
  if(set_ret==ST_TITLE) render_world(0); else { render_world(1); hud(); }
  blend_rect(&scr,0,0,SW,SH,0x000000,190);
  text_c(&scr,&fbg,SW/2,16,"SETTINGS",0xD02020,0,2);
  for(int t=0;t<4;t++){ int x=tab_x(t), on=t==set_tab; if(on) fill_rect(&scr,x-40,56,80,2,0xFF3030); text_c(&scr,&fmd,x,42,set_tabname[t],on?0xFFE080:0x605048,0,1); }
  for(int i=0;i<set_tabn[set_tab];i++){ const SItem*it=&set_tabs[set_tab][i]; int x,y; set_pos(i,&x,&y); int s=i==set_sel; u32 c=s?0xFFE080:0x907060;
    if(x<0){ text_c(&scr,&fmd,SW/2,y,it->name,c,0,1); if(s){ int w=text_w(&fmd,it->name,1)/2; text(&scr,&fmd,SW/2-w-14,y,">",0xFF3030,1); text(&scr,&fmd,SW/2+w+6,y,"<",0xFF3030,1); } continue; }
    text(&scr,&fmd,x,y,it->name,c,1); if(s) text(&scr,&fmd,x-14,y,">",0xFF3030,1);
    char b[48];
    switch(it->type){
      case SI_BAR: { int v=*it->v; for(int k=0;k<10;k++) fill_rect(&scr,250+k*12,y+2,9,9,k<v?(s?0xFF3030:0x902020):0x302020); snprintf(b,sizeof b,"%d",v*10); text(&scr,&fmd,376,y,b,c,1); } break;
      case SI_TOG: case SI_NTOG: { int on=it->type==SI_TOG?*it->v:!*it->v; text(&scr,&fmd,250,y,on?"ON":"OFF",on?(s?0x60FF80:0x40A050):(s?0xFF6060:0x904040),1); } break;
      case SI_OPT: snprintf(b,sizeof b,s?"< %s >":"  %s",it->opt[*it->v]); text(&scr,&fmd,236,y,b,c,1); break;
      case SI_BIND: { int kx=x+118;
        if(bind_wait==it->n){ if(((int)(g.rt*4))&1) text(&scr,&fmd,kx,y,"PRESS A KEY",0xFF3030,1); }
        else { char k1[16],k2[16]; kc_name(binds[it->n][0],k1,sizeof k1); kc_name(binds[it->n][1],k2,sizeof k2); if(binds[it->n][1]) snprintf(b,sizeof b,"%s / %s",k1,k2); else snprintf(b,sizeof b,"%s",k1); text(&scr,&fmd,kx,y,b,s?0xFFFFFF:0xC0A080,1); } } break; } }
  static const char*hint[4]={"Q/E tab   W/S select   A/D or WHEEL change   ESC back   M mutes music","Q/E tab   W/S select   A/D change   ESC back   F11 window/borderless",
    "Q/E tab   W/S select   A/D change   ESC back","ENTER rebind   ESC cancel   mouse is fixed: LMB fire, RMB kick, WHEEL weapon"};
  text_c(&scr,&fsm,SW/2,SH-14,hint[set_tab],0xFFE080,0,1);
}
/* ---------- screen out, shared by both platform layers: brightness, bloom, flicker, scanlines, CRT curve, chromatic aberration ----------
   Writes the SW*scale x SH*scale picture at (ox,oy) of a 0xRRGGBB buffer. Bloom, flicker and brightness work on the 480x270 frame;
   the curve is a per-pixel lookup into it (6 fractional bits), rebuilt only when the window size or the curve setting changes. */
static u32 stage_px[SW*SH]; static u8 bright_lut[256]; static int bright_for=-1; static u32 fx_rng=0x1234567u;
#define BW (SW/4)
#define BH ((SH+3)/4)
static int bl_r[BW*BH], bl_g[BW*BH], bl_b[BW*BH], bl_t[BW*BH];
static void bl_blur(int*a){ /* box blur radius 2, horizontal then vertical */
  for(int y=0;y<BH;y++){ int*r=&a[y*BW]; for(int x=0;x<BW;x++){ int s=0; for(int k=-2;k<=2;k++) s+=r[clampi(x+k,0,BW-1)]; bl_t[y*BW+x]=s/5; } }
  for(int y=0;y<BH;y++) for(int x=0;x<BW;x++){ int s=0; for(int k=-2;k<=2;k++) s+=bl_t[clampi(y+k,0,BH-1)*BW+x]; a[y*BW+x]=s/5; }
}
static void bloom_build(const u32*src){ /* bright parts at quarter size, blurred twice */
  memset(bl_r,0,sizeof bl_r); memset(bl_g,0,sizeof bl_g); memset(bl_b,0,sizeof bl_b);
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++){ u32 c=src[y*SW+x]; int r=CR(c), gg=CG(c), b=CB(c), l=(r*3+gg*6+b)/10-110; if(l<=0) continue; int i=(y>>2)*BW+(x>>2); bl_r[i]+=r*l; bl_g[i]+=gg*l; bl_b[i]+=b*l; }
  for(int i=0;i<BW*BH;i++){ bl_r[i]>>=11; bl_g[i]>>=11; bl_b[i]>>=11; } /* /(16 pixels * 145 max weight) -> 0..255 */
  bl_blur(bl_r); bl_blur(bl_g); bl_blur(bl_b); bl_blur(bl_r); bl_blur(bl_g); bl_blur(bl_b);
}
static u32 *crt_map=NULL; static int *crt_du=NULL, *crt_vc=NULL, *crt_vr=NULL; static int crt_w=0, crt_h=0, crt_cv=-1;
static void crt_build(int W,int H){
  free(crt_map); free(crt_du); free(crt_vc); free(crt_vr);
  crt_map=malloc((size_t)W*H*4); crt_du=malloc(W*sizeof(int)); crt_vc=malloc(W*sizeof(int)); crt_vr=malloc(H*sizeof(int)); crt_w=W; crt_h=H; crt_cv=set_curve;
  for(int x=0;x<W;x++){ float nx=(x+0.5f)/W*2-1; crt_du[x]=(int)(nx*0.9f*64); crt_vc[x]=set_curve?(int)(256*(1-0.35f*nx*nx*nx*nx)):256; } /* fringe: 0.9 px at the edges */
  for(int y=0;y<H;y++){ float ny=(y+0.5f)/H*2-1; crt_vr[y]=set_curve?(int)(256*(1-0.35f*ny*ny*ny*ny)):256; }
  for(int y=0;y<H;y++){ float ny=(y+0.5f)/H*2-1; for(int x=0;x<W;x++){ float nx=(x+0.5f)/W*2-1, u=nx, v=ny;
    if(set_curve){ u=nx*(1+0.07f*ny*ny); v=ny*(1+0.10f*nx*nx); }
    crt_map[y*W+x]=(u<-1||u>1||v<-1||v>1)?0xFFFFFFFFu:(u32)clampi((int)((u+1)*0.5f*SW*64),0,SW*64-1)|((u32)clampi((int)((v+1)*0.5f*SH*64),0,SH*64-1)<<15); } }
}
static void screen_blit(u32*dst,int pitch,int scale,int ox,int oy){
  const u32*src=scr_px;
  if(set_bright!=5||set_bloom||set_flicker){
    if(bright_for!=set_bright){ bright_for=set_bright; float gm=1-(set_bright-5)*0.1f; for(int i=0;i<256;i++) bright_lut[i]=(u8)clampi((int)(255*powf(i/255.f,gm)+0.5f),0,255); }
    if(set_bloom) bloom_build(scr_px);
    int fl=256, band=-999; if(set_flicker){ fx_rng=fx_rng*1664525u+1013904223u; fl=256-(int)((fx_rng>>24)%9); band=(int)fmodf(g.rt*45.f,SH+80)-40; } /* frame-to-frame dip + a slow rolling bright band */
    for(int y=0;y<SH;y++){ int rf=fl+(abs(y-band)<16?(16-abs(y-band)):0); const u32*s=&scr_px[y*SW]; u32*o=&stage_px[y*SW];
      int by=y>>2, fy=(y&3)*64+32, by1=by+1<BH?by+1:by; /* bilinear upsample of the bloom, 8-bit weights */
      for(int x=0;x<SW;x++){ int r=CR(s[x]), gg=CG(s[x]), b=CB(s[x]);
        if(set_bloom){ int bx=x>>2, fx=(x&3)*64+32, bx1=bx+1<BW?bx+1:bx; int i00=by*BW+bx, i01=by*BW+bx1, i10=by1*BW+bx, i11=by1*BW+bx1;
          int w00=(256-fx)*(256-fy)>>8, w01=fx*(256-fy)>>8, w10=(256-fx)*fy>>8, w11=fx*fy>>8;
          r+=(bl_r[i00]*w00+bl_r[i01]*w01+bl_r[i10]*w10+bl_r[i11]*w11)>>8; gg+=(bl_g[i00]*w00+bl_g[i01]*w01+bl_g[i10]*w10+bl_g[i11]*w11)>>8; b+=(bl_b[i00]*w00+bl_b[i01]*w01+bl_b[i10]*w10+bl_b[i11]*w11)>>8;
          if(r>255) r=255; if(gg>255) gg=255; if(b>255) b=255; }
        r=bright_lut[r]; gg=bright_lut[gg]; b=bright_lut[b];
        if(rf!=256){ r=r*rf>>8; gg=gg*rf>>8; b=b*rf>>8; if(r>255) r=255; if(gg>255) gg=255; if(b>255) b=255; }
        o[x]=RGB(r,gg,b); } }
    src=stage_px; }
  int scan=g.crt && scale>=3;
  if(!set_curve && !set_chroma){ /* plain integer scale */
    for(int y=0;y<SH;y++){ const u32*s=&src[y*SW];
      for(int sy=0;sy<scale;sy++){ u32*row=&dst[(oy+y*scale+sy)*pitch+ox]; int dark=scan&&sy==scale-1;
        for(int x=0;x<SW;x++){ u32 c=dark?((s[x]>>1)&0x7F7F7F):s[x]; for(int sx=0;sx<scale;sx++) *row++=c; } } }
    return; }
  int W=SW*scale, H=SH*scale, thr=64*(scale-1)/scale, st=scale>=4?scale/2:1; /* shortcut: columns computed in groups of scale/2 (2x cheaper at 1080p, invisible at 4x+) */
  if(W!=crt_w||H!=crt_h||set_curve!=crt_cv) crt_build(W,H);
  for(int y=0;y<H;y++){ u32*row=&dst[(oy+y)*pitch+ox]; const u32*mp=&crt_map[y*W]; int vr=crt_vr[y];
    for(int x0=0;x0<W;x0+=st){ int x=x0+st/2; u32 m=mp[x], c=0; if(m==0xFFFFFFFFu) goto put;
      int u=m&0x7FFF, v=m>>15; const u32*s=&src[(v>>6)*SW]; c=s[u>>6];
      if(set_chroma){ int d=crt_du[x], ur=clampi(u+d,0,SW*64-1), ub=clampi(u-d,0,SW*64-1); c=(s[ur>>6]&0xFF0000)|(c&0xFF00)|(s[ub>>6]&0xFF); }
      if(scan && (v&63)>=thr) c=(c>>1)&0x7F7F7F;
      if(set_curve){ u32 k=(u32)(crt_vc[x]*vr>>8); if(k<256) c=((((c&0xFF00FF)*k)>>8)&0xFF00FF)|((((c&0xFF00)*k)>>8)&0xFF00); } /* packed: 2 muls */
      put: for(int k=0;k<st;k++) row[x0+k]=c; } }
}
/* ---------- FPS counter and run timer overlay ---------- */
static float fps_acc=0, fps_val=0; static int fps_fr=0;
static void overlay_update(float dt){ fps_acc+=dt; fps_fr++; if(fps_acc>=0.5f){ fps_val=fps_fr/fps_acc; fps_acc=0; fps_fr=0; } }
static void overlay_render(void){ char b[32]; int y=20;
  if(set_timer && (g.state==ST_PLAY||g.state==ST_PAUSE)){ snprintf(b,sizeof b,"%d:%02d.%d",(int)g.gtime/60,(int)g.gtime%60,(int)(g.gtime*10)%10); text_o(&scr,&fsm,SW-8-text_w(&fsm,b,1),y,b,0xFFE080,0,1); y+=set_bigtext?14:9; }
  if(set_showfps){ snprintf(b,sizeof b,"%d FPS",(int)(fps_val+0.5f)); text_o(&scr,&fsm,SW-8-text_w(&fsm,b,1),y,b,0x80FF80,0,1); }
}
/* ---------- difficulty select ---------- */
static int diff_open(int i){ return i<3 || unlock4; }
static void diff_update(float dt){
  g.t+=dt; part_update(dt);
  int prev=g.diff;
  if(in.pressed[K_W]||in.pressed[K_UP]) g.diff=(g.diff+NDIFF-1)%NDIFF;
  if(in.pressed[K_S]||in.pressed[K_DOWN]) g.diff=(g.diff+1)%NDIFF;
  for(int i=0;i<NDIFF;i++){ int y=50+i*46; if(in.pressed[K_1+i]){ g.diff=i; in.pressed[K_ENTER]=1; }
    if(in.my>=y&&in.my<y+40&&in.mx>=50&&in.mx<SW-50){ g.diff=i; if(in.mpress[1]) in.pressed[K_ENTER]=1; } }
  if(g.diff!=prev) snd(S_MENU,0.6f,0,1);
  if(in.pressed[K_ENTER]||in.pressed[K_SPACE]){
    if(!diff_open(g.diff)){ snd(S_EMPTY,0.8f,0,0.6f); }
    else { snd(S_SELECT,1,0,g.diff==0?1.6f:(g.diff==3?0.6f:1)); g.state=ST_CHARSEL; g.act=0; g.sel=0; charsel_next=0; } }
  if(in.pressed[K_ESC]) title_enter();
}
static void draw_pacifier(float x,float y,u32 bg){
  fill_circle(&scr,x-8,y,5,0xFF80C0); fill_circle(&scr,x-8,y,3,bg);           /* ring */
  fill_circle(&scr,x-1,y-4,3.5f,0xF8F0F8); fill_circle(&scr,x-1,y+4,3.5f,0xF8F0F8); fill_rect(&scr,(int)x-4,(int)y-4,6,9,0xF8F0F8); /* shield */
  fill_circle(&scr,x-1,y,1.6f,0xFF80C0);
  fill_circle(&scr,x+5,y,2.2f,0xF0C890); fill_circle(&scr,x+8,y,3,0xF0C890);  /* teat */
}
static void diff_render(void){
  render_world(0); blend_rect(&scr,0,0,SW,SH,0x000000,170);
  if(g.diff==0) blend_rect(&scr,0,0,SW,SH,0xFF90C8,70);
  text_c(&scr,&fbg,SW/2,14,g.diff==0?"AWW, IS THIS TOO SCARY?":"HOW MUCH DO YOU WANT TO BLEED?",g.diff==0?0xFFB0D8:0xD02020,0,1);
  for(int i=0;i<NDIFF;i++){ const DiffDef*d=&dd[i]; int x=50, y=50+i*46, w=SW-100, h=40; int s=i==g.diff, open=diff_open(i);
    u32 bg=i==0?(s?0x5A2440:0x2A1420):(open?(s?0x301010:0x101010):0x080808);
    blend_rect(&scr,x,y,w,h,bg,225); rect_line(&scr,x,y,w,h,s?(i==0?0xFF70B0:0xFF3030):0x404040);
    float ix=x+20, iy=y+20;
    if(i==0) draw_pacifier(ix,iy,bg);
    else if(i==1){ fill_circle(&scr,ix,iy-2,6,0xC8C0B0); fill_rect(&scr,(int)ix-4,(int)iy+2,8,5,0xC8C0B0); fill_circle(&scr,ix-2.5f,iy-2,1.8f,0x101010); fill_circle(&scr,ix+2.5f,iy-2,1.8f,0x101010); }
    else if(i==2||open){ float pu=0.8f+0.2f*sinf(g.rt*(i==3?9:5)); glow(&scr,ix,iy,(i==3?13:10)*pu,i==3?0xFF1000:0xFF5010,1.2f); fill_circle(&scr,ix,iy,3,0xFFE0A0); }
    else { fill_rect(&scr,(int)ix-6,(int)iy-1,12,9,0x505058); fill_circle(&scr,ix,iy-3,4,0x505058); fill_circle(&scr,ix,iy-3,2.2f,bg); fill_rect(&scr,(int)ix-1,(int)iy+2,2,3,0x101010); } /* padlock */
    char k[4]; snprintf(k,sizeof k,"%d",i+1); text(&scr,&fsm,x+w-12,y+4,k,0x806060,1);
    if(open){ text(&scr,&fmd,x+40,y+6,d->name,s?(i==0?0xFFB0D8:0xFFE080):0xC0B090,1); text(&scr,&fsm,x+40,y+25,d->sub,s?0xD0C0B0:0x807060,1); }
    else { text(&scr,&fmd,x+40,y+6,"???",0x606060,1); text(&scr,&fsm,x+40,y+25,"BEAT THE GAME ON FUCKING HELL TO OPEN THIS DOOR",0x605050,1); } }
  text_c(&scr,&fsm,SW/2,SH-14,"W/S or 1-4 + ENTER  or CLICK      ESC back",0xFFE080,0,1);
}
static void charsel_update(float dt){
  g.t+=dt; part_update(dt);
  if(in.pressed[K_A]||in.pressed[K_LEFT]){ g.sel=(g.sel+3)%4; snd(S_MENU,0.6f,0,1); }
  if(in.pressed[K_D]||in.pressed[K_RIGHT]){ g.sel=(g.sel+1)%4; snd(S_MENU,0.6f,0,1); }
  for(int i=0;i<4;i++){ int x=12+i*117; if(in.mx>=x&&in.mx<x+108&&in.my>40&&in.my<240){ if(g.sel!=i){ g.sel=i; snd(S_MENU,0.5f,0,1);} if(in.mpress[1]) in.pressed[K_ENTER]=1; } }
  if(in.pressed[K_ENTER]||in.pressed[K_SPACE]){ snd(S_SELECT,1,0,1); int ch=g.act*4+g.sel; if(charsel_next) start_act(ch); else new_game(ch); }
  if(in.pressed[K_ESC] && !charsel_next){ g.state=ST_DIFF; snd(S_MENU,0.6f,0,1); }
}
static void charsel_render(void){
  render_world(0); blend_rect(&scr,0,0,SW,SH,0x000000,170);
  char hb[64]; snprintf(hb,sizeof hb,"ACT %d: %s - CHOOSE YOUR SINNER",g.act+1,act_names[g.act]); text_c(&scr,&fbg,SW/2,10,hb,0xD02020,0,1);
  for(int i=0;i<4;i++){ int ci=g.act*4+i; const CharDef*c=&cd[ci]; int x=12+i*117, y=34, w=108, h=214; int s=i==g.sel;
    blend_rect(&scr,x,y,w,h,s?0x301010:0x101010,220); rect_line(&scr,x,y,w,h,s?0xFF3030:0x404040);
    float a=s?atan2f(in.my-(y+50),in.mx-(x+w/2)):PI/2+sinf(g.rt+i)*0.3f;
    draw_player_sprite(&scr,ci,x+w/2,y+50,a,s?g.rt*8:0,c->w2,std_var(c->w2,g.act),0,0,256,3.2f);
    text_c(&scr,&fsm,x+w/2,y+90,c->name,s?0xFFFFFF:0xA0A0A0,0,1); text_c(&scr,&fsm,x+w/2,y+100,c->title,0xC04040,0,1);
    text(&scr,&fsm,x+6,y+114,"HP",0x909090,1); bar(x+28,y+115,74,4,c->hp/160,0xC02020,0x200808);
    text(&scr,&fsm,x+6,y+124,"SPD",0x909090,1); bar(x+28,y+125,74,4,(c->speed-70)/50,0x20C0C0,0x082020);
    char buf[48]; snprintf(buf,sizeof buf,"%s",wvars[c->w2][std_var(c->w2,g.act)].name); text(&scr,&fsm,x+6,y+134,buf,0xFFE0A0,1);
    text(&scr,&fsm,x+6,y+146,c->abil,0xFFC040,1); wrap_text(x+6,y+156,w-10,c->abildesc,0xB0A090); wrap_text(x+6,y+188,w-10,c->desc,0x808080); }
  text_c(&scr,&fsm,SW/2,SH-14,charsel_next?"New act, new sinner: weapons and perks start fresh, score carries over":"A/D + ENTER  or CLICK      ESC back",0xFFE080,0,1);
}
static void actclear_update(float dt){ g.card_t+=dt; part_update(dt);
  if(g.card_t>1.0f && (in.pressed[K_ENTER]||in.pressed[K_SPACE]||in.mpress[1])){ snd(S_SELECT,1,0,1); g.act++; g.sel=0; charsel_next=1; g.state=ST_CHARSEL; } }
static void actclear_render(void){
  render_world(1); post_fx(g.rt,0,0,0,0,0,0); blend_rect(&scr,0,0,SW,SH,0x000000,170);
  char b[64]; snprintf(b,sizeof b,"ACT %d COMPLETE",g.act+1); text_c(&scr,&fbg,SW/2,40,b,0x60FF80,0,3);
  text_c(&scr,&fmd,SW/2,96,act_names[g.act],0xE0D0C0,0,1);
  snprintf(b,sizeof b,"NEXT: ACT %d - %s",g.act+2,act_names[g.act+1]); text_c(&scr,&fbg,SW/2,130,b,0xD02020,0,2);
  snprintf(b,sizeof b,"SCORE %ld",g.score); text_c(&scr,&fmd,SW/2,176,b,0xFFE080,0,1);
  text_c(&scr,&fsm,SW/2,SH-24,"ENTER - choose a new character",0xFFFFFF,0,1);
}
/* ---------- loadout: browse owned weapons and variants, pick what to equip before the next level ---------- */
static int lo_sel=0, lo_list[NW], lo_n=0; static float lo_t=0;
static void loadout_build(void){ lo_n=0; for(int w=0;w<NW;w++) if(P.have[w]) lo_list[lo_n++]=w; if(lo_sel>=lo_n) lo_sel=lo_n-1; if(lo_sel<0) lo_sel=0; }
static void loadout_open(void){
  loadout_build(); lo_sel=0; for(int i=0;i<lo_n;i++) if(lo_list[i]==P.cur) lo_sel=i;
  lo_t=0; g.state=ST_LOADOUT;
}
static int lo_vcount(int w){ int c=0, n=nvars(w); for(int i=0;i<n;i++) if(P.vhave[w]&(1<<i)) c++; return c; }
static void loadout_equip(int w,int v){
  if(v<0||v>=nvars(w)||!(P.vhave[w]&(1<<v))){ snd(S_EMPTY,0.5f,0,0.6f); return; }
  if(P.vcur[w]==v) return;
  P.vcur[w]=v; int m=pmag(w); if(P.mag[w]>m){ if(w!=W_PISTOL&&w!=W_CHAINSAW) P.ammo[w]+=P.mag[w]-m; P.mag[w]=m; }
  snd(S_RELOAD,0.5f,0,1.2f);
}
static void loadout_cycle(int d){
  int w=lo_list[lo_sel], n=nvars(w); if(lo_vcount(w)<2){ snd(S_EMPTY,0.4f,0,0.6f); return; }
  int v=P.vcur[w]; for(int k=1;k<=n;k++){ int nv=((v+d*k)%n+n)%n; if(P.vhave[w]&(1<<nv)){ loadout_equip(w,nv); return; } }
}
static void loadout_start(void){
  if(lo_n>0){ int w=lo_list[lo_sel]; if(w!=P.cur){ P.lastw=P.cur; P.cur=w; } }
  snd(S_SELECT,1,0,1); g.state=ST_PLAY; start_level();
}
#define LO_LX 12
#define LO_LY 46
#define LO_RH 14
#define LO_PX 176
#define LO_PY 40
#define LO_VY (LO_PY+24)
#define LO_BTN_Y (SH-29)
static void loadout_update(float dt){
  lo_t+=dt; loadout_build(); if(lo_n==0){ loadout_start(); return; }
  int prev=lo_sel;
  if(in.pressed[K_W]||in.pressed[K_UP]||in.pressed[K_Q]) lo_sel=(lo_sel+lo_n-1)%lo_n;
  if(in.pressed[K_S]||in.pressed[K_DOWN]||in.pressed[K_E]||in.pressed[K_TAB]) lo_sel=(lo_sel+1)%lo_n;
  if(in.wheel) lo_sel=((lo_sel+(in.wheel>0?-1:1))%lo_n+lo_n)%lo_n;
  for(int k=0;k<10;k++) if(in.pressed[K_1+k]){ int st=k<9?k:-1;
    if(k==9){ int c=lo_list[lo_sel]>=9?lo_list[lo_sel]:8; for(int j=1;j<=4;j++){ int w=9+((c-9+j)%4+4)%4; if(P.have[w]){ st=w; break; } } }
    for(int i=0;i<lo_n;i++) if(lo_list[i]==st) lo_sel=i; }
  for(int i=0;i<lo_n;i++){ int y=LO_LY+i*LO_RH; if(in.mx>=LO_LX&&in.mx<LO_LX+152&&in.my>=y&&in.my<y+LO_RH-1){ lo_sel=i; } }
  if(lo_sel!=prev) snd(S_MENU,0.5f,0,1);
  int w=lo_list[lo_sel], n=nvars(w);
  if(in.pressed[K_A]||in.pressed[K_LEFT]||in.pressed[K_LBR]) loadout_cycle(-1);
  if(in.pressed[K_D]||in.pressed[K_RIGHT]||in.pressed[K_RBR]) loadout_cycle(1);
  if(in.mpress[1]){
    for(int v=0;v<n;v++){ int y=LO_VY+v*12; if(in.mx>=LO_PX+4&&in.mx<LO_PX+292&&in.my>=y-2&&in.my<y+10) loadout_equip(w,v); }
    if(lo_t>0.3f && in.mx>=SW/2-50&&in.mx<SW/2+50&&in.my>=LO_BTN_Y&&in.my<LO_BTN_Y+14){ loadout_start(); return; } }
  if(lo_t>0.3f && (in.pressed[K_ENTER]||in.pressed[K_SPACE])) loadout_start();
}
/* one stat row: label, bar (stock variant = 60%), value text, variant modifier vs stock */
static void lo_stat(int x,int y,const char*label,const char*val,float mod,int lower_better){
  text(&scr,&fsm,x,y,label,0x909090,1);
  float f=lower_better?0.6f/fmaxf(mod,0.05f):0.6f*mod;
  u32 col=fabsf(mod-1)<0.005f?0xC0A070:(((mod>1)!=(lower_better!=0))?0x50D060:0xD05040);
  bar(x+52,y+1,96,4,f,col,0x201810); fill_rect(&scr,x+52+57,y,1,6,0x707070);
  text(&scr,&fsm,x+154,y,val,0xE0D0C0,1);
  if(fabsf(mod-1)>=0.005f){ char b[16]; int pc=(int)lrintf((mod-1)*100); snprintf(b,sizeof b,"%+d%%",pc); text(&scr,&fsm,x+210,y,b,col,1); }
}
static void loadout_render(void){
  render_world(1); post_fx(g.rt,0,0,0,0,0,0); blend_rect(&scr,0,0,SW,SH,0x000000,190);
  char buf[96];
  text_c(&scr,&fbg,SW/2,6,"LOADOUT",0xFFE080,0,1);
  { int L=clampi(g.level,1,9); snprintf(buf,sizeof buf,"NEXT: ACT %d-%d  %s",g.act+1,g.level,level_names[g.act][L-1]); text_c(&scr,&fsm,SW/2,26,buf,0xC0A0A0,0,1); }
  if(lo_n==0) return;
  /* weapon list */
  for(int i=0;i<lo_n;i++){ int w=lo_list[i], y=LO_LY+i*LO_RH, s=i==lo_sel; int cnt=lo_vcount(w), n=nvars(w);
    blend_rect(&scr,LO_LX,y,152,LO_RH-2,s?0x401010:0x141010,220); rect_line(&scr,LO_LX,y,152,LO_RH-2,s?0xFF4040:0x403030);
    char k[4]; snprintf(k,sizeof k,"%c",w<9?'1'+w:'0'); text(&scr,&fsm,LO_LX+4,y+3,k,0x806060,1);
    text(&scr,&fsm,LO_LX+14,y+3,wd[w].name,s?0xFFE080:0xC0B090,1);
    if(w==P.cur) text(&scr,&fsm,LO_LX+14+text_w(&fsm,wd[w].name,1)+4,y+3,"*",0xFF6040,1);
    if(n>1){ snprintf(buf,sizeof buf,"%d/%d",cnt,n); text(&scr,&fsm,LO_LX+148-text_w(&fsm,buf,1),y+3,buf,cnt>1?0xA0C0FF:0x606878,1); } }
  /* detail panel */
  int w=lo_list[lo_sel], n=nvars(w), vc=P.vcur[w]; const WeapDef*W=&wd[w]; const WVar*V=&wvars[w][vc];
  int px=LO_PX, py=LO_PY, pw=292, ph=SH-33-LO_PY;
  blend_rect(&scr,px,py,pw,ph,0x141010,230); rect_line(&scr,px,py,pw,ph,0x804040);
  text_o(&scr,&fmd,px+6,py+5,W->name,0xFFE0A0,0,1);
  draw_player_sprite(&scr,P.ch,px+pw-62,py+52,sinf(g.rt*0.8f)*0.2f,0,w,vc,P.vpaint[w],0,256,3.0f);
  for(int v=0;v<n;v++){ int y=LO_VY+v*12, own=(P.vhave[w]>>v)&1, eq=v==vc; const WVar*Q=&wvars[w][v];
    if(eq) blend_rect(&scr,px+4,y-2,200,12,0x502010,200);
    if(own){ text(&scr,&fsm,px+8,y,eq?">":"-",eq?0xFF3030:0x605050,1); text(&scr,&fsm,px+16,y,Q->name,eq?0xFFE080:0xC0B090,1);
      char tg[48]=""; if(Q->light) strcat(tg," LIGHT"); if(Q->scope) strcat(tg," SCOPE"); if(Q->supp) strcat(tg," SILENCED"); if(Q->drum) strcat(tg," DRUM"); if(Q->shortb) strcat(tg," SHORT");
      if(tg[0]) text(&scr,&fsm,px+16+text_w(&fsm,Q->name,1)+2,y,tg,0x7090B0,1); }
    else text(&scr,&fsm,px+16,y,"???  not found yet",0x504848,1); }
  /* stats of the equipped variant, with perks applied; % = variant modifier vs the stock model */
  int sy=LO_VY+6*12+6; fill_rect(&scr,px+6,sy-4,pw-12,1,0x403030);
  float dmg=W->dmg*V->dmg*P.m_dmg, rate=W->rate*V->rate*P.m_rate, spr=W->spread*V->spread*P.m_spread;
  if(W->pellets>1) snprintf(buf,sizeof buf,"%.0f x%d",dmg,W->pellets); else snprintf(buf,sizeof buf,"%.0f",dmg); lo_stat(px+8,sy,"DAMAGE",buf,V->dmg,0);
  snprintf(buf,sizeof buf,"%.1f/s",rate); lo_stat(px+8,sy+12,"FIRE RATE",buf,V->rate,0);
  if(W->speed<=0&&W->proj!=PR_RAIL) snprintf(buf,sizeof buf,"-"); else snprintf(buf,sizeof buf,"%.1f deg",spr*57.3f); lo_stat(px+8,sy+24,"SPREAD",buf,V->spread,1);
  snprintf(buf,sizeof buf,"%d",pmag(w)); lo_stat(px+8,sy+36,w==W_CHAINSAW?"FUEL":"MAGAZINE",buf,V->mag,0);
  if(w==W_CHAINSAW) snprintf(buf,sizeof buf,"-"); else snprintf(buf,sizeof buf,"%.2fs",preload(w)); lo_stat(px+8,sy+48,"RELOAD",buf,V->reload,1);
  snprintf(buf,sizeof buf,"%.0f",dmg*W->pellets*rate); lo_stat(px+8,sy+60,"DPS",buf,V->dmg*V->rate,0);
  if(w==W_PISTOL) snprintf(buf,sizeof buf,"AMMO  %d / INF",P.mag[w]); else if(w==W_CHAINSAW) snprintf(buf,sizeof buf,"FUEL  %d",P.mag[w]); else snprintf(buf,sizeof buf,"AMMO  %d / %d",P.mag[w],P.ammo[w]);
  text(&scr,&fsm,px+8,sy+76,buf,0xA09080,1);
  text(&scr,&fsm,px+pw-6-text_w(&fsm,"% vs stock model",1),sy+76,"% vs stock model",0x605050,1);
  /* start button + hints */
  { int bx=SW/2-50, by=LO_BTN_Y, hv=in.mx>=bx&&in.mx<bx+100&&in.my>=by&&in.my<by+14; blend_rect(&scr,bx,by,100,14,hv?0x502010:0x301010,230); rect_line(&scr,bx,by,100,14,hv?0xFF6040:0xA04040);
    text_c(&scr,&fsm,SW/2,by+4,"START LEVEL",0xFFE080,0,1); }
  text(&scr,&fsm,8,SH-11,"W/S 1-0 WEAPON   A/D [ ] Z/X VARIANT",0x907060,1);
  text(&scr,&fsm,SW-8-text_w(&fsm,"ENTER START  * = IN HAND",1),SH-11,"ENTER START  * = IN HAND",0x907060,1);
}
static void perk_update(float dt){
  (void)dt; for(int k=0;k<3;k++){ int x=40+k*140; if(in.mx>=x&&in.mx<x+120&&in.my>100&&in.my<200){ if(g.sel!=k){ g.sel=k; snd(S_MENU,0.5f,0,1);} if(in.mpress[1]) in.pressed[K_ENTER]=1; }
    if(in.pressed[K_1+k]){ g.sel=k; in.pressed[K_ENTER]=1; } }
  if(in.pressed[K_A]||in.pressed[K_LEFT]){ g.sel=(g.sel+2)%3; snd(S_MENU,0.6f,0,1); }
  if(in.pressed[K_D]||in.pressed[K_RIGHT]){ g.sel=(g.sel+1)%3; snd(S_MENU,0.6f,0,1); }
  if(in.pressed[K_ENTER]){ apply_perk(g.perk_choices[g.sel]); snd(S_SELECT,1,0,1); g.level++; loadout_open(); }
}
static void perk_render(void){
  render_world(1); post_fx(g.rt,0,0,0,0,0,0); blend_rect(&scr,0,0,SW,SH,0x000000,180);
  text_c(&scr,&fbg,SW/2,20,"LEVEL CLEARED",0x60FF80,0,2);
  char buf[96]; snprintf(buf,sizeof buf,"KILLS %d   TIME %d:%02d   SCORE %ld",g.lvkills,(int)g.lvtime/60,(int)g.lvtime%60,g.score); text_c(&scr,&fsm,SW/2,62,buf,0xE0E0E0,0,1);
  text_c(&scr,&fmd,SW/2,80,g.diff==0?"PICK A TOY, SWEETIE":"CHOOSE A GIFT FROM THE DARK",g.diff==0?0xFFB0D8:0xC0A0A0,0,1);
  for(int k=0;k<3;k++){ int x=40+k*140, y=100; int s=k==g.sel; const PerkDef*p=&pd[g.perk_choices[k]];
    blend_rect(&scr,x,y,120,100,s?0x401010:0x141010,230); rect_line(&scr,x,y,120,100,s?0xFF4040:0x504040);
    snprintf(buf,sizeof buf,"%d",k+1); text_o(&scr,&fmd,x+6,y+4,buf,0x806060,0,1);
    text_c(&scr,&fmd,x+60,y+24,p->name,s?0xFFE080:0xC0B090,0,1); wrap_text(x+8,y+50,104,p->desc,0xD0C0B0); }
  text_c(&scr,&fsm,SW/2,SH-20,"1/2/3, A/D + ENTER, or CLICK",0xFFE080,0,1);
}
static void dead_update(float dt){ g.t+=dt*0.3f; part_update(dt*0.3f);
  if((in.pressed[K_C]||in.pressed[K_SPACE]) && can_continue()){ snd(S_SELECT,1,0,1); continue_level(); }
  else if(in.pressed[K_R]){ snd(S_SELECT,1,0,1); new_game(g.lastch); } else if(in.pressed[K_ENTER]||in.pressed[K_ESC]){ title_enter(); } }
static void stats_block(int y){
  char buf[96]; int acc=g.shots?g.hits*100/g.shots:0; if(acc>100) acc=100;
  snprintf(buf,sizeof buf,"REACHED  ACT %d-%d  %s  -  %s",g.act+1,g.level,g.lname?g.lname:"",dd[g.diff].name); text_c(&scr,&fmd,SW/2,y,buf,0xE0D0C0,0,1);
  snprintf(buf,sizeof buf,"KILLS %d    BEST COMBO %d    ACCURACY %d%%",g.total_kills,g.best_combo,acc); text_c(&scr,&fsm,SW/2,y+18,buf,0xC0B0A0,0,1);
  snprintf(buf,sizeof buf,"TIME %d:%02d    SCORE %ld    BEST %ld",(int)g.gtime/60,(int)g.gtime%60,g.score,g.hiscore); text_c(&scr,&fsm,SW/2,y+30,buf,0xFFE080,0,1);
}
static void dead_render(void){
  render_world(0); post_fx(g.rt,0.4f,1,g.hell,0,1,0); draw_screen_blood(); blend_rect(&scr,0,0,SW,SH,0x200000,120);
  text_c(&scr,&fbg,SW/2,60,g.diff==0?"NAP TIME":"YOU DIED",g.diff==0?0xFF80C0:0xD01010,0x000000,4);
  stats_block(140);
  { char b[80]; if(can_continue()){ snprintf(b,sizeof b,"C / SPACE  RETRY FROM CHECKPOINT %d-%d",ck_g.act+1,ck_g.level); text_c(&scr,&fmd,SW/2,SH-50,b,0xFFE080,0,1); }
    else text_c(&scr,&fmd,SW/2,SH-50,"NO RETRIES LEFT. START OVER, SINNER.",0xFF4040,0,1);
    if(DF->ckact) snprintf(b,sizeof b,"checkpoints only at the start of an act - you were warned");
    else if(DF->cont>=0) snprintf(b,sizeof b,"retries left this act: %d - checkpoints every 4 levels",DF->cont-continues>0?DF->cont-continues:0);
    else if(g.diff==0) snprintf(b,sizeof b,"don't cry, sweetie - you can try again as many times as you like");
    else snprintf(b,sizeof b,"checkpoints every 4 levels - score and gear as when you reached it");
    text_c(&scr,&fsm,SW/2,SH-32,b,g.diff==0?0xE090B8:0x907070,0,1); }
  text_c(&scr,&fmd,SW/2,SH-18,"R  NEW RUN        ENTER  MENU",0xFFFFFF,0,1);
}
static void win_update(float dt){ g.t+=dt; part_update(dt);
  if(in.pressed[K_ENTER]){ g.loop++; g.act=0; g.sel=0; charsel_next=1; g.state=ST_CHARSEL; snd(S_ROAR,1,0,0.6f); }
  else if(in.pressed[K_ESC]) title_enter(); }
static void win_render(void){
  render_world(1); post_fx(g.rt,0,0,0.5f,0,0,0); blend_rect(&scr,0,0,SW,SH,0x000000,170);
  text_c(&scr,&fbg,SW/2,40,"YOU CLAWED YOUR WAY",0xE0D0C0,0,2); text_c(&scr,&fbg,SW/2,76,"OUT OF THE DEEP",0xD02020,0,3);
  stats_block(140);
  text_c(&scr,&fmd,SW/2,SH-40,"ENTER  DESCEND AGAIN (HARDER)",0xFFE080,0,1); text_c(&scr,&fsm,SW/2,SH-22,"ESC  MENU",0xA0A0A0,0,1);
}

/* ---------- save / load slots ---------- */
static int slot_mode=0, slot_ret=ST_TITLE, slot_sel=0, slot_confirm=-1; static float slot_note_t=0; static char slot_note[64];
static void slot_open(int save,int ret){ slot_mode=save; slot_ret=ret; slot_sel=0; slot_confirm=-1; slot_note_t=0; g.state=ST_SLOTS; }
static void slots_update(float dt){
  slot_note_t-=dt;
  if(in.pressed[K_W]||in.pressed[K_UP]){ slot_sel=(slot_sel+2)%3; slot_confirm=-1; snd(S_MENU,0.6f,0,1); }
  if(in.pressed[K_S]||in.pressed[K_DOWN]){ slot_sel=(slot_sel+1)%3; slot_confirm=-1; snd(S_MENU,0.6f,0,1); }
  int go=in.pressed[K_ENTER]||in.pressed[K_SPACE];
  for(int k=0;k<3;k++){ if(in.pressed[K_1+k]){ if(slot_sel!=k) slot_confirm=-1; slot_sel=k; go=1; }
    int y=70+k*52; if(in.mx>SW/2-150&&in.mx<SW/2+150&&in.my>=y&&in.my<y+44){ if(slot_sel!=k){ slot_sel=k; slot_confirm=-1; snd(S_MENU,0.5f,0,1);} if(in.mpress[1]) go=1; } }
  if(in.pressed[K_ESC]){ g.state=slot_ret; return; }
  if(!go) return;
  SaveHdr hd; int used=slot_info(slot_sel,&hd);
  if(slot_mode){
    if(used && slot_confirm!=slot_sel){ slot_confirm=slot_sel; snd(S_MENU,0.8f,0,0.7f); return; }
    if(save_slot(slot_sel)){ snd(S_SELECT,1,0,1); snprintf(slot_note,sizeof slot_note,"SAVED TO SLOT %d",slot_sel+1); }
    else { snd(S_EMPTY,1,0,0.6f); snprintf(slot_note,sizeof slot_note,"SAVE FAILED"); }
    slot_note_t=2; slot_confirm=-1;
  } else {
    if(!used){ snd(S_EMPTY,1,0,0.6f); snprintf(slot_note,sizeof slot_note,"SLOT %d IS EMPTY",slot_sel+1); slot_note_t=1.5f; return; }
    snd(S_SELECT,1,0,1); if(!load_slot(slot_sel)){ g.state=ST_SLOTS; snprintf(slot_note,sizeof slot_note,"COULD NOT LOAD SLOT %d",slot_sel+1); slot_note_t=2; }
  }
}
static void slots_render(void){
  if(slot_ret==ST_PAUSE) render_world(1); else render_world(0);
  blend_rect(&scr,0,0,SW,SH,0x000000,190);
  text_c(&scr,&fbg,SW/2,22,slot_mode?"SAVE GAME":"LOAD GAME",slot_mode?0x60FF80:0xFFE080,0,2);
  for(int k=0;k<3;k++){ int y=70+k*52, x=SW/2-150; int s=k==slot_sel; SaveHdr hd; int used=slot_info(k,&hd);
    blend_rect(&scr,x,y,300,44,s?0x301010:0x141010,230); rect_line(&scr,x,y,300,44,s?0xFF4040:0x504040);
    char b[96]; snprintf(b,sizeof b,"SLOT %d",k+1); text_o(&scr,&fmd,x+8,y+5,b,s?0xFFE080:0xA09080,0,1);
    if(used){ snprintf(b,sizeof b,"%s   ACT %d-%d  %s",cd[hd.ch].name,hd.act+1,hd.level,level_names[hd.act][hd.level-1]); text(&scr,&fsm,x+8,y+22,b,0xE0D0C0,1);
      time_t tt=(time_t)hd.when; struct tm*tm=localtime(&tt); char ds[32]="?"; if(tm) strftime(ds,sizeof ds,"%Y-%m-%d %H:%M",tm);
      snprintf(b,sizeof b,"SCORE %ld   %s",hd.score,ds); text(&scr,&fsm,x+8,y+32,b,0x908070,1);
      draw_player_sprite(&scr,hd.ch,x+280,y+22,PI/2,0,cd[hd.ch].w2,0,0,0,256,1.6f); }
    else text(&scr,&fsm,x+8,y+24,"- EMPTY -",0x605050,1);
    if(slot_mode && slot_confirm==k) text_c(&scr,&fsm,SW/2,y+46,"PRESS AGAIN TO OVERWRITE",0xFF6040,0,1); }
  if(slot_note_t>0) text_c(&scr,&fmd,SW/2,SH-44,slot_note,0xFFFFFF,0,1);
  text_c(&scr,&fsm,SW/2,SH-26,slot_mode?"saves your progress at the start of the current level":"you resume at the start of the saved level",0x907070,0,1);
  text_c(&scr,&fsm,SW/2,SH-14,"1/2/3 or W/S + ENTER, CLICK      ESC back",0xFFE080,0,1);
}

/* ---------- dispatch ---------- */
static void game_update(float dt){
  g.rt+=dt; overlay_update(dt);
  if(in.pressed[K_M]){ g.musicoff=!g.musicoff; settings_apply(); settings_save(); }
  switch(g.state){
    case ST_TITLE: title_update(dt); break;
    case ST_HELP: if(in.pressed[K_ENTER]||in.pressed[K_ESC]||in.mpress[1]) g.state=ST_TITLE; part_update(dt); break;
    case ST_CHARSEL: charsel_update(dt); break;
    case ST_DIFF: diff_update(dt); break;
    case ST_SETTINGS: settings_update(dt); break;
    case ST_PLAY: play_update(dt); break;
    case ST_PAUSE: if(in.pressed[K_ESC]||in.pressed[K_P]) g.state=ST_PLAY; if(in.pressed[K_S]||in.pressed[K_F]) slot_open(1,ST_PAUSE); if(in.pressed[K_O]) settings_open(ST_PAUSE); if(in.pressed[K_Q]) { save_hiscore(); title_enter(); } break;
    case ST_SLOTS: slots_update(dt); break;
    case ST_PERK: perk_update(dt); break;
    case ST_LOADOUT: loadout_update(dt); break;
    case ST_DEAD: dead_update(dt); break;
    case ST_WIN: win_update(dt); break;
    case ST_ACTCLEAR: actclear_update(dt); break;
  }
}
static void game_render(void){
  switch(g.state){
    case ST_TITLE: title_render(); break;
    case ST_HELP: help_render(); break;
    case ST_CHARSEL: charsel_render(); break;
    case ST_DIFF: diff_render(); break;
    case ST_SETTINGS: settings_render(); break;
    case ST_PLAY: case ST_PAUSE: {
      render_world(1);
      float lowhp=P.alive?clampf(1-P.hp/(P.maxhp*0.35f),0,1):0;
      post_fx(g.rt,clampf(g.redflash,0,1)*set_flash/10.f,lowhp,g.hell>0.6f?(g.hell-0.6f)*2:0,(g.slowmo>0&&P.alive)?0.6f:0,set_flash<5?0:(g.redflash>0.25f?2:(g.shake*set_shake/10.f>8?1:0)),(PMECH==2&&P.abil_t>0)?0.5f:0);
      draw_screen_blood(); hud();
      if(g.state==ST_PAUSE){ blend_rect(&scr,0,0,SW,SH,0x000000,160); text_c(&scr,&fbg,SW/2,SH/2-30,"PAUSED",0xFFFFFF,0,3); text_c(&scr,&fsm,SW/2,SH/2-44,DF->name,g.diff==0?0xFF90C8:0xC04040,0,1); text_c(&scr,&fsm,SW/2,SH/2+20,"ESC resume    S save game    O settings    Q quit to menu",0xC0C0C0,0,1); }
      else crosshair(P.reload_t>0);
      break; }
    case ST_PERK: perk_render(); break;
    case ST_LOADOUT: loadout_render(); break;
    case ST_SLOTS: slots_render(); break;
    case ST_DEAD: dead_render(); break;
    case ST_WIN: win_render(); break;
    case ST_ACTCLEAR: actclear_render(); break;
  }
  overlay_render();
  if(g.state!=ST_PLAY){ int x=in.mx, y=in.my; fill_rect(&scr,x-1,y-1,3,3,0x000000); pset(&scr,x,y,0xFFFFFF); line(&scr,x,y,x+5,y+3,0xFFFFFF); line(&scr,x,y,x+2,y+5,0xFFFFFF); }
}
