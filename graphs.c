/* graphs.c - Re-Vision 3.5: the match report (graphs at the end of a match)
 *
 * The game keeps a history of only a few statistics (army size, citizens, ages), so Re-Vision records
 * its own: every 10 seconds of game time, for every player, the game's counters (EEPlayerStatistics
 * at player + 0x4a8, see matchinfo.c) - resources gathered, units killed and lost, buildings razed and
 * lost, army, citizens, ages, research, wonders - and the score. In multiplayer every PC runs the same
 * game, so every player's numbers are there on every PC.
 *
 * The score is the game's own (Post Game Statistics, Summary page), worked out the same way the game
 * does it at the end of a match (0x52f853), so the graph shows what the score was at each moment:
 *   Military  = 10 x army + 20 x units killed + 20 x conversions + 50 x buildings razed
 *               - 5 x units lost - 15 x buildings lost
 *   Economy   = food, wood, stone / 10 + gold, iron / 8 + resources gathered / 4
 *   Society   = 10 x citizens + 2 x research + 100 x heroes + 500 x wonders
 *   Age       = for each sample of the ages series: match length / its time x ages advanced x 100
 * At the end the game's own final numbers (the Post Game Statistics data, 0x9183dc) replace the last
 * point, and give the players' names and who lost.
 *
 * A saved game started part way: the army, citizens and ages before it come from the game's own
 * history; the rest is recorded from the moment the game was loaded.
 *
 * When the game opens its Post Game Statistics (the EEUIEPGSEOpen event), the match report opens
 * over it. "Game statistics" and Continue show the game's own pages; a GRAPHS button in the top-right
 * corner brings the report back. GOG / Gold exe only (the code is checked); [Renderer] MatchReport=0
 * turns it off.
 */
#include "d3d11_backend.h"
#include <stdlib.h>
#include <math.h>
#include <wchar.h>

#define EE_WORLD   0x919774
#define EE_GAME    0x918300     /* the game: players at +0x74, start resources setting +0x4fc */
#define EE_PLAYERS 0x918374
#define EE_ME      0x918e84
#define EE_STATS   0x4a8
#define NP         9            /* player slots 1..8 (0 is nature) */
#define MAXS       3000         /* 3000 samples x 10 s = more than 8 hours */
#define STEP_MS    10000.0f

enum { V_FOOD, V_WOOD, V_GOLD, V_STONE, V_IRON, V_KILLED, V_LOST, V_RAZED, V_BLOST, V_ARMY, V_CITIZENS, V_AGES,
       V_CONV, V_RESEARCH, V_WONDER, V_TRIBUTE, NSER,
       V_MIL = NSER, V_ECO, V_SOC, V_AGESC, V_SCORE, NV };
static const int SERIES[NSER] = { 7, 8, 9, 10, 11, 3, 4, 2, 1, 13, 14, 12, 5, 19, 16, 18 };

typedef struct { float t; int full; int v[NP][NV]; } Sample;   /* full = 0: only army, citizens and ages (from the game's history) */
static Sample *s_samp;
static int s_ns;
static float s_last_ms = -1, s_next_ms;
static void *s_last_world;
static unsigned s_present;              /* bit p: player p took part */
int graphs_player_count(void) { return __builtin_popcount(s_present); }   /* 3.9.7: discord.c */
static int s_start_age = 1;             /* the age that the "ages advanced" counter starts from */
static int s_me;
static char s_name[NP][32];             /* the players' names (the game's statistics keep them) */
static int s_stid[NP];                  /* statistics +0x0c, to find each player in the game's final data */
static int s_final, s_fin_score[NP], s_fin_lost[NP];   /* the game's final numbers (Post Game Statistics) */
static volatile LONG s_open;            /* the report is shown over the game's statistics */
static volatile LONG s_pgs;             /* the game's Post Game Statistics are open */
static volatile LONG s_want_exit;       /* CONTINUE: leave the game's statistics as its own button does */
typedef int (__attribute__((thiscall)) *ev_fn)(void *, void *, void *);
static ev_fn o_open, o_close, o_exit;   /* the events' Execute (this, form, control) */
static void *s_form;                    /* the statistics' form */
static unsigned s_fin_have;

static int s_ok = -1;
static int check_build(void)
{
    if (s_ok >= 0) return s_ok;
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    s_ok = nt->OptionalHeader.ImageBase == 0x400000 && nt->OptionalHeader.SizeOfImage >= 0x682000 &&
           *(WORD *)0x5463e3 == 0x05d9 && *(DWORD *)0x5463e5 == 0x9183c0 &&                 /* F11 clock */
           *(DWORD *)0x834f88 == 0x5d342a && *(DWORD *)0x834f74 == 0x5d4dd8 &&             /* PGS open / close */
           *(DWORD *)0x835618 == 0x5d3143 &&                                                 /* PGS exit */
           *(DWORD *)0x5d53e4 == 0x0378c069 &&                                               /* final data */
           *(DWORD *)0x5d3143 == 0x83ec8b55 && *(WORD *)0x5d3147 == 0x7cec;              /* Exit: no use of its arguments */                                                   /* final data */
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Renderer", "MatchReport", 1, ini)) s_ok = 0;
    ee_log("match report: %s", s_ok ? "on" : "off (MatchReport=0 or another game build)");
    return s_ok;
}

static int readable(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!p || !VirtualQuery(p, &mi, sizeof mi)) return 0;
    if (mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const BYTE *)p + n <= (const BYTE *)mi.BaseAddress + mi.RegionSize;
}
/* statistic k: 24 bytes from +0x18 - the history (value, time ms) at +4 .. +8, the current value at +0x10 */
static int stat_of(BYTE *st, int k) { return *(int *)(st + 24 * k + 0x28); }
static int hist(BYTE *st, int k, const int **e)
{
    BYTE *r = st + 24 * k + 0x18, *b = *(BYTE **)(r + 4), *en = *(BYTE **)(r + 8);
    if (!b || en <= b || (en - b) % 8 || en - b > 8 * 200000 || !readable(b, (size_t)(en - b))) return 0;
    *e = (const int *)b;
    return (int)((en - b) / 8);
}
static int hist_at(BYTE *st, int k, float ms)         /* the value a history had at a moment */
{
    const int *e;
    int n = hist(st, k, &e), v = n ? e[0] : 0;
    for (int i = 0; i < n && e[2 * i + 1] <= ms; i++) v = e[2 * i];
    return v;
}
static BYTE *player(int p)
{
    BYTE *pl = readable((void *)(EE_PLAYERS + 4 * p), 4) ? *(BYTE **)(EE_PLAYERS + 4 * p) : NULL;
    return pl && readable(pl, 0xb10) ? pl : NULL;
}

/* the game's score at this moment (as 0x52f853 works it out at the end) */
static void score(const BYTE *pl, float ms, int *v)
{
    BYTE *st = (BYTE *)pl + EE_STATS;
    v[V_MIL] = 10 * v[V_ARMY] + 20 * v[V_KILLED] + 20 * v[V_CONV] + 50 * v[V_RAZED] - 5 * v[V_LOST] - 15 * v[V_BLOST];
    unsigned f = (unsigned)v[V_FOOD], w = (unsigned)v[V_WOOD], g = (unsigned)v[V_GOLD], s = (unsigned)v[V_STONE], i = (unsigned)v[V_IRON];
    int eco = (int)(f / 10 + w / 10 + s / 10 + (g >> 3) + (i >> 3));
    /* + a quarter of everything gathered (the game takes off what came from elsewhere in its last seconds: a few points) */
    int gathered = v[V_FOOD] + v[V_WOOD] + v[V_GOLD] + v[V_STONE] + v[V_IRON] + v[V_TRIBUTE];
    v[V_ECO] = eco + (gathered > 0 ? gathered / 4 : 0);
    const int *e;
    int n = hist(st, 15, &e), heroes = 0;
    for (int k = 0; k + 1 < n; k++) if ((unsigned)e[2 * k] < (unsigned)e[2 * k + 2]) heroes++;
    v[V_SOC] = 10 * v[V_CITIZENS] + 2 * v[V_RESEARCH] + 100 * heroes + 500 * v[V_WONDER];
    n = hist(st, 12, &e);
    int base = n > 1 ? e[2] : 0, age = 0;
    for (int k = 0; k < n; k++) {
        if (e[2 * k + 1] > ms) break;
        unsigned a = (unsigned)e[2 * k] < (unsigned)base ? (unsigned)base : (unsigned)e[2 * k];
        age += (int)((double)(unsigned)ms / ((double)(unsigned)e[2 * k + 1] + 1) * (a - base) * 100.0 + 0.5);
    }
    v[V_AGESC] = age;
    v[V_SCORE] = v[V_MIL] + v[V_ECO] + v[V_SOC] + v[V_AGESC];
}

/* ------------------------------------------------------------------ recording */
extern int g_epoch;
static Sample *new_sample(void)
{
    if (!s_samp) s_samp = calloc(MAXS, sizeof(Sample));
    if (!s_samp) return NULL;
    if (s_ns >= MAXS) {                                   /* very long match: keep every second sample */
        for (int i = 0; i < MAXS / 2; i++) s_samp[i] = s_samp[2 * i];
        s_ns = MAXS / 2;
    }
    return &s_samp[s_ns];
}
static int take_sample(float ms)                          /* 0: no players (the menus' world) */
{
    Sample *S = new_sample();
    if (!S) return 0;
    memset(S, 0, sizeof *S);
    S->t = ms; S->full = 1;
    unsigned got = 0;
    for (int p = 1; p < NP; p++) {
        BYTE *pl = player(p);
        if (!pl) continue;
        got |= 1u << p;
        BYTE *st = pl + EE_STATS;
        for (int j = 0; j < NSER; j++) S->v[p][j] = stat_of(st, SERIES[j]);
        score(pl, ms, S->v[p]);
        /* the score counts what the game counts (the statistics' values); the graphs show the units there are now
           (the last entries of the game's own history: the values only ever go up for the citizens of a defeated player) */
        const int *e;
        int n = hist(st, 13, &e);
        if (n) S->v[p][V_ARMY] = e[2 * n - 2];
        n = hist(st, 14, &e);
        if (n) S->v[p][V_CITIZENS] = e[2 * n - 2];
        const char *nm = *(const char **)(st + 8);
        if (readable(nm, 1)) {
            int k = 0;
            while (k < 31 && readable(nm + k, 1) && (BYTE)nm[k] >= ' ') { s_name[p][k] = nm[k]; k++; }
            s_name[p][k] = 0;
        }
        s_stid[p] = *(int *)(st + 0x0c);
    }
    if (!got) return 0;
    s_present |= got;
    s_ns++;
    return 1;
}
/* a saved game: the time before it from the game's own history (army, citizens, ages) */
static void backfill(void)
{
    if (s_ns != 1 || s_samp[0].t < 15000.0f) return;
    Sample first = s_samp[0];
    int n = (int)(first.t / STEP_MS);
    if (n > MAXS / 2) n = MAXS / 2;
    s_ns = 0;
    for (int i = 0; i < n; i++) {
        Sample *S = &s_samp[s_ns++];
        memset(S, 0, sizeof *S);
        S->t = i * first.t / n;
        for (int p = 1; p < NP; p++) {
            BYTE *pl = (s_present >> p & 1) ? player(p) : NULL;
            if (!pl) continue;
            S->v[p][V_ARMY] = hist_at(pl + EE_STATS, 13, S->t);
            S->v[p][V_CITIZENS] = hist_at(pl + EE_STATS, 14, S->t);
            S->v[p][V_AGES] = hist_at(pl + EE_STATS, 12, S->t);
        }
    }
    s_samp[s_ns++] = first;
    ee_log("match report: a saved game from %.0f s: army, citizens and ages before it from the game's history", first.t / 1000);
}

void graphs_init(void);
void graphs_frame(void)                  /* every frame (backend_present) */
{
    if (!check_build()) return;
    graphs_init();
    if (s_want_exit) {                                    /* after the frame: what the game's "Exit Game Summary" button does */
        s_want_exit = 0;
        if (s_pgs && o_exit) { s_pgs = 0; s_open = 0; ee_log("match report: continue"); o_exit(NULL, s_form, NULL); }
    }
    if (s_pgs) return;                                    /* the report is up: keep the match as it was */
    void *w = *(void **)EE_WORLD;
    if (!readable(w, 0xd4)) return;
    float ms = *(float *)((BYTE *)w + 0x94);
    if (!(ms >= 0 && ms < 1e9f)) return;
    static int pending;
    if (s_last_ms >= 0 && (ms + 2000.0f < s_last_ms || w != s_last_world)) pending = 1;   /* another match, or the menus */
    s_last_world = w;
    if (ms == s_last_ms) return;                          /* paused, or the menus */
    s_last_ms = ms;
    if (pending || s_ns == 0 || ms >= s_next_ms) {
        if (pending) {
            /* only a world with players replaces the match recorded so far (the menus' world has none) */
            for (int p = 1; p < NP; p++) if (player(p)) { pending = 2; break; }
            if (pending != 2) return;
            if (s_ns) ee_log("match report: a new match (or another saved game) at %.0f s", ms / 1000.0f);
            s_ns = 0; s_present = 0; s_start_age = 1; s_final = 0; s_fin_have = 0;
            memset(s_name, 0, sizeof s_name);
            pending = 0;
        }
        s_me = *(int *)EE_ME;
        if (!take_sample(ms)) return;
        s_next_ms = (floorf(ms / STEP_MS) + 1) * STEP_MS;
        if (s_ns == 1) {
            ee_log("match report: recording from %.0f s (player %d of %d)", ms / 1000.0f, s_me, __builtin_popcount(s_present));
            backfill();
        }
    }
    if (g_epoch > 0 && s_ns && s_me > 0 && s_me < NP) {
        int a = g_epoch - s_samp[s_ns - 1].v[s_me][V_AGES];
        if (a >= 1 && a <= 14) s_start_age = a;
    }
}

/* the game's final numbers, when its Post Game Statistics open (a copy of every player's statistics) */
static void read_final(void)
{
    BYTE *bg = *(BYTE **)0x9183dc, *en = *(BYTE **)0x9183e0;
    if (!readable(bg, 4) || en <= bg || (en - bg) % 0x378 || !readable(bg, (size_t)(en - bg))) return;
    int n = (int)((en - bg) / 0x378);
    for (int i = 0; i < n; i++) {
        BYTE *o = bg + i * 0x378;
        if (*(DWORD *)o != 0x82c8c8) continue;
        const char *nm = *(const char **)(o + 8);
        char t[32] = "";
        if (readable(nm, 1)) { int k = 0; while (k < 31 && readable(nm + k, 1) && (BYTE)nm[k] >= ' ') { t[k] = nm[k]; k++; } t[k] = 0; }
        int found = 0;
        for (int p = 1; p < NP && !found; p++)
            if ((s_present >> p & 1) && !(s_fin_have >> p & 1) && s_stid[p] == *(int *)(o + 0x0c) && !strcmp(s_name[p], t)) {
                s_fin_have |= 1u << p;
                s_fin_score[p] = *(int *)(o + 0x34c);
                s_fin_lost[p] = *(BYTE *)(o + 0x362);
                int *last = s_ns ? s_samp[s_ns - 1].v[p] : NULL;
                ee_log("match report: final %s: score %d (military %d, economy %d, age %d, society %d) lost %d; recorded %d (%d %d %d %d)",
                       t, s_fin_score[p], *(int *)(o + 0x358), *(int *)(o + 0x350), *(int *)(o + 0x354), *(int *)(o + 0x35c), s_fin_lost[p],
                       last ? last[V_SCORE] : 0, last ? last[V_MIL] : 0, last ? last[V_ECO] : 0, last ? last[V_AGESC] : 0, last ? last[V_SOC] : 0);
                if (last) {
                    last[V_MIL] = *(int *)(o + 0x358); last[V_ECO] = *(int *)(o + 0x350);
                    last[V_AGESC] = *(int *)(o + 0x354); last[V_SOC] = *(int *)(o + 0x35c); last[V_SCORE] = s_fin_score[p];
                }
                found = 1;
            }
    }
    s_final = 1;
}

/* ------------------------------------------------------------------ the report's state */
static int s_hidden_shown;              /* the player hid the report (the GRAPHS button brings it back) */
static int s_mil = 0, s_eco = 0;        /* chips: army, killed, lost / all, food, wood, stone, gold, iron, population */
static unsigned s_off;                  /* bit p: player p unchecked */
static unsigned s_hash = 1;
static ID3D11Texture2D *s_tex;
static ID3D11ShaderResourceView *s_srv;
static int s_tw, s_th;
static ID3D11Texture2D *s_ttex;         /* the tooltip */
static ID3D11ShaderResourceView *s_tsrv;
static int s_ttw, s_tth;
static unsigned s_thash = 1;
static ID3D11Texture2D *s_btex;         /* the GRAPHS button */
static ID3D11ShaderResourceView *s_bsrv;
static int s_btw, s_bth;
static ID3D11Texture2D *s_dtex;         /* the dots on the lines at the pointer, one per player colour */
static ID3D11ShaderResourceView *s_dsrv;
static int s_dtw, s_dth;
static RECT s_brect;                    /* the GRAPHS button on the window */
static int s_fonts;                     /* 1: the report's own fonts are loaded */

int graphs_capture(void) { return s_open; }

/* a value of a chart at a sample; 0 = not known there (before a saved game was loaded) */
static int value_of(int chart, int p, const Sample *S, float *out)
{
    const int *v = S->v[p];
    switch (chart) {
    case 0: *out = (float)v[V_SCORE]; return S->full;
    case 2: *out = (float)(s_mil == 0 ? v[V_ARMY] : s_mil == 1 ? v[V_KILLED] : v[V_LOST]); return s_mil == 0 || S->full;
    default:
        if (s_eco == 6) { *out = (float)(v[V_ARMY] + v[V_CITIZENS]); return 1; }
        if (s_eco == 0) *out = (float)v[V_FOOD] + v[V_WOOD] + v[V_GOLD] + v[V_STONE] + v[V_IRON];
        else { static const int R[6] = { 0, V_FOOD, V_WOOD, V_STONE, V_GOLD, V_IRON }; *out = (float)v[R[s_eco]]; }
        return S->full;
    }
}
static int first_full(void) { for (int i = 0; i < s_ns; i++) if (s_samp[i].full) return i; return s_ns; }
/* a player whose last units were lost: the moment it happened, or -1 */
static float out_time(int p)
{
    if (!s_ns || s_samp[s_ns - 1].v[p][V_ARMY] + s_samp[s_ns - 1].v[p][V_CITIZENS] > 0) return -1;
    for (int i = s_ns - 1; i >= 0; i--)
        if (s_samp[i].v[p][V_ARMY] + s_samp[i].v[p][V_CITIZENS] > 0) return s_samp[i + 1].t;
    return -1;                                            /* never had units (a scenario of buildings only) */
}
static float end_of(int p) { float o = out_time(p); return o >= 0 ? o : (s_ns ? s_samp[s_ns - 1].t : 0); }
static int final_score(int p)
{
    if (s_fin_have >> p & 1) return s_fin_score[p];
    float e = end_of(p);
    int sc = 0;
    for (int i = 0; i < s_ns && s_samp[i].t <= e + 1; i++) if (s_samp[i].full) sc = s_samp[i].v[p][V_SCORE];
    return sc;
}

/* player colours: the game's colour of each slot, a little lighter on the dark report, and a dash pattern each */
static const DWORD PCOL[NP] = { 0xa0a0a0, 0x4f8ff7, 0xf0574e, 0x3db35a, 0xd4a72c, 0x3fc6c6, 0xb46ee6, 0xb0b8c4, 0xee8a3a };
static const int DASH[NP][4] = { { 0 }, { 0 }, { 14, 7 }, { 4, 6 }, { 16, 6, 4, 6 }, { 10, 4 }, { 2, 5 }, { 18, 5 }, { 6, 3, 2, 3 } };
static const DWORD AGECOL[15] = { 0, 0xe8a048, 0xe2a858, 0xd9ae62, 0xccb46c, 0xbdb977, 0xaebd84, 0x9fbf93, 0x8fc1a3, 0x7fc2b3, 0x6fc3c3,
                                  0x62c0cf, 0x64b2dc, 0x6aa2e6, 0x7290ef };
static const wchar_t *AGENAME[15] = { L"", L"Prehistoric", L"Stone", L"Copper", L"Bronze", L"Dark", L"Middle", L"Renaissance",
                                      L"Imperial", L"Industrial", L"WWI", L"WWII", L"Modern", L"Digital", L"Nano" };
static const wchar_t *AGEFULL[15] = { L"", L"Prehistoric Age", L"Stone Age", L"Copper Age", L"Bronze Age", L"Dark Age", L"Middle Ages",
                                      L"Renaissance", L"Imperial Age", L"Industrial Age", L"World War I", L"World War II", L"Modern Age",
                                      L"Digital Age", L"Nano Age" };
static int age_of(int ages_advanced) { int a = s_start_age + ages_advanced; return a < 1 ? 1 : a > 14 ? 14 : a; }

static void player_name(int p, wchar_t *out, int n)
{
    if (!s_name[p][0]) { _snwprintf(out, n, L"Player %d", p); return; }
    if (!strcmp(s_name[p], "Computer")) {                 /* the game numbers its computer players */
        int k = 0, many = 0;
        for (int q = 1; q < NP; q++) if ((s_present >> q & 1) && !strcmp(s_name[q], "Computer")) { many++; if (q <= p) k++; }
        if (many > 1) { _snwprintf(out, n, L"Computer %d", k); return; }
    }
    MultiByteToWideChar(CP_ACP, 0, s_name[p], -1, out, n);
}

/* ------------------------------------------------------------------ layout (logical pixels at 2560x1440) */
#define LW 2560.0f
#define LHh 1440.0f
typedef struct { float x, y, w, h; } Box;
static float s_k = 1;                   /* window pixels per logical pixel */
static float s_ox, s_oy;                /* the report's top-left corner in window pixels */
static Box s_cardbox[4], s_chart[4];    /* 0 score, 1 ages, 2 military, 3 economy: the card, the plot (logical) */
static Box s_card[NP];
static Box s_mchip[3], s_echip[7];
static Box s_btn_graphs, s_btn_stats, s_btn_continue;
static float s_tmin, s_tmax;
static int s_np;

static void layout(void)
{
    float gx = 80, gw = LW - 160, gy = 334, gh = LHh - 132 - 334, gap = 22;
    float c1 = (gw - gap) * 1.25f / 2.25f, c2 = gw - gap - c1, r = (gh - gap) / 2;
    Box card[4] = { { gx, gy, c1, r }, { gx + c1 + gap, gy, c2, r }, { gx, gy + r + gap, c1, r }, { gx + c1 + gap, gy + r + gap, c2, r } };
    for (int i = 0; i < 4; i++) {
        float L = i == 1 ? 200 : 100, R = i == 1 ? 48 : 175, T = 82, B = 54;
        s_cardbox[i] = card[i];
        s_chart[i] = (Box){ card[i].x + L, card[i].y + T, card[i].w - L - R, card[i].h - T - B };
    }
    s_np = 0;
    for (int p = 1; p < NP; p++) if (s_present >> p & 1) s_np++;
    int n = s_np ? s_np : 1;
    float cw = (gw - 20 * (n - 1)) / n;
    if (cw > 600) cw = 600;
    int k = 0;
    for (int p = 1; p < NP; p++) {
        memset(&s_card[p], 0, sizeof s_card[p]);
        if (!(s_present >> p & 1)) continue;
        s_card[p] = (Box){ gx + k * (cw + 20), 196, cw, 112 };
        k++;
    }
    static const float mw[3] = { 118, 128, 112 }, ew[7] = { 56, 74, 76, 80, 68, 62, 124 };
    float x = card[2].x + card[2].w - 26;
    for (int i = 2; i >= 0; i--) { x -= mw[i]; s_mchip[i] = (Box){ x, card[2].y + 16, mw[i], 38 }; x -= 8; }
    x = card[3].x + card[3].w - 26;
    for (int i = 6; i >= 0; i--) { x -= ew[i]; s_echip[i] = (Box){ x, card[3].y + 16, ew[i], 38 }; x -= 8; }
    s_btn_graphs = (Box){ 80, LHh - 100, 128, 56 };
    s_btn_stats = (Box){ 218, LHh - 100, 222, 56 };
    s_btn_continue = (Box){ LW - 80 - 252, LHh - 104, 252, 64 };
    s_tmax = s_ns ? s_samp[s_ns - 1].t : 1;
    s_tmin = s_ns && s_samp[0].t >= 15000.0f ? s_samp[0].t : 0;      /* (a saved game without history) */
    if (s_tmax - s_tmin < 60000.0f) s_tmax = s_tmin + 60000.0f;
}
static int inbox(const Box *b, float x, float y) { return x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h; }

/* ------------------------------------------------------------------ drawing (GDI at twice the size, then reduced) */
#define KEY 0x00ff00ffu
#define C(rgb) RGB((rgb) >> 16 & 255, (rgb) >> 8 & 255, (rgb) & 255)
#define NOLINE ((COLORREF)-1)
static void load_fonts(void)
{
    if (s_fonts) return;
    s_fonts = -1;
    static const char *f[2] = { "RVReportTitle.ttf", "RVReportLabel.ttf" };
    int ok = 0;
    for (int i = 0; i < 2; i++) {
        char p[MAX_PATH];
        snprintf(p, sizeof p, "%s\\EE2K\\fonts\\%s", g_dir, f[i]);
        if (AddFontResourceExA(p, FR_PRIVATE, 0) > 0) ok++;
    }
    if (ok == 2) s_fonts = 1;
    ee_log("match report: fonts %s", ok == 2 ? "loaded" : "missing (EE2K\\fonts): using Georgia and Segoe UI");
}
enum { F_UI, F_TITLE, F_LABEL };
static HFONT mkfont(float px, int bold, int kind)
{
    const wchar_t *face = L"Segoe UI";
    if (kind == F_TITLE) { face = s_fonts > 0 ? L"RV Report Title" : L"Georgia"; bold = s_fonts > 0 ? 0 : 1; }
    if (kind == F_LABEL) { face = s_fonts > 0 ? L"RV Report Label" : L"Segoe UI"; bold = s_fonts > 0 ? 0 : 1; }
    return CreateFontW(-(int)(px + 0.5f), 0, 0, 0, bold == 2 ? FW_SEMIBOLD : bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                       ANTIALIASED_QUALITY, 0, face);
}
static void rrect(HDC dc, float s, float x, float y, float w, float h, float r, COLORREF fill, COLORREF line, int lw)
{
    HPEN pen = line == NOLINE ? (HPEN)GetStockObject(NULL_PEN) : CreatePen(PS_INSIDEFRAME, lw, line);
    HBRUSH br = fill == NOLINE ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(fill);
    HGDIOBJ op = SelectObject(dc, pen), ob = SelectObject(dc, br);
    if (r > 0) RoundRect(dc, (int)(x * s), (int)(y * s), (int)((x + w) * s) + 1, (int)((y + h) * s) + 1, (int)(r * 2 * s), (int)(r * 2 * s));
    else Rectangle(dc, (int)(x * s), (int)(y * s), (int)((x + w) * s) + 1, (int)((y + h) * s) + 1);
    SelectObject(dc, op); SelectObject(dc, ob);
    if (line != NOLINE) DeleteObject(pen);
    if (fill != NOLINE) DeleteObject(br);
}
static void fill(HDC dc, float s, float x, float y, float w, float h, COLORREF c)
{
    RECT r = { (LONG)(x * s), (LONG)(y * s), (LONG)((x + w) * s + 0.5f), (LONG)((y + h) * s + 0.5f) };
    if (r.bottom <= r.top) r.bottom = r.top + 1;
    if (r.right <= r.left) r.right = r.left + 1;
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
/* text; sp = letter spacing in logical pixels */
static void txt(HDC dc, float s, HFONT f, COLORREF c, float x, float y, float w, float h, UINT fmt, const wchar_t *t, float sp)
{
    RECT r = { (LONG)(x * s), (LONG)(y * s), (LONG)((x + w) * s), (LONG)((y + h) * s) };
    SelectObject(dc, f);
    SetTextColor(dc, c);
    SetTextCharacterExtra(dc, (int)(sp * s + 0.5f));
    if (sp > 0 && (fmt & (DT_RIGHT | DT_CENTER))) {
        /* 3.9.9: DrawText places right-aligned or centred text by its width without the letter spacing, and then
           cuts off what runs past the box ("DEFEAT" lost its last letters): placed here by its real width */
        SIZE z = { 0, 0 };
        GetTextExtentPoint32W(dc, t, (int)wcslen(t), &z);
        int wd = z.cx - (int)(sp * s + 0.5f);                                /* without the spacing after the last letter */
        if (fmt & DT_RIGHT) r.left = r.right - wd;
        else r.left = (r.left + r.right - wd) / 2;
        r.right = r.left + z.cx + 2;
        fmt = (fmt & ~(DT_RIGHT | DT_CENTER)) | DT_LEFT | DT_NOCLIP;
    }
    DrawTextW(dc, t, -1, &r, fmt | DT_NOPREFIX);
    SetTextCharacterExtra(dc, 0);
}
static HPEN line_pen(float s, float width, COLORREF c, const int *dash)
{
    LOGBRUSH lb = { BS_SOLID, c, 0 };
    DWORD st[4];
    int n = 0;
    for (int i = 0; i < 4 && dash[i]; i++) { st[i] = (DWORD)(dash[i] * s); n++; }
    return ExtCreatePen(PS_GEOMETRIC | (n ? PS_USERSTYLE : PS_SOLID) | (n ? PS_ENDCAP_FLAT : PS_ENDCAP_ROUND) | PS_JOIN_ROUND,
                        (DWORD)(width * s + 0.5f), &lb, n, n ? st : NULL);
}
static void swatch(HDC dc, float s, int p, float x, float y, float w, float width)
{
    HPEN pen = line_pen(s, width, C(PCOL[p]), DASH[p]);
    HGDIOBJ op = SelectObject(dc, pen);
    MoveToEx(dc, (int)(x * s), (int)(y * s), NULL);
    LineTo(dc, (int)((x + w) * s), (int)(y * s));
    SelectObject(dc, op);
    DeleteObject(pen);
}
static void fmt_val(float v, wchar_t *b, int n)
{
    float a = fabsf(v);
    if (a >= 1e6f) _snwprintf(b, n, L"%.1fM", v / 1e6f);
    else if (a >= 1e4f) _snwprintf(b, n, L"%.0fk", v / 1000);
    else if (a >= 1000) _snwprintf(b, n, L"%.1fk", v / 1000);
    else _snwprintf(b, n, L"%.0f", v);
}
static void fmt_int(int v, wchar_t *b, int n)          /* 23,167 */
{
    wchar_t t[24];
    _snwprintf(t, 24, L"%d", v < 0 ? -v : v);
    int L = (int)wcslen(t), o = 0;
    if (v < 0 && o < n - 1) b[o++] = L'-';
    for (int i = 0; i < L && o < n - 1; i++) { if (i && (L - i) % 3 == 0 && o < n - 1) b[o++] = L','; b[o++] = t[i]; }
    b[o] = 0;
}
static void fmt_time(float ms, wchar_t *b, int n)
{
    long sec = (long)(ms / 1000);
    if (sec >= 3600) _snwprintf(b, n, L"%ld:%02ld:%02ld", sec / 3600, sec / 60 % 60, sec % 60);
    else _snwprintf(b, n, L"%ld:%02ld", sec / 60, sec % 60);
}
static void chart_range(int chart, float *lo, float *hi)
{
    float mn = 0, mx = 1;
    for (int i = 0; i < s_ns; i++)
        for (int p = 1; p < NP; p++) {
            float v;
            if ((s_present >> p & 1) && !(s_off >> p & 1) && s_samp[i].t <= end_of(p) + 1 && value_of(chart, p, &s_samp[i], &v)) {
                if (v > mx) mx = v;
                if (v < mn) mn = v;
            }
        }
    *lo = mn < 0 ? mn * 1.08f : 0;
    *hi = mx * 1.08f;
}
static float nice_step(float span)
{
    float st = powf(10, floorf(log10f(span / 4)));
    static const float m[5] = { 1, 2, 2.5f, 5, 10 };
    for (int i = 0; i < 5; i++) if (span / (m[i] * st) <= 5) return m[i] * st;
    return 10 * st;
}
static float tx(const Box *b, float t) { return b->x + (t - s_tmin) / (s_tmax - s_tmin) * b->w; }
static void time_axis(HDC dc, float s, HFONT f, const Box *b)
{
    float span = (s_tmax - s_tmin) / 60000.0f;
    float st = (span <= 12 ? 2 : span <= 30 ? 5 : span <= 75 ? 10 : span <= 150 ? 20 : 30) * 60000.0f;
    for (float t = ceilf(s_tmin / st) * st; t <= s_tmax + 1; t += st) {
        wchar_t w[16];
        fmt_time(t, w, 16);
        txt(dc, s, f, C(0x7d8ea6), tx(b, t) - 60, b->y + b->h + 12, 120, 26, DT_CENTER | DT_SINGLELINE, w, 0);
    }
}

static void draw_line_chart(HDC dc, float s, HFONT f_ax, HFONT f_lab, int chart)
{
    const Box *b = &s_chart[chart];
    float lo, hi;
    chart_range(chart, &lo, &hi);
    float st = nice_step(hi - lo);
#define VY(v) (b->y + b->h - ((v) - lo) / (hi - lo) * b->h)
    for (float v = ceilf(lo / st) * st; v <= hi; v += st) {
        float y = VY(v);
        fill(dc, s, b->x, y, b->w, v == 0 ? 1.5f : 1, v == 0 ? C(0x3a5068) : C(0x1a2b42));
        wchar_t w[16];
        fmt_val(v, w, 16);
        txt(dc, s, f_ax, C(0x7d8ea6), b->x - 92, y - 12, 78, 26, DT_RIGHT | DT_SINGLELINE, w, 0);
    }
    time_axis(dc, s, f_ax, b);
    int f0 = first_full();
    if (s_ns - (chart == 2 && s_mil == 0 ? 0 : f0) < 2) {
        txt(dc, s, f_lab, C(0x7d8ea6), b->x, b->y, b->w, b->h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"The match was too short for this graph", 0);
        return;
    }
    struct { int p; float y; } ends[NP];
    int ne = 0;
    for (int pass = 0; pass < 2; pass++)                  /* the player's own line last (on top) and thicker */
        for (int p = 1; p < NP; p++) {
            if (!(s_present >> p & 1) || (s_off >> p & 1) || (p == s_me) != pass) continue;
            float end = end_of(p), o = out_time(p);
            POINT *pt = malloc(sizeof(POINT) * s_ns);
            if (!pt) continue;
            int n = 0;
            for (int i = 0; i < s_ns && s_samp[i].t <= end + 1; i++) {
                float v;
                if (!value_of(chart, p, &s_samp[i], &v)) continue;
                pt[n].x = (LONG)(tx(b, s_samp[i].t) * s); pt[n].y = (LONG)(VY(v) * s); n++;
            }
            HPEN pen = line_pen(s, p == s_me ? 4.0f : 2.6f, C(PCOL[p]), DASH[p]);
            HGDIOBJ op = SelectObject(dc, pen);
            if (n > 1) Polyline(dc, pt, n);
            SelectObject(dc, op);
            DeleteObject(pen);
            if (n) {
                float lx = pt[n - 1].x / s, ly = pt[n - 1].y / s;
                if (o >= 0) {                              /* out of the match: a small cross where the line ends */
                    HPEN cp = CreatePen(PS_SOLID, (int)(3 * s), C(PCOL[p]));
                    op = SelectObject(dc, cp);
                    MoveToEx(dc, (int)((lx - 7) * s), (int)((ly - 7) * s), NULL); LineTo(dc, (int)((lx + 7) * s), (int)((ly + 7) * s));
                    MoveToEx(dc, (int)((lx + 7) * s), (int)((ly - 7) * s), NULL); LineTo(dc, (int)((lx - 7) * s), (int)((ly + 7) * s));
                    SelectObject(dc, op); DeleteObject(cp);
                } else {
                    rrect(dc, s, lx - 5, ly - 5, 10, 10, 5, C(PCOL[p]), C(0x0c1628), (int)(2 * s));
                    ends[ne].p = p; ends[ne].y = ly; ne++;
                }
            }
            free(pt);
        }
    /* names at the right end, pushed apart so they never overlap */
    for (int i = 1; i < ne; i++) for (int j = i; j > 0 && ends[j].y < ends[j - 1].y; j--) { typeof(ends[0]) t = ends[j]; ends[j] = ends[j - 1]; ends[j - 1] = t; }
    for (int i = 1; i < ne; i++) if (ends[i].y - ends[i - 1].y < 26) ends[i].y = ends[i - 1].y + 26;
    for (int i = 0; i < ne; i++) {
        wchar_t nm[48];
        player_name(ends[i].p, nm, 48);
        txt(dc, s, f_lab, C(0xe2e8f2), b->x + b->w + 14, ends[i].y - 14, 160, 28, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, nm, 0);
    }
#undef VY
}

static void draw_ages(HDC dc, float s, HFONT f_ax, HFONT f_lab, HFONT f_labb, HFONT f_seg)
{
    const Box *b = &s_chart[1];
    float span = (s_tmax - s_tmin) / 60000.0f;
    float st = (span <= 12 ? 2 : span <= 30 ? 5 : span <= 75 ? 10 : span <= 150 ? 20 : 30) * 60000.0f;
    for (float t = ceilf(s_tmin / st) * st; t <= s_tmax + 1; t += st) fill(dc, s, tx(b, t), b->y, 1, b->h, C(0x1a2b42));
    time_axis(dc, s, f_ax, b);
    if (!s_np || !s_ns) return;
    float lane = b->h / s_np;
    if (lane > 80) lane = 80;
    int k = 0;
    for (int p = 1; p < NP; p++) {
        if (!(s_present >> p & 1)) continue;
        float h = lane * 0.72f, y0 = b->y + k * lane + (lane - h) / 2;
        k++;
        int off = s_off >> p & 1;
        swatch(dc, s, p, b->x - 182, y0 + h / 2, 26, 4);
        wchar_t nm[48];
        player_name(p, nm, 48);
        txt(dc, s, p == s_me ? f_labb : f_lab, off ? C(0x4a5a6c) : C(0xe2e8f2), b->x - 148, y0, 140, h, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS, nm, 0);
        float end = end_of(p);
        int i = 0;
        while (i < s_ns && s_samp[i].t <= end + 1) {
            int a = s_samp[i].v[p][V_AGES], j = i;
            while (j + 1 < s_ns && s_samp[j + 1].t <= end + 1 && s_samp[j + 1].v[p][V_AGES] == a) j++;
            float t0 = s_samp[i].t, t1 = j + 1 < s_ns && s_samp[j + 1].t <= end + 1 ? s_samp[j + 1].t : end;
            int age = age_of(a);
            float x0 = tx(b, t0), x1 = tx(b, t1);
            if (x1 - x0 >= 2) {
                rrect(dc, s, x0 + 1, y0, x1 - x0 - 2, h, 4, off ? C(0x24364a) : C(AGECOL[age]), NOLINE, 0);
                if (!off && x1 - x0 > wcslen(AGENAME[age]) * 10 + 20)
                    txt(dc, s, f_seg, C(0x0a1222), x0 + 10, y0, x1 - x0 - 12, h, DT_LEFT | DT_SINGLELINE | DT_VCENTER, AGENAME[age], 0);
            }
            i = j + 1;
        }
        if (out_time(p) >= 0) txt(dc, s, f_ax, C(0x7d8ea6), tx(b, end) + 8, y0, 120, h, DT_LEFT | DT_SINGLELINE | DT_VCENTER, L"defeated", 0);
    }
}

static void chip(HDC dc, float s, HFONT f, HFONT fb, const Box *b, int on, const wchar_t *t)
{
    rrect(dc, s, b->x, b->y, b->w, b->h, 8, on ? C(0x1c4a6e) : C(0x0c1729), on ? C(0x5dc8d2) : C(0x22384f), (int)((on ? 2 : 1) * s));
    txt(dc, s, on ? fb : f, on ? C(0xffffff) : C(0xa9b8cc), b->x, b->y, b->w, b->h, DT_CENTER | DT_SINGLELINE | DT_VCENTER, t, 0);
}

/* the result for the local player, from the game's final data: 1 victory, -1 defeat, 0 not known */
static int result(void)
{
    if (!(s_fin_have >> s_me & 1)) return 0;
    if (s_fin_lost[s_me]) return -1;
    for (int p = 1; p < NP; p++) if (p != s_me && (s_fin_have >> p & 1) && s_fin_lost[p]) return 1;
    return 0;
}

static int upload(ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv, int *tw, int *th, int w, int h, const DWORD *px)
{
    if (!*tex || *tw != w || *th != h) {
        SAFE_RELEASE(*srv); SAFE_RELEASE(*tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, tex))) return 0;
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)*tex, NULL, srv);
        *tw = w; *th = h;
    }
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)*tex, 0, NULL, px, (UINT)w * 4, 0);
    return 1;
}

static void render(void)
{
    double t0 = ee_now();
    load_fonts();
    int ss = LW * LHh * s_k * s_k * 4 <= 16.0e6f ? 2 : 1;      /* drawn at twice the size, or as is on very large screens */
    float s = s_k * ss;
    int W2 = (int)(LW * s + 0.5f), H2 = (int)(LHh * s + 0.5f), w = W2 / ss, h = H2 / ss;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W2; bi.bmiHeader.biHeight = -H2;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); ee_log("match report: no memory for the picture (%dx%d)", W2, H2); return; }
    HGDIOBJ obm = SelectObject(dc, bm);
    DWORD *px = bits;
    for (int y = 0; y < H2; y++) {                        /* the night sky: darker at the top */
        float g = (float)y / H2;
        DWORD c = (DWORD)(7 + 9 * g) << 16 | (DWORD)(13 + 14 * g) << 8 | (DWORD)(24 + 22 * g);
        DWORD *row = px + (size_t)y * W2;
        for (int x = 0; x < W2; x++) row[x] = c;
    }
    SetBkMode(dc, TRANSPARENT);
    HFONT f_title = mkfont(62 * s, 0, F_TITLE), f_res = mkfont(46 * s, 0, F_TITLE), f_sub = mkfont(22 * s, 0, F_LABEL),
          f_head = mkfont(22 * s, 0, F_LABEL), f_name = mkfont(26 * s, 1, F_UI), f_civ = mkfont(19 * s, 0, F_UI),
          f_big = mkfont(30 * s, 1, F_UI), f_tag = mkfont(16 * s, 0, F_UI), f_ax = mkfont(17 * s, 0, F_UI), f_lab = mkfont(18 * s, 2, F_UI),
          f_labb = mkfont(19 * s, 1, F_UI), f_seg = mkfont(16 * s, 1, F_UI), f_chip = mkfont(17 * s, 0, F_UI), f_chipb = mkfont(17 * s, 1, F_UI),
          f_tab = mkfont(21 * s, 0, F_UI), f_tabb = mkfont(21 * s, 1, F_UI), f_btn = mkfont(24 * s, 1, F_UI), f_hint = mkfont(18 * s, 0, F_UI),
          f_small = mkfont(22 * s, 0, F_UI);
    HGDIOBJ of = SelectObject(dc, f_title);
    /* header: the title, the match, the result */
    txt(dc, s, f_title, C(0xf0c16a), 80, 42, 1500, 80, DT_LEFT | DT_SINGLELINE, L"MATCH REPORT", 10);
    wchar_t sub[160], tm[24];
    fmt_time(s_ns ? s_samp[s_ns - 1].t : 0, tm, 24);
    _snwprintf(sub, 160, L"%d PLAYER%s  \x00b7  %s", s_np, s_np == 1 ? L"" : L"S", tm);
    txt(dc, s, f_sub, C(0x7d8ea6), 82, 124, 1500, 32, DT_LEFT | DT_SINGLELINE, sub, 6);
    int res = result();
    if (res) {
        wchar_t me[48], line[96];
        player_name(s_me, me, 48);
        txt(dc, s, f_res, C(0xf3c96f), LW - 80 - 900, 56, 900, 60, DT_RIGHT | DT_SINGLELINE, res > 0 ? L"VICTORY" : L"DEFEAT", 14);
        _snwprintf(line, 96, res > 0 ? L"%s won the match" : L"%s lost the match", me);
        txt(dc, s, f_small, C(0xa9b8cc), LW - 80 - 900, 122, 900, 32, DT_RIGHT | DT_SINGLELINE, line, 0);
    }
    {   /* the line under the header: the colours of the ages */
        int n = 64;
        for (int i = 0; i < n; i++) {
            float f = (float)i / (n - 1), a = 1 + f * 13;
            int i0 = (int)a, i1 = i0 < 14 ? i0 + 1 : 14;
            float u = a - i0;
            DWORD c0 = AGECOL[i0], c1 = AGECOL[i1];
            int r = (int)((c0 >> 16 & 255) * (1 - u) + (c1 >> 16 & 255) * u), g = (int)((c0 >> 8 & 255) * (1 - u) + (c1 >> 8 & 255) * u),
                bl = (int)((c0 & 255) * (1 - u) + (c1 & 255) * u);
            fill(dc, s, 80 + i * (LW - 160) / n, 166, (LW - 160) / n + 1, 3, RGB(r, g, bl));
        }
    }
    /* the players */
    for (int p = 1; p < NP; p++) {
        if (!(s_present >> p & 1)) continue;
        const Box *b = &s_card[p];
        int off = s_off >> p & 1;
        rrect(dc, s, b->x, b->y, b->w, b->h, 12, C(0x0c1628), p == s_me ? C(0x5dc8d2) : C(0x22384f), (int)((p == s_me ? 2 : 1) * s));
        int narrow = b->w < 430;                          /* many players: name above, age and score below */
        float cbx = narrow ? b->x + 16 : b->x + 22, nx = narrow ? b->x + 56 : b->x + 128;
        rrect(dc, s, cbx, b->y + 43, 26, 26, 6, off ? C(0x0c1729) : C(0x1c4a6e), C(0x5dc8d2), (int)(2 * s));
        if (!off) {
            HPEN tp = CreatePen(PS_SOLID, (int)(3 * s), C(0xffffff));
            HGDIOBJ op = SelectObject(dc, tp);
            POINT tk[3] = { { (LONG)((cbx + 6) * s), (LONG)((b->y + 56) * s) }, { (LONG)((cbx + 11) * s), (LONG)((b->y + 61) * s) },
                            { (LONG)((cbx + 20) * s), (LONG)((b->y + 50) * s) } };
            Polyline(dc, tk, 3);
            SelectObject(dc, op); DeleteObject(tp);
        }
        wchar_t nm[48], v[24], l[40];
        player_name(p, nm, 48);
        fmt_int(final_score(p), v, 24);
        float o = out_time(p);
        if (o >= 0) { wchar_t t2[24]; fmt_time(o, t2, 24); _snwprintf(l, 40, narrow ? L"OUT %s" : L"DEFEATED %s", t2); } else wcscpy(l, L"SCORE");
        const wchar_t *age = s_ns ? AGEFULL[age_of(s_samp[s_ns - 1].v[p][V_AGES])] : L"";
        if (narrow) {
            swatch(dc, s, p, nx, b->y + 26, 36, p == s_me ? 5 : 4);
            txt(dc, s, f_civ, C(0x7d8ea6), nx + 44, b->y + 13, b->w - (nx - b->x) - 58, 26, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, age, 0);
            txt(dc, s, f_lab, off ? C(0x7d8ea6) : C(0xe2e8f2), nx, b->y + 40, b->w - (nx - b->x) - 12, 30, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, nm, 0);
            txt(dc, s, f_labb, off ? C(0x7d8ea6) : C(0xe2e8f2), nx, b->y + 74, 140, 28, DT_LEFT | DT_SINGLELINE, v, 0);
            txt(dc, s, f_tag, C(0x7d8ea6), nx + 100, b->y + 77, b->w - (nx - b->x) - 112, 24, DT_RIGHT | DT_SINGLELINE, l, 1);
        } else {
            swatch(dc, s, p, b->x + 66, b->y + 56, 44, p == s_me ? 5 : 4);
            txt(dc, s, f_name, off ? C(0x7d8ea6) : C(0xe2e8f2), nx, b->y + 20, b->w - 330, 36, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, nm, 0);
            txt(dc, s, f_civ, C(0x7d8ea6), nx, b->y + 60, b->w - 330, 28, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, age, 0);
            txt(dc, s, f_big, off ? C(0x7d8ea6) : C(0xe2e8f2), b->x + b->w - 200, b->y + 18, 178, 42, DT_RIGHT | DT_SINGLELINE, v, 0);
            txt(dc, s, f_tag, C(0x7d8ea6), b->x + b->w - 260, b->y + 64, 238, 24, DT_RIGHT | DT_SINGLELINE, l, 2);
        }
    }
    /* the four cards */
    static const wchar_t *heads[4] = { L"SCORE", L"AGES", L"MILITARY", L"ECONOMY" };
    for (int i = 0; i < 4; i++) {
        const Box *c = &s_cardbox[i];
        rrect(dc, s, c->x, c->y, c->w, c->h, 14, C(0x0c1628), C(0x22384f), (int)s);
        txt(dc, s, f_head, C(0x5dc8d2), c->x + 26, c->y + 24, 400, 30, DT_LEFT | DT_SINGLELINE, heads[i], 6);
    }
    {
        int f0 = first_full();
        wchar_t hint[120];
        if (f0 > 0 && f0 < s_ns) {
            wchar_t t2[24];
            fmt_time(s_samp[f0].t, t2, 24);
            _snwprintf(hint, 120, L"from %s, when the saved game was loaded", t2);
        } else wcscpy(hint, L"move the mouse over a graph to read the values");
        txt(dc, s, f_hint, C(0x7d8ea6), s_cardbox[0].x + s_cardbox[0].w - 26 - 900, s_cardbox[0].y + 24, 900, 28, DT_RIGHT | DT_SINGLELINE, hint, 0);
    }
    txt(dc, s, f_hint, C(0x7d8ea6), s_cardbox[1].x + s_cardbox[1].w - 26 - 700, s_cardbox[1].y + 24, 700, 28, DT_RIGHT | DT_SINGLELINE,
        L"when each player reached each age", 0);
    static const wchar_t *mil[3] = { L"Army size", L"Units killed", L"Units lost" },
                         *eco[7] = { L"All", L"Food", L"Wood", L"Stone", L"Gold", L"Iron", L"Population" };
    for (int i = 0; i < 3; i++) chip(dc, s, f_chip, f_chipb, &s_mchip[i], s_mil == i, mil[i]);
    for (int i = 0; i < 7; i++) chip(dc, s, f_chip, f_chipb, &s_echip[i], s_eco == i, eco[i]);
    draw_line_chart(dc, s, f_ax, f_lab, 0);
    draw_ages(dc, s, f_ax, f_lab, f_labb, f_seg);
    draw_line_chart(dc, s, f_ax, f_lab, 2);
    draw_line_chart(dc, s, f_ax, f_lab, 3);
    /* the bottom: this page, the game's own pages, continue */
    chip(dc, s, f_tab, f_tabb, &s_btn_graphs, 1, L"Graphs");
    chip(dc, s, f_tab, f_tabb, &s_btn_stats, 0, L"Game statistics");
    rrect(dc, s, s_btn_continue.x, s_btn_continue.y, s_btn_continue.w, s_btn_continue.h, 12, C(0x183a5c), C(0xf0c16a), (int)(2 * s));
    txt(dc, s, f_btn, C(0xfff4d6), s_btn_continue.x, s_btn_continue.y, s_btn_continue.w, s_btn_continue.h, DT_CENTER | DT_SINGLELINE | DT_VCENTER, L"CONTINUE", 0);
    GdiFlush();
    SelectObject(dc, of);
    HFONT fs[] = { f_title, f_res, f_sub, f_head, f_name, f_civ, f_big, f_tag, f_ax, f_lab, f_labb, f_seg, f_chip, f_chipb, f_tab, f_tabb, f_btn, f_hint, f_small };
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) DeleteObject(fs[i]);
    DWORD *out = ss == 1 ? px : malloc((size_t)w * h * 4);
    if (out) {
        if (ss == 2)
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    const DWORD *a = px + (size_t)(2 * y) * W2 + 2 * x, *b = a + W2;
                    DWORD c0 = a[0], c1 = a[1], c2 = b[0], c3 = b[1];
                    DWORD r = ((c0 >> 16 & 255) + (c1 >> 16 & 255) + (c2 >> 16 & 255) + (c3 >> 16 & 255) + 2) / 4;
                    DWORD g = ((c0 >> 8 & 255) + (c1 >> 8 & 255) + (c2 >> 8 & 255) + (c3 >> 8 & 255) + 2) / 4;
                    DWORD bl = ((c0 & 255) + (c1 & 255) + (c2 & 255) + (c3 & 255) + 2) / 4;
                    out[(size_t)y * w + x] = 0xff000000u | r << 16 | g << 8 | bl;
                }
        else for (size_t i = 0; i < (size_t)w * h; i++) out[i] |= 0xff000000u;
        upload(&s_tex, &s_srv, &s_tw, &s_th, w, h, out);
        if (out != px) free(out);
    }
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
    static int logged;
    if (logged++ < 3) ee_log("match report: drawn %dx%d in %.0f ms", w, h, ee_now() - t0);
}

/* a small picture drawn with GDI at twice the size on a key colour: the tooltip, the GRAPHS button, the dots */
static int small_tex(int w, int h, void (*paint)(HDC, float, int, int), ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv, int *tw, int *th)
{
    int W2 = w * 2, H2 = h * 2;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W2; bi.bmiHeader.biHeight = -H2;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); return 0; }
    HGDIOBJ obm = SelectObject(dc, bm);
    DWORD *px = bits;
    for (int i = 0; i < W2 * H2; i++) px[i] = KEY;
    SetBkMode(dc, TRANSPARENT);
    paint(dc, 2, w, h);
    GdiFlush();
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int r = 0, g = 0, b = 0, n = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        DWORD c = px[(y * 2 + j) * W2 + x * 2 + i] & 0xffffff;
                        if (c == KEY) continue;
                        r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; n++;
                    }
                out[(size_t)y * w + x] = n ? (DWORD)(n * 255 / 4) << 24 | (DWORD)(r / n) << 16 | (DWORD)(g / n) << 8 | (DWORD)(b / n) : 0;
            }
        upload(tex, srv, tw, th, w, h, out);
        free(out);
    }
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
    return 1;
}

/* the tooltip: the time and every shown player's value there, largest first */
static int s_tip_chart = -1, s_tip_i;
static void paint_tip(HDC dc, float s, int w, int h)
{
    float k = s_k;
    HFONT f = mkfont(18 * k * s, 0, F_UI), fb = mkfont(18 * k * s, 1, F_UI), ft = mkfont(16 * k * s, 0, F_UI);
    rrect(dc, s, 0, 0, w, h, 10 * k, C(0x080e1a), C(0x4a9aa6), (int)s);
    static const wchar_t *what[4] = { L"SCORE", L"AGES", L"MILITARY", L"ECONOMY" };
    static const wchar_t *mil[3] = { L"ARMY SIZE", L"UNITS KILLED", L"UNITS LOST" },
                         *eco[7] = { L"ALL RESOURCES", L"FOOD", L"WOOD", L"STONE", L"GOLD", L"IRON", L"POPULATION" };
    wchar_t t[64];
    fmt_time(s_samp[s_tip_i].t, t, 64);
    wcscat(t, L"   ");
    wcscat(t, s_tip_chart == 2 ? mil[s_mil] : s_tip_chart == 3 ? eco[s_eco] : what[s_tip_chart]);
    txt(dc, s, ft, C(0x7d8ea6), 16 * k, 10 * k, w - 32 * k, 24 * k, DT_LEFT | DT_SINGLELINE, t, 2 * k);
    struct { int p; float v; } r[NP];
    int n = 0;
    for (int p = 1; p < NP; p++) {
        float v;
        if ((s_present >> p & 1) && !(s_off >> p & 1) && s_samp[s_tip_i].t <= end_of(p) + 1 && value_of(s_tip_chart, p, &s_samp[s_tip_i], &v)) {
            r[n].p = p; r[n].v = v; n++;
        }
    }
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && r[j].v > r[j - 1].v; j--) { typeof(r[0]) x = r[j]; r[j] = r[j - 1]; r[j - 1] = x; }
    for (int i = 0; i < n; i++) {
        float y = (40 + i * 30) * k;
        swatch(dc, s, r[i].p, 16 * k, y + 13 * k, 30 * k, 3 * k);
        wchar_t nm[48], v[24];
        player_name(r[i].p, nm, 48);
        txt(dc, s, f, C(0xe2e8f2), 58 * k, y, w - 58 * k - 120 * k, 26 * k, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, nm, 0);
        fmt_int((int)r[i].v, v, 24);
        txt(dc, s, fb, C(0xffffff), w - 120 * k, y, 104 * k, 26 * k, DT_RIGHT | DT_SINGLELINE, v, 0);
    }
    DeleteObject(f); DeleteObject(fb); DeleteObject(ft);
}
static void paint_button(HDC dc, float s, int w, int h)
{
    HFONT f = mkfont(20 * s_k * s, 1, F_UI);
    rrect(dc, s, 0, 0, w, h, 10 * s_k, C(0x183a5c), C(0xf0c16a), (int)(2 * s));
    txt(dc, s, f, C(0xfff4d6), 0, 0, w, h, DT_CENTER | DT_SINGLELINE | DT_VCENTER, L"MATCH REPORT", 1);
    DeleteObject(f);
}
static int s_dot;                       /* the dots' size in window pixels */
static void paint_dots(HDC dc, float s, int w, int h)
{
    for (int p = 0; p < NP; p++) rrect(dc, s, p * s_dot + 1, 1, s_dot - 2, s_dot - 2, s_dot / 2.0f, C(PCOL[p]), C(0x0c1628), (int)(s * s_dot / 6));
}

/* ------------------------------------------------------------------ the game's statistics open and close */
/* [Debug] MatchReportDemo=N: a made-up match of N players (2..8), to check the report's layout */
static void demo(int np)
{
    if (np < 2) np = 2;
    if (np > 8) np = 8;
    if (!s_samp && !(s_samp = calloc(MAXS, sizeof(Sample)))) return;
    float T = 42 * 60000.0f + 18000.0f;
    s_ns = (int)(T / STEP_MS) + 1; s_present = 0; s_fin_have = 0; s_me = 1; s_start_age = 4;
    float outs[NP] = { 0 };
    for (int p = 1; p <= np; p++) {
        s_present |= 1u << p;
        strcpy(s_name[p], p == 1 ? "Muatasim" : "Computer");
        outs[p] = p >= 3 ? T * (0.62f + 0.3f * ((p * 37) % 10) / 10.0f) : 0;
    }
    for (int i = 0; i < s_ns; i++) {
        Sample *S = &s_samp[i];
        memset(S, 0, sizeof *S);
        S->t = i * STEP_MS; S->full = i >= 12 || np < 4 ? 1 : 0;
        float m = S->t / 60000.0f;
        for (int p = 1; p <= np; p++) {
            float k = 1.0f - 0.09f * (p - 1);
            int *v = S->v[p], alive = !outs[p] || S->t < outs[p];
            float mm = alive ? m : outs[p] / 60000.0f;
            v[V_FOOD] = (int)(mm * mm * 38 * k); v[V_WOOD] = (int)(mm * mm * 30 * k); v[V_GOLD] = (int)(mm * mm * 16 * k);
            v[V_STONE] = (int)(mm * mm * 12 * k); v[V_IRON] = (int)(mm * mm * 9 * k);
            v[V_KILLED] = (int)(mm * mm * 0.09f * k); v[V_LOST] = (int)(mm * mm * 0.08f / k); v[V_RAZED] = (int)(mm * 0.3f * k);
            v[V_ARMY] = alive ? (int)((mm * 4.2f * k) * (0.6f + 0.4f * sinf(mm / 3.0f + p))) + 2 : 0;
            if (v[V_ARMY] < 0) v[V_ARMY] = 0;
            v[V_CITIZENS] = alive ? (int)(8 + mm * 1.6f * k) : 0;
            v[V_AGES] = (int)(mm / (4.2f / k)); if (v[V_AGES] > 10) v[V_AGES] = 10;
            v[V_MIL] = 10 * v[V_ARMY] + 20 * v[V_KILLED] + 50 * v[V_RAZED] - 5 * v[V_LOST];
            v[V_ECO] = (v[V_FOOD] + v[V_WOOD] + v[V_GOLD] + v[V_STONE] + v[V_IRON]) / 3;
            v[V_SOC] = 10 * v[V_CITIZENS] + 2 * (int)(mm * 3);
            v[V_AGESC] = 100 * v[V_AGES] * 3;
            v[V_SCORE] = v[V_MIL] + v[V_ECO] + v[V_SOC] + v[V_AGESC];
        }
    }
    for (int p = 1; p <= np; p++) { s_fin_have |= 1u << p; s_fin_score[p] = s_samp[s_ns - 1].v[p][V_SCORE]; s_fin_lost[p] = p >= 3; }
    if (np == 2) s_fin_lost[2] = 1;
}
static void opened(void)
{
    s_pgs = 1;
    read_final();
    {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        int d = GetPrivateProfileIntA("Debug", "MatchReportDemo", 0, ini);
        if (d) demo(d);
    }
    if (s_ns >= 2 && s_present) { s_open = 1; s_hidden_shown = 0; s_off = 0; s_mil = 0; s_eco = 0; s_hash = 1; }
    ee_log("match report: the game's statistics opened (%d samples from %.0f to %.0f s, %d players)%s", s_ns, s_ns ? s_samp[0].t / 1000 : 0.0,
           s_ns ? s_samp[s_ns - 1].t / 1000 : 0.0, __builtin_popcount(s_present), s_open ? ", report shown" : "");
}
static int __attribute__((thiscall)) my_open(void *self, void *a, void *b)
{
    int r = o_open(self, a, b);
    s_form = a;
    opened();
    return r;
}
static int __attribute__((thiscall)) my_close(void *self, void *a, void *b) { s_pgs = 0; s_open = 0; return o_close(self, a, b); }
static int __attribute__((thiscall)) my_exit(void *self, void *a, void *b)
{
    s_pgs = 0; s_open = 0;
    return o_exit(self, a, b);
}
static void hook_slot(DWORD at, void *repl, ev_fn *orig)
{
    DWORD old;
    if (!VirtualProtect((void *)at, 4, PAGE_READWRITE, &old)) return;
    *orig = *(ev_fn *)at;
    *(void **)at = repl;
    VirtualProtect((void *)at, 4, old, &old);
}
void graphs_init(void)
{
    static int done;
    if (done++ || !check_build()) return;
    hook_slot(0x834f88, (void *)my_open, &o_open);
    hook_slot(0x834f74, (void *)my_close, &o_close);
    hook_slot(0x835618, (void *)my_exit, &o_exit);
    ee_log("match report: ready");
}

/* ------------------------------------------------------------------ input (panel.c hands it on) */
void graphs_click(float wx, float wy)
{
    float x = (wx - s_ox) / s_k, y = (wy - s_oy) / s_k;
    for (int p = 1; p < NP; p++) if ((s_present >> p & 1) && inbox(&s_card[p], x, y)) { s_off ^= 1u << p; return; }
    for (int i = 0; i < 3; i++) if (inbox(&s_mchip[i], x, y)) { s_mil = i; return; }
    for (int i = 0; i < 7; i++) if (inbox(&s_echip[i], x, y)) { s_eco = i; return; }
    if (inbox(&s_btn_stats, x, y)) { s_open = 0; s_hidden_shown = 1; }
    if (inbox(&s_btn_continue, x, y)) { s_open = 0; s_want_exit = 1; }
}
void graphs_key(int dik)
{
    if (dik == 0x01 || dik == 0x1c || dik == 0x9c) { s_open = 0; s_hidden_shown = 1; }   /* Esc, Enter: the game's statistics */
}
/* a click on the button over the game's statistics (cursor in the game's pixels); 1 = taken */
int graphs_button_click(int gx, int gy)
{
    extern RECT g_game_dst;                                               /* where the game's picture is on the window */
    if (!s_pgs || s_open || !s_hidden_shown || s_brect.right <= s_brect.left || !G.rt_w || g_game_dst.right <= g_game_dst.left) return 0;
    float wx = g_game_dst.left + gx * (float)(g_game_dst.right - g_game_dst.left) / G.rt_w;
    float wy = g_game_dst.top + gy * (float)(g_game_dst.bottom - g_game_dst.top) / G.rt_h;
    if (wx >= s_brect.left && wx < s_brect.right && wy >= s_brect.top && wy < s_brect.bottom) { s_open = 1; s_hash = 1; return 1; }
    return 0;
}

void graphs_release(void)
{
    SAFE_RELEASE(s_srv); SAFE_RELEASE(s_tex); SAFE_RELEASE(s_tsrv); SAFE_RELEASE(s_ttex); SAFE_RELEASE(s_bsrv); SAFE_RELEASE(s_btex);
    SAFE_RELEASE(s_dsrv); SAFE_RELEASE(s_dtex);
    s_tw = s_th = s_ttw = s_tth = s_btw = s_bth = s_dtw = s_dth = 0;
    s_hash = s_thash = 1;
}

void graphs_draw(int W, int H, float cx, float cy)
{
    if (!s_pgs) return;
    float k = H / LHh;
    if (LW * k > W) k = W / LW;
    if (!s_open) {                                              /* the button over the game's own pages */
        if (!s_hidden_shown) return;
        int bw = (int)(250 * k), bh = (int)(56 * k);
        if (!s_btex || s_btw != bw || s_bth != bh) { s_k = k; small_tex(bw, bh, paint_button, &s_btex, &s_bsrv, &s_btw, &s_bth); }
        SetRect(&s_brect, W - bw - (int)(30 * k), (int)(20 * k), W - (int)(30 * k), (int)(20 * k) + bh);
        if (s_bsrv) quad_draw(s_bsrv, &s_brect, NULL, s_btw, s_bth, 4, W, H, NULL);
        return;
    }
    if (k != s_k) { s_k = k; s_hash = 1; s_thash = 1; SAFE_RELEASE(s_dsrv); SAFE_RELEASE(s_dtex); s_dtw = 0; }
    s_ox = floorf((W - LW * k) / 2); s_oy = floorf((H - LHh * k) / 2);
    layout();
    unsigned hsh = 2166136261u;
#define MIX(v) hsh = (hsh ^ (unsigned)(v)) * 16777619u
    MIX(s_ns); MIX(s_off); MIX(s_mil); MIX(s_eco); MIX(W); MIX(H); MIX(s_present); MIX(s_start_age); MIX(s_fin_have);
    if (!s_tex || hsh != s_hash) { render(); s_hash = hsh; }
    float bg[4] = { 0.027f, 0.051f, 0.094f, 1.0f };
    RECT full = { 0, 0, W, H };
    quad_draw(NULL, &full, NULL, 1, 1, 4, W, H, bg);
    if (s_srv) {
        RECT dst = { (LONG)s_ox, (LONG)s_oy, (LONG)s_ox + s_tw, (LONG)s_oy + s_th };
        quad_draw(s_srv, &dst, NULL, s_tw, s_th, 4, W, H, NULL);
    }
    /* the pointer over a graph: a line at the nearest sample, a dot on each line, the values */
    float mx = (cx - s_ox) / k, my = (cy - s_oy) / k;
    s_tip_chart = -1;
    for (int c = 0; c < 4 && s_ns >= 2; c++) {
        if (c == 1 || !inbox(&s_chart[c], mx, my)) continue;
        float t = s_tmin + (mx - s_chart[c].x) / s_chart[c].w * (s_tmax - s_tmin);
        int best = -1;
        for (int i = 0; i < s_ns; i++) {
            float v;
            int any = 0;
            for (int p = 1; p < NP && !any; p++) any = (s_present >> p & 1) && !(s_off >> p & 1) && value_of(c, p, &s_samp[i], &v);
            if (any && (best < 0 || fabsf(s_samp[i].t - t) < fabsf(s_samp[best].t - t))) best = i;
        }
        if (best >= 0) { s_tip_chart = c; s_tip_i = best; }
    }
    if (s_tip_chart < 0) return;
    const Box *b = &s_chart[s_tip_chart];
    float lx = floorf(s_ox + tx(b, s_samp[s_tip_i].t) * k);
    float lc[4] = { 0.66f, 0.72f, 0.80f, 0.55f };
    for (float y = b->y; y < b->y + b->h; y += 10) {                    /* dashed */
        RECT ln = { (LONG)lx, (LONG)(s_oy + y * k), (LONG)lx + (k >= 0.75f ? 2 : 1), (LONG)(s_oy + (y + 5) * k) };
        quad_draw(NULL, &ln, NULL, 1, 1, 4, W, H, lc);
    }
    int dsz = (int)(14 * k) & ~1;
    if (dsz < 8) dsz = 8;
    if (!s_dtex || s_dot != dsz) { s_dot = dsz; small_tex(dsz * NP, dsz, paint_dots, &s_dtex, &s_dsrv, &s_dtw, &s_dth); }
    float lo, hi;
    chart_range(s_tip_chart, &lo, &hi);
    int n = 0;
    for (int p = 1; p < NP; p++) {
        float v;
        if (!(s_present >> p & 1) || (s_off >> p & 1) || s_samp[s_tip_i].t > end_of(p) + 1 || !value_of(s_tip_chart, p, &s_samp[s_tip_i], &v)) continue;
        n++;
        float y = s_oy + (b->y + b->h - (v - lo) / (hi - lo) * b->h) * k;
        RECT d = { (LONG)lx + 1 - dsz / 2, (LONG)y - dsz / 2, (LONG)lx + 1 + dsz / 2, (LONG)y + dsz / 2 };
        RECT src = { p * dsz, 0, (p + 1) * dsz, dsz };
        if (s_dsrv) quad_draw(s_dsrv, &d, &src, s_dtw, s_dth, 4, W, H, NULL);
    }
    int tw = (int)(340 * k), th = (int)((52 + n * 30) * k);
    unsigned h2 = (unsigned)s_tip_chart * 7919u + (unsigned)s_tip_i * 31u + s_off * 131u + (unsigned)s_mil * 3u + (unsigned)s_eco * 5u + (unsigned)(k * 1000) + s_fin_have;
    if (!s_ttex || h2 != s_thash) { small_tex(tw, th, paint_tip, &s_ttex, &s_tsrv, &s_ttw, &s_tth); s_thash = h2; }
    float x = lx + 24 * k, y = s_oy + (b->y + 4) * k;
    if (x + s_ttw > s_ox + (b->x + b->w + 160) * k) x = lx - 24 * k - s_ttw;
    RECT d = { (LONG)x, (LONG)y, (LONG)x + s_ttw, (LONG)y + s_tth };
    if (s_tsrv) quad_draw(s_tsrv, &d, NULL, s_ttw, s_tth, 4, W, H, NULL);
}
