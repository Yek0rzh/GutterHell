/* GUTTER HELL - content tables */
/* weapon classes: name dmg rate pellets spread speed mag reload maxammo proj knock pierce snd shake life tier col */
static const WeapDef wd[NW]={
 {"PISTOL",        15, 5.5f, 1, 0.04f, 540, 12, 0.85f, 9999, PR_BULLET, 55, 0, S_PISTOL, 2.0f, 0.9f, 0, 0xFFE080},
 {"SMG",            9, 16,   1, 0.15f, 520, 32, 1.15f, 320,  PR_BULLET, 30, 0, S_UZI,    1.4f, 0.8f, 1, 0xFFD070},
 {"PUMP SHOTGUN",  11, 1.45f,8, 0.20f, 470, 6,  1.5f,  60,   PR_PELLET, 70, 0, S_SHOTGUN,6.0f, 0.55f,1, 0xFFC060},
 {"BREAK-ACTION",  14, 3.2f, 10,0.16f, 540, 2,  1.25f, 50,   PR_PELLET,110, 0, S_SAWED,  9.0f, 0.6f, 2, 0xFFB050},
 {"ASSAULT RIFLE", 17, 10,   1, 0.07f, 620, 30, 1.45f, 270,  PR_BULLET, 50, 0, S_RIFLE,  2.6f, 1.0f, 2, 0xFFE090},
 {"REVOLVER",      48, 2.3f, 1, 0.01f,1050, 6,  1.35f, 66,   PR_BULLET,160, 3, S_MAGNUM, 6.5f, 1.1f, 2, 0xFFFFC0},
 {"CHAINSAW",      15, 20,   1, 0,     0,   100,0.0f,  200,  PR_SAW,    40, 0, S_SAW,    1.2f, 0,    2, 0xFF3020},
 {"FLAMETHROWER",   6, 32,   1, 0.20f, 210, 120,1.8f,  480,  PR_FLAME,  10, 1, S_FLAME,  0.6f, 0.5f, 3, 0xFF8020},
 {"GRENADE LAUNCHER",90,1.5f,1, 0.03f, 300, 4,  1.9f,  28,   PR_GRENADE,200, 0, S_GLAUNCH,3.0f, 0.95f,3, 0xC0FF60},
 {"MINIGUN",       11, 26,   1, 0.13f, 640, 240,3.0f,  720,  PR_BULLET, 35, 0, S_MINIGUN,1.6f, 0.9f, 4, 0xFFF0A0},
 {"ROCKET LAUNCHER",130,1.0f,1, 0.0f,  200, 1,  1.1f,  20,   PR_ROCKET, 250,0, S_ROCKET, 4.0f, 2.0f, 4, 0xFF9040},
 {"RAILGUN",       160, 0.95f,1,0.0f,  0,   3,  1.7f,  27,   PR_RAIL,   200,99,S_RAIL,   7.0f, 0,    4, 0x60C0FF},
 {"SOUL REAPER",   38, 4.5f, 1, 0.12f, 260, 12, 1.4f,  84,   PR_SKULL,  80, 0, S_SOUL,   2.0f, 2.2f, 5, 0x80FF90},
};
/* variants: name dmg rate spread mag reload | light scope supp drum short | barrel-length std(acts bitmask) */
static const WVar wvars[NW][NVAR]={
 /* PISTOL */ {{"PISTOL",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"COLT 1911",1.12f,0.9f,0.6f,0.67f,1, 0,0,0,0,0, 1.05f,2},{"MAKAROV PM",0.95f,1.05f,1,0.67f,0.95f, 0,0,0,0,0, 0.9f,4},
              {"TAC PISTOL",1,1,1,1.25f,1.05f, 1,0,0,0,0, 1.05f,0},{"SILENCED 9MM",0.92f,1,0.9f,1,1, 0,0,1,0,0, 1.4f,0},{"SNUB REVOLVER",1.25f,0.8f,1.2f,0.5f,1.15f, 0,0,0,0,1, 0.7f,0}},
 /* SMG */    {{"UZI",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"MAC-10",0.9f,1.2f,1.3f,1,0.95f, 0,0,0,0,1, 0.8f,0},{"MP5",1.02f,0.95f,0.75f,0.94f,1, 0,0,0,0,0, 1.15f,2},
              {"MP5 TACTICAL",1.02f,0.95f,0.75f,0.94f,1.05f, 1,0,0,0,0, 1.15f,0},{"PPSH-41",0.95f,1.1f,1.15f,2.2f,1.3f, 0,0,0,1,0, 1.25f,4},{"KEDR",0.92f,1.08f,0.95f,0.94f,0.9f, 0,0,1,0,0, 1.0f,0}},
 /* PUMP */   {{"PUMP SHOTGUN",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"FIELD PUMP",1.03f,0.95f,0.85f,1,1.05f, 0,0,0,0,0, 1.15f,2},{"TOZ-194",1,1,0.95f,1.17f,1, 0,0,0,0,0, 1.05f,4},
              {"COMBAT SHOTGUN",0.97f,1.05f,1,1.34f,1.1f, 1,0,0,0,0, 1.05f,0},{"SHORT PUMP",1,1.1f,1.25f,0.84f,0.95f, 0,0,0,0,1, 0.8f,0},{NULL}},
 /* BREAK */  {{"SAWED-OFF",1,1,1.4f,1,1, 0,0,0,0,1, 0.7f,1},{"DOUBLE BARREL",1.05f,0.95f,0.7f,1,1.05f, 0,0,0,0,0, 1.2f,2},{"IZH-43",1.02f,1,0.85f,1,1, 0,0,0,0,0, 1.1f,4},
              {"COACH GUN",1.08f,0.95f,0.9f,1,1.1f, 0,0,0,0,0, 1.0f,0},{"STUB GUN",0.95f,1.08f,1.6f,1,0.9f, 0,0,0,0,1, 0.55f,0},{NULL}},
 /* RIFLE */  {{"AK-47",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"AKS-74U",0.88f,1.15f,1.35f,1,0.95f, 0,0,0,0,1, 0.7f,0},{"AK + LIGHT",1,1,0.95f,1,1.05f, 1,0,0,0,0, 1.0f,0},
              {"AKM",1.03f,0.98f,0.92f,1,1, 0,0,0,0,0, 1.0f,4},{"RPK",1,0.95f,0.85f,1.5f,1.3f, 0,0,0,1,0, 1.25f,0},{"AR-15",0.95f,1.02f,0.8f,1,0.95f, 0,1,0,0,0, 1.05f,2},
              {"SVD DRAGUNOV",4.2f,0.13f,0.15f,0.34f,1.3f, 0,1,0,0,0, 1.55f,0}},
 /* REVOLVER*/{{".357 MAGNUM",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{".44 RANCHER",1.1f,0.9f,0.8f,1,1.05f, 0,0,0,0,0, 1.4f,2},{"NAGANT M1895",0.9f,1.05f,1,1.17f,1.1f, 0,0,0,0,0, 1.1f,4},
              {"HUNTER SCOPE",1.05f,0.85f,0.5f,1,1.1f, 0,1,0,0,0, 1.5f,0},{"BULLDOG",1.15f,0.95f,1.3f,0.84f,1, 0,0,0,0,1, 0.65f,0},{NULL}},
 /* SAW */    {{"CHAINSAW",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"RUSTY SAW",1.1f,0.95f,1,0.9f,1, 0,0,0,0,0, 1.0f,2},{"DRUZHBA-4",1.05f,1,1,1.1f,1, 0,0,0,0,0, 1.15f,4},
              {"BLOOD SAW",1.08f,1.05f,1,0.9f,1, 0,0,0,0,0, 1.1f,0},{NULL}},
 /* FLAMER */ {{"FLAMETHROWER",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"CROP DUSTER",0.95f,1,1.2f,1.2f,1, 0,0,0,0,0, 1.15f,2},{"LPO-50",1.1f,1,0.9f,0.8f,1.1f, 0,0,0,0,0, 1.05f,4},{NULL}},
 /* GL */     {{"GRENADE LAUNCHER",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"M79 THUMPER",1.15f,1.05f,0.9f,0.25f,0.55f, 0,0,0,0,0, 1.0f,2},{"GP-25",1.05f,1.1f,1,0.25f,0.5f, 0,0,0,0,1, 0.7f,4},
              {"DRUM GL",0.95f,1,1,1.5f,1.3f, 0,0,0,1,0, 1.0f,0},{NULL}},
 /* MINIGUN */{{"MINIGUN",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"GATLING",1.12f,0.85f,1.05f,1,1, 0,0,0,0,0, 1.1f,2},{"YAKB-12.7",1.1f,0.9f,0.95f,1,1.05f, 0,0,0,0,0, 1.05f,4},
              {"BUZZ GUN",0.92f,1.15f,1.2f,1,1, 0,0,0,0,0, 0.9f,0},{NULL}},
 /* ROCKET */ {{"ROCKET LAUNCHER",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"BAZOOKA",1.1f,0.95f,1,1,1.1f, 0,0,0,0,0, 1.15f,2},{"RPG-7",1.05f,1,1,1,0.95f, 0,0,0,0,0, 0.95f,4},
              {"TWIN TUBE",0.9f,1,1.1f,2,1.4f, 0,0,0,0,0, 1.0f,0},{NULL}},
 /* RAIL */   {{"RAILGUN",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"COILGUN",0.9f,1.1f,1,1,0.95f, 0,0,0,0,0, 1.0f,2},{"GAUSS-M",1.08f,0.92f,1,1,1.05f, 0,1,0,0,0, 1.1f,4},{NULL}},
 /* REAPER */ {{"SOUL REAPER",1,1,1,1,1, 0,0,0,0,0, 1.0f,1},{"RAD CASTER",0.95f,1.05f,1,1,1, 0,0,0,0,0, 1.0f,2},{"DEEP RELIC",1.05f,0.95f,1,1,1, 0,0,0,0,0, 1.0f,4},
              {"BONE WAND",0.9f,1.1f,1.1f,1,0.95f, 0,0,0,0,1, 0.8f,0},{NULL}},
};
static const u32 paints[NPAINT]={0x2A2A30,0x4A5034,0x8A7A5A,0x9A9AA4,0x6A4A2A,0x7A2020,0xA88838};
static int nvars(int c){ int n=0; while(n<NVAR && wvars[c][n].name) n++; return n; }
static int std_var(int c,int act){ int n=nvars(c); for(int i=0;i<n;i++) if(wvars[c][i].std&(1<<act)) return i; return 0; }

/* melee weapons: name dmg-mult handle-length head-type handle-col head-col */
typedef struct { const char *name; float dmg, len; int head; u32 hc, mc; } MeleeDef;
static const MeleeDef mwd[MW_COUNT]={
 {"BAT",1.0f,9,1,0x6A4A2A,0x7A5A32},{"PIPE",0.95f,9,0,0x707078,0x707078},{"WRENCH",1.0f,8,2,0x606068,0x808088},{"HAMMER",1.05f,7,3,0x5A3A22,0x505058},
 {"CROWBAR",1.0f,9,4,0x5A1A1A,0x601818},{"MACHETE",1.1f,4,5,0x3A2A1A,0xB8B8C0},{"KNIFE",0.9f,3,6,0x202020,0xC0C0C8},{"PITCHFORK",1.05f,12,7,0x6A4A2A,0x707078},
 {"AXE",1.12f,9,8,0x6A4A2A,0x9A9AA0},{"SHOVEL",1.0f,10,9,0x6A4A2A,0x5A5A60},{"SICKLE",1.0f,4,10,0x5A3A22,0xA0A0A8},{"SLEDGE",1.15f,11,11,0x6A4A2A,0x404048},
 {"BATON",0.95f,7,0,0x101012,0x101012},{"PICKAXE",1.1f,9,12,0x6A4A2A,0x606068},{"BONE SPEAR",1.05f,13,13,0xC8C0A8,0xE8E0D0},{"BONE BLADE",1.08f,5,5,0xA89878,0xE0D8C8},
 {"CHAINSAW",1.0f,10,14,0xC09020,0x707078},{"DRILL",1.0f,10,15,0xB8A020,0x808088} };
static const int mpools[7][8]={ {MW_BAT,MW_PIPE,MW_WRENCH,MW_HAMMER,MW_CROWBAR,MW_MACHETE,MW_KNIFE,-1}, {MW_PITCHFORK,MW_AXE,MW_SHOVEL,MW_SICKLE,MW_MACHETE,MW_SLEDGE,MW_HAMMER,-1},
  {MW_BATON,MW_BATON,MW_PIPE,-1}, {MW_PICKAXE,MW_SHOVEL,MW_SLEDGE,MW_WRENCH,MW_HAMMER,-1}, {MW_SPEAR,MW_BONEBLADE,-1}, {MW_CHAINSAW,-1}, {MW_DRILL,-1} };

/* name act look outfit hp speed r atk range cd dmg blood score lmin lmax super c1 c2 c3 wcls melee armor faction shield peak spread rar */
static const EnemyDef ed[NE]={
 /* ---- ACT I: the ghetto, bleeding into hell ---- */
 {"THUG",        0,LK_HUMAN,OF_THUG,   32, 74, 6, A_MELEE,   15, 0.75f,12, B_RED,   100,1,7, 0, 0x50525A,0x2A2A30,0x1A1410,-1,MP_STREET,1.0f,1,0, 1,4,1.0f},
 {"BANGER",      0,LK_HUMAN,OF_GANG,   28, 58, 6, A_PISTOL, 175, 1.15f,10, B_RED,   120,1,8, 0, 0x8A1C1C,0x2A2E44,0x101010,W_PISTOL,-1,1.0f,1,0, 1,4,1.0f},
 {"SHOTGUNNER",  0,LK_HUMAN,OF_GANG,   42, 52, 6, A_SHOTGUN,115, 1.6f,  7, B_RED,   150,1,8, 0, 0x3A4A2A,0x30302A,0x403020,W_PUMP,-1,1.0f,1,0, 2,4,0.8f},
 {"SPRAYER",     0,LK_HUMAN,OF_GANG,   32, 60, 6, A_SMG,    155, 2.3f,  6, B_RED,   150,2,8, 0, 0x2050A0,0x202024,0x101010,W_UZI,-1,1.0f,1,0, 3,4,0.7f},
 {"PITBULL",     0,LK_DOG,  OF_NONE,   22,138, 5, A_MELEE,   12, 0.5f,  9, B_RED,    80,1,6, 0, 0x7A6A5A,0xD8C8B8,0x302020,-1,-1,1.0f,1,0, 2,3,0.7f},
 {"JUNKIE",      0,LK_HUMAN,OF_JUNKIE, 24, 78, 6, A_MOLOTOV,145, 2.6f, 14, B_RED,   130,2,7, 0, 0x6A5A3A,0x3A3A40,0x605040,-1,-1,1.0f,1,0, 3,3,0.6f},
 {"ENFORCER",    0,LK_BRUTE,OF_BRUTE, 150, 44, 9, A_SHOTGUN,120, 1.4f,  9, B_RED,   300,3,9, 0, 0x202020,0x18181C,0x0A0A0A,W_SAWED,-1,0.7f,1,0, 5,4,0.35f},
 {"SNIPER",      0,LK_HUMAN,OF_GANG,   30, 46, 6, A_SNIPER, 330, 3.2f, 34, B_RED,   200,3,8, 0, 0x2A3A2A,0x22261E,0x1A1A1A,W_AK,-1,1.0f,1,0, 4,3,0.35f},
 {"ROTTER",      0,LK_ZOMBIE,OF_NONE,  55, 38, 6, A_MELEE,   15, 0.9f, 14, B_DARK,  120,3,9, 1, 0x4A5A3A,0x3A3028,0x2A2418,-1,-1,1.0f,1,0, 7,4,1.0f},
 {"CULTIST",     0,LK_CULTIST,OF_NONE, 42, 52, 6, A_FIREBALL,185,2.0f, 14, B_RED,   180,4,9, 1, 0x4A0A10,0x1A0608,0xFF4020,-1,-1,1.0f,1,0, 7,3,0.8f},
 {"CRAWLER",     0,LK_CRAWLER,OF_NONE, 26,118, 5, A_LEAP,    80, 1.5f, 14, B_DARK,  140,4,9, 1, 0xC8B8A8,0x8A6A5A,0x501010,-1,-1,1.0f,1,0, 7,3,0.8f},
 {"BLOATER",     0,LK_BLOATER,OF_NONE, 60, 34,10, A_EXPLODE, 24, 1.0f, 42, B_GREEN, 160,4,9, 1, 0x8A9A5A,0xC0C060,0x506020,-1,-1,1.0f,1,0, 7,3,0.6f},
 {"GHOUL",       0,LK_GHOUL,OF_NONE,   46,108, 6, A_MELEE,   17, 0.5f, 12, B_DARK,  160,5,9, 1, 0x7A7A80,0x4A4A50,0x101010,-1,-1,1.0f,1,0, 8,3,0.7f},
 {"HELLHOUND",   0,LK_HOUND,OF_NONE,   52,142, 6, A_BREATH,  60, 2.2f,  5, B_ORANGE,200,6,9, 1, 0x1A1010,0x401010,0xFF6020,-1,-1,1.0f,1,0, 9,3,0.6f},
 {"IMP",         0,LK_IMP,  OF_NONE,   46, 82, 6, A_TELEFIRE,210,1.9f, 15, B_ORANGE,220,6,9, 1, 0xA02018,0x601010,0xFFD040,-1,-1,1.0f,1,0, 9,3,0.7f},
 {"WRAITH",      0,LK_WRAITH,OF_NONE,  62, 62, 7, A_MELEE,   17, 1.0f, 20, B_BLACK, 250,6,9, 1, 0x202430,0x0A0A10,0x80E0FF,-1,-1,1.0f,1,0, 9,3,0.5f},
 {"BROODMOTHER", 0,LK_SPIDER,OF_NONE,  95, 66, 9, A_ACID,   155, 1.8f, 10, B_GREEN, 260,6,9, 1, 0x8A3040,0x501820,0xFFE040,-1,-1,1.0f,1,0, 9,3,0.45f},
 {"WATCHER",     0,LK_EYE,  OF_NONE,   85, 32, 9, A_LASER,  230, 3.4f, 34, B_RED,   280,6,9, 1, 0xE8E0D0,0xA02020,0x40FF60,-1,-1,1.0f,1,0, 9,3,0.4f},
 {"HELL KNIGHT", 0,LK_DEMON,OF_NONE,  300, 56,12, A_CHARGE,  30, 2.5f, 30, B_ORANGE,450,7,9, 1, 0x6A2A1A,0x3A120A,0xFFB040,-1,-1,0.8f,1,0, 9,2,0.25f},
 {"LOST SOUL",   0,LK_SKULL,OF_NONE,   18,150, 5, A_KAMIKAZE,18, 1.0f, 24, B_BONE,  100,6,9, 1, 0xE8E0C8,0xFF8020,0xFF2010,-1,-1,1.0f,1,0, 9,3,0.6f},
 /* ---- ACT II: the holler - rednecks, then mutants, then the special forces sent to clean up ---- */
 {"REDNECK",     1,LK_HUMAN,OF_REDNECK,40, 56, 6, A_SHOTGUN,115, 1.5f,  7, B_RED,   140,1,6, 0, 0x8A2A20,0x2A3A5A,0x000000,W_SAWED,-1,1.0f,1,0, 1.5f,2.5f,1.0f},
 {"HILLBILLY",   1,LK_HUMAN,OF_FARMER, 38, 78, 6, A_MELEE,   16, 0.8f, 14, B_RED,   110,1,6, 0, 0x6A5A3A,0x4A4A6A,0x000000,-1,MP_FARM,1.0f,1,0, 2,2.5f,1.0f},
 {"HUNTER",      1,LK_HUMAN,OF_HUNTER, 30, 46, 6, A_SNIPER, 330, 3.2f, 32, B_RED,   200,2,7, 0, 0x4A5A2A,0x3A3A2A,0x000000,W_MAGNUM,-1,1.0f,1,0, 3,2.5f,0.55f},
 {"MOONSHINER",  1,LK_HUMAN,OF_REDNECK,26, 76, 6, A_MOLOTOV,145, 2.6f, 14, B_RED,   120,1,6, 0, 0x5A4A3A,0x3A3020,0x000000,-1,-1,1.0f,1,0, 2,2.5f,0.65f},
 {"COONHOUND",   1,LK_DOG,  OF_NONE,   24,140, 5, A_MELEE,   12, 0.5f,  9, B_RED,    80,1,6, 0, 0x5A3A20,0x1A1410,0x302020,-1,-1,1.0f,1,0, 2,2.5f,0.7f},
 {"SKINNER",     1,LK_BRUTE,OF_FARMER,170, 52, 9, A_MELEE,   20, 1.1f, 24, B_RED,   320,3,7, 0, 0x6A5A40,0x3A3028,0x000000,-1,MP_SAW,0.8f,1,0, 4,2,0.35f},
 {"TOXIC MUTANT",1,LK_MUTANT,0,        52, 72, 6, A_MELEE,   16, 0.8f, 15, B_GREEN, 140,3,9, 1, 0x7A9A5A,0x4A5A30,0xC0FF40,-1,-1,1.0f,1,0, 6,2.5f,1.0f},
 {"SPITTER",     1,LK_MUTANT,1,        44, 55, 6, A_ACID,   150, 1.9f, 10, B_GREEN, 170,3,9, 1, 0x9AA060,0x504030,0xE0FF40,-1,-1,1.0f,1,0, 6,2.5f,0.7f},
 {"TUMOR",       1,LK_BLOATER,OF_NONE, 64, 34,10, A_EXPLODE, 24, 1.0f, 42, B_GREEN, 160,4,9, 1, 0xA0A050,0xD0C060,0x606020,-1,-1,1.0f,1,0, 6,2.5f,0.5f},
 {"MUTANT HOG",  1,LK_HOG,  OF_NONE,   95, 72, 9, A_CHARGE,  30, 2.2f, 24, B_RED,   260,4,9, 1, 0x8A6A60,0x5A3A30,0xC0FF40,-1,-1,1.0f,1,0, 6.5f,2.5f,0.55f},
 {"RAD ROACH",   1,LK_BUG,  OF_NONE,   16,145, 4, A_MELEE,   10, 0.5f,  7, B_GREEN,  60,3,9, 1, 0x5A3A20,0x2A1A10,0xC0FF40,-1,-1,1.0f,1,0, 6,3,0.8f},
 {"GLOWER",      1,LK_MUTANT,2,       230, 56,11, A_CHARGE,  30, 2.4f, 28, B_GREEN, 420,6,9, 1, 0x6A8A4A,0x3A4A2A,0x80FF40,-1,-1,0.85f,1,0, 8,2,0.35f},
 {"OPERATOR",    1,LK_HUMAN,OF_SOLDIER,55, 64, 6, A_SMG,    175, 1.9f,  8, B_RED,   260,7,9, 0, 0x2A3020,0x22281C,0x000000,W_AK,-1,0.85f,FAC_SF,0, 8.5f,1.5f,1.0f},
 {"SF HEAVY",    1,LK_BRUTE,OF_SOLDIER,170,44, 9, A_SMG,    170, 2.6f,  7, B_RED,   380,7,9, 0, 0x2A3020,0x22281C,0x000000,W_MINIGUN,-1,0.75f,FAC_SF,0, 9,1.5f,0.4f},
 {"GRENADIER",   1,LK_HUMAN,OF_SOLDIER,50, 60, 6, A_GRENADE,170, 2.4f, 35, B_RED,   280,7,9, 0, 0x2A3020,0x22281C,0x000000,W_GL,-1,0.9f,FAC_SF,0, 9,1.5f,0.5f},
 /* ---- ACT III: the deep - militsiya, miners, then what lives under the mines ---- */
 {"MILITSIYA",   2,LK_HUMAN,OF_COP,    30, 58, 6, A_PISTOL, 170, 1.2f, 10, B_RED,   120,1,4, 0, 0x4A5060,0x2A2E38,0x000000,W_PISTOL,-1,1.0f,1,0, 1.5f,2,1.0f},
 {"OMON",        2,LK_HUMAN,OF_RIOT,   75, 56, 6, A_MELEE,   16, 0.9f, 15, B_RED,   180,1,5, 0, 0x2A3038,0x1A1E24,0x000000,-1,MP_POLICE,1.0f,1,1, 2,2,0.7f},
 {"SERGEANT",    2,LK_HUMAN,OF_COP,    42, 58, 6, A_SMG,    160, 2.2f,  7, B_RED,   160,1,5, 0, 0x4A5060,0x2A2E38,0x000000,W_AK,-1,1.0f,1,0, 2.5f,2,0.8f},
 {"POLICE DOG",  2,LK_DOG,  OF_NONE,   24,140, 5, A_MELEE,   12, 0.5f,  9, B_RED,    80,1,4, 0, 0x6A4A28,0x1A1410,0x302020,-1,-1,1.0f,1,0, 2,2,0.55f},
 {"MARKSMAN",    2,LK_HUMAN,OF_COP,    30, 46, 6, A_SNIPER, 330, 3.2f, 34, B_RED,   210,2,4, 0, 0x3A4450,0x2A2E38,0x000000,W_MAGNUM,-1,1.0f,1,0, 3,1.5f,0.4f},
 {"MINER",       2,LK_HUMAN,OF_MINER,  46, 68, 6, A_MELEE,   16, 0.8f, 14, B_RED,   130,3,6, 0, 0x3A3A34,0x2A2A28,0x000000,-1,MP_MINE,1.0f,1,0, 4.5f,1.2f,1.0f},
 {"DYNAMITER",   2,LK_HUMAN,OF_MINER,  38, 60, 6, A_GRENADE,160, 2.6f, 30, B_RED,   160,3,6, 0, 0x4A3A2A,0x2A2A28,0x000000,-1,-1,1.0f,1,0, 4.5f,1.2f,0.6f},
 {"DRILLER",     2,LK_BRUTE,OF_MINER, 180, 52, 9, A_CHARGE,  30, 2.4f, 26, B_RED,   340,4,6, 0, 0x3A3A34,0x2A2A28,0x000000,-1,MP_DRILL,0.85f,1,0, 5,1,0.35f},
 {"BURROWER",    2,LK_CRAWLER,OF_NONE, 30,120, 5, A_LEAP,    80, 1.5f, 14, B_DARK,  150,4,9, 1, 0xB8B0A8,0x6A6058,0x80C0FF,-1,-1,1.0f,1,0, 6,1.5f,1.0f},
 {"PALE ONE",    2,LK_CHUD, OF_NONE,   48,100, 6, A_MELEE,   16, 0.55f,13, B_DARK,  160,4,9, 1, 0xD0D0C8,0x8A8A88,0x000000,-1,-1,1.0f,1,0, 6,1.5f,1.0f},
 {"SPORELING",   2,LK_SPORE,OF_NONE,   55, 40, 8, A_ACID,   150, 2.0f, 10, B_GREEN, 180,5,9, 1, 0x8A7A5A,0xC0A060,0x80FFD0,-1,-1,1.0f,1,0, 6,1.5f,0.6f},
 {"DEEP STALKER",2,LK_WRAITH,OF_NONE,  62, 64, 7, A_MELEE,   17, 1.0f, 20, B_BLACK, 250,6,9, 1, 0x1A2430,0x0A1018,0x40FFC0,-1,-1,1.0f,1,0, 8,1.5f,0.5f},
 {"DEEP WARRIOR",2,LK_UNDERLING,OF_WARRIOR,80,66,7,A_SPEAR,  180, 1.8f, 16, B_DARK,  260,6,9, 1, 0x9AA0A8,0xD8D0B8,0x40E0FF,-1,MP_TRIBAL,0.9f,1,0, 8,1.5f,1.0f},
 {"DEEP PRIEST", 2,LK_UNDERLING,OF_PRIEST,60,50,6, A_FIREBALL,190,2.0f, 14, B_DARK,  240,7,9, 1, 0x8A90A0,0x302838,0x60FFE0,-1,-1,1.0f,1,0, 8.5f,1.5f,0.6f},
 {"BROOD BEAST", 2,LK_BEAST,OF_NONE,  260, 60,12, A_CHARGE,  30, 2.4f, 30, B_DARK,  450,7,9, 1, 0x5A6070,0x2A3038,0x40E0FF,-1,-1,0.85f,1,0, 8.5f,1.5f,0.35f},
};

/* bosses: slot 1/2/3 = levels 3/6/9 of their act */
static const char *boss_names[NBOSS]={"DON MARROW","THE BUTCHER","THE MOTHER","THE PREACHER","BAAL","BIG DADDY HOGG","THE HUSK","COLONEL KRAUSE","MAJOR VOLKOV","THE FOREMAN","THE PALE KING"};
static const char *boss_subs[NBOSS]={"KINGPIN OF THE GUTTER","HE TAKES THE CHOICE CUTS","SHE WHO BIRTHS THE ROT","HIS SERMON IS FIRE","LORD OF THE NINTH CIRCLE",
  "PATRIARCH OF THE HOLLER","WHAT THE CHEMICALS MADE","CLEANUP CREW COMMANDER","THE LAW OF THE BLOCK","HE DUG TOO DEEP","SOVEREIGN OF THE DEEP CITY"};
static const float boss_hp[NBOSS]={2300,2700,3300,2500,4200, 2600,3400,3000, 2500,3300,4400};
static const float boss_r[NBOSS]={13,15,22,12,20, 15,21,13, 13,16,17};
static const int boss_act[NBOSS]={0,0,0,0,0, 1,1,1, 2,2,2};
static const int boss_slot[NBOSS]={1,1,2,2,3, 1,2,3, 1,2,3};
static const int boss_bloodt[NBOSS]={B_RED,B_RED,B_GREEN,B_DARK,B_ORANGE, B_RED,B_GREEN,B_RED, B_RED,B_DARK,B_DARK};
/* generic boss engine for the act II/III bosses */
enum { BA_SPRAY,BA_LOB,BA_SUMMON,BA_CHARGE,BA_FAN,BA_RING,BA_ARTY,BA_SPIKES,BA_TELEPORT,BA_BREATH,BA_SLAM,BA_SPIRAL,BA_ROCKETS,BA_GAS };
typedef struct { int nat; int at[6]; int summon[3]; float speed, pref, melee; int lobtype, ringtype; u32 pcol; } BossAI;
static const BossAI bai[NBOSS]={
 {0},{0},{0},{0},{0},
 /* HOGG    */ {5,{BA_FAN,BA_LOB,BA_SUMMON,BA_CHARGE,BA_SLAM},{24,20,21}, 60,110,24, PR_FRAG,PR_EBULLET,0},
 /* HUSK    */ {5,{BA_RING,BA_BREATH,BA_SUMMON,BA_SPIKES,BA_SLAM},{26,30,28}, 26,0,22, PR_ACID,PR_ACID,0},
 /* KRAUSE  */ {6,{BA_SPRAY,BA_ARTY,BA_SUMMON,BA_LOB,BA_ROCKETS,BA_CHARGE},{32,34,32}, 50,150,20, PR_FRAG,PR_EBULLET,0},
 /* VOLKOV  */ {5,{BA_SPRAY,BA_GAS,BA_SUMMON,BA_FAN,BA_CHARGE},{36,35,37}, 46,130,22, PR_FRAG,PR_EBULLET,0},
 /* FOREMAN */ {5,{BA_CHARGE,BA_SPIKES,BA_SUMMON,BA_SLAM,BA_LOB},{40,41,43}, 52,0,28, PR_FRAG,PR_EBULLET,0},
 /* PALE K. */ {6,{BA_RING,BA_SPIRAL,BA_TELEPORT,BA_SUMMON,BA_SPIKES,BA_BREATH},{44,47,48}, 36,120,24, PR_ACID,PR_ORB,0x40FFD0},
};

enum { H_HAIR,H_CAP,H_BALD,H_VEIL,H_HOOD,H_PONY,H_BEANIE,H_BANDANA,H_COWBOY,H_TRUCKER,H_HELMET,H_POLICECAP,H_USHANKA,H_RIOT,H_MINER,H_MOHAWK,H_BOONIE,H_GASMASK,H_BERET,H_FEDORA,H_LONGHAIR,H_KAMILAVKA };
enum { ACC_NONE,ACC_VEST,ACC_PACK,ACC_CHAIN,ACC_BEARD,ACC_BANDO,ACC_COAT,ACC_APRON };
/* name title desc act mech hp speed w1 w2 abil abildesc cd shirt pants hair skin hat acc */
static const CharDef cd[NCH]={
 {"VIC KOWALSKI","EX-COP","Washed-out detective. Balanced, steady hands.",0,0,100,96,W_PISTOL,W_PUMP,"BULLET TIME","The world slows to a crawl for 5s.",18,0x3A3A50,0x22222A,0x2A1A10,0xD0A080,H_FEDORA,ACC_COAT},
 {"ROSA DIAZ","STREET RAZOR","Fast, fragile. Dashes recharge quicker.",0,1,75,114,W_PISTOL,W_UZI,"BLADE DANCE","Blink between up to 5 enemies, slicing them apart.",11,0x701830,0x18181C,0x101010,0xB07850,H_PONY,ACC_NONE},
 {"BIG TANK","BOUNCER","Built like a wall. Slow, huge health.",0,2,155,82,W_PISTOL,W_SAWED,"RAGE","7s: double damage, take 60% less, kicks crush.",20,0x1A1A1A,0x2A2A30,0x050505,0x7A5038,H_BALD,ACC_CHAIN},
 {"SISTER ASH","EXORCIST","+40% damage against the unholy.",0,3,90,96,W_MAGNUM,W_PISTOL,"HOLY NOVA","Burst of holy fire. Heals you, purges projectiles.",14,0x101014,0x0A0A0C,0xE8E8E8,0xE0B898,H_VEIL,ACC_NONE},
 {"JUNE CALLOWAY","HUNTRESS","Grew up shooting what moved in the holler.",1,0,95,100,W_MAGNUM,W_PUMP,"DEAD EYE","Time crawls for 5s while you line up shots.",18,0x6A4A30,0x2A3A5A,0x8A5A30,0xE0B090,H_COWBOY,ACC_BANDO},
 {"CODY","FERAL KID","Raised by the woods. Quick and mean.",1,1,75,116,W_PISTOL,W_UZI,"MACHETE FRENZY","Leap between up to 5 enemies, hacking them apart.",11,0x5A6A3A,0x3A3020,0x5A3A1A,0xC89060,H_BANDANA,ACC_NONE},
 {"BILLY-RAY","MOONSHINER","Three hundred pounds of bad decisions.",1,2,155,82,W_PISTOL,W_SAWED,"MOONSHINE RAGE","7s: double damage, take 60% less, kicks crush.",20,0x8A2A20,0x2A3A5A,0x3A2A1A,0xD09070,H_TRUCKER,ACC_BEARD},
 {"SISTER MAE","SNAKE PREACHER","+40% damage against the unholy.",1,3,90,96,W_MAGNUM,W_PISTOL,"HOLY FIRE","Burst of holy fire. Heals you, purges projectiles.",14,0xE8E0D0,0x3A3A40,0x8A6A3A,0xE8C0A0,H_LONGHAIR,ACC_NONE},
 {"SASHA ORLOV","EX-MILITSIYA","Quit the force the day the mine went quiet.",2,0,100,96,W_PISTOL,W_PUMP,"FOCUS","The world slows to a crawl for 5s.",18,0x3A4040,0x22262A,0x2A2A2A,0xD8B090,H_USHANKA,ACC_COAT},
 {"ANYA VOLKOVA","GYMNAST","Fast, fragile. Dashes recharge quicker.",2,1,75,116,W_PISTOL,W_UZI,"BLADE WALTZ","Blink between up to 5 enemies, slicing them apart.",11,0x2A3A8A,0x1A1A2A,0xC0A060,0xF0D0B0,H_PONY,ACC_NONE},
 {"MISHA","MINER","Twenty years underground. Hits like a drill.",2,2,155,82,W_PISTOL,W_SAWED,"SHOCK WORK","7s: double damage, take 60% less, kicks crush.",20,0x3A3A34,0x2A2A28,0x2A2018,0xC89878,H_MINER,ACC_BEARD},
 {"FATHER GRIGORY","PRIEST","+40% damage against the unholy.",2,3,90,96,W_MAGNUM,W_PISTOL,"CENSER BLAST","Burst of holy fire. Heals you, purges projectiles.",14,0x0A0A0C,0x0A0A0C,0x6A6A6A,0xE0C0A0,H_KAMILAVKA,ACC_BEARD},
};
static const PerkDef pd[NPERK]={
 {"THICK SKIN","+30 max health, full heal"},
 {"TRIGGER HAPPY","+15% fire rate"},
 {"HOLLOW POINTS","+18% damage"},
 {"FLEET FEET","+10% move speed"},
 {"DEEP POCKETS","+50% max ammo, refill"},
 {"VAMPIRE","Kills heal 2 health"},
 {"FAST HANDS","Reload 30% faster"},
 {"COMBUSTION","Kills have 15% chance to explode"},
 {"DASH MASTER","Dash cooldown -35%"},
 {"BLOODLUST","Combo timer +60%"},
 {"DEMOLITION","+2 grenades, +30% blast radius"},
 {"RICOCHET","Bullets bounce off walls once"},
 {"SECOND WIND","Cheat death once"},
 {"EXECUTIONER","+60% damage to enemies below 30% health"},
 {"ADRENALINE","Each kill cuts ability cooldown by 1s"},
 {"SCAVENGER","Enemies drop pickups 50% more often"},
 {"STEEL TOES","Kicks deal 3x damage, cooldown -30%"},
 {"THORNS","Melee attackers take 20 damage"},
 {"LUCKY STAR","12% chance to shrug off a hit"},
 {"MAGNET","Pickups fly to you from 2.5x as far"},
 {"EXTENDED MAGS","+30% magazine size"},
 {"BERSERKER","+40% damage while below 40% health"},
 {"BLOOD BANK","Health pickups heal 60% more"},
 {"MARKSMAN","-35% spread, +25% bullet speed"},
 {"HOT LEAD","Bullets have 12% chance to ignite"},
 {"LONG DASH","Dashes go 40% further, longer i-frames"},
};
/* name sub | dmg_in ehp ecount erate ebspd kneed heal amb_lo amb_hi | cont ckact | score */
static const DiffDef dd[NDIFF]={
 {"BABY'S FIRST GUTTER","FOR THOSE WHO STILL NEED THE PACIFIER",            0.5f,0.8f,0.8f,0.77f,0.85f,0.6f,1.3f,40,50, -1,0, 0.5f},
 {"GROWN-ASS MAN","THE GUTTER AS IT WAS MEANT TO BLEED",                    1.0f,1.0f,1.0f,1.0f, 1.0f, 0.7f,1.0f,28,40, -1,0, 1.0f},
 {"FUCKING HELL","THEY HIT HARDER, THERE ARE MORE. 3 RETRIES PER ACT",       1.5f,1.2f,1.2f,1.18f,1.1f, 0.7f,0.8f,22,32,  3,0, 1.5f},
 {"YOU'LL FUCKING REGRET THIS","NO MERCY. CHECKPOINTS ONLY AT THE START OF AN ACT",2.0f,1.4f,1.4f,1.43f,1.2f,0.8f,0.6f,16,26, -1,1, 2.5f},
};
#define DF (&dd[g.diff])
static const char *act_names[NACT]={"THE GUTTER","THE HOLLER","THE DEEP"};
static const char *level_names[NACT][9]={
 {"THE PROJECTS","RAT ALLEY","CROWN OF THE BLOCK","THE PITS","SEWER CHURCH","MEAT DISTRICT","BLEEDING BLOCKS","THE BURNING GHETTO","GUTTER HELL"},
 {"DEAD MAN'S HOLLER","CORNROW CROSSING","HOGG FARM","RUNOFF CREEK","THE GLOWING FIELDS","THE HUSK PIT","QUARANTINE LINE","BURN ZONE","OPERATION SCOURGE"},
 {"BLOCK 17","FACTORY NO. 9","THE PRECINCT","SHAFT 4","THE DEEP SEAM","THE HOLLOW","STONE STREETS","TEMPLE OF EYES","THE PALE THRONE"}};
static const char *graffiti_early[]={"666","KILL","RIP","NO GOD","EAT","GUTTER","CREW","X13","PAIN","WAKE UP","SINNERS","F THE LAW","REPENT","THEY WATCH","SUBMIT","DOOM","LOST","OBEY","NO FUTURE"};
static const char *graffiti_late[]={"HE IS COMING","FEED","NO EXIT","BURN","FLESH","BLEED","HAIL","OPEN WIDE","WE SEE U","DIE","666","ALL DIE","FOREVER","PRAY","TEETH"};
static const char *graffiti_rural[]={"KEEP OUT","NO TRESPASSING","PRAISE HIM","STAY INSIDE","QUARANTINE","THEY CHANGED","BURN IT","BIOHAZARD","HELP US","GOD IS DEAD","HOGG LAND","DONT DRINK","SHOOT ON SIGHT","GLOWING"};
static const char *graffiti_soviet[]={"KINO","TSOI ZHIV","CCCP","MIR TRUD MAI","GLORY TO LABOR","DO NOT ENTER","SHAFT 4","DIG DEEPER","THEY LISTEN","GO HOME","ZENIT","SPARTAK","WHO IS BELOW","NO RETURN"};
static const char *neon_words[]={"LIQUOR","XXX","PAWN","MOTEL","OPEN 24","BAR","CHECKS","GIRLS","GUNS","BAIL"};
static const char *neon_soviet[]={"GASTRONOM","APTEKA","KINO","PIVO","HLEB","BANYA","VODKA","MOLOKO"};
