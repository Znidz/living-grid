/* GROOVE-36 - evolve.c : patterns that drift, and music that makes itself. GPL-3.0-or-later.
 *
 * EVOLVE never writes to the song. It keeps a second copy of each pattern, changes that a little at
 * a time, and the sequencer plays the copy. Going back is just throwing the copy away.
 * AMBIENT plays loops whose lengths do not divide into each other (19, 29, 43 and 61 steps), so
 * they line up differently every time round, over chords that move slowly through the key. */
#include "engine.h"
#include "oldskool.h"
#include "dsp.h"
int still_song = 0;                                            /* 1 in GROOVE-36: see still.h */
#include "still.h"                                             /* moods 5 and up (Living Grid) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ evolve: notes */
static Pattern now_[NPAT], base[NPAT]; static uint8_t have[NPAT];
static double clock_;                                          /* bars played, for the slow movements */
static int steps_;
static int key_sc = 1, key_root = 9, key_guess, key_sum = -1;       /* the key changes are made in: scale, root, worked out from the notes?, last one used */
static void find_key(void);

void evo_reset(void) { memset(have, 0, sizeof have); clock_ = 0; steps_ = 0; key_sum = -1; find_key(); }
static int chance(int pc) { return (int)(rnd() % 100) < pc; }
static int same(const Step *a, const Step *b) { return a->on == b->on && (!a->on || !memcmp(a, b, sizeof *a)); }

static void sync_(int p)                                       /* follow whatever the person edits meanwhile */
{
    if (!have[p]) { now_[p] = base[p] = PJ.pat[p]; have[p] = 1; return; }
    if (!memcmp(&base[p], &PJ.pat[p], sizeof(Pattern))) return;
    for (int t = 0; t < NTRK; t++) for (int k = 0; k < NSTEP; k++) if (memcmp(&base[p].s[t][k], &PJ.pat[p].s[t][k], sizeof(Step))) now_[p].s[t][k] = PJ.pat[p].s[t][k];
    base[p] = PJ.pat[p]; now_[p].len = PJ.pat[p].len;
}
const Step *eng_cell(int p, int t, int k) { return PJ.g[G_EVON] && have[p] ? &now_[p].s[t][k] : &PJ.pat[p].s[t][k]; }
int evo_changes(int p)
{
    int n = 0; if (!PJ.g[G_EVON] || !have[p]) return 0;
    for (int t = 0; t < NTRK; t++) for (int k = 0; k < PJ.pat[p].len * 16; k++) n += !same(&now_[p].s[t][k], &PJ.pat[p].s[t][k]);
    return n;
}

/* ---- staying in key
 * Normally that is KEY and SCALE from the EFFECTS screen. If SCALE is "ALL", or a good part of the tune
 * does not fit the setting, the key is worked out from the notes that were written. */

static int in_key(int n) { return snap_key(key_sc, key_root, n, 1) == n; }
static void find_key(void)                                     /* works on copies: the screen and the sound may both ask */
{
    int sc_, ro_, guess_;
    int seen[12] = {0}, total = 0, low = 999, first = -1; const int set = PJ.g[G_SCALE], root = PJ.g[G_ROOT];
    for (int p = 0; p < NPAT; p++) for (int t = T_SYN1; t <= T_SYN2; t++) for (int k = 0; k < PJ.pat[p].len * 16; k++) { const Step *s = &PJ.pat[p].s[t][k];
        if (s->on) { seen[s->note % 12] += s->len > 4 ? 4 : s->len; total += s->len > 4 ? 4 : s->len; if (s->note < low) { low = s->note; first = s->note % 12; } } }
    int out = 0; for (int i = 0; i < 12; i++) if (snap_key(set, root, 60 + i, 1) != 60 + i) out += seen[i];
    sc_ = set; ro_ = root; guess_ = 0;
    if ((!set || out * 5 > total) && total) {                  /* try every minor and major key: most notes inside wins, then the one built on the lowest or most common note */
        int best = -1; for (int m = 1; m <= 2; m++) for (int q = 0; q < 12; q++) { int v = 0; for (int i = 0; i < 12; i++) if (snap_key(m, q, 60 + i, 1) == 60 + i) v += seen[i] * 100;
            v += seen[q] * 9 + seen[(q + 7) % 12] * 3 + (q == first ? 12 : 0) + (q == root ? 4 : 0) + (m == 1); if (v > best) { best = v; sc_ = m; ro_ = q; } }
        guess_ = 1; }
    key_sc = sc_ ? sc_ : 1; key_root = ro_; key_guess = guess_;
}
int evo_key(int *root) { if (!EV.playing || !PJ.g[G_EVON]) find_key(); *root = key_root; return key_sc; }     /* stopped: show the key as it is set now */
int evo_key_guessed(void) { return key_guess; }
int key_near(int n)
{
    if (!PJ.g[G_EVON] && !PJ.g[G_AMB]) return n;                /* only when the music changes by itself */
    const int ev = PJ.g[G_EVON] && !PJ.g[G_AMB], sc = ev ? key_sc : PJ.g[G_SCALE] ? PJ.g[G_SCALE] : 1, ro = ev ? key_root : PJ.g[G_ROOT];
    const int a = snap_key(sc, ro, n, 1), b = snap_key(sc, ro, n, -1); return a - n < n - b ? a : b;
}
/* Does everything this synth plays along with the note fit as well: the arpeggio, and a second oscillator tuned apart? */
static int all_in_key(int t, int n)
{
    const int16_t *p = PJ.p[t]; const int e = p[P_ENGINE], a = p[P_ARP] || e != E_RAVE ? p[P_ARP] : p[P_CHORD]; int c[4]; const int k = chord_of(t, a, n, c);
    for (int i = 0; i < k; i++) { if (!in_key(c[i])) return 0; if (e == 0 && p[P_MIX] > 12 && p[P_MIX] < 115 && !in_key(c[i] + p[P_INTERVAL])) return 0;
        if (e == E_RAVE && OS_MINOR(p[P_RAVE]) && (!in_key(c[i] + 3) || !in_key(c[i] + 7) || (p[P_RAVE] == OS_STAB && !in_key(c[i] + 10)))) return 0; }
    return e != 3 || !p[P_BJUMP] || in_key(n + p[P_BJUMP]);
}
int key_fits(int t, int n) { find_key(); return all_in_key(t, n); }
static int up_down(int t, int note)                            /* a step or two up or down, to a note where all of it fits */
{
    const int d = chance(50) ? 1 : -1, hops = 1 + chance(35); int n = note, plain = 0, got = 0, fit = 0;
    for (int i = 0; i < 14; i++) { n = snap_key(key_sc, key_root, n + d, d); if (!plain) plain = n; if (n <= 24 || n >= 100) break; if (all_in_key(t, n)) { fit = n; if (++got == hops) break; } }
    return fit ? fit : in_key(note) ? note : plain;            /* nothing near fits completely: leave the note where it is */
}
static void follow_key(void)                                   /* once a step: if the key changed, bring earlier changes along */
{
    find_key(); const int sum = key_sc * 16 + key_root; if (sum == key_sum) return; const int first = key_sum < 0; key_sum = sum; if (first) return;
    for (int p = 0; p < NPAT; p++) if (have[p]) for (int t = T_SYN1; t <= T_SYN2; t++) for (int k = 0; k < NSTEP; k++) { Step *s = &now_[p].s[t][k]; if (s->on && !same(s, &PJ.pat[p].s[t][k]) && (!PJ.pat[p].s[t][k].on || s->note != PJ.pat[p].s[t][k].note)) s->note = key_near(s->note); }
}

static void mutate(int p)
{
    Pattern *q = &now_[p]; const Pattern *o = &PJ.pat[p]; const int len = o->len * 16;
    int total = 0, off = 0; static int16_t where[NTRK * NSTEP];
    for (int t = 0; t < NTRK; t++) for (int k = 0; k < len; k++) { total += o->s[t][k].on; if (!same(&q->s[t][k], &o->s[t][k])) where[off++] = t * NSTEP + k; }
    if (!total) return;
    if (off && (off >= (total + 4) * PJ.g[G_EVSTRAY] / 127 || chance(18))) {       /* far enough: put one back */
        const int w = where[rnd() % off]; if (!EV.lock[w / NSTEP]) q->s[w / NSTEP][w % NSTEP] = o->s[w / NSTEP][w % NSTEP]; return; }
    for (int tries = 0; tries < 24; tries++) {
        const int t = rnd() % NTRK, k = rnd() % len; if (EV.lock[t]) continue;
        int notes = 0, last = -1; for (int i = 0; i < len; i++) { const int j = (k + i) % len; if (q->s[t][j].on) { notes++; last = j; } }
        if (!notes) continue;                                  /* an empty track stays empty */
        Step *s = &q->s[t][k]; const int syn = t == T_SYN1 || t == T_SYN2;
        if (is_break(t)) {                                     /* a break swaps slices, and rolls now and then */
            if (s->on && k) { if (chance(70)) s->cut = rnd() % brk_slices(t); else if (chance(50)) s->ratch = s->ratch > 1 ? 1 : 2 + rnd() % 2; else s->rev ^= 1; }
            else if (!s->on && k % 2 == 0 && chance(50)) { *s = q->s[t][last]; s->cut = rnd() % brk_slices(t); s->ratch = 1; s->rev = 0; }
            else continue;
            return; }
        if (s->on) {
            const int anchor = (t == 0 && k % 8 == 0) || (t == 1 && k % 8 == 4) || (t == T_SYN1 && k == 0);        /* keep the bones of the beat */
            if (syn && chance(60)) { const int d = up_down(t, s->note); if (abs(d - o->s[t][k].note) < 13 || !o->s[t][k].on) s->note = d; }
            else if (chance(30)) s->vel = 60 + rnd() % 60;
            else if (!syn && chance(35)) s->ratch = s->ratch > 1 ? 1 : 2 + rnd() % 2;
            else if (!anchor && notes > 2) { Step x = *s; s->on = 0; if (syn && !in_key(x.note)) x.note = key_near(x.note); if (chance(60)) { Step *z = &q->s[t][(k + (chance(50) ? 1 : len - 1)) % len]; if (!z->on) *z = x; } }
            else continue;
        } else {
            if (notes * 2 > len || (t == 0 && chance(70)) || chance(40)) continue;
            *s = q->s[t][last]; s->vel = 50 + rnd() % 35; s->ratch = 1; s->prob = 100; s->len = 1; if (syn) s->note = up_down(t, s->note); else s->note = q->s[t][last].note;
        }
        return;
    }
}

void evo_step(int step)
{
    static const int every[5] = { 8, 16, 32, 64, 128 };
    clock_ += 1 / 16.0; steps_++;
    if (!PJ.g[G_EVON]) return;
    sync_(EV.pat); (void)step;
    follow_key();
    if (PJ.g[G_EVNOTE] && steps_ % every[PJ.g[G_EVERY]] == 0) for (int i = 0; i <= PJ.g[G_EVNOTE] / 22; i++) mutate(EV.pat);
}

/* ------------------------------------------------------------------ evolve: sounds */
/* Two slow waves at unrelated speeds for every setting: it wanders, but always comes back past home. */
static const struct { uint8_t p, range; } wander[] = { {P_CUTOFF,34}, {P_RESO,24}, {P_FENV,14}, {P_FDECAY,22}, {P_DECAY,14}, {P_PAN,34}, {P_DELAY,34}, {P_REVERB,34}, {P_DETUNE,10}, {P_PW,34}, {P_MIX,30}, {P_LDEPTH,16}, {P_BFM,24}, {P_BWARB,18}, {P_BSWEEP,10}, {P_LEVEL,7} };

static int16_t amb_p[3][P_COUNT]; static int amb_mood = -1;
static void amb_sounds(void);

void evo_params(int16_t d[NTRK][P_COUNT])
{
    memcpy(d, PJ.p, sizeof PJ.p);
    if (PJ.g[G_AMB]) { if (amb_mood != PJ.g[G_AMOOD]) amb_sounds();
        for (int i = 0; i < 3; i++) { int16_t *q = d[NDRUM + i]; memcpy(q, amb_p[i], sizeof amb_p[i]); q[P_LEVEL] = q[P_LEVEL] * PJ.p[NDRUM + i][P_LEVEL] / 98; if (q[P_LEVEL] > 127) q[P_LEVEL] = 127; q[P_PAN] = PJ.p[NDRUM + i][P_PAN]; } }
    if (!PJ.g[G_EVON] || !PJ.g[G_EVSOUND]) return;
    static int8_t off[NTRK][16]; static double last = -1;
    if (clock_ != last) { last = clock_;                       /* the waves are only worked out once a step */
        static const float sp[5] = { .11f, .07f, .045f, .026f, .015f }; const float s = sp[PJ.g[G_EVERY]], amt = PJ.g[G_EVSOUND] / 127.f, in = clampf(clock_ / 4, 0, 1);
        for (int t = 0; t < NTRK; t++) for (int i = 0; i < 16; i++) { const float a = 1 + ((t * 7 + i * 5) % 11) * .09f, b = 1.618f + ((t * 3 + i * 11) % 13) * .07f;
            off[t][i] = wander[i].range * amt * in * (.6f * sinf(6.2832f * fmod(clock_ * s * a, 1) + t * 1.7f + i) + .4f * sinf(6.2832f * fmod(clock_ * s * b, 1) + i * 2.3f + t)); }
    }
    for (int t = 0; t < NTRK; t++) { if (EV.lock[t]) continue;
        const int low = t == 0 || t == T_SYN1;                 /* kick and bass stay in the middle, and dry */
        for (int i = 0; i < 16; i++) { const int p = wander[i].p; if (!track_has(t, p)) continue;
            if (p == P_BSWEEP || p == P_BWARB || (p == P_LDEPTH && d[t][P_LDEST] == 2)) continue;      /* these would pull it out of tune */
            if (low && (p == P_PAN || p == P_REVERB || p == P_DELAY)) continue;
            if (t < NDRUM && p == P_DECAY && d[t][p] >= 127) continue;
            const int v = d[t][p] + off[t][i]; d[t][p] = v < PI[p].min ? PI[p].min : v > PI[p].max ? PI[p].max : v; } }
}

void evo_keep(void)
{
    if (!PJ.g[G_EVON]) return;
    for (int p = 0; p < NPAT; p++) if (have[p]) for (int t = 0; t < NTRK; t++) memcpy(PJ.pat[p].s[t], now_[p].s[t], sizeof now_[p].s[t]);
    if (!PJ.g[G_AMB]) { static int16_t d[NTRK][P_COUNT]; evo_params(d); memcpy(PJ.p, d, sizeof d); }
    evo_reset();
}

/* ------------------------------------------------------------------ ambient */
AmbLoop amb_loop[4]; char amb_chord[24];
enum { A_BELL1, A_BELL2, A_BASS, A_NOISE };
static uint8_t cell[4][64], need[4][64];                       /* which chord note, and how busy it must be before it plays */
static int tick_, root_; static float next_;

/* per mood: synth 1 preset, synth 2, noise; then pad: brightness, wave (0 soft .. 1 buzzy), detune, attack and release seconds, octave, level; octave of the bells, swell of the noise */
static const struct { int8_t s1, s2, nz; float cut, wave, det, att, rel; int8_t oct; float lev; int8_t boct; int8_t swell, bleep; } mood[5] = {
 { 1,  9, 4,  900, .35f, .10f, 3.0f, 4.0f, 0, .55f, 1, 1, 0 },   /* CALM: bells and the sea   */
 { 1, 15, 3,  420, .75f, .14f, 5.0f, 6.0f,-1, .70f, 0, 1, 0 },   /* DARK: low, hollow, windy  */
 { 7,  5, 3, 1500, .55f, .22f, 4.0f, 7.0f, 0, .50f, 2, 1, 0 },   /* SPACE: wide and shining   */
 { 1,  5, 7,  700, .25f, .08f, 4.0f, 5.0f, 0, .42f, 2, 0, 0 },   /* RAIN: drops on a window   */
 {10, 20, 6,  600, .90f, .05f, 2.0f, 3.0f,-1, .45f, 1, 0, 1 },   /* MACHINE: a sleeping robot */
};
typedef struct { float ph1, ph2, env, to, note, pan, lfo; Svf f[2]; } Pad;
static Pad pad[8]; static int side;

static void amb_sounds(void)
{
    int m = amb_mood = PJ.g[G_AMOOD]; if (m > 4) m = 0; int16_t *a = amb_p[0], *b = amb_p[1], *c = amb_p[2];
    preset_to(a, T_SYN1, mood[m].s1); preset_to(b, T_SYN2, mood[m].s2); preset_to(c, T_NOISE, mood[m].nz);
    a[P_ATTACK] = 55; a[P_RELEASE] = 85; a[P_SUSTAIN] = 100; a[P_DECAY] = 90; a[P_REVERB] = 45; a[P_LEVEL] = 66; a[P_VCF] = 2; a[P_CUTOFF] = 44; a[P_FENV] = 4; a[P_DRIVE] = 0; a[P_ENGINE] = m == 4 ? 1 : 0;
    if (m == 0) b[P_INTERVAL] = 24;                            /* an octave overtone: a fifth would leave the key on some notes */
    b[P_RELEASE] = 82; b[P_DECAY] = m == 4 ? 50 : 84; b[P_DELAY] = 80; b[P_REVERB] = 100; b[P_LEVEL] = m == 1 ? 60 : 68; b[P_SUSTAIN] = 0;
    if (m == 3) { b[P_DECAY] = 58; b[P_OSC1] = 3; b[P_OSC2] = 3; }
    if (m == 4) { b[P_CHAOS] = 40; b[P_LEVEL] = 58; }
    c[P_REVERB] = 90; c[P_LEVEL] = m == 4 ? 44 : m == 3 ? 62 : 50; if (m != 4) { c[P_ATTACK] = m == 3 ? 40 : 100; c[P_SUSTAIN] = 110; c[P_RELEASE] = 100; }
}

/* the notes of the key, by counting up from the root: degree 0 is the root, 2 the third, 4 the fifth */
static int degree(int d)
{
    const int sc = PJ.g[G_SCALE] ? PJ.g[G_SCALE] : 1;          /* "ALL" has no harmony: use minor */
    int n = snap_in(sc, 36 + PJ.g[G_ROOT], 1); for (int i = 0; i < d; i++) n = snap_in(sc, n + 1, 1);
    return n;
}
static int fold(int n, int lo) { while (n < lo) n += 12; while (n >= lo + 12) n -= 12; return n; }

static void chord(void)
{
    static const char *const nn[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    static const int8_t go[8] = { 0, 5, 3, 2, 4, 5, 3, 6 }; const int old = root_;
    for (int i = 0; i < 6 && root_ == old; i++) root_ = chance(30) ? 0 : go[rnd() % 8];
    const int m = PJ.g[G_AMOOD], o = 48 + mood[m].oct * 12; int nt[4] = { fold(degree(root_), o), fold(degree(root_ + 4), o + 5), fold(degree(root_ + 2), o + 12), fold(degree(root_ + (chance(50) ? 6 : 8)), o + 16) };
    side ^= 4; for (int i = 0; i < 4; i++) { pad[(side ^ 4) | i].to = 0; Pad *q = &pad[side | i]; q->note = nt[i]; q->to = 1; q->pan = (i & 1 ? .3f : -.3f) * (1 + i * .5f); q->lfo = (rnd() & 255) / 255.f; }
    snprintf(amb_chord, sizeof amb_chord, "%s %s %s %s", nn[nt[0] % 12], nn[nt[2] % 12], nn[nt[1] % 12], nn[nt[3] % 12]);
}

static void fill_cell(int l, int i) { cell[l][i] = rnd() % 8; need[l][i] = rnd() % 100; }
void amb_new(uint32_t seed)
{
    static const int len[4] = { 19, 29, 43, 61 }; rng ^= seed * 2654435761u; if (!rng) rng = 1;
    for (int l = 0; l < 4; l++) { amb_loop[l].len = len[l]; amb_loop[l].pos = 0; for (int i = 0; i < 64; i++) fill_cell(l, i); }
    tick_ = 0; next_ = 0; root_ = 7; amb_mood = -1; still_new(seed); for (int i = 0; i < 8; i++) pad[i].to = 0;
}

/* out of a hundred, how many steps play when BUSY is halfway */
static int plays(int l, int i) { static const int odds[4] = { 22, 14, 5, 4 }; return need[l][i] < odds[l] * PJ.g[G_ABUSY] / 64 + (l == A_BASS && i == 0 ? 100 : 0) + (l == A_NOISE && i == 0 ? 100 : 0); }

void amb_step(void)
{
    if (PJ.g[G_AMOOD] > 4) { for (int i = 0; i < 8; i++) pad[i].to = 0; still_step(); tick_ = 0; return; }
    static const int pace[4] = { 32, 64, 128, 256 }; const int m = PJ.g[G_AMOOD]; const float sl = eng_step_len();
    if (tick_ % pace[PJ.g[G_APACE]] == 0) chord();
    for (int l = 0; l < 4; l++) {
        AmbLoop *a = &amb_loop[l]; const int i = a->pos = tick_ % a->len;
        for (int k = 0; k < a->len; k++) a->dot[k] = plays(l, k);
        if (i == 0 && tick_ && chance(45)) fill_cell(l, 1 + rnd() % (a->len - 1));     /* each time round, a loop may change one note */
        const int t = l < 2 ? T_SYN2 : l == A_BASS ? T_SYN1 : T_NOISE;
        if (!plays(l, i) || !eng_audible(t)) continue;
        const int c = cell[l][i];
        if (l < 2) { static const int8_t up[8] = { 0, 2, 4, 6, 2, 4, 8, 1 }; const int n = fold(degree(root_ + up[c]), 60 + 12 * (mood[m].boct - (l == 1)) - (m == 1 ? 0 : 5));
            eng_voice(t, n, 45 + rnd() % 45, sl * (1 + c % 3), 0); }
        else if (l == A_BASS) eng_voice(t, fold(degree(root_ + (c == 7 ? 4 : 0)), 33), 85, sl * (10 + c * 2), 0);
        else eng_voice(t, 60 + c, 60 + rnd() % 30, sl * (mood[m].swell || m == 3 ? 28 + c * 3 : 1), 0);
    }
    if (PJ.g[G_ADRUM] == 1) { static const uint8_t ln[8] = { 32, 0, 0, 27, 21, 0, 53, 37 };        /* a few soft hits, each on a loop of its own */
        for (int t = 0; t < NDRUM; t++) if (ln[t] && tick_ % ln[t] == (t * 5) % ln[t] && eng_audible(t) && chance(30 + PJ.g[G_ABUSY] / 2)) eng_voice(t, 60, t ? 30 + rnd() % 35 : 70, 0, 0); }
    tick_++;
}

void amb_render(float *L, float *R, float *rev, int n)
{
    still_render(L, R, rev, n); const int m = PJ.g[G_AMOOD] > 4 ? 0 : PJ.g[G_AMOOD]; const float open = clampf(1 + EV.cx * .8f, .2f, 2);
    for (int v = 0; v < 8; v++) { Pad *q = &pad[v];
        if (!EV.playing) q->to = 0;
        if (q->to == 0 && q->env < .0005f) { q->env = 0; continue; }
        const float k = 1 - expf(-n / ((q->to ? mood[m].att * .5f : mood[m].rel * .4f) * SR)), e0 = q->env; q->env += (q->to - q->env) * k; const float de = (q->env - e0) / n;
        q->lfo += n * (.03f + v * .007f) / SR; if (q->lfo >= 1) q->lfo -= 1; const float sw = sinf(2 * PI_F * q->lfo);
        const float d1 = 440 * powf(2, (q->note - mood[m].det + sw * .03f - 69) / 12) / SR, d2 = 440 * powf(2, (q->note + mood[m].det - 69) / 12) / SR;
        const SvfC c = svf_coef(mood[m].cut * open * powf(2, sw * .7f), 1.3f); const float wv = mood[m].wave, lv = mood[m].lev * .105f, gl = 1 - q->pan, gr = 1 + q->pan;
        float e = e0;
        for (int i = 0; i < n; i++) { e += de;
            const float x = wv * (osc(0, q->ph1, d1, .5f) + osc(0, q->ph2, d2, .5f)) + (1 - wv) * 1.4f * (osc(2, q->ph1, d1, .5f) + osc(3, q->ph2, d2, .5f));
            if ((q->ph1 += d1) >= 1) q->ph1 -= 1;
            if ((q->ph2 += d2) >= 1) q->ph2 -= 1;
            const float y = svf(&q->f[0], &c, x, 0) * e * lv; L[i] += y * gl; R[i] += y * gr; rev[i] += y * .8f; }
    }
}
