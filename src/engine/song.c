/* GROOVE-36 - song.c : presets, demo songs, dice, sample and project files. GPL-3.0-or-later. */
#include "song.h"
#include "oldskool.h"
#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

void (*audio_lock)(int on);
static int rn(int n) { return n > 0 ? rand() % n : 0; }
static int chance(int pc) { return rn(100) < pc; }

/* ------------------------------------------------------------------ basics */
void step_default(int t, Step *s)
{
    memset(s, 0, sizeof *s);
    s->note = t == T_SYN1 ? 45 : t == T_SYN2 ? 57 : 60;
    s->vel = 100; s->len = 1; s->prob = 100; s->ratch = 1;
}

void project_new(void)
{
    memset(&PJ, 0, sizeof PJ);
    for (int i = 0; i < NPAT; i++) { PJ.pat[i].len = 1;
        for (int t = 0; t < NTRK; t++) for (int s = 0; s < NSTEP; s++) step_default(t, &PJ.pat[i].s[t][s]); }
    for (int t = 0; t < NTRK; t++) track_defaults(t);
    for (int i = 0; i < G_COUNT; i++) PJ.g[i] = GI[i].def;
    for (int l = 0; l < NLANE; l++) for (int i = 0; i < NLP; i++) PJ.lp[l][i] = LI[l][i].def;
    memset(PJ.song, -1, sizeof PJ.song); PJ.song[0] = 0; evo_reset();
    preset_apply(T_SYN1, 0); preset_apply(T_SYN2, 4); preset_apply(T_NOISE, 0);
    EV.pat = 0; EV.queued = -1; EV.songpos = 0;
}

/* ------------------------------------------------------------------ presets: pairs of setting, value */
#define END -1
typedef struct { const char *name; int16_t v[60]; } Preset;
#define ENV(a,d,s,r) P_ATTACK,a,P_DECAY,d,P_SUSTAIN,s,P_RELEASE,r
#define VCF(t,c,q,e,d) P_VCF,t,P_CUTOFF,c,P_RESO,q,P_FENV,e,P_FDECAY,d
#define LFO(w,r,d,to) P_LWAVE,w,P_LRATE,r,P_LDEPTH,d,P_LDEST,to
#define A303(w,c,q,e,d,a) P_ENGINE,2,P_ACWAVE,w,P_CUTOFF,c,P_RESO,q,P_FENV,e,P_FDECAY,d,P_ACCENT,a
#define RAVE(s) P_ENGINE,E_RAVE,P_RAVE,s,P_VCF,0,P_LEVEL,96      /* as loud as in X3 Wrapper */
#define SID(w,m,c) P_ENGINE,1,P_SIDWAVE,w,P_SIDMOD,m,P_CHIP,c
static const Preset synth_pre[] = {
 {"303 SAW",   {A303(0,62,100,42,50,95),P_DIST,1,P_DRIVE,38,P_LEVEL,86,END}},
 {"DEEP BASS", {P_OSC1,1,P_OSC2,0,P_MIX,40,P_SUB,90,P_DETUNE,12, ENV(0,70,90,25), VCF(2,45,15,18,50),P_LEVEL,90,END}},
 {"FAT BASS",  {P_OSC1,0,P_OSC2,0,P_INTERVAL,-12,P_DETUNE,35,P_SUB,40, ENV(0,75,100,25), VCF(2,52,35,30,60),P_DRIVE,30,P_LEVEL,84,END}},
 {"WOBBLE",    {P_OSC1,0,P_OSC2,1,P_DETUNE,40,P_SUB,70, ENV(0,80,127,30), VCF(2,62,60,0,50), LFO(0,5,95,1),P_DRIVE,55,END}},
 {"STAB",      {P_OSC1,0,P_OSC2,0,P_INTERVAL,7,P_DETUNE,30, ENV(0,52,0,40), VCF(2,62,30,40,50),P_DELAY,60,P_REVERB,40,END}},
 {"PLUCK",     {P_OSC1,4,P_OSC2,2,P_PW,35,P_INTERVAL,12,P_DETUNE,15, ENV(0,58,0,50), VCF(1,58,40,45,45),P_DELAY,50,P_REVERB,45,END}},
 {"SOFT PAD",  {P_OSC1,0,P_OSC2,4,P_DETUNE,60, P_PWM,60,P_PWMRATE,25, ENV(75,90,110,85), VCF(2,68,15,10,90), LFO(1,1,30,1),P_REVERB,90,P_LEVEL,76,END}},
 {"LEAD",      {P_OSC1,1,P_OSC2,0,P_DETUNE,28, ENV(8,80,100,45), VCF(2,84,25,15,60), LFO(0,17,14,2),P_GLIDE,45,P_DELAY,45,END}},
 {"HOOVER",    {P_OSC1,0,P_OSC2,4,P_INTERVAL,-12,P_DETUNE,90,P_PWM,90,P_PWMRATE,90, ENV(10,80,120,45), VCF(1,100,10,0,60),P_GLIDE,60,P_DRIVE,30,P_REVERB,40,END}},
 {"BELL",      {P_OSC1,3,P_OSC2,3,P_INTERVAL,19,P_DETUNE,5,P_MIX,45, ENV(0,82,0,70), VCF(0,127,0,0,50),P_DELAY,45,P_REVERB,70,END}},
 {"SID BASS",  {SID(2,0,0),P_PW,45,P_PWM,45,P_PWMRATE,35, ENV(0,68,70,20), VCF(1,70,70,35,50),P_LEVEL,90,END}},
 {"SID LEAD",  {SID(2,0,1),P_PW,55,P_PWM,75,P_PWMRATE,50, ENV(5,80,100,45), VCF(0,127,0,0,50), LFO(0,17,14,2),P_GLIDE,40,P_DELAY,50,END}},
 {"SID ARP",   {SID(2,0,1),P_PW,40,P_PWM,60,P_PWMRATE,30,P_ARP,3,P_ARPSPD,1, ENV(0,66,50,40), VCF(0,127,0,0,50),P_DELAY,40,P_REVERB,20,END}},
 {"SID SYNC",  {SID(1,2,0),P_INTERVAL,-7, ENV(0,75,90,35), VCF(1,92,50,20,60), LFO(1,3,25,2),P_DELAY,35,END}},
 {"SID RING",  {SID(0,1,1),P_INTERVAL,17, ENV(0,76,0,60), VCF(0,127,0,0,50),P_DELAY,40,P_REVERB,50,END}},
 {"SID HOLLOW",{SID(4,0,1),P_PW,70,P_PWM,50,P_PWMRATE,40, ENV(3,75,80,40), VCF(1,95,30,15,60),P_DELAY,35,END}},
 {"SID SNARE", {SID(4,0,0),P_HIT,4,P_PW,60, ENV(0,45,0,20), VCF(3,95,30,0,50),P_LEVEL,96,END}},
 {"303 SQUARE",{A303(1,66,95,38,45,95),P_LEVEL,90,END}},
 {"303 RUBBER",{A303(1,50,70,30,30,100),P_DIST,2,P_DRIVE,20,P_LEVEL,92,END}},
 {"303 SCREAM",{A303(0,74,122,50,80,120),P_DIST,3,P_DRIVE,70,P_DELAY,35,P_LEVEL,76,END}},
 {"BLEEP",     {P_ENGINE,3,P_BWAVE,0,P_BSWEEP,12,P_BSWTIME,25, ENV(0,42,0,25), P_VCF,0,P_DELAY,45,END}},
 {"BLOOP",     {P_ENGINE,3,P_BWAVE,0,P_BSWEEP,-24,P_BSWTIME,45, ENV(0,56,0,30), P_VCF,0,P_REVERB,40,END}},
 /* X3 Wrapper picks presets by number: add new ones at the end */
 {"CRUNCH PIANO",{RAVE(OS_PIANO), ENV(0,127,127,29),P_DELAY,20,P_REVERB,38,END}},
 {"RAVE PIANO",{RAVE(OS_PIANO),P_CHORD,10,P_DOUBLE,3, ENV(0,127,127,29),P_DELAY,20,P_REVERB,38,END}},
 {"RAVE ARP",  {RAVE(OS_ARP),P_ARP,10,P_ARPRATE,3,P_ARPWAY,2,P_ARPOCT,2,P_ARPSWELL,127, ENV(0,127,127,29),P_DELAY,53,P_REVERB,28,END}},
 {"PIANO ARP", {RAVE(OS_PIANO),P_ARP,10,P_ARPRATE,3,P_ARPWAY,4,P_ARPOCT,2,P_ARPGATE,127, ENV(0,127,127,45),P_DELAY,40,P_REVERB,50,END}},
 {"BIG HOOVER",{RAVE(OS_HOOVER), ENV(0,127,127,27),P_DELAY,28,P_REVERB,36,END}},
 {"RAVE STAB", {RAVE(OS_STAB), ENV(0,127,127,29),P_DELAY,30,P_REVERB,38,END}},
 {"REESE BASS",{P_OSC1,0,P_OSC2,0,P_MIX,64,P_DETUNE,66,P_SUB,58, ENV(0,70,112,25), VCF(2,56,22,0,50), LFO(1,7,26,1),P_DRIVE,34,P_GLIDE,40,P_LEVEL,96,END}},
 {"HOUSE ORGAN",{RAVE(OS_ORGAN),P_CHORD,10, ENV(0,127,127,29),P_DELAY,13,P_REVERB,20,END}},
 {"ORGAN BASS",{RAVE(OS_ORGAN), ENV(0,60,70,25),P_LEVEL,108,END}},
 {"ORCH HIT",  {RAVE(OS_ORCH), ENV(0,127,127,60),P_DELAY,15,P_REVERB,64,END}},
 {"CHOIR AAH", {RAVE(OS_CHOIR),P_CHORD,10,P_WIDTH,127, ENV(54,127,127,72),P_DELAY,19,P_REVERB,89,END}},
 {"DUB SIREN", {RAVE(OS_SIREN), ENV(37,127,127,38),P_DELAY,108,P_REVERB,44,END}},
 {"MELLOW LEAD",{P_OSC1,0,P_OSC2,0,P_INTERVAL,7,P_DETUNE,30, ENV(10,60,0,40), VCF(2,70,18,30,50),P_DELAY,60,P_REVERB,40,END}},
};
static const Preset noise_pre[] = {
 {"NOISE HAT",  {P_COLOUR,0, ENV(0,30,0,20), VCF(4,104,20,0,40),P_LEVEL,66,END}},
 {"NOISE SNARE",{P_COLOUR,1, ENV(0,52,0,30), VCF(3,82,20,15,40),P_REVERB,30,P_LEVEL,90,END}},
 {"RISER",      {P_COLOUR,0, ENV(110,127,127,50), VCF(3,70,70,0,50), LFO(3,1,110,1),P_REVERB,60,P_DELAY,30,END}},
 {"WIND",       {P_COLOUR,1, ENV(90,110,110,90), VCF(3,66,75,0,50), LFO(5,3,45,1),P_REVERB,80,END}},
 {"OCEAN",      {P_COLOUR,2, ENV(95,110,120,95), VCF(1,80,10,0,50), LFO(0,0,80,3),P_REVERB,50,P_LEVEL,100,END}},
 {"ZAP",        {P_COLOUR,3, ENV(0,45,0,20), VCF(1,60,80,60,40),P_DELAY,50,END}},
 {"METAL HIT",  {P_COLOUR,4, ENV(0,42,0,30), VCF(4,70,30,0,40),P_CRUSH,20,P_REVERB,30,P_LEVEL,66,END}},
 {"VINYL DUST", {P_COLOUR,5, ENV(20,110,127,60), VCF(3,95,10,0,50),P_LEVEL,60,END}},
};
#define COUNT(a) ((int)(sizeof(a) / sizeof(a[0])))
static const Preset *pre_of(int t, int *n)
{
    if (t < NDRUM) { *n = 0; return 0; }
    if (t == T_NOISE) { *n = COUNT(noise_pre); return noise_pre; }
    *n = COUNT(synth_pre); return synth_pre;
}
int preset_count(int t) { int n; pre_of(t, &n); return n; }
const char *preset_name(int t, int i) { int n; const Preset *p = pre_of(t, &n); return n ? p[i % n].name : "DEFAULT"; }
static int preset_find(const char *name) { for (int i = 0; i < COUNT(synth_pre); i++) if (!strcmp(synth_pre[i].name, name)) return i; return 0; }
void preset_to(int16_t *q, int t, int i)
{
    int n; const Preset *p = pre_of(t, &n);
    defaults_to(q, t);
    if (!n) return;
    q[P_FENV] = 0;
    for (const int16_t *v = p[i % n].v; *v != END; v += 2) q[v[0]] = v[1];
}
void preset_apply(int t, int i)
{
    int16_t old[P_COUNT]; memcpy(old, PJ.p[t], sizeof old); preset_to(PJ.p[t], t, i); PJ.p[t][P_PAN] = old[P_PAN];
    if (t < NDRUM) for (int p = P_BRK; p <= P_RUN; p++) PJ.p[t][p] = old[p];     /* a break stays a break */
}

int preset_next(int t, int i)
{
    const int n = preset_count(t); if (!n) return 0; if (t == T_NOISE) return (i + 1) % n;
    int16_t q[P_COUNT]; const int e = PJ.p[t][P_ENGINE]; preset_to(q, t, i);
    if (q[P_ENGINE] != e) { for (int k = 0; k < n; k++) { preset_to(q, t, k); if (q[P_ENGINE] == e) return k; } }        /* the engine was changed by hand: start with its own */
    /* bleeps come last, because there X rolls a new one instead of going on */
    for (int k = i + 1; k < n; k++) { preset_to(q, t, k); if (q[P_ENGINE] != 3) return k; }
    for (int k = 0; k < n; k++) { preset_to(q, t, k); if (q[P_ENGINE] == 3) return k; }
    return 0;
}

/* ------------------------------------------------------------------ demo songs */
const char *const demo_name[NDEMO] = { "DEMO: 909 ACID", "DEMO: 808 ELECTRO", "DEMO: LINN POP", "DEMO: SID CHIP", "DEMO: BLEEP BLOOP", "DEMO: GLITCH FUNK", "DEMO: AMBIENT DRIFT", "DEMO: JUNGLE", "DEMO: PIANO RAVE", "DEMO: DARKSIDE" };

/* x = hit, X = loud, o = soft, 2-4 = quick repeats, ? = plays half the time */
static void row(int p, int t, const char *s)
{
    for (int i = 0; s[i] && i < NSTEP; i++) { Step *k = &PJ.pat[p].s[t][i]; step_default(t, k); const char c = s[i];
        if (c == '.') continue;
        k->on = 1; k->vel = c == 'X' ? 125 : c == 'o' ? 60 : 98;
        if (c >= '2' && c <= '4') k->ratch = c - '0';
        if (c == '?') k->prob = 50; }
}
/* a chopped break: "step:slice" from 1; r = backwards, 2-4 after x = repeats, -n after = pitch down */
static void chop(int p, int t, const char *s)
{
    int st, sl, u;
    while (sscanf(s, " %d:%d%n", &st, &sl, &u) == 2) { s += u; Step *k = &PJ.pat[p].s[t][st]; step_default(t, k); k->on = 1; k->vel = 115; k->cut = sl - 1;
        if (*s == 'r') { k->rev = 1; s++; } if (*s == 'x') { k->ratch = s[1] - '0'; s += 2; } if (*s == '-') k->note = 60 - strtol(s + 1, (char **)&s, 10); }
}
/* notes: "step:note[+length][s]" ; s = slide */
static void tune(int p, int t, const char *s)
{
    int st, nt, used;
    while (sscanf(s, " %d:%d%n", &st, &nt, &used) == 2) { s += used; Step *k = &PJ.pat[p].s[t][st]; step_default(t, k);
        k->on = 1; k->note = nt; if (*s == '+') k->len = strtol(s + 1, (char **)&s, 10);
        if (*s == 's') { k->slide = 1; s++; } if (*s == '!') { k->vel = 125; s++; } }
}
static void gl(int p, int l, const char *s) { int a, n, u; while (sscanf(s, " %d+%d%n", &a, &n, &u) == 2) { PJ.pat[p].gl[l][a] = n; s += u; } }
/* a piano riff: x = the chord, o = the chord softer. Each lasts until the next, but no longer than hold steps */
static void riff(int p, int t, int from, const char *s, int note, int hold)
{
    for (int i = 0; s[i]; i++) if (s[i] != '.') { Step *k = &PJ.pat[p].s[t][from + i]; step_default(t, k); k->on = 1; k->note = note; k->vel = s[i] == 'x' ? 108 : 92; int n = 1; while (s[i + n] == '.' && n < hold) n++; k->len = n; }
}
static const char *const riffs[5] = { "x..o..x..o..x.o.", "x....o..x....o.o", "x..o..x...o...x.", "..x...x...x...x.", "x..o....x..o..o." };      /* the rhythms of X3 Wrapper's piano */
static void copy(int a, int b) { PJ.pat[b] = PJ.pat[a]; }
static void song(const char *s) { int i = 0, n, u; while (i < NSONG && sscanf(s, "%d%n", &n, &u) == 1) { PJ.song[i++] = n - 1; s += u; } }

void project_demo(int n)
{
    project_new();
    int16_t *g = PJ.g;
    if (n == 0) {
        g[G_BPM] = 128; g[G_VOLUME] = 74; g[G_ROOT] = 9; load_kit("kits/909"); preset_apply(T_SYN1, 0); preset_apply(T_SYN2, 4); preset_apply(T_NOISE, 2);
        PJ.p[2][P_REVERB] = 40; PJ.p[3][P_DELAY] = 60; PJ.p[4][P_LEVEL] = 80; PJ.p[5][P_LEVEL] = 84; PJ.p[T_SYN2][P_LEVEL] = 66; PJ.p[T_SYN1][P_DELAY] = 25;
        row(0,0,"X...X...X...X..."); row(0,5,"..x...x...x...x."); row(0,4,"o.o.o.o.o.o.o.oo");
        tune(0,T_SYN1,"0:33! 2:33 3:45+1s 4:33 6:36 7:33 8:33! 10:43 11:45+1s 12:33 14:31 15:33s");
        copy(0,1); row(1,2,"....x.......x..."); row(1,3,"...x..x....x..?."); tune(1,T_SYN2,"3:57 6:57 11:60 14:55");
        copy(1,2); row(2,1,"....x.......x..o"); tune(2,T_SYN1,"0:33! 2:45 3:48s 4:33 6:36 7:45s 8:33! 10:43 11:45s 12:33 13:57s 14:31 15:33s");
        PJ.pat[3].len = 1; row(3,1,"x.x.x.x.xxxx2233"); row(3,0,"X..............."); tune(3,T_NOISE,"0:60+15"); tune(3,T_SYN1,"0:33 2:33 4:36 6:36 8:38 10:38 12:40 13:41 14:43 15:44");
        song("1 1 1 1 2 2 2 4 3 3 3 3 2 2 3 4");
    } else if (n == 1) {
        g[G_BPM] = 116; g[G_ROOT] = 4; load_kit("kits/808"); preset_apply(T_SYN1, 2); preset_apply(T_SYN2, 5); preset_apply(T_NOISE, 0);
        PJ.p[1][P_REVERB] = 35; PJ.p[2][P_REVERB] = 45; PJ.p[7][P_DELAY] = 40; PJ.p[7][P_LEVEL] = 70; PJ.p[3][P_PAN] = -25; PJ.p[7][P_PAN] = 25; g[G_DUCK] = 30;
        row(0,0,"X..x..X...x....."); row(0,1,"....x.......x..."); row(0,4,"x.xxx.x2x.xxx.3."); row(0,5,"......x........."); row(0,7,"..x..x....x..x..");
        tune(0,T_SYN1,"0:28+2 3:28 6:40 8:28+2 11:31 13:33 14:35");
        copy(0,1); row(1,2,"....x.......x.xx"); tune(1,T_SYN2,"0:64 3:67 6:71 8:74 11:71 14:67");
        copy(1,2); tune(2,T_SYN1,"0:24+2 3:24 6:36 8:26+2 11:26 13:38 14:26"); tune(2,T_SYN2,"0:64 3:67 6:72 8:74 11:72 14:66"); row(2,6,"............x.xx");
        PJ.pat[3].len = 1; row(3,2,"x...x...x.x.xx4."); row(3,0,"X......X..X....."); row(3,3,"..x.x..x..x.x...");
        song("1 1 2 2 3 3 2 4 1 2 3 3 3 4");
    } else if (n == 2) {
        g[G_BPM] = 112; g[G_ROOT] = 0; g[G_SCALE] = 2; g[G_DTIME] = 7; load_kit("kits/LINNDRUM"); preset_apply(T_SYN1, 1); preset_apply(T_SYN2, 7); preset_apply(T_NOISE, 1);
        PJ.p[1][P_REVERB] = 80; PJ.p[2][P_REVERB] = 60; PJ.p[6][P_REVERB] = 50; PJ.p[T_SYN2][P_REVERB] = 40; PJ.p[T_SYN2][P_LEVEL] = 68; g[G_RSIZE] = 90;
        PJ.pat[0].len = 2; row(0,0,"X.....x.x.......X.....x.x..x...."); row(0,1,"....X.......X.......X.......X..."); row(0,4,"x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.xx"); row(0,7,"..o...o...o...o...o...o...o...o.");
        tune(0,T_SYN1,"0:36 2:48 4:36 6:48 8:36 10:48 12:36 14:48 16:33 18:45 20:33 22:45 24:41 26:53 28:43 30:55");
        copy(0,1); row(1,2,"....x.......x.......x.......x.x."); tune(1,T_SYN2,"0:76+3 3:79+3 6:84+4 12:83+2 14:79+2 16:81+6 24:77+4 28:74+2s 30:79+2s");
        copy(1,2); tune(2,T_SYN2,"0:84+3 3:83+3 6:79+4 12:76+2 14:79+2 16:81+3 19:84+5s 24:86+4 28:83+4s"); row(2,6,"..............................xx");
        PJ.pat[3].len = 1; row(3,1,"X..x..X..x..XXXX"); row(3,6,"..x..x..x..x...."); row(3,0,"X.......X......."); tune(3,T_SYN1,"0:43+4 4:43+4 8:43+4 12:43+4");
        song("1 1 2 3 2 3 1 4 2 3 2 3 4");
    } else if (n == 7) {
        g[G_BPM] = 166; g[G_VOLUME] = 84; g[G_ROOT] = 9; g[G_DUCK] = 0; g[G_DTIME] = 7; g[G_RSIZE] = 100; load_kit("kits/909");
        load_sample(0, "kits/JUNGLE BREAKS/ROLLER 165 BPM.wav"); load_sample(1, "kits/JUNGLE BREAKS/CHOPPER 165 BPM.wav");
        for (int t = 0; t < 2; t++) { PJ.p[t][P_BRK] = 1; PJ.p[t][P_LEVEL] = 100; PJ.p[t][P_REVERB] = 14; }
        preset_apply(T_SYN1, 1); PJ.p[T_SYN1][P_LEVEL] = 104; PJ.p[T_SYN1][P_GLIDE] = 58; preset_apply(T_SYN2, 6); PJ.p[T_SYN2][P_LEVEL] = 66; preset_apply(T_NOISE, 2); PJ.p[7][P_LEVEL] = 60; PJ.p[7][P_REVERB] = 60;
        for (int i = 0; i < 6; i++) PJ.pat[i].len = 2;
        chop(0,0,"0:1"); tune(0,T_SYN2,"0:57+16 16:60+16");
        copy(0,1); chop(1,0,"0:1 6:4 8:5 14:3 16:9 20:3 22:3 24:13 28:15x3"); tune(1,T_SYN1,"0:33+7 7:36+4s 12:33+4 16:29+7 23:31+4s 28:28+4");
        copy(1,2); chop(2,0,"0:1 4:3 6:3x2 8:1 10:6 14:7r 16:9 18:10 22:3-5 24:1 26:3 28:3x4 30:3-12"); row(2,7,"X...............");
        copy(1,3); chop(3,0,"0:1 4:3 8:3-3 12:3x2 16:1 18:3 20:3r 24:15 26:15x2 28:15x3 30:15x4"); gl(3,L_FILTER,"8+8"); tune(3,T_NOISE,"0:60+31");
        copy(1,4); for (int i = 0; i < NSTEP; i++) step_default(0, &PJ.pat[4].s[0][i]); chop(4,1,"0:1 6:3 8:5 12:7 16:9 20:11 22:3x2 24:13 28:16x3"); tune(4,T_SYN2,"0:64+8 8:62+8 16:60+16");
        copy(2,5); chop(5,1,"0:1 8:5 16:9 24:13"); PJ.p[1][P_VCF] = 0;
        song("1 1 2 3 2 4 5 5 3 4 6 6 2 3 5 4");
    } else if (n == 8) {                                       /* the two instruments shared with X3 Wrapper */
        g[G_BPM] = 138; g[G_VOLUME] = 84; g[G_ROOT] = 9; g[G_DUCK] = 25; g[G_DTIME] = 7; g[G_RSIZE] = 90; load_kit("kits/909");
        load_sample(1, "kits/JUNGLE BREAKS/ROLLER 165 BPM.wav"); PJ.p[1][P_BRK] = 1; PJ.p[1][P_LEVEL] = 88; PJ.p[1][P_REVERB] = 12; PJ.p[2][P_REVERB] = 45;
        preset_apply(T_SYN1, preset_find("RAVE PIANO")); preset_apply(T_SYN2, preset_find("RAVE ARP")); preset_apply(T_NOISE, 2); PJ.p[T_NOISE][P_LEVEL] = 70; PJ.p[T_SYN2][P_LEVEL] = 100;
        static const uint8_t ch[4] = { 57, 53, 60, 55 }; for (int i = 0; i < 6; i++) PJ.pat[i].len = 4;      /* A minor, F, C, G */
        for (int b = 0; b < 4; b++) { char q[40]; riff(0, T_SYN1, b * 16, riffs[0], ch[b], 2); snprintf(q, sizeof q, "%d:%d+16", b * 16, ch[b]); tune(1, T_SYN2, q); }
        for (int b = 0; b < 4; b++) riff(1, T_SYN1, b * 16, "x...............", ch[b], 14);
        row(1,0,"X...X...X...X...X...X...X...X...X...X...X...X...X...X...X...X.xx"); row(1,5,"..x...x...x...x...x...x...x...x...x...x...x...x...x...x...x...x.");
        copy(1,2); for (int b = 0; b < 4; b++) riff(2, T_SYN1, b * 16, riffs[0], ch[b], 2); row(2,2,"....x.......x.......x.......x.......x.......x.......x.......x.xx"); chop(2,1,"0:1 16:9 32:1 44:3x2 48:9 58:3 60:15x3");
        copy(2,3); for (int i = 0; i < NSTEP; i++) step_default(T_SYN2, &PJ.pat[3].s[T_SYN2][i]); for (int b = 0; b < 4; b++) riff(3, T_SYN1, b * 16, riffs[b % 2 ? 1 : 2], ch[b], 3);
        copy(0,4); tune(4,T_NOISE,"0:60+63"); row(4,2,"................................x...x...x...x...x.x.x.x.xxxx2233");
        copy(1,5); chop(5,1,"0:1 16:9 32:1 48:9"); for (int b = 0; b < 4; b++) for (int i = 0; i < 16; i++) step_default(T_SYN1, &PJ.pat[5].s[T_SYN1][b * 16 + i]);
        song("1 5 3 3 4 3 2 6 5 3 4 3");
    } else if (n == 9) {                                       /* Reese bass, rave stabs and a chopped break, 1993 */
        g[G_BPM] = 162; g[G_VOLUME] = 84; g[G_ROOT] = 5; g[G_DUCK] = 0; g[G_DTIME] = 7; g[G_RSIZE] = 100; load_kit("kits/909");
        load_sample(0, "kits/JUNGLE BREAKS/CHOPPER 165 BPM.wav"); PJ.p[0][P_BRK] = 1; PJ.p[0][P_LEVEL] = 100; PJ.p[0][P_REVERB] = 16; PJ.p[7][P_LEVEL] = 60; PJ.p[7][P_REVERB] = 60;
        preset_apply(T_SYN1, preset_find("REESE BASS")); preset_apply(T_SYN2, preset_find("RAVE STAB")); preset_apply(T_NOISE, 3); PJ.p[T_NOISE][P_LEVEL] = 60;
        for (int i = 0; i < 5; i++) PJ.pat[i].len = 2;
        tune(0,T_SYN1,"0:29+14 16:32+8 24:27+7"); tune(0,T_NOISE,"0:60+31"); tune(0,T_SYN2,"0:53! 6:53 12:53");
        copy(0,1); for (int i = 0; i < NSTEP; i++) step_default(T_NOISE, &PJ.pat[1].s[T_NOISE][i]); chop(1,0,"0:1 6:3 8:5 14:3 16:9 22:3 24:13 28:15x3"); row(1,7,"X...............................");
        copy(1,2); tune(2,T_SYN2,"0:53! 3:53 6:53 11:53 14:53 16:58! 19:58 22:58 27:60 30:60"); chop(2,0,"0:1 4:3 6:3x2 8:1 10:6 14:7r 16:9 18:10 22:3-5 24:1 26:3 28:3x4 30:3-12");
        copy(1,3); tune(3,T_SYN1,"0:29+6 6:29+3 10:41+4 16:25+7 24:27+4 28:39+3"); for (int i = 0; i < NSTEP; i++) step_default(T_SYN2, &PJ.pat[3].s[T_SYN2][i]); tune(3,T_SYN2,"2:53 5:53 10:53! 18:58 21:58 26:60!");
        copy(3,4); chop(4,0,"0:1 2:1 4:3 8:3-3 12:3x2 16:1 18:3 20:3r 24:15 26:15x2 28:15x3 30:15x4"); gl(4,L_FILTER,"8+8");
        song("1 1 2 2 3 2 3 5 4 4 3 5 1 2 3 3");
    } else if (n == 5) {
        g[G_BPM] = 98; g[G_ROOT] = 4; g[G_SWING] = 18; g[G_DUCK] = 25; load_kit("kits/ROCK KIT"); preset_apply(T_SYN1, 2); preset_apply(T_SYN2, 5);
        PJ.p[1][P_REVERB] = 25; PJ.p[T_SYN2][P_LEVEL] = 66; PJ.p[4][P_LEVEL] = 84; PJ.lp[L_RETRIG][1] = 20; PJ.lp[L_STRETCH][1] = 10;
        row(0,0,"X..x..x...x..x.."); row(0,1,"....X..o.o..X..o"); row(0,4,"x.xox.xox.xox.x."); row(0,5,"..............x."); tune(0,T_SYN1,"0:28! 3:28 6:31 10:33 11:34s 12:35s 14:26");
        gl(0,L_RETRIG,"14+2"); gl(0,L_CRUSH,"6+2");
        copy(0,1); gl(1,L_REVERSE,"3+1 11+1"); gl(1,L_SHUFFLE,"8+3"); gl(1,L_GATE,"4+2"); tune(1,T_SYN2,"2:64 5:67 8:71 13:69");
        copy(0,2); memset(PJ.pat[2].gl, 0, sizeof PJ.pat[2].gl); gl(2,L_STRETCH,"4+3"); gl(2,L_SHUFFLE,"0+4"); gl(2,L_RETRIG,"8+4"); gl(2,L_FILTER,"8+4"); gl(2,L_TAPE,"12+4"); tune(2,T_SYN2,"0:64+2 6:62 10:59+3");
        song("1 1 2 1 2 3 1 2 2 3");
    } else if (n == 6) {
        g[G_BPM] = 80; g[G_ROOT] = 2; g[G_SCALE] = 5; g[G_AMB] = 1; g[G_AMOOD] = 2; g[G_SHIMMER] = 60; g[G_EVON] = 1; g[G_DTIME] = 9; g[G_RSIZE] = 115; g[G_COMP] = 20; load_kit("kits/CR-78");
        amb_new(rn(100000));
    } else if (n == 4) {
        g[G_BPM] = 104; g[G_ROOT] = 2; g[G_SCALE] = 3; g[G_SWING] = 30; load_kit("kits/CR-78"); preset_apply(T_SYN1, 18); preset_apply(T_NOISE, 7);
        int16_t *b = PJ.p[T_SYN2]; preset_apply(T_SYN2, 21); b[P_CHAOS] = 45; b[P_DELAY] = 60; b[P_REVERB] = 40; b[P_LEVEL] = 82;
        row(0,0,"X..x..x.X.....x."); row(0,1,"....x..o....x..."); row(0,4,"x.xxx.x2x.xxx.x."); row(0,7,"...x......x....."); tune(0,T_NOISE,"0:60+16");
        tune(0,T_SYN1,"0:38! 3:38 6:41 7:50s 8:38! 11:45 14:36");
        copy(0,1); tune(1,T_SYN2,"0:62 2:74 3:69 6:81 8:65 10:77 11:72 14:86"); row(1,3,"..x..x.x..x..x.x");
        copy(1,2); tune(2,T_SYN2,"1:86 4:62 5:74 7:69 9:81 12:57 13:84 15:72"); PJ.pat[2].s[T_SYN2][5].ratch = 3; PJ.pat[2].s[T_SYN2][13].ratch = 4;
        PJ.pat[3].len = 1; tune(3,T_SYN2,"0:62 1:65 2:67 3:69 4:72 5:74 6:77 7:79 8:81 9:84 10:86 12:62+4"); row(3,0,"X.......X......."); row(3,1,"............x.33");
        song("1 1 2 3 2 3 4 2 3 2 3 4");
    } else {
        g[G_BPM] = 125; g[G_ROOT] = 9; g[G_DUCK] = 20; load_kit("kits/505"); preset_apply(T_SYN1, 10); preset_apply(T_SYN2, 12); preset_apply(T_NOISE, 6);
        PJ.p[T_SYN2][P_LEVEL] = 74; PJ.p[T_NOISE][P_LEVEL] = 52;
        PJ.pat[0].len = 2; row(0,0,"X...X...X...X...X...X...X...X..."); row(0,1,"....x.......x.......x.......x..x"); row(0,T_NOISE,"..x...x...x...x...x...x...x...x.");
        tune(0,T_SYN1,"0:33 2:45 3:33 5:33 6:45 8:33 10:45 11:33 13:31 14:43 16:29 18:41 19:29 21:29 22:41 24:31 26:43 27:31 29:31 30:43");
        copy(0,1); tune(1,T_SYN2,"0:57+3 3:57+3 6:57+2 8:57+3 11:57+3 14:57+2 16:53+3 19:53+3 22:53+2 24:55+3 27:55+3 30:55+2");
        copy(1,2); for (int i = 0; i < 32; i++) step_default(T_SYN2, &PJ.pat[2].s[T_SYN2][i]);
        tune(2,T_SYN2,"0:69 2:72 4:76 6:81 8:79 10:76 12:72 14:69 16:69 18:72 20:77 22:81 24:79 26:74 28:71 30:67");
        PJ.pat[3].len = 1; row(3,1,"x.x.x.x.x.x.xx33"); row(3,0,"X...X...X...X..."); tune(3,T_SYN1,"0:33 2:33 4:33 6:33 8:31 10:31 12:31 14:31"); tune(3,T_SYN2,"0:57+8 8:55+8");
        song("1 2 2 3 2 3 4 1 2 3 3 4");
    }
}

/* ------------------------------------------------------------------ dice */
/* How likely a hit is on each of the 16 steps, per kind of track: random, but it still grooves. */
static const uint8_t odds[NTRK][16] = {
 {99,4,12,18, 45,4,22,14, 80,6,35,10, 45,8,28,16}, {2,5,6,14, 97,4,6,22, 3,16,8,6, 97,5,12,26}, {1,2,5,8, 70,3,5,12, 2,6,8,6, 72,4,16,18},
 {14,10,28,36, 8,18,34,14, 14,30,28,34, 8,22,34,22}, {85,42,88,42, 85,42,88,42, 85,42,88,42, 85,42,88,55}, {4,4,60,4, 4,4,60,8, 4,4,60,4, 4,4,60,14},
 {4,6,8,14, 5,8,12,14, 8,8,18,18, 14,18,26,34}, {12,14,32,20, 10,26,28,14, 14,20,34,24, 10,28,28,20},
 {92,28,48,46, 36,26,56,34, 66,28,52,46, 36,30,52,38}, {50,14,26,44, 14,18,48,14, 36,18,22,46, 14,20,44,16}, {8,12,44,12, 12,10,44,16, 8,12,44,12, 12,10,46,24} };

void dice_pattern(int t, int dens, int amt)
{
    Pattern *p = &PJ.pat[EV.pat];
    const int n = p->len * 16, syn = t == T_SYN1 || t == T_SYN2;
    int note = syn ? scale_snap((t == T_SYN1 ? 24 : 48) + PJ.g[G_ROOT] + 12, 1) : 60;
    const int home = note, acid = syn && PJ.p[t][P_ENGINE] == 2, minor = syn && PJ.p[t][P_ENGINE] == E_RAVE && OS_MINOR(PJ.p[t][P_RAVE]);
    Step bar[16];
    if (is_break(t)) {                                         /* chop: the loop in order, with slices swapped, rolled, turned round and dropped in pitch */
        const int sl = brk_slices(t); const float per = brk_steps(t) / sl; const int hop = per > 2 ? 2 : per < 1 ? 1 : (int)per;
        for (int i = 0; i < n; i++) { Step *s = &p->s[t][i], d; step_default(t, &d); d.vel = 112;
            const int home = (int)(i / per) % sl, wild = i % 16 >= 10;
            d.on = i % 16 == 0 || (i % hop == 0 && chance(30 + dens / 2)) || (dens > 40 && chance(dens / 14)); d.cut = home;
            if (i % 16 && chance(wild ? 60 : 38)) d.cut = rn(sl);
            if (i % 16 && chance(wild ? 22 : 7)) d.ratch = 2 + rn(3);
            if (i % 16 && chance(7)) d.rev = 1;
            if (i % 16 && chance(wild ? 12 : 4)) { static const int8_t dn[5] = { -12, -7, -5, -3, 5 }; d.note = 60 + dn[rn(5)]; }
            if (chance(amt)) *s = d; }
        return;
    }
    const int arps_ = syn && PJ.p[t][P_ARP] && PJ.p[t][P_ARPRATE], keys = syn && PJ.p[t][P_ENGINE] == E_RAVE && PJ.p[t][P_CHORD] && !arps_;
    if (arps_ || keys) {                                       /* chords: a root for each bar or half bar. The arpeggio holds it, the piano plays a riff on it */
        const int8_t *w = (const int8_t[4][4]){ {0,5,2,6}, {0,3,5,4}, {0,0,5,6}, {0,2,3,6} }[rn(4)]; const char *rf = riffs[rn(5)]; int half = chance(25) ? 8 : 16, lo = t == T_SYN1 && arps_ ? 45 : 57;
        for (int i = 0; i < n; i++) { Step *s = &p->s[t][i], d; step_default(t, &d); int r = scale_snap(48 + PJ.g[G_ROOT], 1); for (int k = 0; k < w[i / half % 4]; k++) r = scale_snap(r + 1, 1);
            while (r > lo + 6) r -= 12; while (r < lo - 5) r += 12;
            if (arps_) { d.on = i % half == 0; d.len = half; d.vel = 100; } else { const char c = rf[i % 16]; d.on = c != '.' && (i % 16 == 0 || chance(60 + dens / 2)); d.vel = c == 'x' ? 108 : 92; d.len = 2; }
            d.note = r; if (chance(amt)) *s = d; }
        return;
    }
    for (int i = 0; i < n; i++) {
        Step *s = &p->s[t][i], d;
        /* later bars mostly repeat the first, with small changes: that is what makes it a pattern */
        if (i >= 16 && chance(80)) d = bar[i % 16];
        else {
            step_default(t, &d);
            const int o = odds[t][i % 16] * dens / 50;
            d.on = chance(o > 97 ? 97 : o);
            d.vel = i % 4 == 0 ? 100 + rn(14) : 60 + rn(50); if (chance(10)) d.vel = 125;
            if (!syn && chance(6)) d.ratch = 2 + rn(3);
            if (chance(8)) d.prob = 40 + 10 * rn(5);
            if (syn && d.on) {
                if (chance(35)) note = home;                    /* come home often */
                else { const int j = rn(5) - 2; for (int k = 0; k < abs(j); k++) note = scale_snap(note + (j > 0 ? 1 : -1), j > 0 ? 1 : -1); if (chance(15)) note += chance(50) ? 12 : -12; }
                if (note < home - 12) note += 12;
                if (note > home + 19) note -= 12;
                d.note = scale_snap(note, 1); if (minor) for (int k = 0; k < 9 && !key_fits(t, d.note); k++) d.note = scale_snap(d.note + 1, 1); if (minor) while (d.note > 64) d.note -= 12;       /* a ready-made minor chord only fits on some notes */
                d.len = t == T_SYN1 ? 1 + chance(20) : 1 + rn(3); d.slide = chance(acid ? 30 : t == T_SYN1 ? 22 : 8);
                if (acid) d.vel = chance(32) ? 125 : 90;
            }
            if (t == T_NOISE) d.len = 1 + (chance(10) ? 3 : 0);
        }
        if (i < 16) bar[i] = d;
        if (chance(amt)) *s = d;                               /* amount 100 = all new, 20 = a few steps change */
    }
}

/* Glitch blocks where they tend to work: ends of beats and bars, with the odd surprise. */
void dice_glitch(int dens, int amt)
{
    Pattern *p = &PJ.pat[EV.pat]; static const uint8_t odd[16] = { 3,3,8,14, 5,5,12,18, 5,8,14,18, 14,18,26,22 }, ln[8] = { 1,1,2,2,2,3,4,4 };
    if (amt > 60) memset(p->gl, 0, sizeof p->gl);
    for (int i = 0; i < 16; i++) if (chance(odd[i] * dens / 38)) { const int l = rn(NLANE); int n = ln[rn(8)]; if (n > 16 - i) n = 16 - i; p->gl[l][i] = n; if (chance(60)) i += n - 1; }
    for (int l = 0; l < NLANE; l++) { for (int i = 0; i < 16; i++) if (p->gl[l][i]) for (int k = 1; k < p->gl[l][i] && i + k < 16; k++) if (p->gl[l][i + k]) p->gl[l][i] = k;
        for (int k = 0; k < NLP - 1; k++) if (chance(amt)) { const ParamInfo *q = &LI[l][k]; PJ.lp[l][k] = chance(35) ? q->def : q->min + rn(q->max - q->min + 1); } }
    PJ.g[G_GLON] = 1;
}

/* Sensible limits for random settings: nothing painfully loud, silent or endless. */
static int dice_range(int t, int p, int *lo, int *hi)
{
    const ParamInfo *q = &PI[p]; *lo = q->min; *hi = q->max;
    const int drum = t < NDRUM, bass = t == T_SYN1;
    switch (p) {
    case P_LEVEL: case P_PAN: case P_CHOKE: case P_BRK: case P_SLICES: case P_BARS: case P_FIT: case P_RUN: return 0;
    case P_TUNE: *lo = -7; *hi = 7; if (t == 0) { *lo = -4; *hi = 3; } break;
    case P_START: *lo = 0; *hi = chance(20) ? 30 : 0; break;
    case P_REVERSE: *hi = chance(12) && t > 1; break;
    case P_INTERVAL: { static const int iv[] = {-12,-12,-5,0,0,0,7,7,12,12,19}; *lo = *hi = iv[rn(11)]; break; }
    case P_MIX: *lo = 20; *hi = 107; break;
    case P_SUB: *hi = bass ? 100 : 30; break;
    case P_DETUNE: *hi = 80; break;
    case P_ARP: if (!chance(bass ? 8 : 35)) *hi = 0; break;
    case P_ARPSPD: *hi = 5; break;
    case P_ARPRATE: if (chance(35)) *hi = 0; else { *lo = 1; *hi = 5; } break;
    case P_ARPOCT: *hi = 3; break;
    case P_ARPGATE: *lo = 40; break;
    case P_CHORD: *lo = 9; if (bass || OS_MINOR(PJ.p[t][P_RAVE]) || chance(40)) *lo = *hi = 0; break;
    case P_DOUBLE: if (bass) *hi = 0; break;
    case P_HIT: *hi = chance(20) ? 3 : 0; break;
    case P_ATTACK: *hi = chance(15) && !drum ? 70 : 6; break;
    case P_DECAY: *lo = drum ? 45 : 40; *hi = drum ? 127 : 95; break;
    case P_RELEASE: *lo = 10; *hi = 75; break;
    case P_VCF: if (drum) { if (!chance(35)) *hi = 0; } else if (bass) { *lo = 1; *hi = 2; } else *lo = 1; break;
    case P_CUTOFF: *lo = drum ? 70 : 38; *hi = drum ? 120 : 100; break;
    case P_RESO: *hi = 95; if (!drum && t != T_NOISE && PJ.p[t][P_ENGINE] == 2) { *lo = 60; *hi = 118; } break;
    case P_ACCENT: *lo = 60; break;
    case P_ENGINE: if (bass) *hi = 2; if (chance(30)) *lo = *hi = E_RAVE; break;
    case P_RAVE: { static const uint8_t lowd[4] = { OS_ORGAN, OS_ORGAN, OS_ORGAN, OS_PIANO }, high[8] = { OS_PIANO, OS_PIANO, OS_ARP, OS_HOOVER, OS_STAB, OS_STAB, OS_ORGAN, OS_CHOIR }; *lo = *hi = bass ? lowd[rn(4)] : high[rn(8)]; break; }
    case P_BREP: if (!chance(40)) *hi = 0; break;
    case P_CHAOS: *hi = 50; break;
    case P_FENV: *lo = -10; *hi = 55; break;
    case P_FDECAY: *lo = 25; *hi = 85; break;
    case P_DRIVE: *hi = chance(50) ? 70 : 0; break;
    case P_CRUSH: *hi = chance(25) ? 70 : 0; break;
    case P_LDEPTH: *hi = chance(45) ? 70 : 0; break;
    case P_DELAY: *hi = t == 0 || bass ? 15 : 70; break;
    case P_REVERB: *hi = t == 0 || bass ? 10 : 80; break;
    }
    return 1;
}
/* A random bleep that is meant to sound like something: pick a kind, then roll inside that kind's limits. */
const char *dice_bleep(int t)
{
    #define R(a, b) ((a) + rn((b) - (a) + 1))
    int16_t *p = PJ.p[t]; const int lev = p[P_LEVEL], pan = p[P_PAN], dl = p[P_DELAY], rv = p[P_REVERB];
    track_defaults(t); p[P_ENGINE] = 3; p[P_VCF] = 0; p[P_FENV] = 0; p[P_LEVEL] = lev < 60 ? 80 : lev; p[P_PAN] = pan; p[P_DELAY] = dl ? dl : R(0, 60); p[P_REVERB] = rv ? rv : R(0, 50);
    p[P_SUSTAIN] = 0; p[P_RELEASE] = R(15, 45); p[P_CHAOS] = chance(40) ? R(5, 45) : 0;
    static const char *const name[10] = { "BLIP", "ZAP", "BLOOP", "COIN", "BIRD", "ROBOT", "BUBBLE", "BELL", "SIREN", "GLITCH" };
    const int k = rn(10);
    switch (k) {
    case 0: p[P_BWAVE] = R(0, 2); p[P_DECAY] = R(25, 45); p[P_BSWEEP] = R(-5, 5); break;
    case 1: p[P_BWAVE] = R(0, 3); p[P_BSWEEP] = R(24, 60); p[P_BSWTIME] = R(20, 50); p[P_DECAY] = R(38, 60); if (chance(40)) { p[P_VCF] = 1; p[P_CUTOFF] = R(70, 110); p[P_RESO] = R(20, 90); } break;
    case 2: p[P_BWAVE] = R(0, 1); p[P_BSWEEP] = -R(10, 40); p[P_BSWTIME] = R(30, 58); p[P_DECAY] = R(45, 65); break;
    case 3: { static const int iv[] = {4,5,7,12,7,5}; p[P_BWAVE] = R(1, 2); p[P_BJUMP] = iv[rn(6)]; p[P_BJTIME] = R(24, 42); p[P_DECAY] = R(50, 66); break; }
    case 4: p[P_BWARB] = R(40, 120); p[P_BWSPD] = R(45, 100); p[P_BSWEEP] = R(-20, 30); p[P_BSWTIME] = R(40, 60); p[P_DECAY] = R(48, 66); if (chance(50)) p[P_BREP] = R(40, 80); break;
    case 5: p[P_BWAVE] = R(0, 3); p[P_BFM] = R(50, 110); p[P_BRATIO] = R(1, 24); p[P_BREP] = chance(60) ? R(40, 100) : 0; p[P_DECAY] = R(50, 70); p[P_CRUSH] = chance(40) ? R(20, 70) : 0; break;
    case 6: p[P_BSWEEP] = -R(14, 30); p[P_BSWTIME] = R(25, 45); p[P_BREP] = R(45, 85); p[P_BWARB] = R(0, 40); p[P_DECAY] = R(52, 70); break;
    case 7: { static const int rt[] = {11,14,20,28,16,24}; p[P_BFM] = R(35, 75); p[P_BRATIO] = rt[rn(6)]; p[P_DECAY] = R(65, 88); p[P_RELEASE] = R(50, 75); break; }
    case 8: p[P_BWAVE] = R(0, 2); p[P_BWARB] = R(70, 127); p[P_BWSPD] = R(10, 40); p[P_DECAY] = R(65, 85); p[P_SUSTAIN] = 60; break;
    default: p[P_BWAVE] = R(0, 3); p[P_BSWEEP] = R(-50, 60); p[P_BSWTIME] = R(10, 50); p[P_BFM] = R(0, 110); p[P_BRATIO] = R(1, 32); p[P_BREP] = R(60, 127); p[P_CRUSH] = R(0, 90); p[P_DECAY] = R(35, 65); p[P_CHAOS] = R(50, 127); break;
    }
    return name[k];
    #undef R
}
void dice_sound(int t, int amt)
{
    if ((t == T_SYN1 || t == T_SYN2) && PJ.p[t][P_ENGINE] == 3 && amt >= 50) { dice_bleep(t); return; }
    for (int p = 0; p < P_COUNT; p++) {
            int lo, hi; if (!track_has(t, p) || !dice_range(t, p, &lo, &hi)) continue;
        if (is_break(t) && (p == P_START || p == P_REVERSE || p == P_DECAY || p == P_ATTACK || p == P_TUNE)) continue;   /* a break must stay a break */
        const int want = lo + rn(hi - lo + 1); int16_t *v = &PJ.p[t][p];
        if (PI[p].fmt == F_ENUM) { if (chance(amt)) *v = want; }
        else *v += (want - *v) * amt / 100;                    /* amount 100 = brand new, 20 = a nudge */
    }
}
void dice_fx(int amt)
{
    static const int8_t rg[][3] = { {G_DTIME,2,9},{G_DFB,20,90},{G_DTONE,30,120},{G_DPING,0,1},{G_DWOB,0,60},{G_RSIZE,20,120},{G_RDAMP,10,110},{G_RPRE,0,60},{G_DRIVE,0,60},{G_COMP,20,80},{G_DUCK,0,100},{G_SWING,0,45} };
    for (int i = 0; i < COUNT(rg); i++) { const int w = rg[i][1] + rn(rg[i][2] - rg[i][1] + 1); int16_t *v = &PJ.g[rg[i][0]];
        if (GI[rg[i][0]].fmt == F_ENUM) { if (chance(amt)) *v = w; } else *v += (w - *v) * amt / 100; }
}

/* ------------------------------------------------------------------ files */
static int is_dir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
static int by_name(const void *a, const void *b) { return strcasecmp(((const Entry *)a)->path, ((const Entry *)b)->path); }

static void scan_tree(const char *dir, int depth, Entry *o, int max, int *n)
{
    DIR *d = opendir(dir); if (!d) return;
    const int from = *n; struct dirent *e;
    while ((e = readdir(d)) && *n < max) { if (e->d_name[0] == '.') continue;
        char p[600]; snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (strlen(p) > 250 || !is_dir(p)) continue;
        strcpy(o[*n].path, p); (*n)++; }
    closedir(d);
    const int to = *n; qsort(o + from, to - from, sizeof *o, by_name);
    if (depth > 0) for (int i = from; i < to; i++) scan_tree(o[i].path, depth - 1, o, max, n);
}
int scan_folders(Entry *o, int max)
{
    int n = 0; scan_tree("kits", 0, o, max, &n);
    for (int i = 0; i < n; i++) snprintf(o[i].name, sizeof o[i].name, "%.60s", o[i].path + 5);
    const int k = n; strcpy(o[n].path, "samples"); n++; scan_tree("samples", 3, o, max, &n);
    qsort(o + k, n - k, sizeof *o, by_name);
    for (int i = k; i < n; i++) snprintf(o[i].name, sizeof o[i].name, "%.60s", o[i].path[7] ? o[i].path + 8 : "MY SAMPLES");
    return n;
}
int scan_files(const char *dir, Entry *o, int max)
{
    DIR *d = opendir(dir); if (!d) return 0;
    int n = 0; struct dirent *e;
    while ((e = readdir(d)) && n < max) { const char *x = strrchr(e->d_name, '.');
        if (e->d_name[0] == '.' || !x || (strcasecmp(x, ".wav") && strcasecmp(x, ".wave"))) continue;
        if (strlen(dir) + strlen(e->d_name) > 250) continue;
        snprintf(o[n].path, sizeof o[n].path, "%.120s/%.130s", dir, e->d_name);
        snprintf(o[n].name, sizeof o[n].name, "%.*s", (int)(x - e->d_name) > 60 ? 60 : (int)(x - e->d_name), e->d_name); n++; }
    closedir(d); qsort(o, n, sizeof *o, by_name); return n;
}

/* ---- loops: how long are they, and where do the hits begin? */
int is_loop(const char *path) { const char *b = strrchr(path, '/'); b = b ? b + 1 : path; for (; *b; b++) if (!strncasecmp(b, "BPM", 3) || !strncasecmp(b, "BREAK", 5) || !strncasecmp(b, "LOOP", 4)) return 1; return 0; }
static void study(Sample *s, const char *path)
{
    const int n = s->frames - 2, fr = (int)(s->rate * SR); const float sec = (float)n / fr;
    /* a tempo in the name settles it; otherwise the number of bars that gives a likely tempo */
    float bpm = 0; for (const char *b = path; *b; b++) if (!strncasecmp(b, "BPM", 3)) { const char *q = b; while (q > path && !isdigit((unsigned char)q[-1]) && b - q < 2) q--; const char *e = q; while (q > path && (isdigit((unsigned char)q[-1]) || q[-1] == '.')) q--; if (e > q) bpm = atof(q); }
    s->beats = 4; if (bpm >= 50 && bpm <= 250) { const float b = roundf(sec * bpm / 60); if (b >= 1) s->beats = b; }
    else { for (float b = 1; b <= 64; b *= 2) if (b * 60 / sec >= 88 && b * 60 / sec < 176) s->beats = b; }
    /* 32 even pieces, each moved to the sharpest rise in level close by */
    const int w = fr / 700 + 1, back = fr * 12 / 1000, fwd = fr * 16 / 1000;
    for (int i = 0; i <= 32; i++) { const int g = (int64_t)n * i / 32; int best = g; float top = 0;
        if (i && i < 32) for (int k = g - back; k < g + fwd; k += w / 2 + 1) { float a = 1e-4f, b = 0; if (k - w * 3 < 0 || k + w >= n) continue;
            for (int j = 0; j < w; j++) b += fabsf(s->d[(k + j) * s->ch] - s->d[(k + j - 1) * s->ch]); for (int j = 1; j < w * 3; j++) a += fabsf(s->d[(k - j) * s->ch] - s->d[(k - j - 1) * s->ch]) / 3;
            const float r = b / (a + .02f * w); if (b > .01f * w && r > 2.2f && r > top) { top = r; best = k - w / 2; } }
        s->cut[i] = best < 0 ? 0 : best; }
    float mx = 1e-6f, v[184]; for (int i = 0; i < 184; i++) { v[i] = 0; for (int64_t k = (int64_t)n * i / 184; k < (int64_t)n * (i + 1) / 184; k++) { const float a = fabsf(s->d[k * s->ch]); if (a > v[i]) v[i] = a; } if (v[i] > mx) mx = v[i]; }
    for (int i = 0; i < 184; i++) s->view[i] = v[i] / mx * 255;
}

static uint32_t u32(const uint8_t *b) { return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; }
int load_sample(int slot, const char *path)
{
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    uint8_t h[12], c[8], fm[40] = {0}; Sample s = {0}; int fmt = 0, bits = 0, ch = 0, rate = 0;
    if (fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVE", 4))
    while (fread(c, 1, 8, f) == 8) {
        const uint32_t sz = u32(c + 4);
        if (!memcmp(c, "fmt ", 4)) { const uint32_t k = sz > 40 ? 40 : sz; if (fread(fm, 1, k, f) != k) break;
            fseek(f, sz - k + (sz & 1), SEEK_CUR);
            fmt = fm[0] | fm[1] << 8; ch = fm[2] | fm[3] << 8; rate = u32(fm + 4); bits = fm[14] | fm[15] << 8; if (fmt == 0xFFFE) fmt = fm[24] | fm[25] << 8;
        } else if (!memcmp(c, "data", 4)) {
            const int by = bits / 8;
            if (ch < 1 || ch > 32 || rate < 1000 || rate > 400000 || !((fmt == 1 && by >= 1 && by <= 4) || (fmt == 3 && by == 4))) break;
            const long at = ftell(f); fseek(f, 0, SEEK_END); const long left = ftell(f) - at; fseek(f, at, SEEK_SET);
            long fr = (sz < (uint32_t)left ? (long)sz : left) / (by * ch); if (fr > rate * 60L) fr = rate * 60L;   /* a minute at most */
            if (fr < 8) break;
            uint8_t *raw = malloc((size_t)fr * by * ch); const int oc = ch > 1 ? 2 : 1; float *d = calloc(fr + 4, sizeof(float) * oc);
            if (!raw || !d) { free(raw); free(d); break; }
            fr = fread(raw, by * ch, fr, f);
            for (long i = 0; i < fr; i++) for (int k = 0; k < oc; k++) { const uint8_t *b = raw + (i * ch + k) * by; float x;
                if (fmt == 3) { memcpy(&x, b, 4); if (!(x > -8 && x < 8)) x = 0; }
                else if (by == 1) x = (b[0] - 128) / 128.f;
                else if (by == 2) x = (int16_t)(b[0] | b[1] << 8) / 32768.f;
                else x = (int32_t)((uint32_t)b[by-3] << 8 | b[by-2] << 16 | (uint32_t)b[by-1] << 24) / 2147483648.f;
                d[i * oc + k] = x; }
            free(raw); s.d = d; s.frames = fr + 2; s.ch = oc; s.rate = (float)rate / SR; break;
        } else fseek(f, (long)sz + (sz & 1), SEEK_CUR);
    }
    fclose(f);
    if (!s.d) return 0;
    study(&s, path);
    audio_lock(1); eng_set_sample(slot, s); if (slot < NDRUM) snprintf(PJ.smp[slot], sizeof PJ.smp[slot], "%.250s", path); audio_lock(0);
    return 1;
}
void reload_samples(void)
{
    for (int i = 0; i < NDRUM; i++) { char p[256]; strcpy(p, PJ.smp[i]);
        if (!p[0] || !load_sample(i, p)) { audio_lock(1); eng_set_sample(i, (Sample){0}); audio_lock(0); } }
}

/* Which drum is it? Goes by the words in the file name. */
static int has_word(const char *name, const char *w)
{
    const int n = strlen(w);
    for (const char *p = name; *p; p++) if (!strncasecmp(p, w, n)) {
        if (n > 3) return 1;                                   /* short codes such as BD must stand alone */
        if ((p == name || !isalpha((unsigned char)p[-1])) && !isalpha((unsigned char)p[n])) return 1; }
    return 0;
}
int load_kit(const char *dir)
{
    static const char *const w[NDRUM][10] = { {"KICK","BD","KIK","BASSDRUM","BASS DRUM","BASS","KD"}, {"SNARE","SD","SNR","SN"}, {"CLAP","CP","SNAP","CLP"}, {"RIM","STICK","RS","CLAVE","BLOCK","RIMSHOT"},
        {"HATCL","CLOSED","CH","HHC","CLHAT","HIHAT","HAT","HH"}, {"HATOP","OPEN","OH","HHO","OPHAT"}, {"TOM","TT","CONGA","BONGO","LT","MT","HT"}, {"PERC","COW","CRASH","CYM","RIDE","SHAKE","TAMB","CB"} };
    static Entry f[MAXFILE]; const int n = scan_files(dir, f, MAXFILE); static uint8_t used[MAXFILE]; memset(used, 0, sizeof used);
    if (!n) return 0;
    int pick[NDRUM]; static const int order[NDRUM] = {5,4,0,1,2,3,6,7}; memset(pick, -1, sizeof pick);
    for (int k = 0; k < NDRUM; k++) { const int t = order[k];
        for (int j = 0; j < 10 && w[t][j] && pick[t] < 0; j++) for (int i = 0; i < n; i++) if (!used[i] && has_word(f[i].name, w[t][j])) { pick[t] = i; used[i] = 1; break; } }
    for (int t = 0, i = 0; t < NDRUM; t++) if (pick[t] < 0) { while (i < n && used[i]) i++; if (i < n) { pick[t] = i; used[i] = 1; } }
    int got = 0;
    for (int t = 0; t < NDRUM; t++) if (pick[t] >= 0) got += load_sample(t, f[pick[t]].path);
    return got;
}
void dice_kit(const uint8_t *locked)
{
    static Entry fo[MAXFOLD], f[MAXFILE]; const int nf = scan_folders(fo, MAXFOLD); if (!nf) return;
    static const char *const w[NDRUM] = {"KICK","SNARE","CLAP","RIM","HATCL","HATOP","TOM","PERC"};
    for (int t = 0; t < NDRUM; t++) if (!locked[t] && !is_break(t)) for (int tries = 0; tries < 20; tries++) {
        const int n = scan_files(fo[rn(nf)].path, f, MAXFILE); int c[64], k = 0;
        for (int i = 0; i < n && k < 64; i++) if (has_word(f[i].name, w[t])) c[k++] = i;
        if (k && load_sample(t, f[c[rn(k)]].path)) break; }
}

void track_name(int t, char *o)
{
    if (t >= NDRUM) { strcpy(o, t == T_SYN1 ? "SYNTH 1" : t == T_SYN2 ? "SYNTH 2" : "NOISE"); return; }
    if (!PJ.smp[t][0]) { strcpy(o, "EMPTY"); return; }
    const char *s = strrchr(PJ.smp[t], '/'); s = s ? s + 1 : PJ.smp[t]; const char *b = s;
    while (isdigit((unsigned char)*s) || *s == ' ' || *s == '_' || *s == '-') s++;
    if (!*s || *s == '.') s = b;
    if (!strncmp(s, "PERC ", 5)) s += 5;
    const char *end = strstr(s, "BPM"); if (end) while (end > s && !isalpha((unsigned char)end[-1])) end--;       /* ROLLER 165 BPM is just ROLLER */
    int n = 0; while (*s && *s != '.' && n < 9 && !(end && end > b && s >= end)) { const unsigned char c = *s++; o[n++] = c < 32 || c > 126 ? '?' : toupper(c); } o[n] = 0;
    if (!strcmp(o, "HATCL")) strcpy(o, "CL HAT"); if (!strncmp(o, "HATOP", 5)) strcpy(o, "OP HAT");
}

/* ---- projects: plain text, one fact a line, so a newer version can still read an old song */
int project_save(const char *path)
{
    char tmp[300]; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w"); if (!f) return 0;
    fprintf(f, "GROOVE36 1\n");
    for (int i = 0; i < G_COUNT; i++) if (i != G_STEPS) fprintf(f, "g %d %s\n", PJ.g[i], GI[i].name);
    for (int t = 0; t < NTRK; t++) { fprintf(f, "m %d %d %d\n", t, PJ.mute[t], PJ.solo[t]);
        if (t < NDRUM) fprintf(f, "s %d %s\n", t, PJ.smp[t]);
        for (int p = 0; p < P_COUNT; p++) if (track_has(t, p)) fprintf(f, "p %d %d %s\n", t, PJ.p[t][p], PI[p].name); }
    for (int i = 0; i < NPAT; i++) { fprintf(f, "l %d %d\n", i, PJ.pat[i].len);
        for (int l = 0; l < NLANE; l++) for (int k = 0; k < 16; k++) if (PJ.pat[i].gl[l][k]) fprintf(f, "b %d %d %d %d\n", i, l, k, PJ.pat[i].gl[l][k]);
        for (int t = 0; t < NTRK; t++) for (int k = 0; k < NSTEP; k++) { const Step *s = &PJ.pat[i].s[t][k]; if (s->on) fprintf(f, "n %d %d %d %d %d %d %d %d %d %d %d\n", i, t, k, s->note, s->vel, s->len, s->slide, s->prob, s->ratch, s->cut, s->rev); } }
    for (int l = 0; l < NLANE; l++) for (int i = 0; i < NLP; i++) fprintf(f, "q %d %d %d\n", l, i, PJ.lp[l][i]);
    for (int i = 0; i < NSONG && PJ.song[i] >= 0; i++) fprintf(f, "o %d %d\n", i, PJ.song[i]);
    fprintf(f, "x %d %d\nend\n", PJ.songmode, EV.pat);
    int ok = !ferror(f) && !fflush(f) && !fsync(fileno(f)); ok &= !fclose(f);
    return ok && !rename(tmp, path);                           /* the old file is only replaced once the new one is complete */
}
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
int project_load(const char *path)
{
    FILE *f = fopen(path, "r"); if (!f) return 0;
    char ln[400]; if (!fgets(ln, sizeof ln, f) || strncmp(ln, "GROOVE36", 8)) { fclose(f); return 0; }
    audio_lock(1); eng_stop(); project_new(); PJ.song[0] = -1;
    while (fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\r\n")] = 0; int a, b, c, n = 0, v[11] = {0};
        switch (ln[0]) {
        case 'g': if (sscanf(ln, "g %d %n", &a, &n) == 1 && n) for (int i = 0; i < G_COUNT; i++) if (!strcmp(ln + n, GI[i].name)) PJ.g[i] = lim(a, GI[i].min, GI[i].max); break;
        case 'm': if (sscanf(ln, "m %d %d %d", &a, &b, &c) == 3 && a >= 0 && a < NTRK) { PJ.mute[a] = !!b; PJ.solo[a] = !!c; } break;
        case 's': if (sscanf(ln, "s %d %n", &a, &n) == 1 && n && a >= 0 && a < NDRUM) snprintf(PJ.smp[a], 256, "%.250s", ln + n); break;
        case 'p': if (sscanf(ln, "p %d %d %n", &a, &b, &n) == 2 && n && a >= 0 && a < NTRK) for (int i = 0; i < P_COUNT; i++) if (!strcmp(ln + n, PI[i].name)) PJ.p[a][i] = lim(b, PI[i].min, PI[i].max); break;
        case 'l': if (sscanf(ln, "l %d %d", &a, &b) == 2 && a >= 0 && a < NPAT) PJ.pat[a].len = lim(b, 1, 4); break;
        case 'n': if (sscanf(ln, "n %d %d %d %d %d %d %d %d %d %d %d", v,v+1,v+2,v+3,v+4,v+5,v+6,v+7,v+8,v+9,v+10) >= 9 && v[0] >= 0 && v[0] < NPAT && v[1] >= 0 && v[1] < NTRK && v[2] >= 0 && v[2] < NSTEP)
            PJ.pat[v[0]].s[v[1]][v[2]] = (Step){1, lim(v[3],12,108), lim(v[4],1,127), lim(v[5],1,NSTEP), !!v[6], lim(v[7],0,100), lim(v[8],1,4), lim(v[9],0,31), !!v[10]}; break;
        case 'b': if (sscanf(ln, "b %d %d %d %d", v,v+1,v+2,v+3) == 4 && v[0] >= 0 && v[0] < NPAT && v[1] >= 0 && v[1] < NLANE && v[2] >= 0 && v[2] < 16) PJ.pat[v[0]].gl[v[1]][v[2]] = lim(v[3], 1, 16 - v[2]); break;
        case 'q': if (sscanf(ln, "q %d %d %d", v,v+1,v+2) == 3 && v[0] >= 0 && v[0] < NLANE && v[1] >= 0 && v[1] < NLP) PJ.lp[v[0]][v[1]] = lim(v[2], LI[v[0]][v[1]].min, LI[v[0]][v[1]].max); break;
        case 'o': if (sscanf(ln, "o %d %d", &a, &b) == 2 && a >= 0 && a < NSONG) PJ.song[a] = lim(b, 0, NPAT-1); break;
        case 'x': if (sscanf(ln, "x %d %d", &a, &b) == 2) { PJ.songmode = !!a; EV.pat = lim(b, 0, NPAT-1); } break;
        } }
    fclose(f); if (PJ.song[0] < 0) PJ.song[0] = 0;
    PJ.g[G_FREEZE] = PJ.g[G_ASLEEP] = 0;                       /* these belong to the moment, not the song */
    audio_lock(0); reload_samples(); return 1;
}

int export_wav(const char *path, void (*progress)(float))
{
    FILE *f = fopen(path, "wb"); if (!f) return 0;
    static float b[2048]; static int16_t o[2048];
    uint8_t h[44] = "RIFF....WAVEfmt \x10\0\0\0\1\0\2\0"; long done = 0;
    int ok = fwrite(h, 1, 44, f) == 44;
    audio_lock(1); eng_stop(); eng_reset_fx(); const int was = EV.songpos; EV.songpos = 0;
    const float sec = eng_song_seconds(); const long body = sec * SR, all = body + SR * 3;
    eng_play(PJ.songmode);
    for (int k = 0; done < all && ok; k++) { long n = all - done; if (n > 1024) n = 1024; if (done < body && done + n > body) n = body - done;
        eng_render(b, n); done += n; if (done == body) eng_stop();
        for (int i = 0; i < n * 2; i++) o[i] = b[i] * 32767;
        ok = fwrite(o, 4, n, f) == (size_t)n; if (k % 40 == 0) progress((float)done / all); }
    EV.songpos = was; audio_lock(0);
    const uint32_t q[] = { SR, SR * 4 }; memcpy(h + 24, q, 8); h[32] = 4; h[34] = 16; memcpy(h + 36, "data", 4);
    uint32_t z = done * 4; memcpy(h + 40, &z, 4); z += 36; memcpy(h + 4, &z, 4);
    fseek(f, 0, SEEK_SET); ok &= fwrite(h, 1, 44, f) == 44; ok &= !fflush(f) && !fsync(fileno(f)); return !fclose(f) && ok;
}
