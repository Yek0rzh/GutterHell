/* GUTTER HELL - core definitions (unity build) */
#ifndef CORE_H
#define CORE_H
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define SW 480
#define SH 270
#define TS 16
#define WH 9
#define MAXMW 112
#define MAXMH 112
#define PI 3.14159265358979f
#define TAU 6.28318530717958f

typedef uint32_t u32; typedef uint16_t u16; typedef uint8_t u8; typedef int16_t i16;
typedef struct { u32 *px; int w, h; } Surf;

/* ---------- rng / math ---------- */
static u32 rng_s = 0x9E3779B9u;
static inline u32 rnd(void){ u32 x=rng_s; x^=x<<13; x^=x>>17; x^=x<<5; return rng_s=x; }
static inline float frnd(void){ return (float)(rnd()>>8)*(1.0f/16777216.0f); }
static inline float frange(float a,float b){ return a+(b-a)*frnd(); }
static inline int irnd(int n){ return n>0?(int)(rnd()%(u32)n):0; }
static inline float fsgn(void){ return (rnd()&1)?1.f:-1.f; }
static inline float clampf(float v,float a,float b){ return v<a?a:(v>b?b:v); }
static inline int clampi(int v,int a,int b){ return v<a?a:(v>b?b:v); }
static inline float lerpf(float a,float b,float t){ return a+(b-a)*t; }
static inline float sqr(float x){ return x*x; }
static inline float dist(float ax,float ay,float bx,float by){ return sqrtf(sqr(ax-bx)+sqr(ay-by)); }
static inline float wrapang(float a){ while(a>PI)a-=TAU; while(a<-PI)a+=TAU; return a; }
static inline float approach_ang(float a,float t,float s){ float d=wrapang(t-a); if(d>s)d=s; if(d<-s)d=-s; return a+d; }

#undef RGB
#define RGB(r,g,b) ((u32)((((u32)(r))<<16)|(((u32)(g))<<8)|((u32)(b))))
#define CR(c) ((int)(((c)>>16)&255))
#define CG(c) ((int)(((c)>>8)&255))
#define CB(c) ((int)((c)&255))
static inline u32 rgbc(int r,int g,int b){ return RGB(clampi(r,0,255),clampi(g,0,255),clampi(b,0,255)); }
static inline u32 mixc(u32 a,u32 b,float t){ return rgbc((int)lerpf(CR(a),CR(b),t),(int)lerpf(CG(a),CG(b),t),(int)lerpf(CB(a),CB(b),t)); }
static inline u32 mulc(u32 c,float f){ return rgbc((int)(CR(c)*f),(int)(CG(c)*f),(int)(CB(c)*f)); }
static inline u32 jit(u32 c,int a){ int d=irnd(2*a+1)-a; return rgbc(CR(c)+d,CG(c)+d,CB(c)+d); }

static inline u32 hash3(int x,int y,u32 s){ u32 h=(u32)x*374761393u+(u32)y*668265263u+s*2246822519u; h=(h^(h>>13))*1274126177u; return h^(h>>16); }
static inline float hashf(int x,int y,u32 s){ return (float)(hash3(x,y,s)&0xFFFFFF)/16777216.0f; }
static float vnoise(float x,float y,u32 s){
  int xi=(int)floorf(x), yi=(int)floorf(y); float fx=x-xi, fy=y-yi;
  fx=fx*fx*(3-2*fx); fy=fy*fy*(3-2*fy);
  float a=hashf(xi,yi,s),b=hashf(xi+1,yi,s),c=hashf(xi,yi+1,s),d=hashf(xi+1,yi+1,s);
  return lerpf(lerpf(a,b,fx),lerpf(c,d,fx),fy);
}
static float fbm(float x,float y,u32 s){ return vnoise(x,y,s)*0.55f+vnoise(x*2.1f,y*2.1f,s+17)*0.3f+vnoise(x*4.3f,y*4.3f,s+31)*0.15f; }

/* ---------- input ---------- */
enum { K_W,K_A,K_S,K_D,K_UP,K_DOWN,K_LEFT,K_RIGHT,K_SPACE,K_SHIFT,K_ESC,K_ENTER,K_R,K_Q,K_E,K_F,K_G,K_TAB,K_P,K_M,K_F2,K_F11,
       K_1,K_2,K_3,K_4,K_5,K_6,K_7,K_8,K_9,K_0, K_V,K_C, K_LBR,K_RBR, K_O, K_COUNT };
typedef struct { u8 down[K_COUNT], pressed[K_COUNT]; int mx,my; u8 mb[4], mpress[4]; int wheel; int quit; } Input;
static Input in;
/* key codes passed from the platform layers = Windows virtual-key numbers (letters and digits are their ASCII) */
enum { KC_BACK=0x08, KC_TAB=0x09, KC_ENTER=0x0D, KC_SHIFT=0x10, KC_CTRL=0x11, KC_ALT=0x12, KC_ESC=0x1B, KC_SPACE=0x20, KC_LEFT=0x25, KC_UP=0x26, KC_RIGHT=0x27, KC_DOWN=0x28, KC_F1=0x70, KC_F2=0x71, KC_F11=0x7A, KC_LBR=0xDB, KC_RBR=0xDD };
/* player settings read by game code (the settings screen and file live in ui.c); 0-10 scales, 5 = the original look for grain */
static int set_shake=10, set_flash=10, set_grain=5, set_bigtext=0, set_aim=0;

/* ---------- audio ---------- */
enum { S_PISTOL,S_UZI,S_SHOTGUN,S_SAWED,S_RIFLE,S_MAGNUM,S_SAW,S_FLAME,S_GLAUNCH,S_MINIGUN,S_ROCKET,S_RAIL,S_SOUL,S_ESHOT,
       S_EXPLO,S_SPLAT,S_SPLAT2,S_GIB,S_HIT,S_RICO,S_PICKUP,S_WPICKUP,S_HURT,S_SCREAM,S_SCREAM2,S_GROWL,S_DASH,S_KICK,
       S_RELOAD,S_EMPTY,S_FIREBALL,S_LASER,S_ROAR,S_BARK,S_PORTAL,S_ABILITY,S_MENU,S_SELECT,S_HEART,S_SHELL,S_THROW,S_SCREECH,S_SNIPER,
       S_COUNT };
enum { MUS_SILENT, MUS_TITLE, MUS_LEVEL, MUS_BOSS, MUS_DEAD, MUS_CALM };
static void snd(int id,float vol,float pan,float pitch);
static void snd_at(int id,float x,float y,float vol);
static void music_set(int mode,int level);

/* ---------- map ---------- */
enum { T_FLOOR, T_WALL, T_LAVA, T_SLUDGE }; /* T_LAVA = lava (act 1), toxic waste (act 2), deep ichor (act 3) */
static int MW, MH;
static u8 tile[MAXMH][MAXMW], fst[MAXMH][MAXMW], wst[MAXMH][MAXMW], seen[MAXMH][MAXMW], corrupt[MAXMH][MAXMW];
static i16 flow[MAXMH][MAXMW];
static Surf floorS, wallS;
static inline int is_wall(int tx,int ty){ if(tx<0||ty<0||tx>=MW||ty>=MH) return 1; return tile[ty][tx]==T_WALL; }
static inline int wall_at(float x,float y){ return is_wall((int)floorf(x/TS),(int)floorf(y/TS)); }
static inline int tile_at(float x,float y){ int tx=(int)floorf(x/TS),ty=(int)floorf(y/TS); if(tx<0||ty<0||tx>=MW||ty>=MH) return T_WALL; return tile[ty][tx]; }

/* ---------- game data ---------- */
#define NW 13
enum { W_PISTOL,W_UZI,W_PUMP,W_SAWED,W_AK,W_MAGNUM,W_CHAINSAW,W_FLAMER,W_GL,W_MINIGUN,W_ROCKET,W_RAIL,W_REAPER };
enum { PR_BULLET,PR_PELLET,PR_FLAME,PR_GRENADE,PR_ROCKET,PR_RAIL,PR_SKULL,PR_SAW,
       PR_EBULLET,PR_FIREBALL,PR_ACID,PR_MOLOTOV,PR_CLEAVER,PR_FRAG,PR_EFLAME,PR_ORB,PR_HOOK,PR_SPEAR };
typedef struct { const char *name; float dmg, rate; int pellets; float spread, speed; int mag; float reload; int maxammo;
  int proj; float knock; int pierce; int snd; float shake, life; int tier; u32 col; } WeapDef;
/* weapon variants: same class, slightly different stats and look. std = bitmask of acts where it is the default */
#define NVAR 7
#define V_SVD 6 /* ASSAULT RIFLE variant 7: SVD DRAGUNOV sniper rifle */
typedef struct { const char *name; float dmg, rate, spread, mag, reload; int light, scope, supp, drum, shortb; float len; int std; } WVar;
#define NPAINT 7
enum { MW_BAT,MW_PIPE,MW_WRENCH,MW_HAMMER,MW_CROWBAR,MW_MACHETE,MW_KNIFE,MW_PITCHFORK,MW_AXE,MW_SHOVEL,MW_SICKLE,MW_SLEDGE,MW_BATON,MW_PICKAXE,MW_SPEAR,MW_BONEBLADE,MW_CHAINSAW,MW_DRILL,MW_COUNT };
enum { MP_NONE=-1, MP_STREET, MP_FARM, MP_POLICE, MP_MINE, MP_TRIBAL, MP_SAW, MP_DRILL };

enum { A_MELEE,A_PISTOL,A_SHOTGUN,A_SMG,A_MOLOTOV,A_SNIPER,A_FIREBALL,A_LEAP,A_EXPLODE,A_BREATH,A_TELEFIRE,A_ACID,A_LASER,A_CHARGE,A_KAMIKAZE,A_GRENADE,A_SPEAR,A_BOSS };
enum { LK_HUMAN,LK_DOG,LK_BRUTE,LK_ZOMBIE,LK_CULTIST,LK_CRAWLER,LK_BLOATER,LK_GHOUL,LK_HOUND,LK_IMP,LK_WRAITH,LK_SPIDER,LK_EYE,LK_DEMON,LK_SKULL,
       LK_MUTANT,LK_HOG,LK_BUG,LK_CHUD,LK_SPORE,LK_UNDERLING,LK_BEAST,
       LK_KINGPIN,LK_BUTCHER,LK_MOTHER,LK_PREACHER,LK_BAAL,LK_HOGG,LK_HUSK,LK_COLONEL,LK_MAJOR,LK_FOREMAN,LK_PALEKING };
/* human outfits: drive per-instance appearance randomization */
enum { OF_NONE,OF_GANG,OF_THUG,OF_JUNKIE,OF_BRUTE,OF_REDNECK,OF_FARMER,OF_HUNTER,OF_SOLDIER,OF_COP,OF_RIOT,OF_MINER,OF_PRIEST,OF_WARRIOR };
enum { FAC_ENEMY=1, FAC_SF=2 };
enum { B_RED,B_DARK,B_GREEN,B_BLACK,B_ORANGE,B_BONE };
enum { HELD_NONE,HELD_PISTOL,HELD_SHOTGUN,HELD_BAT,HELD_BOTTLE,HELD_SMG,HELD_RIFLE,HELD_MINIGUN,HELD_CLEAVER,HELD_KNIFE };
/* wcls: weapon class held (-1 none); melee: melee pool; peak/spread: when in the act (levels 1-9) it shows up most */
typedef struct { const char *name; int act, look, outfit; float hp,speed,r; int atk; float range,cd,dmg; int blood,score,lmin,lmax,super_;
  u32 c1,c2,c3; int wcls, melee; float armor; int faction, shield; float peak, spread, rar; } EnemyDef;
#define NE 50
#define NBOSS 11
typedef struct { const char *name,*title,*desc; int act, mech; float hp,speed; int w1,w2; const char *abil,*abildesc; float abil_cd; u32 shirt,pants,hair,skin; int hat, acc; } CharDef;
#define NCH 12
#define NACT 3
typedef struct { const char *name,*desc; } PerkDef;
/* difficulty: dmg_in = damage to player, ehp/ecount = enemy health/numbers, erate = enemy attack speed, ebspd = enemy bullet speed,
   kneed = share of kills that opens the exit, heal = health pickups, amb = ambush interval, cont = continues per act (-1 = unlimited),
   ckact = checkpoints only at the start of an act, score = score multiplier */
typedef struct { const char *name,*sub; float dmg_in, ehp, ecount, erate, ebspd, kneed, heal, amb_lo, amb_hi; int cont, ckact; float score; } DiffDef;
#define NDIFF 4
#define NPERK 26
enum { DK_BULLET,DK_PELLET,DK_EXPLO,DK_FIRE,DK_SAW,DK_MELEE,DK_RAIL,DK_HOLY,DK_ACID };

typedef struct {
  int alive, type, boss; float x,y,vx,vy,r,ang,aim; float hp,maxhp;
  float atkcd, st, stun, flash, anim, burn, z, vz, spawn, alpha;
  int state, alerted, cnt, phase; float tx,ty, t2, t3, lx, ly; float think; int burst, hasLOS, wander;
  float dirx, diry; float lastseen; float kickt;
  u32 vs; int wv, paint, mw, faction, target; float dmgm, retarget;
  float heat; /* flamethrower burn stacks 0..6 */
} Ent;
#define MAXE 300
/* dying enemy: at most one per level - a whole body that keeps crawling or rolling in agony for a few seconds before it dies */
typedef struct { int alive, used, type, mode, bt, look, burn; u32 vs, skin, shirt, pants; float x,y,ang,t,life,trail,voice,dir; } Dyer;
static Dyer dyer; static float dyer_chance=0.20f;

typedef struct { int alive,type,owner,pierce,bounce,weap; float x,y,vx,vy,life,dmg,r,knock,z,vz,t,ang; u32 col; int lasthit; int target; int fac, src; } Proj;
#define MAXPR 1200

typedef struct { u8 alive, type, sub, bt; float x,y,z,vx,vy,vz,life,max,size,ang,va; u32 col; float trail; } Part;
#define MAXPT 8000
enum { PT_BLOOD,PT_MIST,PT_GIB,PT_SPARK,PT_SMOKE,PT_FIRE,PT_SHELL,PT_EMBER,PT_DEBRIS,PT_FLASH,PT_GHOST,PT_SOUL,PT_RAIN,PT_RING };
enum { GIB_HEAD,GIB_ARM,GIB_LEG,GIB_CHUNK,GIB_GUTS,GIB_EYE,GIB_BONE,GIB_HORN,GIB_SKULL };

typedef struct { int alive,type,solid; float x,y,hw,hh,hp,t; int var; } Prop;
#define MAXPROP 500
enum { PP_BARREL,PP_FIREBARREL,PP_CAR,PP_CRATE,PP_DUMPSTER,PP_LAMP,PP_PILLAR,PP_CANDLES,PP_CAGE,PP_WRECK,PP_TOTEM,PP_SOFA,
       PP_HAYBALE,PP_TRACTOR,PP_TOXBARREL,PP_MILTRUCK,PP_LADA,PP_KIOSK,PP_BENCH,PP_MINECART,PP_CRYSTAL,PP_FUNGUS,PP_SUPPORT,PP_STUMP,PP_TNT };

typedef struct { int alive,type,sub,var,paint; float x,y,t; } Pickup;
#define MAXPK 240
enum { PK_HEALTH,PK_ARMOR,PK_AMMO,PK_WEAPON,PK_GRENADE,PK_BIGHEALTH };

typedef struct { int alive,type,owner; float x,y,r,t,life,dmg,tick; int bt; } Hazard;
#define MAXHZ 200
enum { HZ_FIRE,HZ_ACID,HZ_METEOR,HZ_WAVE,HZ_POOL,HZ_TENTACLE,HZ_TNT,HZ_ROCK }; /* TNT: lit fuse, ROCK: falling rock (cave-in) */

typedef struct { int alive; float x,y,t; char s[28]; u32 col; } FText;
#define MAXFT 48

typedef struct { float x,y,r,cr,cg,cb; int flick; } SLight;
#define MAXSL 700

typedef struct {
  float x,y,vx,vy,ang; float hp,maxhp,armor; int ch;
  int cur, have[NW], mag[NW], ammo[NW]; float firecd, reload_t, spin, sawsnd, flamesnd;
  int vhave[NW], vcur[NW], vpaint[NW];
  float dash_t, dash_cd, dashx, dashy, inv, kick_cd, kick_t, abil_cd, abil_t, abil_tick; int grenades;
  float anim, hurt, muzzle; int alive; float speed;
  float m_dmg,m_rate,m_speed,m_reload,m_ammo,m_dash,m_combo,m_blast; int vamp,combust,ricochet,second_wind;
  int perkc[NPERK]; float heartbeat; float recoil; float deadt; int lastw;
  float m_exec, m_kick, m_luck, m_magnet, m_mag, m_berserk, m_heal, m_spread, m_ignite, m_dashlen, m_scav; int adren, thorns;
  float ar_buff; int ar_tried, pdash; /* active reload damage buff; active reload already tried this reload; close call already triggered this dash */
} Player;

enum { ST_TITLE, ST_CHARSEL, ST_PLAY, ST_PAUSE, ST_PERK, ST_DEAD, ST_WIN, ST_HELP, ST_SLOTS, ST_ACTCLEAR, ST_LOADOUT, ST_DIFF, ST_SETTINGS };
typedef struct {
  int state; float t, rt; int level, loop, act; float hell; int gen; const char *lname;
  int kills, kneed, etotal, exit_open; float exitx, exity, startx, starty;
  long score; int combo; float combo_t; int best_combo; int total_kills;
  float shake, hitstop, ts, slowmo, flashw, redflash;
  float camx, camy; int boss_level, boss_id, boss_spawned, boss_idx; float ax0,ay0,ax1,ay1;
  int boss_used[NBOSS]; char msg[64]; float msg_t; float card_t; char bossname[40]; char bosssub[48]; float bosscard;
  int perk_choices[3]; int sel; float ambr,ambg,ambb; u32 seed; float flowt; long hiscore; int crt; float gtime; int shots, hits;
  int bossdead; float endt; float ambush_t; int lastch, lastboss; float rage; int musicoff; float lvtime; int lvkills;
  int diff;
} Game;

static Game g; static Player P;
static Ent ents[MAXE]; static Proj prj[MAXPR]; static Part pts[MAXPT]; static Prop props[MAXPROP];
static Pickup pks[MAXPK]; static Hazard hzs[MAXHZ]; static FText fts[MAXFT]; static SLight sls[MAXSL]; static int nsls;
typedef struct { float x,y,r,a; } SBlood; static SBlood sbl[48];

/* per-user data directory (high score, save slots) */
#ifdef _WIN32
#include <direct.h>
static void data_path(const char*file,char*out,int n){ const char*a=getenv("APPDATA"); char d[400]; snprintf(d,sizeof d,"%s\\GutterHell",a?a:"."); _mkdir(d); snprintf(out,n,"%s\\%s",d,file); }
#else
#include <sys/stat.h>
static void data_path(const char*file,char*out,int n){ const char*h=getenv("HOME"); if(!h) h="."; char p[400];
  snprintf(p,sizeof p,"%s/.local",h); mkdir(p,0755); snprintf(p,sizeof p,"%s/.local/share",h); mkdir(p,0755); snprintf(p,sizeof p,"%s/.local/share/gutterhell",h); mkdir(p,0755);
  snprintf(out,n,"%s/%s",p,file); }
#endif
/* forward decls across modules */
static void hurt_enemy(Ent *e,float dmg,float dx,float dy,float knock,int kind);
static void hurt_player(float dmg,float sx,float sy,int kind);
static int  spawn_enemy(int type,float x,float y,int alerted);
static int dmg_src_player=1;
static float wcard_until=0; /* weapon name card near screen centre is shown until this g.rt */
static int hit_weap=-1; /* player weapon class of the projectile currently dealing damage, -1 otherwise (drives kill impact) */
static void add_ftext(float x,float y,const char *s,u32 col);
static void draw_corpse(Surf *s,int type,float x,float y,float ang,float ox,float oy,int headless,u32 vs,float bright,float flash);
static void draw_gib(Surf *s,int sub,float x,float y,float ang,u32 col,int bt,float sz);
static void explosion(float x,float y,float r,float dmg,int owner);
static u32 blood_col(int bt);
static void decal_blood(float x,float y,float r,int bt,int amount);
#endif
