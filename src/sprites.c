/* GUTTER HELL - procedural sprites: every actor is built from outlined ellipses/capsules at runtime */
typedef struct { u8 k; float x,y,a,b,ang,x2,y2; u32 c; } SPart;
#define MAXSP 200
static SPart sp[MAXSP]; static int nsp;
static float S_x,S_y,S_ca,S_sa,S_sc,S_ang;
#define OUTLINE 0x0A0606
#define GUNMETAL 0x2A2A30
#define WOOD 0x6A4A2A
static void sp_begin(float x,float y,float ang,float sc){ nsp=0; S_x=x; S_y=y; S_ca=cosf(ang); S_sa=sinf(ang); S_sc=sc; S_ang=ang; }
static void tl(float f,float r,float*x,float*y){ *x=S_x+(f*S_ca-r*S_sa)*S_sc; *y=S_y+(f*S_sa+r*S_ca)*S_sc; }
static void E(float f,float r,float a,float b,float rot,u32 c){ if(nsp>=MAXSP) return; SPart*p=&sp[nsp++]; p->k=0; tl(f,r,&p->x,&p->y); p->a=a*S_sc; p->b=b*S_sc; p->ang=S_ang+rot; p->c=c; }
static void C(float f,float r,float rad,u32 c){ E(f,r,rad,rad,0,c); }
static void K(float f0,float r0,float f1,float r1,float w,u32 c){ if(nsp>=MAXSP) return; SPart*p=&sp[nsp++]; p->k=1; tl(f0,r0,&p->x,&p->y); tl(f1,r1,&p->x2,&p->y2); p->a=w*S_sc; p->c=c; }
static void sp_flush(Surf*s,float flash,int alpha,float dark,int outline){
  for(int pass=outline?0:1;pass<2;pass++) for(int i=0;i<nsp;i++){ SPart*p=&sp[i]; u32 c;
    if(pass==0) c=OUTLINE; else { c=p->c; if(dark!=1.0f) c=mulc(c,dark); if(flash>0) c=mixc(c,0xFFFFFF,clampf(flash,0,1)); }
    float o=pass==0?1.0f:0.0f;
    if(p->k==0) ellipse_rot(s,p->x,p->y,p->a+o,p->b+o,p->ang,c,alpha);
    else capsule(s,p->x,p->y,p->x2,p->y2,p->a+o,c,alpha); }
  nsp=0;
}
static void shadow(Surf*s,float x,float y,float r,int a){ ellipse_rot(s,x+1.5f,y+2.5f,r*1.05f,r*0.75f,0,0x000000,a); }

/* ---------- per-instance appearance ---------- */
typedef struct { u32 skin,shirt,pants,hair,hatc,accc; int hat,acc,acc2; float bulk, scale; } Look;
static u32 hpick(const u32*a,int n,u32 vs,int k){ return a[hash3((int)vs,k,911)%(u32)n]; }
static int ipick(const int*a,int n,u32 vs,int k){ return a[hash3((int)vs,k,913)%(u32)n]; }
static float hfr(u32 vs,int k){ return hashf((int)vs,k,917); }
static const u32 skins[6]={0xF0C8A0,0xD8A880,0xC09070,0x9A6A48,0x7A5038,0x5A3A28};
static void make_look(const EnemyDef*d,u32 vs,Look*L){
  memset(L,0,sizeof *L); L->skin=hpick(skins,6,vs,1); L->bulk=0.92f+hfr(vs,2)*0.18f; L->scale=1; L->shirt=d?d->c1:0x606060; L->pants=d?d->c2:0x303030;
  static const u32 hairs[6]={0x101010,0x2A1A10,0x5A3A1A,0x8A6A3A,0x6A6A6A,0xC0B070};
  L->hair=hpick(hairs,6,vs,3); L->hatc=L->hair; L->accc=0xC8A040;
  int of=d?d->outfit:OF_NONE;
  switch(of){
    case OF_THUG: { static const u32 sh[6]={0x50525A,0x202024,0x1A2240,0x5A1A1A,0x3A4030,0x6A6A70}; static const int hs[5]={H_HOOD,H_HOOD,H_BEANIE,H_CAP,H_BANDANA};
      L->shirt=hpick(sh,6,vs,4); L->hat=ipick(hs,5,vs,5); L->hatc=L->hat==H_HOOD?L->shirt:hpick(sh,6,vs,6); if(hfr(vs,7)<0.25f) L->acc=ACC_CHAIN; break; }
    case OF_GANG: { u32 sh[7]={d->c1,0x8A1C1C,0x1C3A8A,0xD8D8D0,0x151515,0xC0A020,0x5A2A7A}; static const int hs[7]={H_CAP,H_HAIR,H_BANDANA,H_BEANIE,H_MOHAWK,H_BALD,H_CAP};
      L->shirt=hpick(sh,7,vs,4); L->hat=ipick(hs,7,vs,5); L->hatc=hpick(sh,7,vs,6); if(L->hat==H_MOHAWK) L->hatc=hfr(vs,8)<0.5f?0xD02020:0x20A0D0;
      if(hfr(vs,7)<0.3f) L->acc=ACC_CHAIN; else if(hfr(vs,7)<0.4f) L->acc=ACC_PACK; break; }
    case OF_JUNKIE: { static const u32 sh[4]={0x6A5A3A,0x5A5A50,0x4A3A3A,0x7A6A5A}; static const int hs[4]={H_HAIR,H_LONGHAIR,H_BEANIE,H_HOOD};
      L->shirt=hpick(sh,4,vs,4); L->hat=ipick(hs,4,vs,5); L->hatc=mulc(L->shirt,0.8f); L->skin=mixc(L->skin,0xB0B8A0,0.35f); break; }
    case OF_BRUTE: { static const u32 sh[4]={0x202020,0x2A1A1A,0x1A2028,0x2A2A20}; static const int hs[4]={H_BALD,H_BALD,H_BEANIE,H_GASMASK};
      L->shirt=hpick(sh,4,vs,4); L->hat=ipick(hs,4,vs,5); L->hatc=0x181818; if(hfr(vs,7)<0.6f){ L->acc=ACC_VEST; L->accc=0x303034; } break; }
    case OF_REDNECK: { static const u32 sh[6]={0x8A2A20,0x2A4A8A,0x3A6A3A,0x7A5A2A,0xD8D0C0,0x6A2A4A}; static const u32 pa[3]={0x2A3A5A,0x3A4A6A,0x4A3A2A}; static const int hs[6]={H_TRUCKER,H_COWBOY,H_CAP,H_HAIR,H_BANDANA,H_BALD};
      static const u32 hc[5]={0x2A4A2A,0x8A1A1A,0xD8D0B0,0x5A3A1A,0x1A1A3A};
      L->shirt=hpick(sh,6,vs,4); L->pants=hpick(pa,3,vs,9); L->hat=ipick(hs,6,vs,5); L->hatc=L->hat==H_COWBOY?0x6A4A2A:hpick(hc,5,vs,6);
      if(hfr(vs,7)<0.5f) L->acc=ACC_BEARD; if(hfr(vs,10)<0.15f) L->acc2=ACC_BANDO; break; }
    case OF_FARMER: { static const u32 sh[4]={0x4A5A7A,0x6A5A3A,0x7A3A2A,0x5A6A4A}; static const int hs[5]={H_COWBOY,H_BOONIE,H_TRUCKER,H_HAIR,H_BALD};
      L->shirt=hpick(sh,4,vs,4); L->hat=ipick(hs,5,vs,5); L->hatc=hfr(vs,6)<0.5f?0xC0A060:0x5A4A30; if(hfr(vs,7)<0.4f) L->acc=ACC_BEARD; if(hfr(vs,10)<0.3f){ L->acc2=ACC_APRON; L->accc=0x8A7A6A; } break; }
    case OF_HUNTER: { static const u32 sh[4]={0x4A5A2A,0x5A4A2A,0x3A4A30,0xD06020}; static const int hs[3]={H_BOONIE,H_CAP,H_BEANIE};
      L->shirt=hpick(sh,4,vs,4); L->hat=ipick(hs,3,vs,5); L->hatc=hfr(vs,6)<0.5f?0xE06010:0x4A5A2A; L->acc=hfr(vs,7)<0.5f?ACC_BANDO:ACC_PACK; L->accc=0x5A3A1A; break; }
    case OF_SOLDIER: { static const u32 sh[3]={0x2A3020,0x3A3A2A,0x22222A}; static const int hs[4]={H_HELMET,H_HELMET,H_GASMASK,H_BERET};
      L->shirt=hpick(sh,3,vs,4); L->pants=mulc(L->shirt,0.8f); L->hat=ipick(hs,4,vs,5); L->hatc=L->hat==H_BERET?0x6A1818:0x3A402A; L->acc=ACC_VEST; L->accc=0x1E2218; if(hfr(vs,7)<0.3f) L->acc2=ACC_PACK; break; }
    case OF_COP: { static const u32 sh[3]={0x4A5060,0x505868,0x3A4450}; static const int hs[4]={H_POLICECAP,H_POLICECAP,H_USHANKA,H_HAIR};
      L->shirt=hpick(sh,3,vs,4); L->hat=ipick(hs,4,vs,5); L->hatc=L->hat==H_USHANKA?0x4A4038:0x3A4450; if(hfr(vs,7)<0.25f){ L->acc=ACC_COAT; L->accc=0x4A4A48; } break; }
    case OF_RIOT: L->shirt=0x2A3038; L->hat=H_RIOT; L->hatc=0x1A1E24; L->acc=ACC_VEST; L->accc=0x14181E; L->bulk=1.08f; break;
    case OF_MINER: { static const u32 sh[4]={0x3A3A34,0x2A3040,0x4A3A2A,0x8A5A20}; L->shirt=hpick(sh,4,vs,4); L->hat=H_MINER; L->hatc=hfr(vs,6)<0.7f?0xD0B020:0xD06010;
      L->skin=mulc(L->skin,0.85f); if(hfr(vs,7)<0.4f) L->acc=ACC_BEARD; if(hfr(vs,10)<0.25f) L->acc2=ACC_PACK; break; }
    default: L->hat=H_HAIR;
  }
}
static u32 tint(u32 c,u32 vs,int k){ float b=0.85f+hfr(vs,k)*0.3f; return mulc(c,b); }

/* ---------- weapons in hand ---------- */
enum { HOLD_NONE, HOLD_ONE, HOLD_TWO, HOLD_HEAVY, HOLD_MELEE, HOLD_THROW, HOLD_SHIELD };
static int hold_for(int cls){
  switch(cls){ case W_PISTOL: case W_MAGNUM: return HOLD_ONE; case W_MINIGUN: case W_ROCKET: case W_CHAINSAW: return HOLD_HEAVY; case -1: return HOLD_NONE; }
  return HOLD_TWO;
}
static float gun_end(int cls,int var){
  const WVar*v=&wvars[cls][var<0?0:var]; float L=v->len;
  switch(cls){ case W_PISTOL: return 5+5*L+(v->supp?3:0); case W_MAGNUM: return 5+6*L; case W_UZI: return 3+8*L; case W_PUMP: return 3+11*L; case W_SAWED: return 3+10*L;
    case W_AK: return 2+14*L; case W_MINIGUN: return 20; case W_ROCKET: return 16*L; case W_FLAMER: return 17; case W_GL: return 6+7*L; case W_CHAINSAW: return 6+12*L; }
  return 16;
}
static void gun_parts(int cls,int var,int paint){
  if(var<0) var=0; const WVar*v=&wvars[cls][var]; float L=v->len; u32 m=paint>=0&&paint<NPAINT?paints[paint]:GUNMETAL; u32 dk=mulc(m,0.6f);
  switch(cls){
    case W_PISTOL: K(5,0.5f,5+5*L,0.5f,0.95f,m); if(v->supp) K(5+5*L,0.5f,8+5*L,0.5f,1.2f,0x18181A); if(v->shortb) C(6,0.5f,1.3f,dk); break;
    case W_MAGNUM: K(5,0.5f,5+6*L,0.5f,0.9f,m); C(6.5f,0.5f,1.5f,dk); if(v->scope) K(6,0.5f,9+2*L,0.5f,0.75f,0x505060); break;
    case W_UZI: K(3,0.5f,3+8*L,0.5f,1.2f,m); if(v->drum) C(6,0.5f,2.4f,dk); else K(6,0.5f,6,3,0.6f,dk); if(!v->shortb) K(1,0.5f,3,0.5f,0.6f,dk); break;
    case W_PUMP: K(-1,1,3,1,1.2f,WOOD); K(3,1,3+11*L,1,1.0f,m); K(8,1,11,1,1.3f,v->shortb?dk:0x3A2A1A); break;
    case W_SAWED: if(!v->shortb||L>0.6f) K(-1,1,3,1,1.2f,WOOD); K(3,0.4f,3+10*L,0.4f,0.7f,m); K(3,1.6f,3+10*L,1.6f,0.7f,m); break;
    case W_AK: { if(v->shortb) K(0,1,2,1,0.5f,dk); else K(-2,1,2,1,1.2f,paint==0||paint==4?WOOD:m); K(2,1,2+14*L,1,0.95f,m);
      if(v->drum) C(7,1,2.6f,dk); else { K(6,1,7,3,0.8f,dk); K(7,3,6.5f,4.5f,0.7f,dk); }
      K(8,1,8+4*L,1,1.25f,paint==0?WOOD:mulc(m,1.2f)); if(v->scope) K(4,1,9,1,0.8f,0x505060); break; }
    case W_CHAINSAW: K(6,1,6+12*L,1,2.2f,0x707078); K(3,1,7,1,2.4f,paint==0?0xC09020:m); for(int i=0;i<6;i++) C(8+i*2*L,(i&1)?3.2f:-1.2f,0.5f,0xD0D0D0); break;
    case W_FLAMER: C(-3.5f,0,2.6f,var==1?0x4A7A2A:0xA02010); K(2,1,10,1,1.1f,m); K(10,1,17,1,1.0f,0x505050); break;
    case W_GL: K(0,1,3,1,1.1f,WOOD); K(3,1,6+7*L,1,2.0f,var==1?0x4A5A2A:m); if(v->drum) C(5,1,3,dk); break;
    case W_MINIGUN: K(2,1,19,1,2.6f,0x34343A); K(8,1,21,1,1.4f,m); C(4,1,3,0x202024); break;
    case W_ROCKET: K(-2,1.5f,16*L,1.5f,2.4f,var==2?0x5A4A30:0x3A4A30); C(16*L,1.5f,2.0f,0x101010); if(v->mag>1.5f) K(-2,4.5f,16*L,4.5f,2.2f,0x3A4A30); break;
    case W_RAIL: K(4,1,18*L,1,1.4f,var==1?0x7A5020:0x2050A0); for(int i=0;i<4;i++) C(7+i*3,1,1.5f,0x80C0FF); break;
    case W_REAPER: K(2,1,16*L,1,0.9f,0x403020); C(16*L,1,2.6f,var==1?0xC0FF60:(var==2?0x60E0FF:0xD8D0B8)); break;
  }
  if(v->light) { K(gun_end(cls,var)-3,-0.9f,gun_end(cls,var)-0.5f,-0.9f,0.8f,0x30303A); C(gun_end(cls,var)-0.3f,-0.9f,0.6f,0xF0F0D0); }
}
static void melee_parts(int mw,float sx,float sy,float ang_off,u32 skin){
  /* weapon held at hand (sx,sy) pointing outward along angle ang_off relative to facing */
  const MeleeDef*m=&mwd[mw<0?0:mw]; float ca=cosf(ang_off), sa=sinf(ang_off); float L=m->len; float ex=sx+ca*L, ey=sy+sa*L;
  K(sx-ca*1.5f,sy-sa*1.5f,ex,ey,m->head==14||m->head==15?1.8f:0.75f,m->hc);
  float px=-sa, py=ca;
  switch(m->head){
    case 1: K(sx+ca*L*0.4f,sy+sa*L*0.4f,ex,ey,1.4f,m->mc); break;
    case 2: E(ex,ey,1.4f,1.0f,ang_off,m->mc); C(ex+ca*0.8f,ey+sa*0.8f,0.5f,0x101010); break;
    case 3: K(ex-px*1.6f,ey-py*1.6f,ex+px*1.6f,ey+py*1.6f,0.9f,m->mc); break;
    case 4: K(ex,ey,ex+px*2.2f-ca*0.8f,ey+py*2.2f-sa*0.8f,0.6f,m->mc); break;
    case 5: K(sx+ca*1,sy+sa*1,ex+ca*4,ey+sa*4,0.9f,m->mc); break;
    case 6: K(ex,ey,ex+ca*3,ey+sa*3,0.5f,m->mc); break;
    case 7: K(ex-px*1.5f,ey-py*1.5f,ex+px*1.5f,ey+py*1.5f,0.4f,m->mc); for(int i=-1;i<=1;i++) K(ex+px*1.5f*i,ey+py*1.5f*i,ex+px*1.5f*i+ca*3,ey+py*1.5f*i+sa*3,0.35f,m->mc); break;
    case 8: E(ex-ca*0.5f+px*1.4f,ey-sa*0.5f+py*1.4f,1.6f,1.2f,ang_off,m->mc); break;
    case 9: E(ex+ca*1.5f,ey+sa*1.5f,2.0f,1.5f,ang_off,m->mc); break;
    case 10: K(ex,ey,ex+px*2.5f+ca*1,ey+py*2.5f+sa*1,0.5f,m->mc); K(ex+px*2.5f+ca*1,ey+py*2.5f+sa*1,ex+px*1.5f+ca*3,ey+py*1.5f+sa*3,0.5f,m->mc); break;
    case 11: K(ex-px*2,ey-py*2,ex+px*2,ey+py*2,1.5f,m->mc); break;
    case 12: K(ex-px*3,ey-py*3,ex+px*3,ey+py*3,0.6f,m->mc); break;
    case 13: K(ex,ey,ex+ca*3,ey+sa*3,0.8f,m->mc); break;
    case 14: K(sx,sy,ex+ca*4,ey+sa*4,1.4f,0x707078); for(int i=0;i<5;i++) C(sx+ca*(3+i*2)+px*((i&1)?1.6f:-1.6f),sy+sa*(3+i*2)+py*((i&1)?1.6f:-1.6f),0.4f,0xD0D0D0); break;
    case 15: K(sx,sy,ex+ca*3,ey+sa*3,1.6f,0x707078); for(int i=0;i<4;i++) C(sx+ca*(4+i*2.5f),sy+sa*(4+i*2.5f),1.4f-i*0.25f,0x9A9AA0); break;
  }
  C(sx,sy,1.2f,skin);
}
/* arms + weapon. melee swing phase in 'swing' (0..1) */
static void arms_and_weapon(int hold,int cls,int var,int paint,int mw,float bulk,u32 sleeve,u32 skin,float walk,float lift){
  float ph=sinf(walk)*1.8f;
  switch(hold){
    case HOLD_ONE: K(0,3.4f*bulk,6,0.8f,1.2f,sleeve); K(0,-3.4f*bulk,5.5f,0.2f,1.2f,sleeve); gun_parts(cls,var,paint); C(6,0.5f,1.2f,skin); break;
    case HOLD_TWO: K(0,3.4f*bulk,4,1.4f,1.2f,sleeve); K(0,-3.4f*bulk,8,0.6f,1.2f,sleeve); gun_parts(cls,var,paint); C(4,1.4f,1.2f,skin); C(8,0.6f,1.2f,skin); break;
    case HOLD_HEAVY: K(0,4*bulk,6,2.5f,1.6f,sleeve); K(0,-4*bulk,6,-1,1.6f,sleeve); gun_parts(cls,var,paint); C(6,2.2f,1.3f,skin); break;
    case HOLD_MELEE: { float sw=lift; float a=0.6f-sw*1.6f; float hx=3+ph*0.6f+sw*3, hy=4.5f-sw*3;
      K(0,3.4f*bulk,hx,hy,1.2f,sleeve); melee_parts(mw,hx,hy,a,skin); K(0,-3.4f*bulk,-ph,-4.5f*bulk,1.2f,sleeve); C(-ph,-4.7f*bulk,1.1f,skin); break; }
    case HOLD_THROW: K(0,3.4f*bulk,2,6.5f+lift,1.2f,sleeve); K(0,-3.4f*bulk,-ph,-4.5f,1.2f,sleeve); break;
    case HOLD_SHIELD: { K(0,-3.4f*bulk,4,-3,1.2f,sleeve); K(5,-7,5,3,1.6f,0x3A4A5A); K(5.6f,-6.5f,5.6f,2.5f,0.6f,0x8AA0B8);
      float sw=lift; float hx=3+sw*3, hy=4.5f-sw*2.5f; K(0,3.4f*bulk,hx,hy,1.2f,sleeve); melee_parts(mw,hx,hy,0.6f-sw*1.4f,skin); break; }
    default: K(0,3.4f*bulk,-ph*0.8f,4.6f*bulk,1.2f,sleeve); K(0,-3.4f*bulk,ph*0.8f,-4.6f*bulk,1.2f,sleeve); C(-ph*0.8f,4.8f*bulk,1.1f,skin); C(ph*0.8f,-4.8f*bulk,1.1f,skin);
  }
}
static void head_and_hat(const Look*L){
  float hr=3.0f*fminf(L->bulk,1.25f); u32 sk=L->skin, hc=L->hatc;
  switch(L->hat){
    case H_CAP: C(0.4f,0,hr,sk); C(-0.2f,0,hr*0.97f,hc); E(2.0f,0,1.4f,2.6f,0,hc); break;
    case H_BALD: C(0.6f,0,hr*1.03f,sk); C(1.6f,-0.8f,0.6f,mulc(sk,1.25f)); break;
    case H_VEIL: E(-1.0f,0,3.8f,3.6f,0,L->hair); C(1.0f,0,2.0f,sk); K(-1,-3.4f,-1,3.4f,0.7f,0xE8E8E8); break;
    case H_HOOD: C(0.3f,0,hr*1.13f,hc); C(1.5f,0,1.6f,0x080404); break;
    case H_PONY: C(0.6f,0,hr,sk); C(-0.6f,0,hr*0.87f,L->hair); E(-3.6f,0,2.4f,1.2f,0,L->hair); break;
    case H_BEANIE: C(0.6f,0,hr,sk); C(-0.3f,0,hr*0.95f,hc); K(0.6f,-hr*0.85f,0.6f,hr*0.85f,0.45f,mulc(hc,0.7f)); break;
    case H_BANDANA: C(0.6f,0,hr,sk); C(-0.4f,0,hr*0.9f,hc); E(-3.1f,0.6f,1.3f,0.8f,0.5f,hc); break;
    case H_COWBOY: E(0.2f,0,hr*1.75f,hr*1.55f,0,hc); C(0.2f,0,hr*0.95f,mulc(hc,1.18f)); K(0.2f,-hr*0.95f,0.2f,hr*0.95f,0.35f,mulc(hc,0.6f)); break;
    case H_TRUCKER: C(0.4f,0,hr,sk); C(-0.2f,0,hr*0.97f,hc); C(0.9f,0,hr*0.62f,0xE0E0D8); E(2.3f,0,1.4f,2.6f,0,hc); break;
    case H_HELMET: C(0.6f,0,hr*1.18f,hc); K(1.8f,-hr*0.9f,1.8f,hr*0.9f,0.35f,mulc(hc,0.6f)); break;
    case H_POLICECAP: C(0.6f,0,hr*1.4f,0xA01818); C(0.6f,0,hr*1.25f,hc); E(2.7f,0,1.0f,2.2f,0,0x101010); C(2.1f,0,0.6f,0xD0B040); break;
    case H_USHANKA: E(0.2f,-hr*1.05f,1.6f,1.1f,0,hc); E(0.2f,hr*1.05f,1.6f,1.1f,0,hc); C(0.3f,0,hr*1.15f,hc); E(1.9f,0,1.1f,hr*1.0f,0,mulc(hc,1.25f)); break;
    case H_RIOT: C(0.6f,0,hr*1.22f,hc); E(2.5f,0,1.4f,hr*0.95f,0,0x405868); break;
    case H_MINER: E(0.6f,0,hr*1.4f,hr*1.3f,0,mulc(hc,0.85f)); C(0.6f,0,hr*1.08f,hc); K(-1.5f,0,1.8f,0,0.5f,mulc(hc,0.7f)); C(hr*1.05f+0.6f,0,1.1f,0xF0F0E0); break;
    case H_MOHAWK: C(0.6f,0,hr,sk); K(-2.6f,0,2.6f,0,0.85f,hc); break;
    case H_BOONIE: E(0.4f,0,hr*1.6f,hr*1.6f,0,hc); C(0.4f,0,hr*0.98f,mulc(hc,1.12f)); break;
    case H_GASMASK: C(0.6f,0,hr,0x202020); C(2.9f,0,1.2f,0x404040); C(1.9f,-1.2f,0.8f,0x405060); C(1.9f,1.2f,0.8f,0x405060); break;
    case H_BERET: C(0.6f,0,hr,sk); C(-0.6f,0,hr*0.8f,L->hair); E(-0.2f,-0.7f,hr*0.92f,hr*1.0f,0.3f,hc); break;
    case H_FEDORA: E(0.3f,0,hr*1.45f,hr*1.4f,0,hc); C(0.1f,0,hr*0.92f,mulc(hc,1.15f)); K(0.1f,-hr*0.9f,0.1f,hr*0.9f,0.3f,0x101010); break;
    case H_LONGHAIR: E(-1.4f,0,hr*1.22f,hr*1.05f,0,L->hair); C(0.9f,0,hr*0.9f,sk); C(0.2f,0,hr*0.7f,L->hair); break;
    case H_KAMILAVKA: E(-1.2f,0,hr*1.1f,hr*1.0f,0,L->hair); C(0.6f,0,hr*0.95f,sk); C(0,0,hr*0.95f,0x141418); C(0,0,hr*0.8f,0x0A0A0C); break;
    default: C(0.6f,0,hr,sk); C(-0.6f,0,hr*0.83f,L->hair);
  }
  if(L->acc==ACC_BEARD||L->acc2==ACC_BEARD) E(2.6f,0,1.3f,hr*0.7f,0,L->hair);
}
static void build_human_l(const Look*L,int hold,int cls,int var,int paint,int mw,float walk,float lift){
  float b=L->bulk, ph=sinf(walk)*2.6f;
  E(ph,-2.3f*b,2.6f,1.6f*b,0,L->pants); E(-ph,2.3f*b,2.6f,1.6f*b,0,L->pants);
  if(L->acc==ACC_COAT) E(-3.0f,0,3.5f,5.2f*b,0,L->accc?L->accc:mulc(L->shirt,0.8f));
  if(L->acc==ACC_PACK||L->acc2==ACC_PACK) E(-3.4f,0,2.0f,3.6f*b,0,0x3A3A2A);
  arms_and_weapon(hold,cls,var,paint,mw,b,L->shirt,L->skin,walk,lift);
  E(0,0,3.3f*b,5.6f*b,0,L->shirt);
  if(L->acc==ACC_VEST) E(0.2f,0,2.6f*b,4.6f*b,0,L->accc);
  if(L->acc2==ACC_APRON) E(1.0f,0,2.4f*b,4.0f*b,0,L->accc);
  if(L->acc==ACC_BANDO||L->acc2==ACC_BANDO) K(-2,-4*b,2,4*b,0.7f,0x5A3A1A);
  if(L->acc==ACC_CHAIN) E(1.6f,0,1.0f,3.0f*b,0,0xD0A830);
  head_and_hat(L);
}

/* ---------- player ---------- */
static const u32 char_hatc[NCH]={0x3A3028,0,0,0x101014, 0x6A4A2A,0xA02020,0x2A4A2A,0, 0x4A4038,0,0xD0B020,0};
static void char_look(int ch,Look*L){ const CharDef*c=&cd[ch]; memset(L,0,sizeof *L); L->skin=c->skin; L->shirt=c->shirt; L->pants=c->pants; L->hair=c->hair; L->hat=c->hat; L->acc=c->acc;
  L->hatc=char_hatc[ch]?char_hatc[ch]:c->hair; L->accc=c->acc==ACC_COAT?mulc(c->shirt,0.85f):0xC8A040; L->bulk=c->mech==2?1.3f:1.0f; L->scale=1; }
static void draw_player_sprite(Surf*s,int ch,float x,float y,float ang,float walk,int w,int var,int paint,float flash,int alpha,float sc){
  Look L; char_look(ch,&L); sp_begin(x,y,ang,sc);
  build_human_l(&L,hold_for(w),w,var,paint,-1,walk,0);
  sp_flush(s,flash,alpha,1.0f,1);
}

/* ---------- monsters ---------- */
static void build_monster(int look,const EnemyDef*d,float walk,float t,int state,u32 vs){
  float ph=sinf(walk)*2.6f; u32 c1=d?tint(d->c1,vs,21):0x808080, c2=d?tint(d->c2,vs,22):0x404040, c3=d?d->c3:0xFF0000;
  switch(look){
    case LK_ZOMBIE: { Look L; make_look(NULL,vs,&L); u32 sk=mixc(0x7A8A6A,L.skin,0.25f);
      E(ph,-2.3f,2.6f,1.6f,0,c2); E(-ph,2.3f,2.6f,1.6f,0,c2);
      K(0,3.3f,9+ph*0.4f,2.6f,1.3f,sk); K(0,-3.3f,9-ph*0.4f,-2.6f,1.3f,sk);
      E(0,0,3.3f,5.6f,0,hfr(vs,30)<0.5f?c1:mulc(L.shirt,0.7f)); C(0.5f,-1.5f,1.2f,0x3A1A10); C(1,0,3.0f,sk); C(2,-1,0.7f,0x200000); if(hfr(vs,31)<0.6f) C(-0.4f,0.8f,1.4f,mulc(L.hair,0.8f)); break; }
    case LK_CULTIST: E(0,0,4.8f,6.6f,0,c1); K(0,4,5,3,1.4f,c1); K(0,-4,5,-3,1.4f,c1); C(5.5f,0,1.6f,0xFF6020); C(0.5f,0,3.5f,c2); C(1.8f,0,1.8f,0x050202); if(hfr(vs,32)<0.4f) K(-1,-2,-1,2,0.5f,0xC0A040); break;
    case LK_CRAWLER: for(int i=0;i<2;i++){ float sgn=i?1:-1; K(3,2*sgn,7+ph*sgn,7*sgn,1.1f,c1); K(-3,2*sgn,-7-ph*sgn,7*sgn,1.1f,c1); }
      E(0,0,6,3,0,c1); E(-1,0,3,2,0,mulc(c1,0.8f)); C(6,0,2.6f,c1); C(7.5f,0,1.2f,0x300000); break;
    case LK_BLOATER: { float sw=1+0.04f*sinf(t*6)+(state==1?0.25f*sinf(t*30)+0.2f:0); K(0,7*sw,5,8,1.6f,c1); K(0,-7*sw,5,-8,1.6f,c1);
      C(0,0,8.5f*sw,c1); int np=4+(int)(hfr(vs,33)*5); for(int i=0;i<np;i++){ float a=hfr(vs,40+i)*TAU, r=hfr(vs,50+i)*6; C(cosf(a)*r*sw,sinf(a)*r*sw,1.0f+hfr(vs,60+i)*1.2f,c2); }
      C(6.5f*sw,0,3,mulc(c1,1.1f)); C(8*sw,0,1.2f,0x201000); break; }
    case LK_GHOUL: E(ph,-2,2.2f,1.3f,0,c2); E(-ph,2,2.2f,1.3f,0,c2);
      K(0,3,10+ph,5.5f,1.0f,c1); K(0,-3,10-ph,-5.5f,1.0f,c1); for(int i=-1;i<=1;i++){ K(10+ph,5.5f,12.5f+ph,5.5f+i*1.2f,0.4f,0xE0E0D0); K(10-ph,-5.5f,12.5f-ph,-5.5f+i*1.2f,0.4f,0xE0E0D0); }
      E(-0.5f,0,2.8f,4.2f,0,c1); C(1.4f,0,2.4f,mulc(c1,1.15f)); break;
    case LK_DOG: case LK_HOUND: { float sz=look==LK_HOUND?1.25f:1.0f; int spot=hfr(vs,34)<0.5f;
      E(4+ph,-2.4f*sz,1.8f,1.0f,0,mulc(c1,0.7f)); E(4-ph,2.4f*sz,1.8f,1.0f,0,mulc(c1,0.7f)); E(-4-ph,-2.4f*sz,1.8f,1.0f,0,mulc(c1,0.7f)); E(-4+ph,2.4f*sz,1.8f,1.0f,0,mulc(c1,0.7f));
      K(-6*sz,0,-10*sz,sinf(t*12)*2,0.8f,c1); E(0,0,7*sz,3.2f*sz,0,c1); if(look==LK_DOG&&spot) E(-1,1,3,2,0.3f,c2); if(look==LK_DOG&&!spot) E(1,0,4,1.6f,0,c2);
      C(7.5f*sz,0,2.9f*sz,c1); E(10*sz,0,2.0f,1.4f,0,look==LK_DOG?c2:0x300808); C(6.5f*sz,-2.2f*sz,1.0f,mulc(c1,0.6f)); C(6.5f*sz,2.2f*sz,1.0f,mulc(c1,0.6f));
      if(look==LK_DOG && hfr(vs,35)<0.4f) K(5,-3,5,3,0.5f,0xA01818);
      if(look==LK_HOUND){ for(int i=0;i<4;i++) K(-4+i*2.5f,0,-5+i*2.5f,(i&1)?2.5f:-2.5f,0.5f,0x501010); } break; }
    case LK_IMP: K(-2,0,-6,sinf(t*8)*2,0.7f,c1); E(ph*0.6f,-1.8f,1.8f,1.2f,0,c2); E(-ph*0.6f,1.8f,1.8f,1.2f,0,c2);
      K(0,2.8f,4,4.5f,1.0f,c1); K(0,-2.8f,4,-4.5f,1.0f,c1); E(0,0,3,4.2f,0,c1); C(1,0,2.7f,c1); { float hl=3+hfr(vs,36)*2; K(0,-1.6f,-hl,-3.6f,0.7f,0xE0D0B0); K(0,1.6f,-hl,3.6f,0.7f,0xE0D0B0); } break;
    case LK_WRAITH: for(int i=0;i<5;i++){ float a=-3-i*1.6f; E(a,sinf(t*5+i)*2.0f,2.4f,3.6f-i*0.4f,0,mulc(c1,0.9f-i*0.1f)); }
      K(0,3.6f,7,4+sinf(t*7),1.0f,c1); K(0,-3.6f,7,-4-sinf(t*7),1.0f,c1); E(0,0,4,5.8f,0,c1); C(0.8f,0,3.4f,c2); C(2,0,1.9f,0x000000); break;
    case LK_SPIDER: for(int i=0;i<4;i++) for(int sd=-1;sd<=1;sd+=2){ float a=(-50+i*33)*PI/180*sd; float wob=sinf(walk*1.5f+i*1.7f+(sd>0?PI:0))*0.25f;
        float kx=cosf(a+wob)*8, ky=sinf(a+wob)*8*1.2f, fx=cosf(a+wob)*13, fy=sinf(a+wob)*13*1.3f; K(1,sd*1.5f,kx+1,ky,1.0f,c2); K(kx+1,ky,fx+1,fy,0.8f,c2); }
      C(-5,0,6.2f,c1); C(-6,0,2.5f,mulc(c1,1.3f)); C(3,0,3.8f,c2); break;
    case LK_EYE: for(int i=0;i<5;i++){ float a=PI*0.7f+i*0.15f*PI; float w=sinf(t*4+i)*0.3f; K(-4,0,cosf(a+w)*16,sinf(a+w)*14,1.1f-i*0.05f,0x803040); }
      C(0,0,8,c1); C(4.2f,0,3.6f,c3); C(5.6f,0,1.8f,0x000000); C(6.2f,-0.8f,0.5f,0xFFFFFF); break;
    case LK_DEMON: E(ph*1.2f,-3.5f,3.8f,2.4f,0,c2); E(-ph*1.2f,3.5f,3.8f,2.4f,0,c2);
      K(0,6.5f,9+ph*0.5f,7,2.2f,c1); K(0,-6.5f,9-ph*0.5f,-7,2.2f,c1); for(int i=-1;i<=1;i++){ K(9,7,12.5f,7+i*1.6f,0.6f,0xE0D0B0); K(9,-7,12.5f,-7+i*1.6f,0.6f,0xE0D0B0); }
      E(0,0,5.5f,8.5f,0,c1); for(int i=0;i<3;i++) K(-2,-3+i*3,-5,-3+i*3,0.8f,0xC0B090); C(2.2f,0,3.8f,mulc(c1,1.15f));
      { float hl=1+hfr(vs,37)*2; K(1,-2.4f,-3,-5.5f,1.0f,0xE0D0B0); K(-3,-5.5f,-5-hl,-4,0.7f,0xE0D0B0); K(1,2.4f,-3,5.5f,1.0f,0xE0D0B0); K(-3,5.5f,-5-hl,4,0.7f,0xE0D0B0); } break;
    case LK_SKULL: C(0,0,4.6f,c1); E(3.2f,0,1.6f,2.8f,0,mulc(c1,0.85f)); C(1.2f,-1.7f,1.3f,0x100000); C(1.2f,1.7f,1.3f,0x100000); C(3.6f,0,0.6f,0x100000); break;
    case LK_MUTANT: { int v=d?d->outfit:0; float b=v==2?1.6f:1.0f; int big=hfr(vs,38)<0.5f?1:-1;
      E(ph,-2.3f*b,2.6f,1.7f*b,0,c2); E(-ph,2.3f*b,2.6f,1.7f*b,0,c2);
      K(0,3.6f*b*big,(8+ph)*b,5*b*big,1.9f*b,c1); C((8+ph)*b,5*b*big,2.1f*b,mulc(c1,0.85f)); K(0,-3.2f*b*big,(6-ph)*b,-4*b*big,1.0f*b,c1);
      E(-0.6f,0,3.6f*b,5.8f*b,0,mixc(c2,0x3A3020,0.5f)); int nt=2+(int)(hfr(vs,39)*4); for(int i=0;i<nt;i++){ float a=hfr(vs,70+i)*TAU, r=hfr(vs,80+i)*4.5f*b; C(cosf(a)*r,sinf(a)*r,(1+hfr(vs,90+i))*b,mulc(c1,1.25f)); }
      if(v==1) C(2.6f*b,0,2.7f,c3);
      C(1.4f*b,0.6f,2.8f*fminf(b,1.3f),c1); C(2.6f*b,1.2f,0.7f,0x101000); if(hfr(vs,41)<0.25f) C(0.4f,-3.4f*b,1.8f,mulc(c1,0.9f)); break; }
    case LK_HOG: { E(5+ph,-3,2.4f,1.4f,0,mulc(c1,0.7f)); E(5-ph,3,2.4f,1.4f,0,mulc(c1,0.7f)); E(-5-ph,-3.2f,2.4f,1.4f,0,mulc(c1,0.7f)); E(-5+ph,3.2f,2.4f,1.4f,0,mulc(c1,0.7f));
      K(-8,0,-11,sinf(t*9),0.6f,c1); E(0,0,9,5.5f,0,c1); for(int i=0;i<5;i++) K(-6+i*3,0,-5+i*3,(i&1)?1.5f:-1.5f,0.6f,c2);
      int nt=1+(int)(hfr(vs,42)*3); for(int i=0;i<nt;i++) C(-4+hfr(vs,100+i)*8,(hfr(vs,110+i)-0.5f)*7,1.4f,mulc(c1,1.25f));
      C(9,0,4,c1); E(12.5f,0,2,2.4f,0,mulc(c1,1.2f)); C(13.6f,-0.8f,0.5f,0x201010); C(13.6f,0.8f,0.5f,0x201010);
      K(11,-2.2f,14,-3.8f,0.6f,0xE8E0C0); K(11,2.2f,14,3.8f,0.6f,0xE8E0C0); E(7.5f,-3.2f,1.2f,0.8f,0.5f,mulc(c1,0.8f)); E(7.5f,3.2f,1.2f,0.8f,-0.5f,mulc(c1,0.8f)); break; }
    case LK_BUG: { for(int i=0;i<3;i++) for(int sd=-1;sd<=1;sd+=2){ float wob=sinf(walk*2+i*2+(sd>0?PI:0))*1.2f; K(1.5f-i*2,sd*1.5f,3-i*3+wob,sd*5.5f,0.4f,c2); }
      E(0,0,4.5f,2.8f,0,c1); K(-4,0,3.5f,0,0.25f,mulc(c1,0.6f)); C(4.6f,0,1.5f,c2); K(5,-0.6f,9,-2.5f-sinf(t*10)*0.5f,0.22f,c2); K(5,0.6f,9,2.5f+sinf(t*10)*0.5f,0.22f,c2); break; }
    case LK_CHUD: { E(ph,-1.8f,2.2f,1.1f,0,c1); E(-ph,1.8f,2.2f,1.1f,0,c1);
      K(0,3,10+ph,4,0.8f,c1); K(0,-3,10-ph,-4,0.8f,c1); for(int i=-1;i<=1;i++){ K(10+ph,4,12+ph,4+i,0.3f,c1); K(10-ph,-4,12-ph,-4+i,0.3f,c1); }
      E(0,0,2.8f,4.2f,0,mulc(c1,0.92f)); E(1.6f,0,3.2f,3.0f,0,c1); C(3.0f,-1.2f,0.95f,0x050505); C(3.0f,1.2f,0.95f,0x050505); if(hfr(vs,43)<0.4f) K(-1,-2,-1,2,0.4f,mulc(c1,0.7f)); break; }
    case LK_SPORE: { K(0,3,2+ph,6,1.2f,c1); K(0,-3,2-ph,-6,1.2f,c1); C(0,0,6.5f,c1); int nc=3+(int)(hfr(vs,44)*4);
      for(int i=0;i<nc;i++){ float a=hfr(vs,120+i)*TAU, r=2+hfr(vs,130+i)*4; float cr=1.8f+hfr(vs,140+i)*1.8f; C(cosf(a)*r,sinf(a)*r,cr,c2); C(cosf(a)*r+0.6f,sinf(a)*r-0.4f,cr*0.35f,mulc(c2,1.25f)); }
      C(5,0,2.0f,mulc(c1,1.1f)); break; }
    case LK_UNDERLING: { int pr=d&&d->outfit==OF_PRIEST; E(ph,-2.3f,2.6f,1.5f,0,c1); E(-ph,2.3f,2.6f,1.5f,0,c1);
      if(pr){ E(0,0,4.6f,6.4f,0,c2); K(0,4,6,3,1.2f,c1); K(0,-4,6,-3,1.2f,c1); C(6.4f,3,1.1f,c1); C(6.4f,-3,1.1f,c1); C(1,0,2.9f,c1); K(-3.5f,0,0.5f,0,1.0f,mulc(c2,1.4f)); K(-3,-1.5f,0,-1.8f,0.5f,0xD8D0B8); K(-3,1.5f,0,1.8f,0.5f,0xD8D0B8); }
      else { K(0,-3.4f,5,-2,1.1f,c1); E(0,0,3.4f,5.4f,0,c1); E(0.5f,-3.6f,1.6f,1.8f,0,c2); E(0.5f,3.6f,1.6f,1.8f,0,c2); E(0.8f,0,2.0f,2.8f,0,c2);
        float hx=4.5f, hy=4.0f; K(0,3.4f,hx,hy,1.1f,c1); melee_parts(MW_SPEAR,hx,hy,0.15f,c1);
        C(1.2f,0,2.8f,c1); K(-3.5f,0,0.6f,0,0.8f,c2); } break; }
    case LK_BEAST: { E(6+ph,-5,3,1.8f,0,mulc(c1,0.7f)); E(6-ph,5,3,1.8f,0,mulc(c1,0.7f)); E(-6-ph,-5.5f,3,1.8f,0,mulc(c1,0.7f)); E(-6+ph,5.5f,3,1.8f,0,mulc(c1,0.7f));
      K(-10,0,-15,sinf(t*5)*2,1.2f,c1); E(0,0,12,7,0,c1); for(int i=0;i<5;i++) E(-8+i*4,0,2.2f,4.5f-(i==2?-0.5f:0),0,c2);
      C(12,0,5,c1); E(15.5f,0,2.4f,3.6f,0,mulc(c1,0.8f)); for(int i=-2;i<=2;i++) C(17,i*1.2f,0.45f,0xE8E0D0); break; }
    /* ---- bosses ---- */
    case LK_KINGPIN: { Look L={0x8A5A3A,0xE8E4DC,0xD8D4CC,0x101010,0x1A1A1A,0xFFD030,H_FEDORA,ACC_CHAIN,0,1.9f,1}; build_human_l(&L,HOLD_HEAVY,W_MINIGUN,0,3,-1,walk,0); break; }
    case LK_BUTCHER: { Look L={0xC89878,0xD8D0C0,0x2A2A2A,0x000000,0,0x8A0A0A,H_BALD,ACC_NONE,ACC_APRON,2.3f,1}; L.accc=0xC0B0A0; build_human_l(&L,HOLD_MELEE,-1,0,0,MW_MACHETE,walk,0.2f); C(-2,-5,2.5f,0x8A0A0A); C(-1,6,2,0x8A0A0A); C(1.5f,4,1.6f,0x6A0808); break; }
    case LK_MOTHER: { for(int i=0;i<9;i++){ float a=i*TAU/9+sinf(t*1.5f+i)*0.2f; float L=26+sinf(t*3+i*2)*4; K(cosf(a)*14,sinf(a)*14,cosf(a+0.3f*sinf(t*2+i))*L,sinf(a+0.3f*sinf(t*2+i))*L,2.2f,0x8A3A4A); }
      C(0,0,20,0x9A4A50); C(-4,-6,8,0xB05A60); C(5,6,7,0x8A3038); for(int i=0;i<4;i++){ float a=i*TAU/4+0.4f; E(cosf(a)*10,sinf(a)*10,4,2.2f,a,0x200508); for(int k=-2;k<=2;k++) C(cosf(a)*10+cosf(a+PI/2)*k*1.4f,sinf(a)*10+sinf(a+PI/2)*k*1.4f,0.6f,0xF0E8D0); }
      C(8,0,3.4f,0xF0E8D0); C(9.3f,0,1.6f,0x60FF40); break; }
    case LK_PREACHER: E(-1,0,7,10,0,0x1A1418); K(0,8,8,6,2,0x0A0A0E); K(0,-8,8,-6,2,0x0A0A0E); C(8.5f,6,1.6f,0xD8B8A0); C(8.5f,-6,1.6f,0xD8B8A0); E(2,0,1.4f,3.4f,0,0xF0F0F0); C(1,0,4,0xD8B8A0); C(-0.5f,0,3.6f,0x1A1A1A); break;
    case LK_BAAL: { float fl=sinf(t*3)*0.15f; E(-4,-14,9,5,-0.5f+fl,0x3A0A0A); E(-4,14,9,5,0.5f-fl,0x3A0A0A); K(-4,-10,-14,-24,1.6f,0x2A0606); K(-4,10,-14,24,1.6f,0x2A0606);
      E(ph*1.4f,-6,5,3.4f,0,0x3A1208); E(-ph*1.4f,6,5,3.4f,0,0x3A1208);
      K(0,11,14+ph*0.6f,12,3.4f,0x7A2A16); K(0,-11,14-ph*0.6f,-12,3.4f,0x7A2A16); for(int i=-1;i<=1;i++){ K(14,12,19,12+i*2.5f,0.9f,0xE0D0B0); K(14,-12,19,-12+i*2.5f,0.9f,0xE0D0B0); }
      E(0,0,10,15,0,0x7A2A16); for(int i=0;i<4;i++) K(-3,-6+i*4,-9,-6+i*4,1.1f,0xC0A080); C(5,0,6.2f,0x8A3418);
      K(3,-4,-4,-11,1.8f,0xE0D0B0); K(-4,-11,-9,-8,1.2f,0xE0D0B0); K(3,4,-4,11,1.8f,0xE0D0B0); K(-4,11,-9,8,1.2f,0xE0D0B0); break; }
    case LK_HOGG: { Look L={0xD89070,0x4A5A7A,0x2A3A5A,0x6A4A2A,0x8A1A1A,0,H_TRUCKER,ACC_BEARD,0,2.4f,1}; E(1.5f,0,5,7,0,0xD89070); build_human_l(&L,HOLD_TWO,W_SAWED,1,4,-1,walk,0);
      K(-1,-5,3,-3,0.8f,0x3A4A6A); K(-1,5,3,3,0.8f,0x3A4A6A); break; }
    case LK_HUSK: { for(int i=0;i<7;i++){ float a=i*TAU/7+sinf(t+i)*0.15f; K(cosf(a)*12,sinf(a)*12,cosf(a)*(22+sinf(t*2+i)*3),sinf(a)*(22+sinf(t*2+i)*3),2.6f,0x8A9A50); }
      C(0,0,19,0xA0A858); for(int i=0;i<9;i++){ float a=hfr(vs,150+i)*TAU, r=hfr(vs,160+i)*13; C(cosf(a)*r,sinf(a)*r,2+hfr(vs,170+i)*3,0xC8C870); }
      for(int k=-1;k<=1;k++){ C(14,k*7,4,0xB0B060); C(16.5f,k*7,1,0x101000); C(16,k*7-1.5f,0.8f,0xFFFF80); } break; }
    case LK_COLONEL: { Look L={0xC09070,0x3A402A,0x2A2E20,0x101010,0x3A402A,0x1E2218,H_GASMASK,ACC_VEST,ACC_PACK,2.0f,1}; E(-4.5f,0,2.4f,5.5f,0,0x404448); build_human_l(&L,HOLD_HEAVY,W_MINIGUN,1,1,-1,walk,0);
      E(0,-7,2.2f,2.4f,0,0x505448); E(0,7,2.2f,2.4f,0,0x505448); break; }
    case LK_MAJOR: { Look L={0xD8B090,0x4A4E58,0x2A2E38,0x2A2A2A,0x3A4450,0x5A5A5C,H_POLICECAP,ACC_COAT,0,1.9f,1}; build_human_l(&L,HOLD_TWO,W_AK,3,4,-1,walk,0);
      for(int i=0;i<3;i++) C(1.5f,-2.5f+i*1.2f,0.5f,0xD0B040); break; }
    case LK_FOREMAN: { Look L={0x8A7A70,0x3A3A34,0x2A2A28,0x2A2018,0xD0B020,0,H_MINER,ACC_BEARD,0,2.2f,1}; build_human_l(&L,HOLD_NONE,-1,0,0,-1,walk,0);
      melee_parts(MW_DRILL,6,6,0.1f,0x8A7A70); for(int i=0;i<6;i++) C(-3+hfr(vs,180+i)*6,(hfr(vs,190+i)-0.5f)*12,1.4f+hfr(vs,200+i),0x5A5A60); break; }
    case LK_PALEKING: { for(int i=0;i<2;i++){ float sd=i?1:-1; K(0,4*sd,10+ph,9*sd,1.4f,0xC8D0D8); K(-1,3*sd,7-ph,12*sd,1.2f,0xB8C0C8); }
      E(0,0,8,11,0,0x3A4058); E(-1,0,5,7,0,0xD0D8E0); C(2.5f,0,4.2f,0xD8E0E8);
      for(int i=0;i<7;i++){ float a=-PI/2+i*PI/6; K(2.5f+cosf(a+PI)*3,sinf(a)*3.8f,2.5f+cosf(a+PI)*6.5f,sinf(a)*7,0.6f,0xE8E0C8); }
      K(4,-11,18,-11,0.8f,0xA89878); C(18,-11,2,0x40FFD0); break; }
  }
}
/* glowing eyes / lamps / emissive details, drawn after lighting */
static void monster_glow(Surf*s,int look,float x,float y,float ang,float sc,float t,int state,const EnemyDef*d){
  float ca=cosf(ang), sa=sinf(ang);
  #define GP(f,r,rad,col,inten) glow(s,x+((f)*ca-(r)*sa)*sc,y+((f)*sa+(r)*ca)*sc,(rad)*sc,col,inten)
  switch(look){
    case LK_CULTIST: GP(2.2f,-0.8f,1.6f,0xFF3010,1.5f); GP(2.2f,0.8f,1.6f,0xFF3010,1.5f); GP(5.5f,0,5,0xFF6020,0.9f); break;
    case LK_ZOMBIE: GP(2.5f,-1,1.2f,0xC0FF60,0.8f); GP(2.5f,1,1.2f,0xC0FF60,0.8f); break;
    case LK_HOUND: GP(9,-1.2f,2,0xFF3010,1.5f); GP(9,1.2f,2,0xFF3010,1.5f); break;
    case LK_IMP: GP(2.5f,-0.9f,1.5f,0xFFD040,1.5f); GP(2.5f,0.9f,1.5f,0xFFD040,1.5f); break;
    case LK_WRAITH: { u32 c=d?d->c3:0x80E0FF; GP(2.4f,-0.9f,2,c,1.8f); GP(2.4f,0.9f,2,c,1.8f); break; }
    case LK_SPIDER: for(int i=0;i<4;i++) GP(5.5f,-1.5f+i,1.1f,0xFFE040,1.2f); break;
    case LK_EYE: GP(5,0,4,0x40FF60,1.0f); break;
    case LK_DEMON: GP(4.5f,-1.3f,2,0xFFB040,1.5f); GP(4.5f,1.3f,2,0xFFB040,1.5f); break;
    case LK_SKULL: GP(1.2f,-1.7f,2.2f,0xFF2010,2.0f); GP(1.2f,1.7f,2.2f,0xFF2010,2.0f); GP(-3,0,8,0xFF8020,0.6f); break;
    case LK_CRAWLER: GP(7.5f,0,1.4f,d?d->c3:0xFF2020,0.8f); break;
    case LK_GHOUL: GP(2.4f,-0.8f,1.2f,0xFFFFFF,0.9f); GP(2.4f,0.8f,1.2f,0xFFFFFF,0.9f); break;
    case LK_MUTANT: if(d&&d->outfit==2){ GP(0,0,12,0x80FF40,0.45f); GP(1.4f,0,3,0xC0FF60,0.9f); } else GP(2.6f,1.2f,1.2f,0xC0FF40,0.8f); if(d&&d->outfit==1) GP(2.6f,0,3,0xE0FF40,0.5f); break;
    case LK_HOG: GP(8.5f,-1.8f,1.3f,0xC0FF40,1.2f); GP(8.5f,1.8f,1.3f,0xC0FF40,1.2f); break;
    case LK_CHUD: GP(3.0f,-1.2f,1.0f,0xA0C0FF,0.5f); GP(3.0f,1.2f,1.0f,0xA0C0FF,0.5f); break;
    case LK_SPORE: GP(0,0,9,d?d->c3:0x80FFD0,0.35f); GP(5,0,2,d?d->c3:0x80FFD0,0.9f); break;
    case LK_UNDERLING: { u32 c=d?d->c3:0x40E0FF; GP(3.6f,-1,1.1f,c,1.4f); GP(3.6f,1,1.1f,c,1.4f); if(d&&d->outfit==OF_PRIEST){ GP(6.4f,3,3,c,1.0f); GP(6.4f,-3,3,c,1.0f); } break; }
    case LK_BEAST: for(int i=-1;i<=1;i+=2){ GP(14,i*2,1.3f,0x40E0FF,1.4f); GP(13,i*3.5f,1.0f,0x40E0FF,1.0f); } break;
    case LK_MOTHER: GP(9,0,4,0x60FF40,1.0f); break;
    case LK_PREACHER: ring(s,x-ca*1*sc,y-sa*1*sc,7*sc,1.2f,0xFFC040,200,1); GP(1.5f,-1,1.5f,0xFFFFFF,1.5f); GP(1.5f,1,1.5f,0xFFFFFF,1.5f); break;
    case LK_BAAL: GP(8,-2.5f,3,0xFF6010,2); GP(8,2.5f,3,0xFF6010,2); GP(0,0,30,0xFF3000,0.25f); break;
    case LK_BLOATER: if(state==1) GP(0,0,10,0xC0FF40,0.6f); break;
    case LK_HUSK: GP(0,0,30,0x9AFF40,0.3f); for(int k=-1;k<=1;k++) GP(16,k*7-1.5f,1.5f,0xFFFF80,1.3f); break;
    case LK_COLONEL: GP(-7,0,4,0xFF9030,0.8f+0.4f*sinf(t*20)); GP(5,-2,1,0xFF2020,1.5f); break;
    case LK_FOREMAN: GP(5.6f,0,2.2f,0xFFF0C0,1.8f); break;
    case LK_PALEKING: GP(4.5f,-1.4f,1.4f,0x40FFD0,1.8f); GP(4.5f,1.4f,1.4f,0x40FFD0,1.8f); GP(18,-11,6,0x40FFD0,1.2f); GP(0,0,26,0x40FFD0,0.15f); break;
  }
  #undef GP
}
static int boss_look(int id){ static const int lk[NBOSS]={LK_KINGPIN,LK_BUTCHER,LK_MOTHER,LK_PREACHER,LK_BAAL,LK_HOGG,LK_HUSK,LK_COLONEL,LK_MAJOR,LK_FOREMAN,LK_PALEKING}; return lk[id]; }
static int is_humanlook(int look){ return look==LK_HUMAN||look==LK_BRUTE; }
static int ent_hold(Ent*e,const EnemyDef*d){
  if(d->shield) return HOLD_SHIELD;
  if(d->atk==A_MOLOTOV || (d->atk==A_GRENADE && d->wcls<0)) return HOLD_THROW;
  if(d->wcls>=0) return hold_for(d->wcls);
  if(d->melee>=0) return HOLD_MELEE;
  return HOLD_NONE;
}
static float hfrac_e(Ent*e){ return e->atkcd>0 ? clampf(1-e->atkcd/0.25f,0,1) : 0; }
static void draw_actor(Surf*s,Ent*e,float sx,float sy,int pass){
  int look; const EnemyDef*d=NULL; float sc=1.0f;
  if(e->boss){ look=boss_look(e->type); } else { d=&ed[e->type]; look=d->look; sc=0.94f+hfr(e->vs,12)*0.12f; }
  float yo=-e->z;
  if(pass==1){
    monster_glow(s,look,sx,sy+yo,e->ang,sc,g.t,e->state,d);
    if(d && is_humanlook(look)){ Look L; make_look(d,e->vs,&L); float ca=cosf(e->ang), sa=sinf(e->ang);
      if(L.hat==H_MINER){ float hr=3.0f*fminf(L.bulk,1.25f)*(look==LK_BRUTE?1.55f:1); float f=(hr*1.05f+0.6f)*sc; glow(s,sx+ca*f,sy+sa*f,3,0xFFF0C0,1.6f); }
      if(d->wcls>=0 && wvars[d->wcls][e->wv].light){ float f=gun_end(d->wcls,e->wv)*sc; glow(s,sx+ca*f+sa*0.9f,sy+sa*f-ca*0.9f,2.5f,0xFFFFE0,1.6f); } }
    return; }
  int alpha=256; if(look==LK_WRAITH) alpha=(int)(120+60*sinf(g.t*5+e->x*0.1f)); if(e->spawn>0) alpha=(int)(alpha*(1-e->spawn));
  sp_begin(sx,sy+yo,e->ang,sc);
  if(d && is_humanlook(look)){ Look L; make_look(d,e->vs,&L); if(look==LK_BRUTE) L.bulk=1.5f+hfr(e->vs,13)*0.15f;
    int hold=ent_hold(e,d); float lift=0; if(hold==HOLD_MELEE||hold==HOLD_SHIELD) lift=e->kickt>0?0:clampf(e->flash>0?0:(d->cd-e->atkcd<0.2f?1-(d->cd-e->atkcd)/0.2f:0),0,1); if(hold==HOLD_THROW) lift=e->state==1?2:0;
    build_human_l(&L,hold,d->wcls,e->wv,e->paint,e->mw,e->anim,lift);
    if(hold==HOLD_THROW){ if(d->atk==A_GRENADE) K(2,6.5f,2.5f,9.5f,0.8f,0xB02010); else C(2.5f,7.5f,1.6f,d->act==1?0x8A6A3A:0x2A6A2A); } }
  else build_monster(look,d,e->anim,g.t+e->x*0.01f,e->state,e->vs);
  sp_flush(s,e->flash*4,alpha,e->burn>0?0.7f:1.0f,1);
}
static void draw_corpse(Surf*s,int type,float x,float y,float ang,float ox,float oy,int headless,u32 vs,float bright,float flash){
  const EnemyDef*d=&ed[type<0?0:(type>=NE?0:type)]; x-=ox; y-=oy;
  sp_begin(x,y,ang,1.0f);
  if(is_humanlook(d->look)||d->look==LK_ZOMBIE){ Look L; make_look(d,vs,&L); float b=d->look==LK_BRUTE?1.5f:1.0f; u32 skin=d->look==LK_ZOMBIE?0x6A7A5A:L.skin;
    K(-2,-2*b,-10*b,-4*b,1.6f*b,L.pants); K(-2,2*b,-9*b,6*b,1.6f*b,L.pants); K(1,-4*b,4*b,-10*b,1.2f*b,L.shirt); K(1,4*b,7*b,8*b,1.2f*b,L.shirt);
    E(0,0,3.3f*b,5.6f*b,0,L.shirt); if(L.acc==ACC_VEST) E(0.2f,0,2.6f*b,4.6f*b,0,L.accc);
    if(!headless){ C(5.2f*b,0.8f,3*fminf(b,1.2f),skin); C(5.8f*b,0.6f,2.3f,L.hat==H_HAIR||L.hat==H_BALD?L.hair:L.hatc); } else { C(3.6f*b,0,1.9f,0x700808); C(3.8f*b,0,0.9f,0xD0C0B0); }
  } else build_monster(d->look,d,0,0,0,vs);
  sp_flush(s,flash,256,bright,1);
}
static void draw_gib(Surf*s,int sub,float x,float y,float ang,u32 col,int bt,float sz){
  sp_begin(x,y,ang,sz); u32 bl=blood_col(bt==B_BONE?B_RED:bt);
  switch(sub){
    case GIB_HEAD: C(0,0,2.7f,col?col:0x8A5A3A); C(-0.8f,0,2.2f,0x151010); C(2.2f,0,1.2f,bl); break;
    case GIB_ARM: K(-3,0,3,0,1.2f,col?col:0x8A5A3A); C(3.6f,0,1.2f,col?col:0x8A5A3A); C(-3.4f,0,1.3f,bl); break;
    case GIB_LEG: K(-3.5f,0,3.5f,0,1.5f,col?col:0x30303A); E(4.2f,0.8f,1.8f,1.2f,0,0x101010); C(-3.8f,0,1.5f,bl); break;
    case GIB_CHUNK: E(0,0,2.4f,1.7f,0.4f,bl); E(1,0.8f,1.4f,1.1f,1.0f,mulc(bl,1.4f)); C(-0.8f,-0.5f,0.7f,0xE0D0C0); break;
    case GIB_GUTS: for(int i=0;i<5;i++) C(-4+i*2,sinf(i*1.7f)*1.4f,1.1f,0xB05060); break;
    case GIB_EYE: C(0,0,1.4f,0xF0F0E0); C(0.7f,0,0.6f,0x203080); break;
    case GIB_BONE: K(-2.5f,0,2.5f,0,0.6f,0xE0D8C0); C(-2.8f,-0.6f,0.8f,0xE0D8C0); C(-2.8f,0.6f,0.8f,0xE0D8C0); C(2.8f,-0.6f,0.8f,0xE0D8C0); C(2.8f,0.6f,0.8f,0xE0D8C0); break;
    case GIB_SKULL: C(0,0,2.5f,0xD8D0B8); C(0.8f,-0.9f,0.7f,0x100000); C(0.8f,0.9f,0.7f,0x100000); E(1.9f,0,0.9f,1.4f,0,0xC8C0A8); break;
    case GIB_HORN: K(-2,0,2.5f,0.6f,0.9f,0x403020); break;
  }
  sp_flush(s,0,256,1.0f,sub!=GIB_CHUNK);
}

/* ---------- props / pickups ---------- */
static void box(Surf*s,int x0,int y0,int w,int h,u32 c){ fill_rect(s,x0-1,y0-1,w+2,h+2,OUTLINE); fill_rect(s,x0,y0,w,h,c); }
static void draw_prop(Surf*s,Prop*p,float ox,float oy){
  float x=p->x-ox, y=p->y-oy; int hor=p->hw>p->hh; int w=(int)(p->hw*2), h=(int)(p->hh*2), x0=(int)(x-p->hw), y0=(int)(y-p->hh);
  switch(p->type){
    case PP_BARREL: fill_circle(s,x,y,5.5f,OUTLINE); fill_circle(s,x,y,4.6f,0xA01810); ring(s,x,y,3.0f,0.6f,0x600A08,255,0); fill_circle(s,x-1.2f,y-1.2f,1.2f,0xE04030); break;
    case PP_TOXBARREL: fill_circle(s,x,y,5.5f,OUTLINE); fill_circle(s,x,y,4.6f,0xC0A020); ring(s,x,y,3.0f,0.6f,0x302010,255,0); fill_circle(s,x+1,y+1,1.6f,0x60C020); break;
    case PP_FIREBARREL: fill_circle(s,x,y,5.5f,OUTLINE); fill_circle(s,x,y,4.6f,0x5A4A3A); fill_circle(s,x,y,3.4f,0x1A0A04); break;
    case PP_CAR: case PP_WRECK: case PP_LADA: { u32 cols[6]={0x5A1A1A,0x1A2A4A,0x3A3A30,0x6A5A2A,0x202020,0x4A4A50}; u32 lada[5]={0xD8D4C8,0xC8B890,0x7A2020,0x2A5A5A,0x3A4A2A};
      u32 c=p->type==PP_WRECK?0x2A1E18:(p->type==PP_LADA?lada[p->var%5]:cols[p->var%6]);
      fill_rect(s,x0-1,y0+1,w+2,h-2,OUTLINE); fill_rect(s,x0+1,y0-1,w-2,h+2,OUTLINE); fill_rect(s,x0,y0,w,h,c);
      u32 gl=p->type==PP_WRECK?0x050505:0x203040;
      if(hor){ fill_rect(s,x0+7,y0+2,w-14,h-4,mulc(c,p->type==PP_LADA?1.1f:1.25f)); fill_rect(s,x0+w-11,y0+2,3,h-4,gl); fill_rect(s,x0+8,y0+2,2,h-4,gl);
        if(p->type!=PP_WRECK){ pset(s,x0+w-1,y0+2,0xFFF0C0); pset(s,x0+w-1,y0+h-3,0xFFF0C0); pset(s,x0,y0+2,0xA01010); pset(s,x0,y0+h-3,0xA01010); } }
      else { fill_rect(s,x0+2,y0+7,w-4,h-14,mulc(c,1.2f)); fill_rect(s,x0+2,y0+8,w-4,2,gl); fill_rect(s,x0+2,y0+h-11,w-4,3,gl); }
      if(p->type==PP_WRECK) for(int i=0;i<12;i++) pset(s,x0+(int)(hashf(p->var,i,1)*w),y0+(int)(hashf(p->var,i,2)*h),0x6A3010);
      break; }
    case PP_TRACTOR: { u32 c=(p->var&1)?0x8A1A12:0x2A6A2A; if(hor){ fill_circle(s,x0+4,y0+1,4,OUTLINE); fill_circle(s,x0+4,y0+h-1,4,OUTLINE); fill_circle(s,x0+4,y0+1,3,0x141414); fill_circle(s,x0+4,y0+h-1,3,0x141414); }
      box(s,x0+2,y0+3,w-4,h-6,c); fill_rect(s,x0+3,y0+5,8,h-10,0x202830); fill_rect(s,x0+w-8,y0+4,6,h-8,mulc(c,0.8f)); break; }
    case PP_MILTRUCK: box(s,x0,y0,w,h,0x3A4228); if(hor){ fill_rect(s,x0+2,y0+1,w-12,h-2,0x4A5234); for(int i=x0+4;i<x0+w-12;i+=4) line(s,i,y0+1,i,y0+h-2,0x3A4228); fill_rect(s,x0+w-9,y0+2,6,h-4,0x202830); }
      else { fill_rect(s,x0+1,y0+2,w-2,h-12,0x4A5234); fill_rect(s,x0+2,y0+h-9,w-4,6,0x202830); } break;
    case PP_CRATE: fill_rect(s,(int)(x-7),(int)(y-7),14,14,OUTLINE); fill_rect(s,(int)(x-6),(int)(y-6),12,12,0x8A6232); line(s,x-6,y-6,x+5,y+5,0x5A3A1A); line(s,x+5,y-6,x-6,y+5,0x5A3A1A); rect_line(s,(int)(x-6),(int)(y-6),12,12,0x6A4A22); break;
    case PP_TNT: fill_rect(s,(int)(x-5),(int)(y-5),10,10,OUTLINE); fill_rect(s,(int)(x-4),(int)(y-4),8,8,0x9A2014); line(s,x-4,y-1,x+3,y-1,0xE0C080); line(s,x-4,y+1,x+3,y+1,0xE0C080); pset(s,(int)x+3,(int)y-6,0xFFD060); break;
    case PP_HAYBALE: fill_circle(s,x,y,7,OUTLINE); fill_circle(s,x,y,6,0xB8A050); ring(s,x,y,4,0.6f,0x8A7838,255,0); ring(s,x,y,2,0.6f,0x8A7838,255,0); break;
    case PP_DUMPSTER: box(s,x0,y0,w,h,0x1E4A2A);
      if(hor) for(int i=4;i<w;i+=6) line(s,x0+i,y0,x0+i,y0+h-1,0x143A20); else for(int i=4;i<h;i+=6) line(s,x0,y0+i,x0+w-1,y0+i,0x143A20); break;
    case PP_KIOSK: box(s,x0,y0,w,h,0x2A5A8A); fill_rect(s,x0+2,y0+h-4,w-4,2,0xC8D8E0); fill_rect(s,x0,y0,w,2,0xD8D0B0); break;
    case PP_BENCH: box(s,x0,y0,w,h,0x5A4028); if(hor) line(s,x0,y0+h/2,x0+w-1,y0+h/2,0x3A2818); else line(s,x0+w/2,y0,x0+w/2,y0+h-1,0x3A2818); break;
    case PP_MINECART: box(s,x0,y0,w,h,0x4A4038); fill_rect(s,x0+2,y0+2,w-4,h-4,0x2A2420); for(int i=0;i<5;i++) fill_circle(s,x0+3+hashf(p->var,i,3)*(w-6),y0+3+hashf(p->var,i,4)*(h-6),1.6f,0x5A5048); break;
    case PP_LAMP: fill_circle(s,x,y,2.5f,OUTLINE); fill_circle(s,x,y,1.8f,0x40404A); break;
    case PP_PILLAR: fill_circle(s,x,y,7,OUTLINE); fill_circle(s,x,y,6,0xC8BCA0); for(int i=0;i<5;i++){ float a=i*TAU/5+p->var; fill_circle(s,x+cosf(a)*3.5f,y+sinf(a)*3.5f,1.6f,0xE0D8C0); fill_circle(s,x+cosf(a)*3.5f+0.5f,y+sinf(a)*3.5f,0.6f,0x201010); } break;
    case PP_SUPPORT: box(s,x0,y0,w,h,0x5A4028); line(s,x0,y0,x0+w-1,y0+h-1,0x3A2818); break;
    case PP_STUMP: fill_circle(s,x,y,5.5f,OUTLINE); fill_circle(s,x,y,4.6f,0x5A4028); ring(s,x,y,2.5f,0.5f,0x7A5A38,255,0); break;
    case PP_CANDLES: for(int i=0;i<5;i++){ float a=i*TAU/5+p->var; float cx=x+cosf(a)*3.5f, cy=y+sinf(a)*3.5f; fill_rect(s,(int)cx,(int)cy,1,2,0xE8E0C0); } break;
    case PP_CRYSTAL: for(int i=0;i<5;i++){ float a=i*TAU/5+p->var*0.3f; float l=3+hashf(p->var,i,5)*4; capsule(s,x,y,x+cosf(a)*l,y+sinf(a)*l,1.2f,OUTLINE,256); capsule(s,x,y,x+cosf(a)*l,y+sinf(a)*l,0.7f,(p->var&1)?0x60E0FF:0x40FFC0,256); } break;
    case PP_FUNGUS: for(int i=0;i<4;i++){ float a=i*TAU/4+p->var; fill_circle(s,x+cosf(a)*3,y+sinf(a)*3,2+hashf(p->var,i,6)*1.5f,(p->var&1)?0x6A9AA0:0x9A7AA0); } break;
    case PP_CAGE: shadow(s,x,y,6,90); rect_line(s,(int)(x-5),(int)(y-5),11,11,0x303034); line(s,x-5,y,x+5,y,0x303034); line(s,x,y-5,x,y+5,0x303034);
      { Look L; make_look(NULL,(u32)p->var,&L); L.shirt=0x3A2A20; L.pants=0x2A2018; sp_begin(x,y,(float)(p->var%7),0.7f); build_human_l(&L,HOLD_NONE,-1,0,0,-1,0,0); sp_flush(s,0,256,0.6f,1); } break;
    case PP_TOTEM: fill_circle(s,x,y,7,OUTLINE); fill_circle(s,x,y,6,0x8A3040); for(int i=0;i<3;i++){ fill_circle(s,x-3+i*3,y-1+((i&1)?2:0),1.8f,0xD8D0B8); pset(s,(int)(x-3+i*3),(int)(y-1+((i&1)?2:0)),0x100000); } break;
    case PP_SOFA: { u32 c=(p->var&1)?0x4A3A22:0x2A3A2A; box(s,x0,y0,w,h,c);
      if(hor){ fill_rect(s,x0,y0,w,3,mulc(c,0.7f)); for(int i=1;i<3;i++) line(s,x0+i*w/3,y0+3,x0+i*w/3,y0+h-1,mulc(c,0.6f)); } else { fill_rect(s,x0,y0,3,h,mulc(c,0.7f)); }
      blend_circle(s,x+2,y+1,2.5f,0x3A2A10,120); break; }
  }
}
static void draw_pickup(Surf*s,Pickup*k,float ox,float oy,int pass){
  float x=k->x-ox, y=k->y-oy+sinf(k->t*4)*1.2f;
  if(pass==1){ u32 c= k->type==PK_HEALTH||k->type==PK_BIGHEALTH?0xFF3030:(k->type==PK_ARMOR?0x3080FF:(k->type==PK_WEAPON?0xFFD040:(k->type==PK_GRENADE?0x80FF40:0xFFB040)));
    glow(s,x,y,10+2*sinf(k->t*5),c,0.35f); return; }
  shadow(s,k->x-ox,k->y-oy,4,90);
  switch(k->type){
    case PK_HEALTH: case PK_BIGHEALTH: { int b=k->type==PK_BIGHEALTH?2:0;
      if(g.act==0 && g.hell>0.6f){ fill_circle(s,x-2-b*0.5f,y-1,3+b*0.5f,OUTLINE); fill_circle(s,x+2+b*0.5f,y-1,3+b*0.5f,OUTLINE); fill_circle(s,x-2-b*0.5f,y-1,2.2f+b*0.5f,0xC01020); fill_circle(s,x+2+b*0.5f,y-1,2.2f+b*0.5f,0xC01020); for(int i=0;i<4+b;i++) line(s,x-4-b+i,y+i,x+4+b-i,y+i,0xC01020); }
      else { fill_rect(s,(int)x-5-b,(int)y-4-b,11+b*2,9+b*2,OUTLINE); fill_rect(s,(int)x-4-b,(int)y-3-b,9+b*2,7+b*2,0xE8E8E8); fill_rect(s,(int)x-1,(int)y-2-b,3,5+b*2,0xD01010); fill_rect(s,(int)x-3-b,(int)y,7+b*2,1+((b>0)?1:0),0xD01010); }
      break; }
    case PK_ARMOR: fill_rect(s,(int)x-5,(int)y-5,10,10,OUTLINE); fill_rect(s,(int)x-4,(int)y-4,8,8,0x2A4A8A); fill_rect(s,(int)x-1,(int)y-4,2,8,0x1A2A5A); break;
    case PK_AMMO: fill_rect(s,(int)x-5,(int)y-4,10,8,OUTLINE); fill_rect(s,(int)x-4,(int)y-3,8,6,0x5A5A2A); for(int i=0;i<3;i++) fill_rect(s,(int)x-3+i*3,(int)y-2,1,3,0xE0C040); break;
    case PK_GRENADE: fill_circle(s,x,y,3.6f,OUTLINE); fill_circle(s,x,y,2.8f,0x3A5A2A); pset(s,(int)x,(int)y-3,0xC0C0C0); break;
    case PK_WEAPON: { sp_begin(x-6,y,-0.4f,0.9f); gun_parts(k->sub,k->var,k->paint); sp_flush(s,0,256,1,1);
      const char*nm=wvars[k->sub][k->var].name; text_o(s,&fsm,(int)x-text_w(&fsm,nm,1)/2,(int)y-12,nm,0xFFE080,0x000000,1); break; }
  }
}
