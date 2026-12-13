/* GUTTER HELL - all audio is synthesized at runtime: SFX + a procedural gabber sequencer.
   Output: raw s16le stereo PCM piped to pacat / aplay. */
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#else
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#endif
#define SR 44100
typedef struct { float *d; int n; } Sample;
static Sample smp[S_COUNT];
static u32 ans=0x2545F491u;
static inline float an(void){ ans^=ans<<13; ans^=ans>>17; ans^=ans<<5; return (float)((int)ans)*(1.0f/2147483648.0f); }
static float *sal(int id,float sec){ int n=(int)(sec*SR); smp[id].d=calloc(n,sizeof(float)); smp[id].n=n; return smp[id].d; }
static void snorm(int id,float pk){ float m=1e-6f; for(int i=0;i<smp[id].n;i++) m=fmaxf(m,fabsf(smp[id].d[i])); for(int i=0;i<smp[id].n;i++) smp[id].d[i]*=pk/m;
  int f=SR/200; for(int i=0;i<f&&i<smp[id].n;i++) smp[id].d[smp[id].n-1-i]*=(float)i/f; }
typedef struct { float lo,bp; } SVF;
static inline float svf(SVF*f,float x,float fc,float q,int mode){ float F=2.f*sinf(PI*fminf(fc,SR*0.23f)/SR); float hi=x-f->lo-q*f->bp; f->bp+=F*hi; f->lo+=F*f->bp; return mode==0?f->lo:(mode==1?f->bp:hi); }
static inline float saw(float ph){ return 2.f*(ph-floorf(ph))-1.f; }

static void mk_gun(int id,float len,float bright,float decay,float thump,float tdec,float drive,float tail){
  float*d=sal(id,len); SVF f={0,0}; float ph=0;
  for(int i=0;i<smp[id].n;i++){ float t=(float)i/SR; float n=an();
    float fc=250+bright*expf(-t*18); float x=svf(&f,n,fc,0.6f,0)*expf(-t*decay)*2.2f;
    float tf=thump*(1+3*expf(-t*60)); ph+=TAU*tf/SR; x+=sinf(ph)*expf(-t*tdec)*1.0f;
    x+=an()*0.07f*expf(-t*tail); if(t<0.003f) x+=an()*1.4f;
    d[i]=tanhf(x*drive); }
  snorm(id,0.95f);
}
static void mk_formant(int id,float len,float f0,float f1,float vib,float fa,float fb,float noise,float drive){
  float*d=sal(id,len); SVF a={0,0},b={0,0}; float ph=0;
  for(int i=0;i<smp[id].n;i++){ float t=(float)i/SR, u=t/len;
    float f=f0+(f1-f0)*u+sinf(t*TAU*7)*vib*f0+an()*f0*0.02f; ph+=f/SR;
    float src=saw(ph)+an()*noise;
    float x=svf(&a,src,fa*(1-0.25f*u),0.18f,1)+0.7f*svf(&b,src,fb*(1-0.2f*u),0.2f,1);
    float env=fminf(1,t*40)*powf(1-u,1.3f);
    d[i]=tanhf(x*env*drive); }
  snorm(id,0.85f);
}
/* heavy handgun ("meaty heavy"): noise crack, low-passed noise blast, fast-dropping punch, low rumble, then a de-hiss slide.
   one-pole filters only (no resonance), so nothing rings or wobbles */
static inline float op1(float*s,float x,float fc){ *s+=(1-expf(-TAU*fc/SR))*(x-*s); return *s; }
static void heavy_into(float*d,int n){
  float b1=0,b2=0,r1=0,r2=0,h1=0,h2=0,ph=0;
  for(int i=0;i<n;i++){ float t=(float)i/SR, x=0;
    if(t<0.003f) x+=an()*1.6f*(1-t/0.003f);
    float fc=350+5650*expf(-t*35); x+=op1(&b2,op1(&b1,an(),fc),fc)*3.0f*expf(-t*22)*2.2f;
    ph+=TAU*(46+89*expf(-t*42))/SR; x+=sinf(ph)*3.0f*expf(-t*18);
    x+=op1(&r2,op1(&r1,an(),220),220)*0.8f*expf(-t*7)*(1-expf(-t*80))*6.0f;
    float y=clampf(tanhf(x*7.5f),-0.74f,0.74f);
    float hc=t<0.006f?16000:2300+13700*expf(-(t-0.006f)*120); d[i]=op1(&h2,op1(&h1,y,hc),hc); }
  for(int i=n-220;i<n;i++) d[i]*=(float)(n-i)/220;
}
static void mk_heavy(int id){ float*d=sal(id,0.7f); heavy_into(d,smp[id].n); snorm(id,0.95f); } /* SVD sniper rifle */
/* revolver: half the original magnum report (minus its white-noise tail = the hiss), half the heavy body, then de-hissed */
static void mk_revolver(int id){
  float*d=sal(id,0.8f); int n=smp[id].n, hn=(int)(0.7f*SR); float*hv=calloc(n,sizeof(float)); heavy_into(hv,hn);
  float m=1e-6f; for(int i=0;i<hn;i++) m=fmaxf(m,fabsf(hv[i])); for(int i=0;i<hn;i++) hv[i]/=m;
  SVF f={0,0}; float ph=0, h1=0, h2=0, om=1e-6f;
  for(int i=0;i<n;i++){ float t=(float)i/SR; float x=svf(&f,an(),250+4600*expf(-t*18),0.6f,0)*expf(-t*9)*2.2f;
    ph+=TAU*(65*(1+3*expf(-t*60)))/SR; x+=sinf(ph)*expf(-t*9); if(t<0.003f) x+=an()*1.4f;
    d[i]=tanhf(x*4.6f); om=fmaxf(om,fabsf(d[i])); }
  for(int i=0;i<n;i++){ float t=(float)i/SR; float y=0.55f*d[i]/om+0.45f*hv[i];
    float hc=t<0.006f?16000:3200+12800*expf(-(t-0.006f)*90); d[i]=op1(&h2,op1(&h1,y,hc),hc); }
  for(int i=n-220;i<n;i++) d[i]*=(float)(n-i)/220;
  free(hv); snorm(id,0.95f);
}
/* ---------- MC voice: a tiny formant speech synthesizer (Klatt-style cascade) for the techno vocal samples ----------
   Phrases are written in ARPAbet phonemes ("1" = stressed, "|" = short pause) and rendered once at startup,
   each as a shouted take and a whispered take. The sequencer chops, pitches and distorts them (see vox_voice). */
typedef struct { const char *ph; int kind; float f1,f2,f3, av, af, ff, fbw, dur; float f1b,f2b,f3b; } Phon;
enum { PK_V, PK_DIPH, PK_SEMI, PK_NAS, PK_FRIC, PK_STOP, PK_H, PK_PAUSE };
/* kind, formants, voicing amp, frication amp, frication centre/bandwidth, duration (s), diphthong end formants */
static const Phon phons[]={
  {"IY",PK_V,270,2290,3010,1,0,0,0,.13f},   {"IH",PK_V,390,1990,2550,1,0,0,0,.10f}, {"EH",PK_V,530,1840,2480,1,0,0,0,.12f},
  {"AE",PK_V,660,1720,2410,1,0,0,0,.14f},   {"AA",PK_V,730,1090,2440,1,0,0,0,.15f}, {"AO",PK_V,570,840,2410,1,0,0,0,.15f},
  {"UH",PK_V,440,1020,2240,1,0,0,0,.10f},   {"UW",PK_V,300,870,2240,1,0,0,0,.13f},  {"AH",PK_V,640,1190,2390,1,0,0,0,.10f},
  {"ER",PK_V,490,1350,1690,1,0,0,0,.13f},
  {"AY",PK_DIPH,730,1090,2440,1,0,0,0,.24f,300,2200,2900}, {"OW",PK_DIPH,570,900,2410,1,0,0,0,.22f,320,870,2240},
  {"AW",PK_DIPH,730,1090,2440,1,0,0,0,.24f,400,1000,2240}, {"EY",PK_DIPH,530,1840,2480,1,0,0,0,.2f,300,2200,2900},
  {"Y",PK_SEMI,260,2070,3020,.8f,0,0,0,.06f}, {"W",PK_SEMI,290,610,2150,.8f,0,0,0,.06f},
  {"L",PK_SEMI,330,1050,2880,.75f,0,0,0,.07f}, {"R",PK_SEMI,330,1060,1380,.8f,0,0,0,.07f},
  {"M",PK_NAS,280,1100,2130,.45f,0,0,0,.08f}, {"N",PK_NAS,280,1500,2470,.45f,0,0,0,.08f},
  {"S",PK_FRIC,320,1700,2600,0,.9f,5600,1800,.12f}, {"SH",PK_FRIC,300,1700,2400,0,.9f,2800,1200,.12f},
  {"F",PK_FRIC,320,1000,2300,0,.35f,6000,5000,.1f}, {"TH",PK_FRIC,320,1400,2600,0,.3f,5000,5000,.09f},
  {"Z",PK_FRIC,300,1700,2600,.4f,.6f,5600,1800,.09f}, {"V",PK_FRIC,300,1000,2300,.45f,.25f,5000,5000,.07f},
  {"DH",PK_FRIC,300,1400,2600,.45f,.2f,4500,5000,.05f}, {"ZH",PK_FRIC,300,1700,2400,.4f,.6f,2800,1200,.08f},
  {"P",PK_STOP,300,900,2300,0,.8f,900,1500,.11f},  {"T",PK_STOP,300,1700,2600,0,.8f,4200,2500,.11f}, {"K",PK_STOP,300,1900,2400,0,.8f,2000,1200,.12f},
  {"B",PK_STOP,300,900,2300,.3f,.5f,900,1500,.07f}, {"D",PK_STOP,300,1700,2600,.3f,.5f,4000,2500,.07f}, {"G",PK_STOP,300,1900,2400,.3f,.5f,2000,1200,.08f},
  {"HH",PK_H,500,1500,2500,0,0,0,0,.07f}, {"|",PK_PAUSE,500,1500,2500,0,0,0,0,.035f},
};
#define NPHON ((int)(sizeof phons/sizeof phons[0]))
enum { VX_HARDCORE, VX_GUTTERHELL, VX_KILL, VX_DIE, VX_BLOOD, VX_NOMERCY, VX_COMEON, VX_YEAH, VX_TERROR, VX_BURN, VX_MF, VX_WELCOME, VX_LOUDER, VX_DEATH, VX_KILLALL, VX_JUMP, NVOX };
static const char *vox_text[NVOX]={
  "HH AA1 R D K AO1 R", "G AH1 T ER | HH EH1 L", "K IH1 L", "D AY1", "B L AH1 D", "N OW1 | M ER1 S IY", "K AH1 M AA1 N", "Y EH1 AH",
  "T EH1 R ER", "B ER1 N", "M AH1 DH ER F AH1 K ER", "W EH1 L K AH M T UW | HH EH1 L", "L AW1 D ER", "D EH1 TH", "K IH1 L | DH EH M AO1 L", "JH AH1 M P" };
static Sample vox[NVOX][2]; /* [0] shouted, [1] whispered */
/* Klatt resonator */
typedef struct { float a,b,c,y1,y2; } Reso;
static void reso_set(Reso*r,float f,float bw){ float T=1.0f/SR; r->c=-expf(-TAU*bw*T); r->b=2*expf(-PI*bw*T)*cosf(TAU*f*T); r->a=1-r->b-r->c; }
static inline float reso(Reso*r,float x){ float y=r->a*x+r->b*r->y1+r->c*r->y2; r->y2=r->y1; r->y1=y; return y; }
static void vox_render(int id,int whisper){
  /* parse */
  int seq[48], str[48], n=0; const char*p=vox_text[id];
  while(*p && n<46){ while(*p==' ') p++; if(!*p) break; char tok[4]={0}; int k=0, st=0; while(*p && *p!=' '){ if(*p=='1') st=1; else if(k<3) tok[k++]=*p; p++; }
    if(!strcmp(tok,"JH")){ seq[n]=-1; for(int j=0;j<NPHON;j++) if(!strcmp(phons[j].ph,"D")) seq[n]=j; str[n++]=0; strcpy(tok,"ZH"); }
    int f=-1; for(int j=0;j<NPHON;j++) if(!strcmp(phons[j].ph,tok)) f=j; if(f>=0){ seq[n]=f; str[n++]=st; } }
  float stretch=whisper?1.1f:1.18f; /* shouted MC lines are drawn out a bit */
  float total=0.08f; for(int i=0;i<n;i++) total+=phons[seq[i]].dur*(str[i]?1.5f:1)*stretch; total+=0.18f;
  int len=(int)(total*SR); float*o=calloc(len,sizeof(float)); vox[id][whisper].d=o; vox[id][whisper].n=len;
  Reso r1,r2,r3,r4,r5; memset(&r1,0,sizeof r1); r2=r3=r4=r5=r1; SVF fsv={0,0}; reso_set(&r4,3300,250); reso_set(&r5,3750,300);
  float F1=500,F2=1500,F3=2500, AV=0, AF=0, AH=0, FF=4000, FB=2000, f0=0, ph=0, gprev=0, lp=0;
  float base=whisper?120:140; /* shouting pitch */
  int pos=(int)(0.05f*SR), seg=0; float segt=0, segd=0; u32 sd=0x1234567u+id*977u;
  const float kf=1-expf(-1.0f/(SR*0.014f)), ka=1-expf(-1.0f/(SR*0.006f)), kp=1-expf(-1.0f/(SR*0.05f));
  float tF1=500,tF2=1500,tF3=2500,tAV=0,tAF=0,tAH=0,tf0=base; int kind=PK_PAUSE, cur=-1;
  for(int i=0;i<len;i++){
    if(i>=pos){ if(seg<n){ cur=seq[seg]; const Phon*q=&phons[cur]; kind=q->kind; segd=q->dur*(str[seg]?1.5f:1)*stretch; segt=0; pos=i+(int)(segd*SR);
        /* next voiced sound, for consonant colouring */
        int nx=-1; for(int j=seg+1;j<n;j++){ int kk=phons[seq[j]].kind; if(kk==PK_V||kk==PK_DIPH||kk==PK_SEMI){ nx=seq[j]; break; } }
        float nf1=nx>=0?phons[nx].f1:500, nf2=nx>=0?phons[nx].f2:1500, nf3=nx>=0?phons[nx].f3:2500;
        tF1=q->f1; tF2=q->f2; tF3=q->f3; tAV=q->av; tAF=q->af; tAH=0; FF=q->ff; FB=q->fbw;
        if(kind==PK_H){ tF1=nf1; tF2=nf2; tF3=nf3; tAH=0.8f; }
        if(kind==PK_STOP||kind==PK_FRIC){ tF2=0.5f*(q->f2+nf2); tF3=0.5f*(q->f3+nf3); }
        if(kind==PK_PAUSE){ tAV=0; }
        float pitch=base*(1+(str[seg]?0.22f:0)-0.18f*(float)i/len); /* stressed syllables jump up, the line falls */
        if(kind==PK_V||kind==PK_DIPH) tf0=pitch;
        seg++; }
      else { kind=PK_PAUSE; tAV=0; tAF=0; tAH=0; pos=len; } }
    segt+=1.0f/SR; float u=segd>0?segt/segd:1;
    /* stops: closure (voice bar for B D G), burst, then aspiration for P T K */
    float av=tAV, af=tAF, ah=tAH;
    if(kind==PK_STOP){ const Phon*q=&phons[cur]; int voiced=q->av>0; float cl=voiced?0.55f:0.45f;
      if(u<cl){ av=voiced?0.25f:0; af=0; ah=0; } else if(u<cl+0.1f){ av=voiced?0.4f:0; af=q->af*1.2f; ah=0; } else { av=voiced?0.7f:0; af=q->af*0.15f; ah=voiced?0:0.5f*(1-u); } }
    if(kind==PK_DIPH && u>0.35f){ const Phon*q=&phons[cur]; tF1=q->f1b; tF2=q->f2b; tF3=q->f3b; }
    if(kind==PK_V||kind==PK_DIPH){ float tail=seg>=n&&u>0.6f?(1-u)/0.4f:1; av*=tail; } /* last vowel fades */
    F1+=(tF1-F1)*kf; F2+=(tF2-F2)*kf; F3+=(tF3-F3)*kf; AV+=(av-AV)*ka; AF+=(af-AF)*ka; AH+=(ah-AH)*ka; f0+=(tf0-f0)*kp;
    if((i&7)==0){ reso_set(&r1,F1,80); reso_set(&r2,F2,100); reso_set(&r3,F3,160); }
    /* glottal source: Rosenberg pulse, differentiated (lip radiation), with jitter */
    sd^=sd<<13; sd^=sd>>17; sd^=sd<<5; float nz=(float)((int)sd)*(1.0f/2147483648.0f);
    ph+=f0*(1+nz*0.01f)/SR; if(ph>=1) ph-=1;
    float g= ph<0.4f? 0.5f*(1-cosf(PI*ph/0.4f)) : (ph<0.56f? cosf(PI*(ph-0.4f)/0.32f) : 0);
    float src=(g-gprev)*12; gprev=g;
    float voice = whisper? 0 : src*AV;
    float asp = nz*(AH*0.6f + (whisper? AV*0.5f : 0.03f*AV*g)); /* aspiration; a shout has some breath in the voice */
    float x=reso(&r5,reso(&r4,reso(&r3,reso(&r2,reso(&r1,voice+asp*0.6f)))));
    float fr=svf(&fsv,nz,FF,fminf(1.4f,FB/FF),1)*AF*0.5f; (void)lp;
    o[i]=x+fr;
  }
  /* normalize, then a little grit so it cuts through the kick */
  float m=1e-6f; for(int i=0;i<len;i++) m=fmaxf(m,fabsf(o[i])); for(int i=0;i<len;i++) o[i]=o[i]/m*0.9f;
}
static void vox_init(void){ for(int i=0;i<NVOX;i++){ vox_render(i,0); vox_render(i,1); } }
static void sfx_init(void){
  mk_gun(S_PISTOL,.35f,5200,22,140,30,2.6f,8);
  mk_gun(S_UZI,.18f,6000,35,170,40,2.2f,14);
  mk_gun(S_SHOTGUN,.75f,3600,10,90,12,3.6f,4);
  mk_gun(S_SAWED,.9f,3000,7,70,8,4.8f,3);
  mk_gun(S_RIFLE,.42f,5600,16,120,22,3.2f,6);
  mk_revolver(S_MAGNUM); mk_heavy(S_SNIPER);
  mk_gun(S_MINIGUN,.12f,6500,45,180,50,2.0f,20);
  mk_gun(S_ESHOT,.28f,2600,24,120,30,2.0f,10);
  mk_gun(S_GLAUNCH,.32f,900,16,75,14,2.0f,10);
  { float*d=sal(S_EXPLO,1.8f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_EXPLO].n;i++){ float t=(float)i/SR;
      float x=svf(&f,an(),150+2400*expf(-t*5),0.5f,0)*expf(-t*2.6f)*2.5f; ph+=TAU*(38+60*expf(-t*8))/SR; x+=sinf(ph)*expf(-t*3)*1.2f;
      if(an()>0.995f) x+=an()*expf(-t*3); if(t<0.01f) x+=an()*1.5f; d[i]=tanhf(x*3.2f); } snorm(S_EXPLO,1.0f); }
  { float*d=sal(S_SPLAT,.4f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_SPLAT].n;i++){ float t=(float)i/SR;
      float n=svf(&f,an(),900+1500*expf(-t*20),0.4f,0); ph+=TAU*(170*(1+n*0.8f)*expf(-t*4))/SR;
      d[i]=tanhf((n*2.2f+sinf(ph)*0.8f)*expf(-t*11)*1.8f); } snorm(S_SPLAT,0.9f); }
  { float*d=sal(S_SPLAT2,.55f); SVF f={0,0}; for(int i=0;i<smp[S_SPLAT2].n;i++){ float t=(float)i/SR;
      float burst=expf(-fmodf(t,0.09f)*30)*expf(-t*5); d[i]=tanhf(svf(&f,an(),700+900*burst,0.3f,0)*burst*3); } snorm(S_SPLAT2,0.9f); }
  { float*d=sal(S_GIB,.7f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_GIB].n;i++){ float t=(float)i/SR;
      float x=svf(&f,an(),600+2000*expf(-t*14),0.35f,0)*expf(-t*6)*2.5f; ph+=TAU*(90*expf(-t*3)+40)/SR; x+=sinf(ph)*expf(-t*7);
      if(an()>0.993f && t<0.35f) x+=an()*3; d[i]=tanhf(x*2.2f); } snorm(S_GIB,1.0f); }
  { float*d=sal(S_HIT,.14f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_HIT].n;i++){ float t=(float)i/SR;
      ph+=TAU*(60+90*expf(-t*40))/SR; d[i]=tanhf((sinf(ph)+svf(&f,an(),700,0.5f,0)*1.5f)*expf(-t*28)*2); } snorm(S_HIT,0.8f); }
  { float*d=sal(S_RICO,.45f); float ph=0; for(int i=0;i<smp[S_RICO].n;i++){ float t=(float)i/SR;
      ph+=TAU*(1700+1600*expf(-t*7))/SR; d[i]=(sinf(ph)*0.7f+an()*0.2f*expf(-t*40))*expf(-t*7); } snorm(S_RICO,0.5f); }
  { float*d=sal(S_PICKUP,.2f); float ph=0; for(int i=0;i<smp[S_PICKUP].n;i++){ float t=(float)i/SR; float f=t<0.07f?880:1320;
      ph+=f/SR; d[i]=(saw(ph)>0?0.5f:-0.5f)*expf(-t*12); } snorm(S_PICKUP,0.5f); }
  { float*d=sal(S_WPICKUP,.45f); float ph=0; SVF f={0,0}; for(int i=0;i<smp[S_WPICKUP].n;i++){ float t=(float)i/SR;
      float fr=t<0.1f?440:(t<0.2f?554:659); ph+=fr/SR; float x=saw(ph)*0.5f*expf(-fmodf(t,0.1f)*8);
      if(t<0.02f||(t>0.25f&&t<0.27f)) x+=svf(&f,an(),4000,0.3f,2)*1.5f; d[i]=x*expf(-t*3); } snorm(S_WPICKUP,0.6f); }
  mk_formant(S_HURT,.32f,150,95,0.02f,600,1000,0.25f,3);
  mk_formant(S_SCREAM,.75f,520,240,0.04f,800,1250,0.35f,3.5f);
  mk_formant(S_SCREAM2,.9f,760,380,0.06f,950,1500,0.5f,4);
  mk_formant(S_BARK,.2f,420,260,0.0f,700,1200,0.6f,4);
  mk_formant(S_SCREECH,.7f,900,1500,0.08f,1400,2600,0.8f,4);
  { float*d=sal(S_GROWL,.9f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_GROWL].n;i++){ float t=(float)i/SR;
      ph+=(65+10*sinf(t*13))/SR; float am=0.6f+0.4f*sinf(t*TAU*23); float x=svf(&f,saw(ph)*am+an()*0.4f,500,0.4f,0);
      d[i]=tanhf(x*3*fminf(1,t*10)*(1-t/0.9f)); } snorm(S_GROWL,0.85f); }
  { float*d=sal(S_ROAR,1.9f); SVF f={0,0}; float p1=0,p2=0,p3=0; for(int i=0;i<smp[S_ROAR].n;i++){ float t=(float)i/SR;
      float w=1+0.1f*sinf(t*9)+0.05f*an(); p1+=55*w/SR; p2+=58.5f*w/SR; p3+=82*w/SR;
      float x=saw(p1)+saw(p2)+saw(p3)*0.7f+an()*0.6f; x=svf(&f,x,400+600*sinf(t*2.5f)*sinf(t*2.5f),0.3f,0);
      d[i]=tanhf(x*2.5f*fminf(1,t*3)*fminf(1,(1.9f-t)*2)); } snorm(S_ROAR,1.0f); }
  { float*d=sal(S_DASH,.25f); SVF f={0,0}; for(int i=0;i<smp[S_DASH].n;i++){ float t=(float)i/SR;
      d[i]=svf(&f,an(),700+3000*t/0.25f,0.5f,1)*sinf(PI*t/0.25f); } snorm(S_DASH,0.5f); }
  { float*d=sal(S_KICK,.2f); float ph=0; for(int i=0;i<smp[S_KICK].n;i++){ float t=(float)i/SR;
      ph+=TAU*(50+120*expf(-t*35))/SR; d[i]=tanhf((sinf(ph)*expf(-t*18)+an()*expf(-t*120))*2); } snorm(S_KICK,0.8f); }
  { float*d=sal(S_RELOAD,.4f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_RELOAD].n;i++){ float t=(float)i/SR;
      float a=expf(-t*90), b=t>0.2f?expf(-(t-0.2f)*70):0; ph+=2300.f/SR;
      d[i]=svf(&f,an(),3500,0.4f,2)*(a+b)+sinf(TAU*ph)*(a+b)*0.3f; } snorm(S_RELOAD,0.55f); }
  { float*d=sal(S_EMPTY,.06f); SVF f={0,0}; for(int i=0;i<smp[S_EMPTY].n;i++){ float t=(float)i/SR; d[i]=svf(&f,an(),4500,0.4f,2)*expf(-t*120); } snorm(S_EMPTY,0.4f); }
  { float*d=sal(S_FIREBALL,.65f); SVF f={0,0}; for(int i=0;i<smp[S_FIREBALL].n;i++){ float t=(float)i/SR; float u=t/0.65f;
      float x=svf(&f,an(),300+1400*sinf(PI*u),0.4f,0)*sinf(PI*u)*2; if(an()>0.99f) x+=an(); d[i]=tanhf(x*2); } snorm(S_FIREBALL,0.6f); }
  { float*d=sal(S_LASER,.5f); float ph=0; for(int i=0;i<smp[S_LASER].n;i++){ float t=(float)i/SR;
      ph+=(400+900*expf(-t*6)+60*sinf(t*120))/SR; d[i]=((saw(ph)>0?0.6f:-0.6f)+an()*0.15f)*expf(-t*4); } snorm(S_LASER,0.5f); }
  { float*d=sal(S_PORTAL,1.3f); SVF f={0,0}; float p[3]={0,0,0}; for(int i=0;i<smp[S_PORTAL].n;i++){ float t=(float)i/SR; float u=t/1.3f;
      float x=0; float fr[3]={110,165,220}; for(int k=0;k<3;k++){ p[k]+=fr[k]*(1+u*2)/SR; x+=saw(p[k]); }
      d[i]=svf(&f,x,300+3000*u,0.3f,0)*sinf(PI*u); } snorm(S_PORTAL,0.6f); }
  { float*d=sal(S_ABILITY,1.0f); SVF f={0,0}; float ph=0,p2=0; for(int i=0;i<smp[S_ABILITY].n;i++){ float t=(float)i/SR;
      ph+=TAU*(40+200*expf(-t*10))/SR; p2+=(220+440*t)/SR; d[i]=tanhf(sinf(ph)*expf(-t*4)*1.5f+svf(&f,an(),2000*expf(-t*3)+200,0.4f,1)*expf(-t*3)+saw(p2)*0.3f*expf(-t*3)); } snorm(S_ABILITY,0.9f); }
  { float*d=sal(S_MENU,.06f); float ph=0; for(int i=0;i<smp[S_MENU].n;i++){ float t=(float)i/SR; ph+=660.f/SR; d[i]=(saw(ph)>0?0.4f:-0.4f)*expf(-t*50); } snorm(S_MENU,0.35f); }
  { float*d=sal(S_SELECT,.35f); float a=0,b=0,c=0; for(int i=0;i<smp[S_SELECT].n;i++){ float t=(float)i/SR; a+=220.f/SR; b+=330.f/SR; c+=440.f/SR;
      d[i]=(saw(a)+saw(b)+saw(c)*(t>0.08f))*0.3f*expf(-t*7); } snorm(S_SELECT,0.5f); }
  { float*d=sal(S_HEART,.5f); float ph=0; for(int i=0;i<smp[S_HEART].n;i++){ float t=(float)i/SR; float e=expf(-t*25)+(t>0.2f?expf(-(t-0.2f)*25)*0.8f:0);
      ph+=TAU*52/SR; d[i]=sinf(ph)*e; } snorm(S_HEART,0.7f); }
  { float*d=sal(S_SHELL,.18f); for(int i=0;i<smp[S_SHELL].n;i++){ float t=(float)i/SR; float e=expf(-t*60)+(t>0.08f?expf(-(t-0.08f)*80)*0.5f:0);
      d[i]=(sinf(TAU*3200*t)+0.6f*sinf(TAU*4710*t)+0.4f*sinf(TAU*6100*t))*e; } snorm(S_SHELL,0.25f); }
  { float*d=sal(S_THROW,.2f); SVF f={0,0}; for(int i=0;i<smp[S_THROW].n;i++){ float t=(float)i/SR; d[i]=svf(&f,an(),1500,0.6f,1)*sinf(PI*t/0.2f); } snorm(S_THROW,0.4f); }
  { float*d=sal(S_SAW,.22f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_SAW].n;i++){ float t=(float)i/SR;
      ph+=(92+8*sinf(t*60))/SR; float am=0.7f+0.3f*sinf(t*TAU*31); d[i]=tanhf((saw(ph)*am+svf(&f,an(),2500,0.4f,1)*0.8f)*3); } snorm(S_SAW,0.6f); }
  { float*d=sal(S_FLAME,.32f); SVF f={0,0}; for(int i=0;i<smp[S_FLAME].n;i++){ float t=(float)i/SR;
      float x=svf(&f,an(),900,0.5f,1)*1.5f; if(an()>0.985f) x+=an(); d[i]=x*sinf(PI*t/0.32f); } snorm(S_FLAME,0.5f); }
  { float*d=sal(S_ROCKET,.9f); SVF f={0,0}; float ph=0; for(int i=0;i<smp[S_ROCKET].n;i++){ float t=(float)i/SR;
      ph+=TAU*(80+40*t)/SR; d[i]=tanhf((svf(&f,an(),400+1500*t,0.4f,0)*2+sinf(ph)*0.5f)*expf(-t*2)*2+(t<0.01f?an():0)); } snorm(S_ROCKET,0.8f); }
  { float*d=sal(S_RAIL,.8f); SVF f={0,0}; float ph=0,p2=0; for(int i=0;i<smp[S_RAIL].n;i++){ float t=(float)i/SR;
      ph+=(100+2400*expf(-t*9))/SR; p2+=TAU*1200/SR; d[i]=tanhf(((saw(ph)>0?0.7f:-0.7f)+svf(&f,an(),3000,0.2f,1)*expf(-t*3)+sinf(p2)*0.3f*expf(-t*5))*expf(-t*3.5f)*2); } snorm(S_RAIL,0.85f); }
  { float*d=sal(S_SOUL,.7f); float a=0,b=0; for(int i=0;i<smp[S_SOUL].n;i++){ float t=(float)i/SR; float v=1+0.03f*sinf(t*40);
      a+=300*v/SR; b+=452*v/SR; d[i]=(sinf(TAU*a)+sinf(TAU*b)*0.7f+an()*0.25f)*sinf(PI*t/0.7f); } snorm(S_SOUL,0.55f); }
  vox_init();
}

/* ---------- voices / queue ---------- */
typedef struct { int id; float pos, rate, vl, vr; int on; } Voice;
#define NVOICE 40
static Voice voices[NVOICE];
typedef struct { int id; float vol, pan, rate; } SndEvt;
static SndEvt evq[256]; static unsigned evw=0, evr=0;
static volatile int audio_run=0, audio_ok=0;
static float music_vol=0.62f, sfx_vol=0.85f;
static volatile int req_mode=MUS_SILENT, req_level=1, req_ver=0; static int cur_ver=-1;

static void snd(int id,float vol,float pan,float pitch){
  if(!audio_ok||id<0||id>=S_COUNT||vol<0.01f) return;
  unsigned w=__atomic_load_n(&evw,__ATOMIC_RELAXED), r=__atomic_load_n(&evr,__ATOMIC_ACQUIRE);
  if(w-r>=255) return;
  SndEvt e={id,vol,clampf(pan,-1,1),pitch}; evq[w&255]=e; __atomic_store_n(&evw,w+1,__ATOMIC_RELEASE);
}
static void music_set(int mode,int level){
  if(mode==req_mode && level==req_level) return;
  req_mode=mode; req_level=level; __atomic_add_fetch(&req_ver,1,__ATOMIC_RELEASE);
}

/* ---------- hardcore sequencer: 8 styles, 6 riff algorithms, evolving movements ---------- */
enum { STY_GABBER, STY_INDUSTRIAL, STY_FRENCH, STY_TERROR, STY_ACID, STY_DOOM, STY_BREAK, STY_UPTEMPO, STY_NOISE, NSTY };
enum { SEC_INTRO, SEC_MAIN, SEC_BREAK, SEC_DROP, SEC_STOMP, SEC_HALF, SEC_BUILD, SEC_ARP };
enum { LW_HOOVER, LW_SQUARE, LW_FM, LW_ACID, LW_SCREECH, LW_REESE };
#define REST (-100)
static const u8 kick_vars[10][16]={
  {1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0}, {1,0,0,0,1,0,0,0,1,0,0,0,1,0,1,1}, {1,0,0,0,1,0,0,0,1,0,0,1,1,0,1,0},
  {1,0,0,1,0,0,1,0,1,0,0,1,0,0,1,0}, {1,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0}, {1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,1},
  {1,0,0,0,1,0,0,1,0,0,1,0,1,0,0,0}, {1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,1}, {1,0,0,1,0,0,1,0,0,0,1,0,1,0,0,0},
  {1,0,1,0,1,0,0,0,1,0,1,0,1,0,0,0} };
static const u8 brk_vars[6][16]={ /* 1 kick, 2 snare */
  {1,0,0,0,2,0,0,1,0,1,1,0,2,0,0,0}, {1,0,1,0,2,0,0,1,0,0,1,0,2,0,1,0}, {1,0,0,1,2,0,1,0,0,1,0,0,2,0,2,0},
  {1,0,0,0,2,0,1,0,1,0,0,0,2,0,0,2}, {1,1,0,0,2,0,0,0,1,0,1,0,2,2,0,2}, {1,0,0,0,2,0,0,0,1,0,0,1,0,0,2,0} };
static const int progs[8][4]={{0,5,3,4},{0,3,4,0},{0,6,5,4},{0,0,5,6},{0,4,5,3},{0,1,0,6},{0,2,5,4},{0,5,1,4}};
typedef struct { float bmin,bmax, fend,fdec,hold,len,drive,click,kvol; int waves[3]; float dens, swing; int rumble, reese, breaks, offbass, vox; int kv[5]; } StyleDef;
static const StyleDef sty[NSTY]={
 /*GABBER */ {165,190, 46,32,0.18f,0.42f,9, 0.6f,0.38f,{LW_HOOVER,LW_SCREECH,LW_SQUARE},0.6f, 0,    0,0,0,0,1,{0,1,2,7,9}},
 /*INDUS  */ {140,160, 40,22,0.25f,0.60f,4, 0.6f,0.42f,{LW_FM,LW_ACID,LW_SQUARE},       0.4f, 0.08f,1,0,0,0,0,{0,4,6,8,0}},
 /*FRENCH */ {190,202, 54,38,0.12f,0.32f,16,0.9f,0.44f,{LW_SCREECH,LW_SQUARE,LW_HOOVER},0.6f, 0,    0,0,0,1,1,{0,2,3,1,7}},
 /*TERROR */ {210,250, 60,50,0.08f,0.22f,22,1.0f,0.38f,{LW_HOOVER,LW_SCREECH,LW_FM},    0.7f, 0,    0,0,0,0,0,{5,3,1,2,9}},
 /*ACID   */ {165,180, 48,30,0.12f,0.38f,3.5f,0.6f,0.44f,{LW_ACID,LW_ACID,LW_FM},       0.75f,0.10f,0,0,0,0,0,{0,1,6,7,0}},
 /*DOOM   */ {120,150, 38,18,0.30f,0.75f,5, 0.4f,0.46f,{LW_FM,LW_HOOVER,LW_REESE},      0.35f,0.05f,1,1,0,0,1,{4,0,6,8,4}},
 /*BREAK  */ {165,190, 50,34,0.10f,0.30f,3, 0.7f,0.42f,{LW_ACID,LW_SQUARE,LW_SCREECH},  0.55f,0.12f,0,1,1,0,0,{0,0,0,0,0}},
 /*UPTEMPO*/ {198,212, 44,30,0.20f,0.50f,14,0.7f,0.36f,{LW_SCREECH,LW_HOOVER,LW_SQUARE},0.6f, 0,    0,0,0,1,1,{0,1,2,7,0}},
 /*NOISE  */ {118,132, 38,20,0.25f,0.65f,6, 0.5f,0.44f,{LW_FM,LW_ACID,LW_REESE},       0.3f, 0,    1,1,0,0,0,{0,4,6,8,0}},
};
typedef struct {
  int mode, level, style; float bpm, hell; int spstep; long cnt, nextt; int step, bar;
  int riff[4][16], acc[4][16], sld[4][16]; int bassp[16]; u8 hatx[16], perc[16], snr[16];
  int scale[7], root, prog; int chord[4];
  int sec, sec_bars, sec_start, kvar, hvar, rvar, transp, mov_start, mov_len, bvar, fill_kind;
  int lwave; float ldet, lcut, ldrive, swing, echo_mix, lfilt_mod; int use_snare; float rlen;
  float *ks; int kn; float kpos; int kplay; float ktime; float kvol;
  float lf, ltf, lt, lacc, lrel; int lgate, lsl; float lph[6]; SVF lflt;
  float bf, btm, bph; SVF bflt;
  float rph[2], rfreq, ramp, rtarget; SVF rflt;
  float af, at, aph; int astep, aon; SVF aflt;
  float pph[9], pf[9]; SVF pfl; float pamp;
  float ht, oht, ct, rt, pt, snt, cyt, tomt, tomf, voxt, voxf; SVF cf, rf, df, pcf, snf, cyf, vf1, vf2; float hlp, cylp; float dph, tph, vph; float stab_t, stabf[3], sph[3];
  float pph1, pph2, pfreq; int vowel;
  float *dl; int dln, dpos; SVF dlf;
  float *eb; int ebn, epos;
  /* MC vocal: a phrase from vox[], played at a rate, optionally chopped into a stutter of the first chop samples */
  int mc_on, mc_id, mc_wh, mc_next, mc_armed; float *mb; int mbn, mbpos; float mc_pos, mc_rate, mc_chop, mc_gain, mc_drive, mc_radio, mc_echo; SVF mc_hp, mc_lp;
} Song;
static Song song;
#ifdef MUSIC_DEBUG
static unsigned dbg_hash;
#endif
static int style_hist[3]={-1,-1,-1};
static float mtof(float m){ return 440.f*powf(2.f,(m-69.f)/12.f); }
static float ur(void){ return (an()+1)*0.5f; }
static int ri(int n){ int v=(int)(ur()*n); return v>=n?n-1:(v<0?0:v); }
static int deg2(Song*s,int d){ int o=0; while(d<0){ d+=7; o-=12; } while(d>=7){ d-=7; o+=12; } return s->scale[d]+o; }
static int rand_deg(void){ float q=ur(); return q<0.33f?0:(q<0.52f?4:(q<0.66f?2:(q<0.78f?5:(q<0.9f?1:(q<0.97f?6:3))))); }

/* six ways of writing a 16-step lead line */
static void gen_riff(Song*s,int v,int algo,float dens){
  int*r=s->riff[v],*a=s->acc[v],*sl=s->sld[v];
  for(int i=0;i<16;i++){ r[i]=REST; a[i]=0; sl[i]=0; }
  switch(algo){
    case 0: /* random walk */
      for(int i=0;i<16;i++){ if(!(i==0||ur()<dens)) continue; if(i>0&&r[i-1]!=REST&&ur()>0.75f) continue;
        int oct=ur()<0.18f?12:(ur()<0.08f?-12:0); if(i%8==0) oct=0; r[i]=deg2(s,rand_deg())+oct; a[i]=ur()<0.4f||(i%4==0); sl[i]=ur()<0.22f; } break;
    case 1: { /* motif + transforms */
      int len=2+ri(3), m[4]; for(int k=0;k<len;k++) m[k]=(k==0||ur()<0.75f)?rand_deg():-99;
      for(int b=0;b<4;b++){ int t=b==0?0:ri(4);
        for(int k=0;k<len&&b*4+k<16;k++){ if(m[k]==-99) continue; int d=m[k]; if(t==1) d+=2; if(t==2) d=-d; int n=deg2(s,d)+(t==3?12:0); r[b*4+k]=n; a[b*4+k]=k==0; } }
      if(ur()<0.5f){ r[12]=deg2(s,0); r[13]=REST; } break; }
    case 2: { /* chord arpeggio */
      static const int ch[4]={0,2,4,7}; int dir=ri(3), rate=dens>0.6f?1:2, idx=0;
      for(int i=0;i<16;i+=rate){ int k; if(dir==0) k=idx%4; else if(dir==1) k=3-idx%4; else { int p=idx%6; k=p<4?p:6-p; } r[i]=deg2(s,ch[k])+((idx/4)%2&&ur()<0.4f?12:0); a[i]=(i%4==0); idx++; } break; }
    case 3: { /* rhythmic stabs */
      static const u8 masks[4][16]={{1,0,0,1,0,0,1,0,0,0,1,0,1,0,0,0},{1,0,1,0,0,1,0,1,0,0,1,0,0,1,0,0},{1,1,0,1,1,0,1,0,1,1,0,1,1,0,1,0},{1,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0}};
      int mk=ri(4), base=deg2(s,ur()<0.7f?0:4);
      for(int i=0;i<16;i++) if(masks[mk][i]){ r[i]=base+((i/2)%3==1?12:0)+((i==14&&ur()<0.5f)?s->scale[4]:0); a[i]=1; } break; }
    case 4: { /* chromatic horror descent */
      int n=12+ri(5); for(int i=0;i<16;i+=2){ r[i]=n; a[i]=(i%8==0); if(ur()<0.25f) r[i+1]=n+12; n-=1+(ur()<0.2f); } break; }
    case 5: /* call and response */
      for(int i=0;i<8;i++){ if(!(i==0||ur()<dens)) continue; r[i]=deg2(s,rand_deg())+(ur()<0.15f?12:0); a[i]=(i%4==0); sl[i]=ur()<0.2f; }
      for(int i=0;i<5;i++){ r[8+i]=r[i]; a[8+i]=a[i]; }
      r[13]=REST; r[14]=deg2(s,ur()<0.5f?0:4); r[15]=ur()<0.4f?deg2(s,0)+12:REST; a[14]=1; break;
  }
  if(r[0]==REST){ r[0]=deg2(s,0); a[0]=1; }
}
static void mutate_riff(Song*s,int v,int n){
  for(int k=0;k<n;k++){ int i=1+ri(15); if(ur()<0.3f) s->riff[v][i]=REST; else { s->riff[v][i]=deg2(s,rand_deg())+(ur()<0.2f?12:0); s->acc[v][i]=ur()<0.5f; s->sld[v][i]=ur()<0.25f; } }
}
static void gen_hats(Song*s){ for(int i=0;i<16;i++){ s->hatx[i]=ur()<0.18f+s->hell*0.2f; s->perc[i]=ur()<0.28f; s->snr[i]=ur()<0.14f; } s->perc[0]=0; }
static void gen_bass(Song*s){
  for(int i=0;i<16;i++) s->bassp[i]=-1;
  if(sty[s->style].offbass){ for(int i=2;i<16;i+=4){ s->bassp[i]=0; if(ur()<0.4f) s->bassp[i+1]=ur()<0.3f?12:0; } }
  else for(int i=0;i<16;i++) if(i%4==2 && ur()<0.5f) s->bassp[i]=ur()<0.2f?7:0;
}
static void set_prog(Song*s){ s->prog=ri(8); if(s->hell>0.6f&&ur()<0.4f) s->prog=5; for(int i=0;i<4;i++) s->chord[i]=s->scale[progs[s->prog][i]]; }
static void roll_timbre(Song*s){
  const StyleDef*d=&sty[s->style];
  s->lwave=d->waves[ri(3)]; s->ldet=frange(0.6f,1.6f); s->lcut=frange(0.7f,1.4f); s->ldrive=frange(0.8f,1.5f);
  s->echo_mix=ur()<0.5f?frange(0.15f,0.35f):0; s->swing=d->swing*ur(); s->use_snare=ur()<0.35f;
}
static int pick_style(int mode,float h){
  static const float early[NSTY]={1,0.8f,0.3f,0.1f,1,0.5f,0.8f,0.3f}, mid[NSTY]={1,0.7f,1,0.5f,0.7f,0.7f,0.8f,0.8f}, late[NSTY]={0.8f,0.5f,1,1,0.4f,0.9f,0.6f,1},
    boss[NSTY]={1,0.1f,0.8f,1.2f,0.1f,0.1f,0.6f,1}, title[NSTY]={0,1,0,0,0,1,0,0};
  const float*b = mode==MUS_BOSS?boss:(mode==MUS_TITLE?title:(h<0.35f?early:(h<0.7f?mid:late)));
  float w[NSTY], tot=0; for(int i=0;i<NSTY;i++){ w[i]=b[i]; for(int k=0;k<3;k++) if(style_hist[k]==i && mode!=MUS_TITLE) w[i]*=0.05f; tot+=w[i]; }
  float r=ur()*tot; for(int i=0;i<NSTY;i++){ r-=w[i]; if(r<=0&&w[i]>0) return i; }
  return STY_GABBER;
}
static void build_kick(Song*s){
  const StyleDef*d=&sty[s->style]; free(s->ks);
  float len=d->len*frange(0.85f,1.15f), drive=d->drive*frange(0.8f,1.25f), fend=d->fend*frange(0.9f,1.1f), fdec=d->fdec*frange(0.8f,1.2f), hold=d->hold*frange(0.8f,1.2f), click=d->click;
  if(s->mode==MUS_BOSS) drive*=1.25f;
  s->kn=(int)(SR*len); s->ks=calloc(s->kn,sizeof(float)); float ph=0, lp=0;
  for(int i=0;i<s->kn;i++){ float t=(float)i/SR; float f=fend+280*expf(-t*fdec)+55*expf(-t*7); ph+=TAU*f/SR;
    float amp=t<hold?1.0f:expf(-(t-hold)*14); float x=sinf(ph)*amp+an()*expf(-t*400)*click;
    float y=tanhf(x*drive); lp+=0.55f*(y-lp); s->ks[i]=lp*0.92f*fminf(1,(len-t)*40); }
  s->kvol=d->kvol;
}
static void new_movement(Song*s){
  /* every 24-40 bars: new motifs, possible key change, new sound */
  s->mov_start=s->bar; s->mov_len=24+ri(17);
  gen_riff(s,0,ri(6),sty[s->style].dens); gen_riff(s,3,ri(6),fminf(0.9f,sty[s->style].dens+0.2f));
  memcpy(s->riff[1],s->riff[0],sizeof s->riff[0]); memcpy(s->acc[1],s->acc[0],sizeof s->acc[0]); memcpy(s->sld[1],s->sld[0],sizeof s->sld[0]); mutate_riff(s,1,4);
  gen_riff(s,2,ri(6),sty[s->style].dens);
  if(ur()<0.45f){ static const int mod[5]={5,-2,3,-5,2}; int nr=s->root+mod[ri(5)]; if(nr<40) nr+=12; if(nr>52) nr-=12; s->root=nr; }
  if(ur()<0.5f) set_prog(s);
  if(ur()<0.4f){ s->lwave=sty[s->style].waves[ri(3)]; s->ldet=frange(0.6f,1.6f); s->lcut=frange(0.7f,1.4f); }
  if(ur()<0.35f) s->echo_mix=ur()<0.5f?frange(0.15f,0.35f):0;
  if(ur()<0.3f) build_kick(s);
  gen_hats(s); gen_bass(s); s->use_snare=ur()<0.35f;
}
static void elec_build(int mode,int level,int forced){
  Song*s=&song; float *old=s->ks, *odl=s->dl, *oeb=s->eb, *omb=s->mb;
  memset(s,0,sizeof *s); free(old); free(odl); free(oeb); free(omb);
  int lv=(level-1)%9+1;
  s->mode=mode; s->level=level; s->hell=clampf((lv-1)/8.0f,0,1);
  ans^=(u32)(level*7919+mode*104729+(int)time(NULL)); for(int i=0;i<7;i++) an();
  int st=forced>=0?forced:pick_style(mode,s->hell);
  if(mode==MUS_LEVEL||mode==MUS_BOSS){ style_hist[2]=style_hist[1]; style_hist[1]=style_hist[0]; style_hist[0]=st; }
  s->style=st; const StyleDef*d=&sty[st];
  s->bpm=frange(d->bmin,d->bmax); if(st==STY_GABBER||st==STY_TERROR) s->bpm+=lv*1.5f;
  if(mode==MUS_BOSS) s->bpm+=8; if(mode==MUS_DEAD) s->bpm=80; if(mode==MUS_CALM) s->bpm=frange(100,120);
  s->spstep=(int)(SR*60.0f/s->bpm/4.0f);
  static const int sc_min[7]={0,2,3,5,7,8,10}, sc_hm[7]={0,2,3,5,7,8,11}, sc_phr[7]={0,1,4,5,7,8,10}, sc_loc[7]={0,1,3,5,6,8,10}, sc_dor[7]={0,2,3,5,7,9,10}, sc_phr2[7]={0,1,3,5,7,8,10};
  const int* pool[6]={sc_min,sc_hm,sc_phr,sc_loc,sc_dor,sc_phr2}; int sci;
  if(s->hell<0.3f) sci=ur()<0.5f?0:(ur()<0.5f?4:5); else if(s->hell<0.6f) sci=ur()<0.5f?1:(ur()<0.5f?5:0); else sci=ur()<0.4f?2:(ur()<0.5f?3:5);
  if(mode==MUS_BOSS) sci=ur()<0.5f?2:1;
  memcpy(s->scale,pool[sci],sizeof s->scale);
  s->root=42+ri(8);
  roll_timbre(s); set_prog(s); build_kick(s);
  s->dln=s->spstep*2; if(s->dln>24000) s->dln=24000; s->dl=calloc(s->dln,sizeof(float));
  s->ebn=s->spstep*3; if(s->ebn>40000) s->ebn=40000; s->eb=calloc(s->ebn,sizeof(float));
  s->mbn=s->spstep*3; if(s->mbn>40000) s->mbn=40000; s->mb=calloc(s->mbn,sizeof(float)); /* vocal echo, a dotted eighth */
  new_movement(s); s->mov_start=0;
  s->ht=s->oht=s->ct=s->rt=s->pt=s->snt=s->cyt=s->tomt=s->voxt=s->stab_t=9; s->lrel=9; s->ktime=9; s->btm=9; s->at=9; s->rlen=1;
  s->sec=SEC_INTRO; s->sec_bars=(mode==MUS_LEVEL||mode==MUS_BOSS)?(ur()<0.5f?4:8):8; s->kvar=d->kv[0]; s->lfilt_mod=1; s->mc_next=-1; s->mc_id=-1;
  if(mode==MUS_BOSS){ s->sec=SEC_MAIN; s->sec_bars=4; }
}
static void next_section(Song*s){
  int from=s->sec, to=SEC_MAIN; float r=ur();
  switch(from){
    case SEC_INTRO: to=r<0.5f?SEC_MAIN:(r<0.75f?SEC_STOMP:SEC_ARP); break;
    case SEC_MAIN:  to=r<0.2f?SEC_BREAK:(r<0.35f?SEC_STOMP:(r<0.55f?SEC_DROP:(r<0.65f?SEC_HALF:(r<0.78f?SEC_ARP:(r<0.9f?SEC_BUILD:SEC_MAIN))))); break;
    case SEC_BREAK: to=r<0.6f?SEC_BUILD:SEC_DROP; break;
    case SEC_BUILD: to=SEC_DROP; break;
    case SEC_DROP:  to=r<0.3f?SEC_MAIN:(r<0.5f?SEC_STOMP:(r<0.7f?SEC_BREAK:(r<0.85f?SEC_HALF:SEC_ARP))); break;
    case SEC_STOMP: to=r<0.4f?SEC_MAIN:(r<0.7f?SEC_DROP:SEC_BUILD); break;
    case SEC_HALF:  to=r<0.5f?SEC_DROP:(r<0.8f?SEC_MAIN:SEC_BUILD); break;
    case SEC_ARP:   to=r<0.4f?SEC_MAIN:(r<0.7f?SEC_BUILD:SEC_DROP); break; }
  if(s->style==STY_TERROR && to==SEC_HALF && ur()<0.5f) to=SEC_DROP;
  if(s->bar-s->mov_start>=s->mov_len){ new_movement(s); if(to==SEC_MAIN&&ur()<0.5f) to=SEC_BREAK; }
  s->sec=to; s->sec_start=s->bar;
  s->sec_bars=(to==SEC_BREAK||to==SEC_HALF||to==SEC_BUILD)?(ur()<0.7f?4:2):(to==SEC_ARP?4:(ur()<0.55f?8:4));
  const StyleDef*d=&sty[s->style];
  s->kvar=d->kv[ri(5)]; if(to==SEC_STOMP) s->kvar=s->style==STY_TERROR?5:(ur()<0.5f?2:3);
  s->bvar=ri(6); s->hvar=ri(3); s->rvar= to==SEC_DROP?(ur()<0.6f?3:2):(ur()<0.5f?0:1);
  static const int tr[7]={0,0,0,5,7,-2,3}; s->transp=(to==SEC_DROP||to==SEC_MAIN)&&ur()<0.3f?tr[ri(7)]:0;
  mutate_riff(s,1+ri(3),2+ri(3)); if(ur()<0.25f) gen_hats(s); if(ur()<0.2f) gen_bass(s);
  if(to==SEC_MAIN||to==SEC_DROP||to==SEC_STOMP||to==SEC_ARP) s->cyt=0;
  if(to==SEC_BUILD){ s->rt=0; s->rlen=s->sec_bars*16.0f*s->spstep/SR; }
}
/* MC vocals: shouted lines for the hard styles, slow pitched-down whispers for industrial, doom and noise */
static int mc_pick(Song*s){
  static const u8 hard[]={VX_HARDCORE,VX_HARDCORE,VX_GUTTERHELL,VX_KILL,VX_DIE,VX_BLOOD,VX_NOMERCY,VX_COMEON,VX_YEAH,VX_TERROR,VX_BURN,VX_MF,VX_LOUDER,VX_JUMP,VX_KILLALL,VX_WELCOME};
  static const u8 dark[]={VX_GUTTERHELL,VX_WELCOME,VX_DIE,VX_BLOOD,VX_DEATH,VX_KILL,VX_BURN,VX_NOMERCY,VX_KILLALL};
  static const u8 boss[]={VX_NOMERCY,VX_DIE,VX_KILLALL,VX_DEATH,VX_KILL,VX_BLOOD,VX_TERROR,VX_MF};
  int v; if(s->mode==MUS_BOSS) v=boss[ri(sizeof boss)]; else if(s->mode==MUS_TITLE) v=ur()<0.5f?VX_GUTTERHELL:VX_WELCOME;
  else if(s->mc_wh) v=dark[ri(sizeof dark)]; else v=hard[ri(sizeof hard)];
  if(v==s->mc_id && ur()<0.7f) v=(v+1+ri(NVOX-1))%NVOX; return v;
}
static int mc_dark(Song*s){ return s->style==STY_INDUSTRIAL||s->style==STY_DOOM||s->style==STY_NOISE; }
#ifdef MUSIC_DEBUG
static int dbg_mc; static double dbg_mce, dbg_alle;
#endif
static void mc_fire(Song*s,int id,float chop){
#ifdef MUSIC_DEBUG
  dbg_mc++;
#endif
  int dk=mc_dark(s);
  s->mc_on=1; s->mc_id=id; s->mc_pos=0; s->mc_chop=chop;
  s->mc_wh= dk && ur()<0.7f; /* dark styles mostly whisper; the rest is a demon voice, pitched way down */
  if(dk) s->mc_rate=frange(0.62f,0.78f);
  else if(s->style==STY_TERROR||s->style==STY_UPTEMPO) s->mc_rate=frange(0.95f,1.12f);
  else s->mc_rate=frange(0.82f,1.0f);
  if(s->mode==MUS_BOSS) s->mc_rate*=0.85f;
  s->mc_drive= dk?1.5f:(s->style==STY_TERROR||s->style==STY_FRENCH?5.0f:3.0f);
  s->mc_radio= !dk && ur()<0.35f; s->mc_echo= dk?0.6f:(ur()<0.4f?0.35f:0.12f);
  s->mc_gain= dk?(s->mc_wh?1.6f:1.0f):0.55f;
}
static void song_step(Song*s){
  int st=s->step;
  if(st==0 && (s->mode==MUS_LEVEL||s->mode==MUS_BOSS||s->mode==MUS_TITLE) && s->bar>0 && s->bar-s->sec_start>=s->sec_bars) next_section(s);
  const StyleDef*d=&sty[s->style];
  int bar_in=s->bar-s->sec_start, last_bar=(bar_in==s->sec_bars-1);
  if(st==0){ s->fill_kind=ri(6); if(d->breaks && ur()<0.35f) s->bvar=ri(6); }
  int kick=0, hat=0, ohat=0, clap=0, lead=0, bass=0, perc=0, snare=0, arp=0, tom=0, sec=s->sec;
  const u8*kp=kick_vars[s->kvar];
  int doomhalf = s->style==STY_DOOM;
  s->lfilt_mod=1;
  if(s->mode==MUS_DEAD){ }
  else if(s->mode==MUS_CALM){ hat=(st%4==2); perc=s->perc[st]&&(s->bar%2); arp=(st%2==0); }
  else switch(sec){
    case SEC_INTRO: kick=doomhalf?(st==0||st==8):(st%4==0); hat=(st%4==2); perc=s->perc[st]&&s->style==STY_INDUSTRIAL; lead=bar_in>=s->sec_bars/2; s->lfilt_mod=0.4f+0.6f*bar_in/s->sec_bars; break;
    case SEC_MAIN: kick=kp[st]; hat=s->hvar==0?(st%4==2):(s->hvar==1?(st%2==0):1); if(s->hatx[st]) hat=1; ohat=(st%4==2)&&s->hvar==2; clap=doomhalf?(st==8):(st==4||st==12); lead=1; bass=1; perc=s->perc[st]; break;
    case SEC_DROP: kick=kp[st]|(st%4==0&&!doomhalf); hat=1; ohat=(st%4==2); clap=doomhalf?(st==8):(st==4||st==12); snare=s->snr[st]; lead=1; bass=1; perc=s->perc[st]; break;
    case SEC_STOMP: kick=kp[st]; hat=(st%2==0); clap=(st==12); bass=1; perc=s->perc[st]; snare=s->snr[st]&&(s->style==STY_TERROR||s->style==STY_BREAK); lead=(d->offbass)&&(st%8==0); break;
    case SEC_HALF: kick=(st==0||st==10); clap=(st==8); hat=(st%2==0); lead=1; perc=s->perc[st]; break;
    case SEC_ARP: kick=doomhalf?(st==0||st==8):(st%4==0); hat=(st%4==2)||s->hatx[st]; arp=1; bass=1; clap=(st==12)&&(s->bar%2); break;
    case SEC_BUILD: { float u=(bar_in+st/16.0f)/s->sec_bars; int div=u<0.5f?4:(u<0.85f?2:1); kick=(st%div==0); snare=(st%(div>1?div:1)==0)&&u>0.25f; hat=(st%2==0); lead=(st%2==0); s->lfilt_mod=0.25f+0.75f*u; break; }
    case SEC_BREAK: kick=0; lead=(st%2==0)||s->style==STY_ACID; hat=last_bar&&(st%2==0); arp=s->style==STY_DOOM||(s->bar%2==1&&ur()<0.5f); break; }
  /* breakbeats replace the 4/4 kick in breakcore */
  if(d->breaks && (sec==SEC_MAIN||sec==SEC_DROP||sec==SEC_STOMP||sec==SEC_ARP)){ u8 c=brk_vars[s->bvar][st]; if(ur()<0.08f) c=brk_vars[ri(6)][(st+ri(4))%16]; kick=c&1; snare=(c&2)!=0; clap=0; hat=1; }
  if(s->use_snare && clap){ clap=0; snare=1; }
  if(last_bar && (sec==SEC_MAIN||sec==SEC_DROP||sec==SEC_STOMP||sec==SEC_ARP) && s->mode!=MUS_CALM && s->mode!=MUS_DEAD && st>=12){
    switch(s->fill_kind){
      case 0: kick=1; break;
      case 1: snare=1; kick=(st==12); break;
      case 2: kick=(st%2==0); snare=(st%2==1); break;
      case 3: tom=1; kick=(st==12); s->tomf=170-(st-12)*25.f; break;
      case 4: kick=0; hat=0; ohat=0; clap=0; snare=0; perc=0; break;
      default: if(st==12){ s->cyt=0; } snare=(st>=14); break; } }
  if(s->style==STY_TERROR && (sec==SEC_DROP||sec==SEC_STOMP) && ur()<0.12f) kick=1;
#ifdef MUSIC_DEBUG
  dbg_hash=dbg_hash*131+(unsigned)(kick|snare<<1|clap<<2|arp<<3|tom<<4)*7+(unsigned)(lead?s->riff[s->rvar][st]+200:0)*1009+(unsigned)s->root*31+(unsigned)s->lwave*17;
#endif
  if(kick){ s->kplay=1; s->kpos=0; s->ktime=0; }
  if(hat) s->ht=0; if(ohat) s->oht=0; if(clap) s->ct=0; if(snare) s->snt=0; if(tom) s->tomt=0;
  if(perc){ s->pt=0; s->pfreq=s->style==STY_INDUSTRIAL||s->style==STY_DOOM?(180+ri(4)*90.f):(400+ri(5)*140.f); }
  if(last_bar && sec==SEC_BREAK && st==0){ s->rt=0; s->rlen=16.0f*s->spstep/SR; }
  int ch=s->chord[s->bar%4];
  if(st==0){ int nts[3]={0,3,7}; if(s->hell>0.7f) nts[2]=6;
    for(int k=0;k<9;k++) s->pf[k]=mtof(s->root+12+ch+nts[k%3]+(sec==SEC_BREAK&&k>=6?12:0))*(1+((k/3)-1)*0.006f);
    if((s->hell>0.5f||s->style==STY_INDUSTRIAL||s->style==STY_DOOM) && (s->bar%8)==0 && s->mode!=MUS_CALM){ s->stab_t=0; for(int k=0;k<3;k++) s->stabf[k]=mtof(s->root+24+ch+k*6+(k==2)); }
    s->rtarget=(d->reese && s->mode!=MUS_CALM && s->mode!=MUS_DEAD && sec!=SEC_INTRO && sec!=SEC_BUILD)?1:0; s->rfreq=mtof(s->root-12+ch);
    if(d->vox && (sec==SEC_DROP||sec==SEC_MAIN||sec==SEC_STOMP) && bar_in%4==0 && ur()<0.6f){ s->voxt=0; s->vowel=ri(3); s->voxf=s->style==STY_DOOM?mtof(s->root):frange(130,190); } }
  /* MC vocal cues */
  if(s->mode==MUS_LEVEL||s->mode==MUS_BOSS||s->mode==MUS_TITLE){
    int playing=s->mc_on && s->mc_chop<=0;
    if(sec==SEC_BUILD && last_bar && st>=4){ /* build-up: stutter the first syllable faster and faster into the drop */
      if(st==4){ s->mc_next=mc_pick(s); s->mc_armed=1; }
      int every= st<8?2:1; if(st%every==0){ float chop=s->spstep*(st<12?1.6f:0.8f); mc_fire(s,s->mc_next,chop); s->mc_gain*=0.6f+0.4f*(st-4)/12.0f; } }
    else if(st==0 && (!playing || s->mc_armed)){ float r=ur(), pr=0;
      if(s->mc_armed && bar_in==0) pr=1; /* the line the build-up stuttered lands in full on the drop */
      else if(bar_in==0 && (sec==SEC_DROP||sec==SEC_STOMP)) pr=0.7f;
      else if(sec==SEC_MAIN && bar_in%8==4) pr=0.35f;
      else if(sec==SEC_BREAK && bar_in==1) pr=0.5f;
      else if(sec==SEC_HALF && bar_in==0) pr=0.5f;
      if(s->mode==MUS_TITLE) pr=(s->bar%16==8)?0.8f:0;
      if(s->mode==MUS_BOSS) pr=fminf(1,pr*1.3f);
      if(r<pr){ mc_fire(s,s->mc_armed?s->mc_next:mc_pick(s),0); if(sec==SEC_BREAK){ s->mc_wh=1; s->mc_echo=0.6f; } }
      s->mc_armed=0; }
    else if(!playing && s->mc_id>=0 && (sec==SEC_DROP||sec==SEC_STOMP||sec==SEC_MAIN) && st==12 && bar_in%4==3 && ur()<0.3f) /* a quick chop on the last beat */
      mc_fire(s,s->mc_id,s->spstep*1.0f);
  }
  int cho=(sec==SEC_DROP&&s->style!=STY_ACID)?ch:0;
  if(lead){ int v=s->rvar; if(sec==SEC_MAIN && (s->bar%2)) v=(s->rvar==0)?1:2; int n=s->riff[v][st];
    if(n!=REST){ int oct=(sec==SEC_DROP && (bar_in%4)>=2)?12:0; float f=mtof(s->root+n+oct+cho+s->transp+(s->lwave==LW_ACID||s->lwave==LW_REESE?-12:0));
      s->lsl=s->sld[v][st]&&s->lgate; s->ltf=f; if(s->lf<=0||(s->lwave==LW_ACID&&!s->lsl)) s->lf=f;
      if(!s->lsl) s->lt=0; s->lgate=1; s->lacc=s->acc[v][st]?1.0f:0.55f; s->lrel=0; }
    else if(s->lgate){ s->lgate=0; s->lrel=0; } }
  else if(s->lgate){ s->lgate=0; s->lrel=0; }
  if(bass && s->bassp[st]>=0){ s->bf=mtof(s->root-12+s->bassp[st]+(d->offbass?ch:0)); s->btm=0; }
  if(arp){ static const int ad[6]={0,2,4,7,4,2}; s->af=mtof(s->root+12+ch+deg2(s,ad[s->astep%6])+((s->astep/6)%2?12:0)); s->at=0; s->astep++; }
}
static float lead_voice(Song*s,float dt){
  s->lt+=dt; s->lrel+=dt;
  float genv = s->lgate? fminf(1,s->lt*300)*(0.78f+0.22f*expf(-s->lt*8)) : 0.78f*expf(-s->lrel*25)*(s->lt>0?1:0);
  if(genv<0.001f || s->ltf<=0) return 0;
  float glide = s->lwave==LW_ACID?(s->lsl?18:200):(s->lwave==LW_REESE?14:60); s->lf+=(s->ltf-s->lf)*fminf(1,dt*glide);
  float x=0, out=0, cm=s->lcut*s->lfilt_mod, dv=s->ldrive;
  switch(s->lwave){
    case LW_ACID: { s->lph[0]+=s->lf*dt; s->lph[0]-=floorf(s->lph[0]); x=saw(s->lph[0]);
      float fc=(250+(s->lacc>0.9f?3200:1500)*expf(-s->lt*(s->lacc>0.9f?6:11))+400*s->hell)*cm; out=svf(&s->lflt,x,fc,0.12f,0); out=tanhf(out*2.6f*dv)*genv*0.5f; break; }
    case LW_SCREECH: { float vib=1+0.012f*sinf(s->lt*38); float pe=1+0.5f*expf(-s->lt*30);
      for(int v=0;v<3;v++){ s->lph[v]+=s->lf*pe*vib*(1+(v-1)*0.01f*s->ldet)*dt; s->lph[v]-=floorf(s->lph[v]); x+=(s->lph[v]<0.3f?1.f:-1.f); }
      out=svf(&s->lflt,x*0.4f,(1800+2000*s->lacc)*cm,0.25f,0); out=tanhf(out*5*dv)*genv*0.34f; break; }
    case LW_FM: { s->lph[0]+=s->lf*dt; s->lph[1]+=s->lf*(2.0f+0.41f*s->ldet)*dt; float mod=sinf(TAU*s->lph[1])*3*expf(-s->lt*4)*cm;
      out=sinf(TAU*s->lph[0]+mod)*genv; out=tanhf(out*2.2f*dv)*0.36f; out+=svf(&s->lflt,an(),s->lf*2,0.1f,1)*0.15f*genv; break; }
    case LW_SQUARE: { float pw=0.5f+0.35f*sinf(s->lt*3+s->cnt*0.00001f);
      for(int v=0;v<2;v++){ s->lph[v]+=s->lf*(1+(v?0.008f*s->ldet:0))*dt; s->lph[v]-=floorf(s->lph[v]); x+=s->lph[v]<pw?1.f:-1.f; }
      out=svf(&s->lflt,x*0.5f,(600+3000*s->lacc*expf(-s->lt*7))*cm,0.3f,0); out=tanhf(out*2.5f*dv)*genv*0.36f; break; }
    case LW_REESE: { for(int v=0;v<2;v++){ s->lph[v]+=s->lf*(1+(v?0.012f*s->ldet:0))*dt; s->lph[v]-=floorf(s->lph[v]); x+=saw(s->lph[v]); }
      out=svf(&s->lflt,x*0.5f,(300+900*(0.5f+0.5f*sinf(s->lt*2.5f)))*cm,0.3f,0); out=tanhf(out*3*dv)*genv*0.4f; break; }
    default: { static const float det[6]={-0.019f,-0.008f,0,0.007f,0.017f,-0.5f}; float pe=1-0.22f*expf(-s->lt*14);
      for(int v=0;v<6;v++){ s->lph[v]+=s->lf*pe*(1+det[v]*(v<5?s->ldet:1))*dt; s->lph[v]-=floorf(s->lph[v]); }
      for(int v=0;v<5;v++) x+=saw(s->lph[v]); x=x*0.25f+sinf(TAU*s->lph[5])*0.5f;
      float fc=(500+3800*s->lacc*expf(-s->lt*5)+700*s->hell)*cm; out=svf(&s->lflt,x,fc,0.35f,0); out=tanhf(out*(2.4f+s->hell*2.5f+(s->style==STY_TERROR?3:0))*dv)*genv*0.4f; }
  }
  return out;
}
/* ---------- band engine: hip-hop, thrash, death, brutal death, grindcore, nu-metal, groove, rock, funk metal ---------- */
enum { BS_HIPHOP, BS_THRASH, BS_DEATH, BS_BRUTAL, BS_GRIND, BS_NUMETAL, BS_GROOVE, BS_ROCK, BS_FUNK, NBS };
enum { BSEC_INTRO, BSEC_VERSE, BSEC_CHORUS, BSEC_BREAK, BSEC_BLAST, BSEC_SOLO, BSEC_BRIDGE, BSEC_QUIET };
typedef struct { float *d; int n; } DSmp;
typedef struct { const float *d; int n; float pos, vol, pan; } DVoice;
typedef struct {
  int style, boss; float bpm, swing; int spstep; long cnt, nextt; int step, bar;
  int root, scale[7], prog[4];
  int riff[4][16]; u8 mute[4][16], acc[4][16]; int lead[16];
  int sec, sec_start, sec_bars, ri, mov_start, mov_len, kv, fillk;
  DSmp kick, snare, hat, ohat, ride, crash, china, tom1, tom2, rim;
  DVoice dv[20];
  float gf, gt, genv; int gon, gm, clean, nch; float cr[4]; float gph[2][4]; SVF gpre[2], gc1[2], gc2[2]; float gdrive, gcut;
  float bf, bt; int bon, slap; float bph; SVF bfl;
  float lf, ltf, lt; int lon; float lph[2]; SVF lfl; float *eb; int ebn, epos;
  struct { float f,t,amp; } pn[6]; int pnext;
  float sf, st, sph;
  float pph[6], pf[6]; SVF padf; float pamp, ptarget;
  SVF lofi, crf; float crk;
} Band;
static Band band; static int fam_band=0;
static void ds_alloc(DSmp*d,float sec){ free(d->d); d->n=(int)(sec*SR); d->d=calloc(d->n,sizeof(float)); }
static void ds_norm(DSmp*d,float pk){ float m=1e-6f; for(int i=0;i<d->n;i++) m=fmaxf(m,fabsf(d->d[i])); for(int i=0;i<d->n;i++) d->d[i]*=pk/m; }
static void mk_kick_ac(DSmp*d,float f0,float dec,float click,float drive,float len){ ds_alloc(d,len); float ph=0; SVF f={0,0};
  for(int i=0;i<d->n;i++){ float t=(float)i/SR; ph+=TAU*(f0+110*expf(-t*40))/SR; float x=sinf(ph)*expf(-t*dec)+svf(&f,an(),5000,0.5f,2)*expf(-t*220)*click; d->d[i]=tanhf(x*drive); } ds_norm(d,1); }
static void mk_snare(DSmp*d,float body,float snap,float len,float room){ ds_alloc(d,len); float ph=0; SVF f={0,0},r={0,0};
  for(int i=0;i<d->n;i++){ float t=(float)i/SR; ph+=TAU*body*(1+0.4f*expf(-t*60))/SR; float x=sinf(ph)*expf(-t*28)*0.8f+svf(&f,an(),4200,0.4f,1)*expf(-t*snap)*1.6f+svf(&r,an(),1800,0.6f,1)*expf(-t*6)*room; d->d[i]=tanhf(x*1.6f); } ds_norm(d,1); }
static void mk_hat(DSmp*d,float len,float dec){ ds_alloc(d,len); SVF f={0,0}; for(int i=0;i<d->n;i++){ float t=(float)i/SR; float x=svf(&f,an(),9000,0.3f,2); x+=0.4f*sinf(TAU*6900*t)*an(); d->d[i]=x*expf(-t*dec); } ds_norm(d,0.8f); }
static void mk_cym(DSmp*d,float len,float dec,float trash,float f0){ ds_alloc(d,len); SVF f={0,0};
  for(int i=0;i<d->n;i++){ float t=(float)i/SR; float m=sinf(TAU*f0*t)+0.7f*sinf(TAU*f0*1.47f*t)+0.5f*sinf(TAU*f0*2.21f*t); float x=svf(&f,an()*(1+trash*m),6000,0.3f,2)+0.15f*m;
    d->d[i]=tanhf(x*(1+trash))*expf(-t*dec)*fminf(1,t*400); } ds_norm(d,0.85f); }
static void mk_tom(DSmp*d,float f0){ ds_alloc(d,0.45f); float ph=0; for(int i=0;i<d->n;i++){ float t=(float)i/SR; ph+=TAU*f0*(1+0.5f*expf(-t*20))/SR; d->d[i]=tanhf((sinf(ph)*expf(-t*7)+an()*expf(-t*90)*0.3f)*1.5f); } ds_norm(d,1); }
static void bdrum(DSmp*d,float vol,float pan){ Band*b=&band; if(!d->d) return; int best=0; float bp=-1;
  for(int i=0;i<20;i++){ if(!b->dv[i].d){ best=i; break; } if(b->dv[i].pos>bp){ bp=b->dv[i].pos; best=i; } }
  DVoice*v=&b->dv[best]; v->d=d->d; v->n=d->n; v->pos=0; v->vol=vol; v->pan=pan; }
static int bdeg(Band*b,int d){ int o=0; while(d<0){ d+=7; o-=12; } while(d>=7){ d-=7; o+=12; } return b->scale[d]+o; }
static void band_riff(Band*b,int v){
  int*r=b->riff[v]; u8*m=b->mute[v],*a=b->acc[v]; for(int i=0;i<16;i++){ r[i]=REST; m[i]=0; a[i]=0; }
  static const int dark[9]={0,1,3,5,6,7,8,10,12};
  switch(b->style){
    case BS_THRASH: case BS_GROOVE: for(int bt=0;bt<4;bt++){ int c=ri(b->style==BS_GROOVE?3:4), s0=bt*4; int n=dark[ri(9)];
        if(c==0){ r[s0]=0; r[s0+2]=0; r[s0+3]=0; m[s0]=m[s0+2]=m[s0+3]=1; }
        else if(c==1){ for(int k=0;k<4;k++){ r[s0+k]=0; m[s0+k]=1; } if(ur()<0.5f){ r[s0+2]=n; m[s0+2]=0; } }
        else if(c==2){ r[s0]=n; a[s0]=1; r[s0+2]=0; m[s0+2]=1; }
        else { for(int k=0;k<4;k++){ r[s0+k]=n; } } } break;
    case BS_DEATH: for(int bt=0;bt<4;bt++){ int n=dark[ri(9)]-(ur()<0.3f?12:0); int c=ri(3); for(int k=0;k<4;k++){ r[bt*4+k]=c==2&&k>0?-50:n; } if(c==2) a[bt*4]=1; } break;
    case BS_BRUTAL: { static const u8 sl[3][16]={{1,0,0,1,0,0,1,0,1,0,0,0,1,0,1,0},{1,0,0,0,1,0,1,0,0,1,0,0,1,0,0,0},{1,1,0,1,0,0,1,1,0,1,0,0,1,0,0,0}}; int k=ri(3);
      if(ur()<0.5f){ for(int i=0;i<16;i++) if(sl[k][i]){ r[i]=ur()<0.8f?0:-1; m[i]=1; } } else for(int i=0;i<16;i++){ r[i]=(i/4)%2?-1:0; } break; }
    case BS_GRIND: for(int i=0;i<16;i+=2){ if(ur()<0.85f){ int n=dark[ri(9)]; r[i]=n; r[i+1]=n; } } break;
    case BS_NUMETAL: { static const u8 pat[4][16]={{1,0,0,1,0,0,1,0,0,0,1,1,0,0,1,0},{1,0,1,0,0,1,0,0,1,0,0,1,0,1,0,0},{1,0,0,0,0,0,1,0,1,0,0,0,0,1,0,0},{1,1,0,0,1,0,0,1,0,0,1,0,0,0,0,0}}; int k=ri(4);
      for(int i=0;i<16;i++) if(pat[k][i]){ r[i]=ur()<0.85f?0:(ur()<0.5f?-1:1); m[i]=ur()<0.8f; } if(ur()<0.5f){ r[0]=0; m[0]=0; a[0]=1; } break; }
    case BS_ROCK: { static const int ad[8]={0,2,4,7,4,2,0,4}; int sh=ri(3); for(int i=0;i<16;i+=2){ r[i]=bdeg(b,ad[(i/2+sh)%8])+12; } break; }
    case BS_FUNK: for(int i=0;i<16;i++){ if((i%4==2||i%4==3) && ur()<0.7f){ r[i]=ur()<0.7f?0:bdeg(b,ri(5)); m[i]=1; } } break;
    default: break;
  }
}
static void band_lead(Band*b){
  static const int pent[6]={0,3,5,7,10,12};
  for(int i=0;i<16;i++){ b->lead[i]=REST;
    if(b->style==BS_NUMETAL){ if(i%8==0||ur()<0.12f) b->lead[i]=24+(ur()<0.5f?1:6); }
    else if(b->style==BS_ROCK||b->style==BS_HIPHOP){ if(i%2==0 && ur()<0.7f) b->lead[i]=12+pent[ri(6)]+(ur()<0.3f?12:0); }
    else if(ur()<0.85f) b->lead[i]=12+pent[ri(6)]+(ur()<0.4f?12:0); }
}
static void band_movement(Band*b){
  b->mov_start=b->bar; b->mov_len=24+ri(17);
  for(int v=0;v<4;v++) band_riff(b,v); band_lead(b);
  if(ur()<0.4f){ static const int mod[4]={5,-2,3,-5}; b->root+=mod[ri(4)]; if(b->root<28) b->root+=12; if(b->root>45) b->root-=12; }
  static const int pr[6][4]={{0,5,3,4},{0,3,4,0},{0,6,5,4},{0,0,5,6},{0,1,0,6},{0,2,5,4}}; int p=ri(6); for(int i=0;i<4;i++) b->prog[i]=b->scale[pr[p][i]];
}
static void band_build(int style,int boss,int level){
  Band*b=&band; DSmp keep[10]={b->kick,b->snare,b->hat,b->ohat,b->ride,b->crash,b->china,b->tom1,b->tom2,b->rim}; float*oeb=b->eb;
  memset(b,0,sizeof *b); for(int i=0;i<10;i++) free(keep[i].d); free(oeb);
  b->style=style; b->boss=boss;
  static const float bmin[NBS]={78,175,150,130,180,92,100,125,105}, bmax[NBS]={92,215,190,170,220,108,125,150,125};
  b->bpm=frange(bmin[style],bmax[style])*(boss?1.1f:1.0f); b->spstep=(int)(SR*60.0f/b->bpm/4.0f);
  b->swing = style==BS_HIPHOP?frange(0.12f,0.22f):(style==BS_FUNK?frange(0.05f,0.12f):0);
  static const int sc_min[7]={0,2,3,5,7,8,10}, sc_phr[7]={0,1,3,5,7,8,10}, sc_loc[7]={0,1,3,5,6,8,10}, sc_dor[7]={0,2,3,5,7,9,10};
  const int*sc= style==BS_ROCK||style==BS_HIPHOP?(ur()<0.5f?sc_min:sc_dor):(style==BS_FUNK?sc_dor:(ur()<0.5f?sc_phr:sc_loc)); if(style==BS_THRASH&&ur()<0.4f) sc=sc_min;
  memcpy(b->scale,sc,sizeof b->scale);
  b->root = style==BS_HIPHOP||style==BS_ROCK?40+ri(6):(style==BS_BRUTAL||style==BS_NUMETAL?28+ri(4):33+ri(6));
  b->clean = style==BS_ROCK; b->slap = style==BS_FUNK;
  b->nch = style==BS_NUMETAL||style==BS_BRUTAL?2:(style==BS_FUNK?4:3);
  if(b->nch==2){ b->cr[0]=1; b->cr[1]=2; } else if(b->nch==4){ b->cr[0]=1; b->cr[1]=1.189f; b->cr[2]=1.498f; b->cr[3]=1.782f; } else { b->cr[0]=1; b->cr[1]=1.498f; b->cr[2]=2; }
  b->gdrive = style==BS_ROCK?1.2f:(style==BS_FUNK?10:frange(16,30)); b->gcut = style==BS_BRUTAL||style==BS_DEATH?2600:(style==BS_ROCK?2400:3400);
  int hip=style==BS_HIPHOP;
  mk_kick_ac(&b->kick,hip?44:frange(52,62),hip?5:14,hip?0.3f:1.0f,hip?2.5f:2.0f,hip?0.6f:0.3f);
  mk_snare(&b->snare,frange(170,210),hip?14:24,hip?0.5f:0.3f,hip?0.6f:0.25f);
  mk_hat(&b->hat,0.08f,60); mk_hat(&b->ohat,0.4f,9); mk_cym(&b->ride,0.9f,4,0.3f,520); mk_cym(&b->crash,1.6f,2.2f,0.6f,410); mk_cym(&b->china,1.2f,3,1.6f,370);
  mk_tom(&b->tom1,frange(130,160)); mk_tom(&b->tom2,frange(80,100)); mk_snare(&b->rim,600,60,0.08f,0);
  b->ebn=b->spstep*3; if(b->ebn>40000) b->ebn=40000; b->eb=calloc(b->ebn,sizeof(float));
  band_movement(b); b->mov_start=0;
  b->sec=boss?BSEC_VERSE:BSEC_INTRO; b->sec_bars=boss?4:(style==BS_NUMETAL||style==BS_ROCK?4:2); b->gt=9; b->bt=9; b->st=9; b->lt=9;
  b->ptarget = hip?0.11f:(style==BS_ROCK?0.08f:0.04f); (void)level;
}
static void band_next(Band*b){
  int from=b->sec, to=BSEC_VERSE; float r=ur(); int metal=b->style!=BS_HIPHOP&&b->style!=BS_ROCK;
  switch(from){
    case BSEC_INTRO: to=BSEC_VERSE; break;
    case BSEC_VERSE: to=r<0.4f?BSEC_CHORUS:(r<0.55f?BSEC_BREAK:(r<0.7f&&metal?BSEC_BLAST:(r<0.82f?BSEC_SOLO:(r<0.92f?BSEC_BRIDGE:BSEC_VERSE)))); break;
    case BSEC_CHORUS: to=r<0.45f?BSEC_VERSE:(r<0.65f?BSEC_BRIDGE:(r<0.8f?BSEC_BREAK:BSEC_SOLO)); break;
    case BSEC_BREAK: to=r<0.5f?BSEC_CHORUS:(metal&&r<0.75f?BSEC_BLAST:BSEC_VERSE); break;
    case BSEC_BLAST: to=r<0.5f?BSEC_BREAK:BSEC_VERSE; break;
    case BSEC_SOLO: to=r<0.6f?BSEC_CHORUS:BSEC_VERSE; break;
    case BSEC_BRIDGE: to=r<0.5f?BSEC_CHORUS:(b->style==BS_NUMETAL||b->style==BS_ROCK?BSEC_QUIET:BSEC_BREAK); break;
    case BSEC_QUIET: to=BSEC_CHORUS; break; }
  if(b->style==BS_HIPHOP){ to= r<0.6f?BSEC_VERSE:(r<0.85f?BSEC_CHORUS:BSEC_QUIET); }
  if((b->style==BS_GRIND||b->style==BS_BRUTAL) && to==BSEC_VERSE && ur()<0.5f) to=BSEC_BLAST;
  if(b->bar-b->mov_start>=b->mov_len) band_movement(b);
  b->sec=to; b->sec_start=b->bar; b->sec_bars= to==BSEC_SOLO||to==BSEC_BREAK||to==BSEC_QUIET?4:(b->style==BS_GRIND?2:(ur()<0.5f?4:8));
  b->ri = to==BSEC_CHORUS?2:(to==BSEC_BRIDGE?3:ri(2)); b->kv=ri(3);
  if(to!=BSEC_QUIET) bdrum(&b->crash,0.5f,-0.3f);
}
static void band_step(Band*b){
  int st=b->step;
  if(st==0 && b->bar>0 && b->bar-b->sec_start>=b->sec_bars) band_next(b);
  int bar_in=b->bar-b->sec_start, last=bar_in==b->sec_bars-1, sec=b->sec, sty_=b->style;
  int k=0,sn=0,h=0,oh=0,rd=0,ghost=0,tom=0,ch=0;
  int ch_root=b->prog[b->bar%4];
  switch(sty_){
    case BS_HIPHOP: { static const u8 kp[3][16]={{1,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0},{1,0,0,1,0,0,0,0,0,0,1,0,0,0,0,1},{1,0,0,0,0,0,0,0,1,0,1,1,0,0,0,0}};
      if(sec!=BSEC_QUIET){ k=kp[b->kv][st]; sn=(st==4||st==12); h=(st%2==0)||(sec==BSEC_CHORUS&&ur()<0.3f); ghost=(st==14&&ur()<0.3f); } else h=(st%4==2); break; }
    case BS_THRASH: case BS_DEATH: case BS_GRIND:
      if(sec==BSEC_BLAST||(sty_==BS_GRIND&&sec!=BSEC_BREAK&&sec!=BSEC_INTRO)){ k=1; sn=st%2==1; rd=1; }
      else if(sec==BSEC_CHORUS||(sty_==BS_DEATH&&sec==BSEC_VERSE)){ k=1; sn=(st==4||st==12); h=st%2==0; }
      else if(sec==BSEC_BREAK){ k=(st==0||st==3||st==6); sn=(st==8); ch=(st==0||st==8); }
      else if(sec==BSEC_INTRO){ tom=(st>=8&&st%2==0); k=(st%4==0); }
      else { k=(st%4==0); sn=(st%4==2); h=(st%2==0); }
      break;
    case BS_BRUTAL:
      if(sec==BSEC_BLAST||sec==BSEC_VERSE){ k=1; sn=1; rd=st%2==0; }
      else if(sec==BSEC_BREAK||sec==BSEC_CHORUS){ k=b->riff[b->ri][st]!=REST; sn=(st==8); ch=(st==0||st==8); }
      else { k=(st%4==0); sn=(st==8); h=1; }
      break;
    case BS_NUMETAL: if(sec==BSEC_QUIET){ h=(st%2==0); k=(st==0); break; }
      if(sec==BSEC_CHORUS){ k=b->riff[b->ri][st]!=REST||st==0; sn=(st==4||st==12); rd=st%2==0; }
      else { static const u8 kp[3][16]={{1,0,0,1,0,0,1,0,0,0,1,1,0,0,0,0},{1,0,0,0,0,0,1,0,1,0,1,0,0,0,0,0},{1,0,1,0,0,0,0,1,0,0,1,0,0,1,0,0}}; k=kp[b->kv][st]; sn=(st==4||st==12); h=st%2==0; ghost=(st==7||st==15); }
      break;
    case BS_GROOVE:
      if(sec==BSEC_INTRO||sec==BSEC_BREAK){ tom=1; k=(st%4==0); sn=(st==12); }
      else { static const u8 kp[2][16]={{1,0,0,1,0,0,0,0,1,0,1,0,0,0,0,0},{1,0,0,0,0,0,1,0,1,0,0,1,0,0,0,0}}; k=kp[b->kv&1][st]; sn=(st==4||st==12); if(sec==BSEC_CHORUS) rd=st%2==0; else h=st%2==0; }
      break;
    case BS_ROCK: if(sec==BSEC_QUIET){ h=st%2==0; break; }
      k=(st==0||st==8||(b->kv==1&&st==6)||(sec==BSEC_CHORUS&&st==10)); sn=(st==4||st==12); if(sec==BSEC_CHORUS) rd=st%2==0; else h=st%2==0; break;
    case BS_FUNK: { static const u8 kp[2][16]={{1,0,0,1,0,0,0,0,0,0,1,0,0,1,0,0},{1,0,0,0,0,0,1,0,0,1,1,0,0,0,0,0}};
      k=kp[b->kv&1][st]; sn=(st==4||st==12); ghost=(st==7||st==9||st==15); h=1; oh=(st==6||st==14); break; }
  }
  if(last && sec!=BSEC_QUIET && st>=12){ int f=(b->bar*5+sec)%4;
    if(f==0){ sn=1; } else if(f==1){ tom=1; } else if(f==2){ k=1; sn=st%2; } }
  if(k) bdrum(&b->kick,sty_==BS_HIPHOP?0.7f:0.55f,0);
  if(sn) bdrum(&b->snare,0.5f,0.05f);
  if(ghost) bdrum(sty_==BS_HIPHOP?&b->rim:&b->snare,0.14f,0.1f);
  if(h) bdrum(&b->hat,0.16f*(st%4==0?1.2f:0.8f),0.35f);
  if(oh) bdrum(&b->ohat,0.15f,0.35f);
  if(rd) bdrum(&b->ride,0.12f,-0.35f);
  if(ch) bdrum(&b->china,0.3f,-0.4f);
  if(tom) bdrum((st/2)%2?&b->tom2:&b->tom1,0.45f,(st/2)%2?-0.3f:0.3f);
  /* guitar / bass */
  int gplay = sty_!=BS_HIPHOP && !(sec==BSEC_INTRO && (sty_==BS_GROOVE)) ;
  if(sty_==BS_NUMETAL&&sec==BSEC_QUIET) gplay=0;
  if(gplay){ int n=b->riff[b->ri][st]; int cho=(sty_==BS_ROCK||sty_==BS_FUNK)?ch_root:0;
    if(sty_==BS_ROCK&&sec==BSEC_QUIET) n=(st%4==0)?b->riff[0][st]:REST;
    if(n==-50){ }
    else if(n!=REST){ b->gf=mtof(b->root+12+n+cho); b->gt=0; b->gon=1; b->gm=b->mute[b->ri][st]; if(b->acc[b->ri][st]) bdrum(&b->crash,0.15f,0.4f); }
    else if(sty_!=BS_DEATH) b->gon=0; }
  else b->gon=0;
  int bnote=REST;
  if(sty_==BS_HIPHOP){ if(k) bnote=0; }
  else if(sty_==BS_ROCK){ if(st%2==0) bnote=(st==14&&ur()<0.4f)?7:0; }
  else if(sty_==BS_FUNK){ static const int fl[16]={0,REST,12,0,REST,0,10,REST,0,REST,12,7,REST,0,REST,10}; if(fl[st]!=REST && (sec!=BSEC_QUIET)) bnote=fl[(st+b->kv*3)%16]; }
  else if(b->riff[b->ri][st]!=REST && b->riff[b->ri][st]!=-50 && gplay) bnote=b->riff[b->ri][st];
  if(bnote!=REST && bnote!=-50){ int cho=(sty_==BS_ROCK||sty_==BS_FUNK||sty_==BS_HIPHOP)?ch_root:0; b->bf=mtof(b->root+(sty_==BS_HIPHOP||sty_==BS_ROCK?-12:0)+bnote+cho); b->bt=0; b->bon=1; }
  /* 808 for hip-hop */
  if(sty_==BS_HIPHOP && k && sec!=BSEC_QUIET){ b->sf=mtof(b->root-12+ch_root); b->st=0; }
  /* lead */
  int lplay = sec==BSEC_SOLO || (sty_==BS_NUMETAL&&(sec==BSEC_CHORUS||sec==BSEC_QUIET)) || (sty_==BS_ROCK&&sec==BSEC_CHORUS) || (sty_==BS_HIPHOP&&sec==BSEC_CHORUS);
  if(lplay){ int n=b->lead[(st+bar_in*5)%16]; if(sec==BSEC_SOLO && ur()<0.25f) n=12+bdeg(b,ri(7))+(ur()<0.4f?12:0);
    if(n!=REST){ b->ltf=mtof(b->root+12+n+(sty_==BS_ROCK?ch_root:0)); if(b->lf<=0) b->lf=b->ltf; b->lt=0; b->lon=1; } else if(sty_!=BS_NUMETAL) b->lon=0; }
  else b->lon=0;
  /* keys: hip-hop piano, rock / doom pad */
  if(st==0){ int nts[3]={0,3,7}; for(int i=0;i<6;i++) b->pf[i]=mtof(b->root+12+ch_root+nts[i%3])*(1+(i/3)*0.005f); }
  if(sty_==BS_HIPHOP){ int stab=(st==0)||(st==6&&b->kv!=1)||(st==10&&ur()<0.5f)||(sec==BSEC_CHORUS&&st==14);
    if(stab){ int nts[3]={0,3,7}; for(int i=0;i<3;i++){ int v=b->pnext; b->pnext=(b->pnext+1)%6; b->pn[v].f=mtof(b->root+12+ch_root+nts[i]+(i==2&&ur()<0.3f?3:0)); b->pn[v].t=0; b->pn[v].amp=st==0?0.9f:0.55f; } } }
}
static void band_render(float*L,float*R,int n){
  Band*b=&band; if(!b->kick.d) return; const float dt=1.0f/SR;
  for(int i=0;i<n;i++){
    if(b->spstep>0 && b->cnt>=b->nextt){ band_step(b); b->nextt+=(long)(b->spstep*((b->step&1)?(1-b->swing):(1+b->swing))); b->step++; if(b->step>=16){ b->step=0; b->bar++; } }
    b->cnt++;
    float l=0,r=0;
    for(int v=0;v<20;v++){ DVoice*d=&b->dv[v]; if(!d->d) continue; int p=(int)d->pos; if(p>=d->n){ d->d=NULL; continue; } float x=d->d[p]*d->vol; l+=x*(1-d->pan*0.6f); r+=x*(1+d->pan*0.6f); d->pos+=1; }
    /* rhythm guitar, double-tracked */
    b->gt+=dt; float tgt = b->gon ? (b->gm? expf(-b->gt*16) : (b->clean? expf(-b->gt*3.5f) : 0.9f)) : 0;
    b->genv += (tgt-b->genv)*fminf(1,dt*(b->gon&&b->gt<0.004f?900:60));
    if(b->genv>0.0005f && b->gf>0){ float gs[2];
      for(int sd=0;sd<2;sd++){ float x=0; for(int c=0;c<b->nch;c++){ b->gph[sd][c]+=b->gf*b->cr[c]*(1+(sd?0.0035f:-0.0025f))*dt; b->gph[sd][c]-=floorf(b->gph[sd][c]); x+=saw(b->gph[sd][c])*(c==0?1:0.8f); }
        if(b->clean){ x=svf(&b->gc1[sd],x*0.4f,2400,0.5f,0)*b->genv; }
        else { x=svf(&b->gpre[sd],x,160,0.7f,2)*b->gdrive*b->genv; x=tanhf(x+0.25f)-0.245f; float cut=b->gm?b->gcut*0.55f:b->gcut; x=svf(&b->gc1[sd],x,cut,0.55f,0); x=svf(&b->gc2[sd],x,cut*1.15f,0.8f,0); }
        gs[sd]=x; }
      float gv=b->clean?0.36f:0.24f; l+=gs[0]*gv*1.3f+gs[1]*gv*0.3f; r+=gs[1]*gv*1.3f+gs[0]*gv*0.3f; }
    /* bass */
    b->bt+=dt; if(b->bf>0 && b->bt<1.2f){ b->bph+=b->bf*dt; b->bph-=floorf(b->bph); float x=saw(b->bph)*0.6f+(b->bph<0.5f?0.4f:-0.4f); float e=b->slap?expf(-b->bt*6):expf(-b->bt*(b->style==BS_HIPHOP?1.5f:3.0f));
      float fc=b->slap?300+3000*expf(-b->bt*25):(b->style==BS_ROCK?900:600); x=svf(&b->bfl,x,fc,0.4f,0); x=tanhf(x*(b->slap?3:1.6f))*e*0.3f; l+=x; r+=x; }
    /* 808 */
    b->st+=dt; if(b->sf>0 && b->st<1.6f){ float f=b->sf*(1+0.5f*expf(-b->st*30)); b->sph+=f*dt; float x=tanhf(sinf(TAU*b->sph)*1.6f)*expf(-b->st*1.4f)*0.42f; l+=x; r+=x; }
    /* lead */
    b->lt+=dt; float ld=0; if(b->lon || b->lt<0.15f){ b->lf+=(b->ltf-b->lf)*fminf(1,dt*40); float vib=1+(b->lt>0.15f?0.008f*sinf(b->lt*36):0);
      for(int k2=0;k2<2;k2++){ b->lph[k2]+=b->lf*vib*(1+k2*0.004f)*dt; b->lph[k2]-=floorf(b->lph[k2]); ld+=saw(b->lph[k2]); }
      float e=b->lon?fminf(1,b->lt*200):expf(-(b->lt)*20);
      if(b->style==BS_ROCK||b->style==BS_HIPHOP){ ld=svf(&b->lfl,ld*0.4f,1800,0.5f,0)*e*0.4f; } else { ld=tanhf(svf(&b->lfl,ld,3200,0.5f,0)*6)*e*0.18f; } }
    if(b->eb){ float ec=b->eb[b->epos]; b->eb[b->epos]=tanhf(ld+ec*0.4f); b->epos=(b->epos+1)%b->ebn; ld+=ec*0.35f; }
    l+=ld*1.1f; r+=ld*0.9f;
    /* piano */
    float pn=0; for(int v=0;v<6;v++){ if(b->pn[v].f<=0) continue; float t=b->pn[v].t; if(t>3){ b->pn[v].f=0; continue; } float f=b->pn[v].f;
      pn+=(sinf(TAU*f*t)+0.5f*sinf(TAU*2*f*t)*expf(-t*3)+0.25f*sinf(TAU*3.01f*f*t)*expf(-t*5))*expf(-t*2.0f)*b->pn[v].amp+(t<0.004f?an()*0.2f:0); b->pn[v].t+=dt; }
    pn*=0.16f; l+=pn*0.9f; r+=pn*1.1f;
    /* pad */
    b->pamp+=(b->ptarget-b->pamp)*dt*2; if(b->pamp>0.002f && b->pf[0]>0){ float x=0; for(int v=0;v<6;v++){ b->pph[v]+=b->pf[v]*dt; x+=saw(b->pph[v]); } x=svf(&b->padf,x*0.15f,800,0.5f,0)*b->pamp*2.4f; l+=x; r+=x; }
    /* hip-hop: vinyl crackle and lo-fi filter */
    if(b->style==BS_HIPHOP){ float c=svf(&b->crf,an(),3000,0.5f,1)*0.012f; if(ur()>0.9993f) c+=an()*0.25f; l+=c; r+=c; l=svf(&b->lofi,l,5500,0.7f,0); }
    L[i]+=l*music_vol; R[i]+=r*music_vol;
  }
}

static void song_build(int mode,int level){
  int act=clampi((level-1)/9,0,2), lv=(level-1)%9+1;
  fam_band=0;
  if(mode==MUS_LEVEL||mode==MUS_BOSS){ int boss=mode==MUS_BOSS;
    ans^=(u32)(level*31+mode*7+(int)time(NULL)); an();
    if(act==0){ if(!boss && ur()<0.38f){ fam_band=1; band_build(BS_HIPHOP,0,level); } }
    else if(act==1){ int bs; if(lv<=3) bs=ur()<0.55f?BS_THRASH:BS_DEATH; else if(lv<=6) bs=ur()<0.55f?BS_BRUTAL:BS_GRIND; else bs=ur()<0.55f?BS_NUMETAL:BS_GROOVE;
      if(boss){ if(lv==3) bs=BS_THRASH; else if(lv==6) bs=BS_GRIND; else bs=ur()<0.5f?BS_GROOVE:BS_NUMETAL; } fam_band=1; band_build(bs,boss,level); }
    else { if(lv<=3){ fam_band=1; band_build(BS_ROCK,boss,level); } else if(lv<=6){ elec_build(mode,level,STY_NOISE); if(boss){ song.bpm+=10; song.spstep=(int)(SR*60.0f/song.bpm/4.0f); } return; }
      else { fam_band=1; band_build(BS_FUNK,boss,level); } } }
  if(!fam_band) elec_build(mode,level,-1);
}
static void music_render(float*L,float*R,int n){
  if(fam_band){ band_render(L,R,n); return; }
  Song*s=&song; if(!s->ks) return;
  const float dt=1.0f/SR;
  float padtarget = s->mode==MUS_DEAD?0.26f:(s->mode==MUS_CALM?0.2f:(s->sec==SEC_BREAK?0.26f:(s->sec==SEC_INTRO||s->style==STY_DOOM?0.17f:0.12f)));
  for(int i=0;i<n;i++){
    if(s->spstep>0 && s->cnt>=s->nextt){ song_step(s); float sw=s->swing*(s->style==STY_BREAK||s->style==STY_ACID||s->style==STY_INDUSTRIAL||s->style==STY_DOOM?1:0);
      s->nextt+=(long)(s->spstep*((s->step&1)?(1-sw):(1+sw))); s->step++; if(s->step>=16){ s->step=0; s->bar++; } }
    s->cnt++;
    float k=0;
    if(s->kplay){ int ki=(int)s->kpos; if(ki<s->kn){ k=s->ks[ki]*s->kvol; s->kpos+=1; } else s->kplay=0; }
    if(s->dl){ int rum=sty[s->style].rumble; float dd=s->dl[s->dpos]; float in_=(rum?k*0.9f:0)+dd*0.5f; s->dl[s->dpos]=tanhf(svf(&s->dlf,in_,260,1.2f,0)); s->dpos=(s->dpos+1)%s->dln; if(rum) k+=tanhf(dd*2.5f)*0.3f; }
    s->ktime+=dt; float duck=1-0.45f*expf(-s->ktime*11);
    float ld=lead_voice(s,dt);
    if(s->eb){ float e=s->eb[s->epos]; s->eb[s->epos]=tanhf(ld+e*0.38f); s->epos=(s->epos+1)%s->ebn; ld+=e*s->echo_mix; }
    float bs=0; s->btm+=dt; if(s->btm<0.2f && s->bf>0){ s->bph+=s->bf*dt; float x=saw(s->bph)+saw(s->bph*1.005f); float e=expf(-s->btm*(sty[s->style].offbass?14:20));
      bs=tanhf(svf(&s->bflt,x,200+1800*e,0.3f,0)*(sty[s->style].offbass?6:3))*e*0.36f; }
    s->ramp+=(s->rtarget-s->ramp)*dt*3; float rs2=0;
    if(s->ramp>0.003f && s->rfreq>0){ s->rph[0]+=s->rfreq*dt; s->rph[1]+=s->rfreq*1.007f*dt; float x=saw(s->rph[0])+saw(s->rph[1]); rs2=tanhf(svf(&s->rflt,x,180+260*(0.5f+0.5f*sinf(s->cnt*dt*1.7f)),0.35f,0)*2.2f)*s->ramp*0.3f; }
    float ar=0; s->at+=dt; if(s->at<0.25f && s->af>0){ s->aph+=s->af*dt; float x=(s->aph-floorf(s->aph))<0.5f?1.f:-1.f; ar=svf(&s->aflt,x,800+3000*expf(-s->at*20),0.3f,0)*expf(-s->at*14)*0.22f; }
    s->pamp+=(padtarget-s->pamp)*dt*2; float pd=0;
    if(s->pamp>0.002f && s->pf[0]>0){ for(int v=0;v<9;v++){ s->pph[v]+=s->pf[v]*dt; pd+=saw(s->pph[v]); }
      pd=svf(&s->pfl,pd*0.12f,700+500*sinf(s->cnt*dt*0.7f),0.5f,0)*s->pamp*2.6f; }
    float dr=0; if(s->hell>0.2f||s->mode==MUS_BOSS||s->mode==MUS_DEAD||s->style==STY_INDUSTRIAL||s->style==STY_DOOM){ s->dph+=mtof(s->root-12)*dt; dr=svf(&s->df,saw(s->dph),160+120*sinf(s->cnt*dt*1.3f),0.2f,0)*0.2f; }
    float hh=0; s->ht+=dt; if(s->ht<0.08f){ float nn=an(); s->hlp+=0.4f*(nn-s->hlp); hh=(nn-s->hlp)*expf(-s->ht*65)*0.27f; }
    s->oht+=dt; if(s->oht<0.3f){ float nn=an(); hh+=(nn-s->hlp)*expf(-s->oht*12)*0.12f; }
    float cl=0; s->ct+=dt; if(s->ct<0.25f){ float e=expf(-s->ct*25)+(s->ct>0.011f?expf(-(s->ct-0.011f)*45)*0.6f:0)+(s->ct>0.022f?expf(-(s->ct-0.022f)*45)*0.5f:0);
      cl=svf(&s->cf,an(),1400,0.45f,1)*e*0.75f; }
    float sn=0; s->snt+=dt; if(s->snt<0.15f){ sn=tanhf((svf(&s->snf,an(),2200,0.5f,1)*1.5f+sinf(TAU*190*s->snt)*0.6f)*expf(-s->snt*30)*3)*0.42f; }
    float tm=0; s->tomt+=dt; if(s->tomt<0.25f){ s->tph+=s->tomf*(1+expf(-s->tomt*30))*dt; tm=tanhf(sinf(TAU*s->tph)*expf(-s->tomt*12)*2)*0.4f; }
    float cy=0; s->cyt+=dt; if(s->cyt<1.5f){ float nn=an(); s->cylp+=0.5f*(nn-s->cylp); cy=(nn-s->cylp)*expf(-s->cyt*2.5f)*0.2f; }
    float vx=0; s->voxt+=dt; if(s->voxt<0.32f){ s->vph+=s->voxf*(1-0.15f*s->voxt)*dt; float src=saw(s->vph)+an()*0.2f; static const float F1[3]={750,550,400}, F2[3]={1250,1750,2200};
      vx=(svf(&s->vf1,src,F1[s->vowel],0.15f,1)+0.6f*svf(&s->vf2,src,F2[s->vowel],0.15f,1)); vx=tanhf(vx*3)*fminf(1,s->voxt*60)*expf(-s->voxt*6)*0.3f; }
    float mc=0; if(s->mc_on){ const Sample*vs=&vox[s->mc_id][s->mc_wh]; float lim=s->mc_chop>0?fminf(s->mc_chop,(float)vs->n-2):(float)vs->n-2;
      int p=(int)s->mc_pos; if(!vs->d || s->mc_pos>=lim){ s->mc_on=0; } else { float fr=s->mc_pos-p; float x=vs->d[p]+(vs->d[p+1]-vs->d[p])*fr;
        if(s->mc_chop>0){ float e=lim-s->mc_pos; if(e<200) x*=e/200; } /* click-free chop */
        x=svf(&s->mc_hp,x,140,0.7f,2); if(s->mc_radio) x=svf(&s->mc_lp,x,2600,0.5f,1)*2.2f;
        mc=tanhf(x*s->mc_drive)/tanhf(s->mc_drive)*s->mc_gain; s->mc_pos+=s->mc_rate; } }
    float pc=0; s->pt+=dt; if(s->pt<0.2f){ s->pph1+=s->pfreq*dt; s->pph2+=s->pfreq*3.53f*dt; pc=sinf(TAU*s->pph1+2.5f*sinf(TAU*s->pph2))*expf(-s->pt*(s->style==STY_INDUSTRIAL?18:35))*0.28f; }
    float rsr=0; s->rt+=dt; if(s->rt<s->rlen){ float u=s->rt/s->rlen; rsr=svf(&s->rf,an(),300+5000*u*u,0.25f,1)*u*0.3f; }
    float sb=0; s->stab_t+=dt; if(s->stab_t<1.2f){ for(int v=0;v<3;v++){ s->sph[v]+=s->stabf[v]*dt; sb+=saw(s->sph[v]); } sb=tanhf(sb*0.8f)*expf(-s->stab_t*3)*0.18f; }
    if(s->style==STY_NOISE){ float nz=svf(&s->rf,an(),400+1600*(0.5f+0.5f*sinf(s->cnt*dt*0.31f)),0.15f,1)*0.11f; if(ur()>0.9996f){ s->pt=0; s->pfreq=120+ur()*500; } dr+=nz+(ur()>0.997f?an()*0.15f:0); }
    if(s->mb){ float e=s->mb[s->mbpos]; s->mb[s->mbpos]=mc+e*s->mc_echo; s->mbpos=(s->mbpos+1)%s->mbn; mc+=e*0.55f; }
    float bus=(ld*1.25f+pd+dr+bs*1.2f+rs2+ar+rsr+sb+vx+mc*0.7f)*duck + mc*0.45f + hh*1.15f + cl + sn + pc + tm + cy;
#ifdef MUSIC_DEBUG
    if(fabsf(mc)>1e-4f){ dbg_mce+=(double)mc*mc*0.81f; dbg_alle+=(double)(k+bus)*(k+bus); }
#endif
    float l = k + bus + ld*0.15f + pc*0.3f + ar*0.25f, r = k + bus - ld*0.15f + hh*0.3f - pc*0.3f - ar*0.25f;
    L[i]+=l*music_vol; R[i]+=r*music_vol;
  }
}

/* ---------- mixer ---------- */
#define ABUF 512
static void audio_render(short*out){
  float L[ABUF],R[ABUF];
  int v=__atomic_load_n(&req_ver,__ATOMIC_ACQUIRE);
  if(v!=cur_ver){ cur_ver=v; song_build(req_mode,req_level); }
  unsigned w=__atomic_load_n(&evw,__ATOMIC_ACQUIRE);
  while(evr!=w){ SndEvt e=evq[evr&255];
    int best=-1; float bp=-1; for(int i=0;i<NVOICE;i++){ if(!voices[i].on){ best=i; break; } if(voices[i].pos>bp){ bp=voices[i].pos; best=i; } }
    Voice*vc=&voices[best]; vc->id=e.id; vc->pos=0; vc->rate=e.rate; vc->on=1;
    float pan=e.pan; vc->vl=e.vol*sfx_vol*fminf(1,1-pan); vc->vr=e.vol*sfx_vol*fminf(1,1+pan);
    __atomic_store_n(&evr,evr+1,__ATOMIC_RELEASE); }
  memset(L,0,sizeof L); memset(R,0,sizeof R);
  if(req_mode!=MUS_SILENT) music_render(L,R,ABUF);
  for(int vi=0;vi<NVOICE;vi++){ Voice*vc=&voices[vi]; if(!vc->on) continue; Sample*sm=&smp[vc->id];
    for(int i=0;i<ABUF;i++){ int p=(int)vc->pos; if(p>=sm->n-1){ vc->on=0; break; } float fr=vc->pos-p; float x=sm->d[p]+(sm->d[p+1]-sm->d[p])*fr;
      L[i]+=x*vc->vl; R[i]+=x*vc->vr; vc->pos+=vc->rate; } }
  for(int i=0;i<ABUF;i++){ float l=tanhf(L[i]*0.9f), r=tanhf(R[i]*0.9f); out[i*2]=(short)(l*30000); out[i*2+1]=(short)(r*30000); }
}
#ifdef _WIN32
/* Windows: waveOut (MMSYSTEM) with a ring of small buffers */
#define NWBUF 6
static HWAVEOUT hwo; static WAVEHDR whdr[NWBUF]; static short wbuf[NWBUF][ABUF*2]; static HANDLE wev, wth;
static DWORD WINAPI audio_thread(LPVOID u){
  (void)u;
  for(int i=0;i<NWBUF;i++){ audio_render(wbuf[i]); waveOutWrite(hwo,&whdr[i],sizeof(WAVEHDR)); }
  while(audio_run){ WaitForSingleObject(wev,50);
    for(int i=0;i<NWBUF;i++) if(whdr[i].dwFlags&WHDR_DONE){ audio_render(wbuf[i]); waveOutWrite(hwo,&whdr[i],sizeof(WAVEHDR)); } }
  return 0;
}
static void audio_init(void){
  sfx_init();
  WAVEFORMATEX wf; memset(&wf,0,sizeof wf); wf.wFormatTag=WAVE_FORMAT_PCM; wf.nChannels=2; wf.nSamplesPerSec=SR; wf.wBitsPerSample=16; wf.nBlockAlign=4; wf.nAvgBytesPerSec=SR*4;
  wev=CreateEvent(NULL,FALSE,FALSE,NULL);
  if(waveOutOpen(&hwo,WAVE_MAPPER,&wf,(DWORD_PTR)wev,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){ return; }
  for(int i=0;i<NWBUF;i++){ memset(&whdr[i],0,sizeof(WAVEHDR)); whdr[i].lpData=(LPSTR)wbuf[i]; whdr[i].dwBufferLength=sizeof wbuf[i]; waveOutPrepareHeader(hwo,&whdr[i],sizeof(WAVEHDR)); }
  audio_ok=1; audio_run=1; wth=CreateThread(NULL,0,audio_thread,NULL,0,NULL);
  if(!wth){ audio_ok=0; audio_run=0; }
}
static void audio_shutdown(void){
  if(audio_run){ audio_run=0; WaitForSingleObject(wth,500); }
  if(audio_ok){ waveOutReset(hwo); for(int i=0;i<NWBUF;i++) waveOutUnprepareHeader(hwo,&whdr[i],sizeof(WAVEHDR)); waveOutClose(hwo); }
}
#else
/* Linux: raw PCM piped into pacat / pw-cat / aplay */
static int afd=-1; static FILE *apipe=NULL; static pthread_t ath;
static void *audio_thread(void *u){
  (void)u; short out[ABUF*2];
  while(audio_run){ audio_render(out);
    size_t off=0; while(off<sizeof out){ ssize_t wr=write(afd,(char*)out+off,sizeof out-off); if(wr<=0){ audio_ok=0; audio_run=0; return NULL; } off+=(size_t)wr; } }
  return NULL;
}
static void audio_init(void){
  sfx_init();
  signal(SIGPIPE,SIG_IGN);
  const char *cmd=NULL;
  if(system("command -v pacat >/dev/null 2>&1")==0) cmd="pacat --raw --format=s16le --rate=44100 --channels=2 --latency-msec=45 --client-name=GutterHell 2>/dev/null";
  else if(system("command -v pw-cat >/dev/null 2>&1")==0) cmd="pw-cat -p --format=s16 --rate=44100 --channels=2 --latency=45ms - 2>/dev/null";
  else if(system("command -v aplay >/dev/null 2>&1")==0) cmd="aplay -q -f S16_LE -r 44100 -c 2 --buffer-time=60000 2>/dev/null";
  if(!cmd){ fprintf(stderr,"[audio] no pacat/pw-cat/aplay found, running silent\n"); return; }
  apipe=popen(cmd,"w"); if(!apipe){ fprintf(stderr,"[audio] popen failed\n"); return; }
  afd=fileno(apipe);
#ifdef F_SETPIPE_SZ
  fcntl(afd,F_SETPIPE_SZ,4096);
#endif
  audio_ok=1; audio_run=1;
  if(pthread_create(&ath,NULL,audio_thread,NULL)!=0){ audio_ok=0; audio_run=0; }
}
static void audio_shutdown(void){ if(audio_run){ audio_run=0; pthread_join(ath,NULL); } if(apipe){ pclose(apipe); apipe=NULL; } }
#endif
static void snd_at(int id,float x,float y,float vol){
  float dx=x-P.x, dy=y-P.y; float d=sqrtf(dx*dx+dy*dy); float v=vol*clampf(1.15f-d/420.f,0,1); if(v<0.02f) return;
  snd(id,v,dx/260.f,frange(0.92f,1.08f));
}
static void snd_dist(int id,float x,float y,float vol,float pitch){ /* snd_at with a chosen pitch */
  float dx=x-P.x, dy=y-P.y; float d=sqrtf(dx*dx+dy*dy); float v=vol*clampf(1.15f-d/420.f,0,1); if(v<0.02f) return;
  snd(id,v,dx/260.f,pitch);
}
