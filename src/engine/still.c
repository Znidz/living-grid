/* Living Grid - still.c : thirteen quiet moods, added to GROOVE-36's ambient mode. GPL-3.0-or-later.
 *
 * PACIFIC (mood 5): clean Japanese environmental music. A short phrase in the five-note major scale comes round and round on a soft
 *   electric piano, and a note or two of it changes now and then. Open chords, a round bass and a breeze.
 * TAPES (mood 6): long loops of tape. Seven sung notes and two scraps of soft piano each come round in their own time, 17 to 32 seconds,
 *   so they meet differently every time. The chords are whatever happens to overlap.
 * 8-BIT (mood 7): a games console left on at night. Two pulse waves, a triangle of 16 levels and hiss, as those chips had: volume in 15 steps,
 *   changed 60 times a second, and an echo made by playing the tune again, softer. Broken chords roll under a slow tune.
 * NEW AGE (mood 8): panpipes, glass bells and chimes, all made by FM as the keyboards of the 1980s did, over slow pads and distant voices.
 *   The pipes play a line and the bells answer it.
 * Moods 9 to 14 are in more.h, and 15 to 17 in studio.h.
 * Everything is composed here by dice and rules; nothing is taken from a recording.
 *
 * evolve.c calls still_step() and still_render() in place of its own when the mood is 5 or more. */
#include "engine.h"
#include "dsp.h"
#include "still.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void (*amb_heard)(int t, int note, int vel);
static float sine[2049], voice_tab[4][1025]; static int ready;
enum { EP, GLASS, PIANO, SING, PAD, BASS, PULSE, TRI, CHORD, PIPE, BELL, SYN, METAL };
typedef struct { int on, type, tab; float ph, ph2, ph3, d, d2, d3, age, gate, e, vel, l, r, rev, lp, lp2, dec, duty, hz[4], at[4], slide; int nh, note; const struct Patch_ *p; Svf f; } Key;
#define KEYS 36
static Key key[KEYS];
/* In a song (GROOVE-36) the moods keep to its key. A major mood in a minor song moves to the relative major, and a minor one the other way, so its tunes already fit; whatever is left over goes to the nearest note of the scale */
static int tick, slow_;                                              /* 1: the song is fast, so the mood goes at half its speed */
static float step_len(void) { return eng_step_len() * (1 + slow_); }
static int key_(void)
{
    const int r = PJ.g[G_ROOT], m = PJ.g[G_AMOOD], sc = PJ.g[G_SCALE]; if (!still_song || !sc) return r;
    const int minor = snap_key(sc, 0, 3, 1) == 3, pelog = m == 10, major = m == 5 || m == 6 || m == 7 || m == 8 || m == 12 || m == 15 || m == 17; return (r + (minor ? major ? 3 : pelog ? 7 : 0 : major ? 0 : pelog ? 4 : 9)) % 12;
}
static int tune(int n) { if (!still_song || !PJ.g[G_SCALE]) return n; for (int d = 0; d < 6; d++) { if (scale_snap(n - d, -1) == n - d) return n - d; if (scale_snap(n + d, 1) == n + d) return n + d; } return n; }
static int chance(int pc) { return (int)(rnd() % 100) < pc; }
static int pick(int n) { return rnd() % n; }

static void tables(void)
{
    for (int i = 0; i <= 2048; i++) sine[i] = sinf(2 * PI_F * i / 2048);
    /* 0-2: a voice singing "oo-ah", for low, middle and high notes: harmonics made louder near the throat's own resonances. 3: a piano string */
    static const float f0[3] = { 130, 220, 370 };
    for (int t = 0; t < 4; t++) { float mx = 0; for (int i = 0; i < 1024; i++) { float s = 0; for (int k = 1; k <= 14; k++) { float a;
                if (t == 3) a = powf(k, -1.35f) * (k % 7 ? 1 : .2f); else { const float f = f0[t] * k; if (f > 4000) break; a = (exp2f(-powf((f - 480) / 260, 2)) + .5f * exp2f(-powf((f - 880) / 240, 2)) + .10f * exp2f(-powf((f - 2600) / 500, 2)) + .12f) / sqrtf(k); }
                s += a * sinf(2 * PI_F * k * i / 1024 + (t == 3 ? 0 : k * k * .7f)); } voice_tab[t][i] = s; if (fabsf(s) > mx) mx = fabsf(s); }
        for (int i = 0; i < 1024; i++) voice_tab[t][i] /= mx; voice_tab[t][1024] = voice_tab[t][0]; }
    ready = 1;
}
static inline float look(const float *t, int n, float ph) { ph *= n; const int i = (int)ph; return t[i] + (t[i + 1] - t[i]) * (ph - i); }
static inline float sn(float x) { x -= floorf(x); return look(sine, 2048, x); }

static Key *last_, mute_; static int row_ = -1;
static void play(int type, int note, float vel, float gate, float pan)
{
    note = tune(note); int tr = row_ >= 0 ? row_ : type == BASS || type == TRI ? T_SYN1 : T_SYN2; row_ = -1; if (type == PAD || type == CHORD || type == SING) amb_loop[1].dot[tick % 64] = 1;
    if (still_song) { if (!eng_audible(tr)) { last_ = &mute_; memset(&mute_, 0, sizeof mute_); mute_.d = .001f; return; } vel *= PJ.p[tr][P_LEVEL] / 98.f; }
    int b = 0; float q = 1e9f; for (int i = 0; i < KEYS; i++) { const float w = key[i].on ? key[i].e + (key[i].age < .5f ? 9 : 0) : -1; if (w < q) q = w, b = i; }      /* a free one, or the quietest */
    Key *k = last_ = &key[b]; memset(k, 0, sizeof *k); const float hz = 440 * exp2f((note - 69) / 12.f); k->on = 1; k->type = type; k->d = hz / SR; k->d2 = k->d * (type == EP ? 1.0012f : type == GLASS ? 4.001f : type == SING ? 1.0045f : 2); k->d3 = hz * 9 < 9000 ? hz * 9 / SR : 0;
    k->gate = gate; k->vel = vel; k->l = 1 - pan * .7f; k->r = 1 + pan * .7f; k->tab = type == PIANO ? 3 : hz < 170 ? 0 : hz < 290 ? 1 : 2; k->ph2 = type == SING ? rnd() % 1000 / 1000.f : 0; k->dec = exp2f((60 - note) / 20.f);
}
/* the console's sounds. PULSE: a tune or broken chord. TRI: the bass. CHORD: one pulse running round three notes so fast that it sounds like a chord */
static Key *chip(int type, int note, float vel, float gate, float pan, float duty) { play(type, note, vel, gate, pan); Key *k = last_; k->duty = duty; for (int i = 0; i < 3; i++) k->hz[i] = k->d; return k; }
static inline float edge(float p, float d) { if (p < d) { p /= d; return p + p - p * p - 1; } if (p > 1 - d) { p = (p - 1) / d; return p * p + p + p + 1; } return 0; }      /* rounds off a jump, so that it does not whistle */
static void chip_render(Key *k, float *L, float *R, float *rev, int n, float open)
{
    static const float lev[3] = { .125f, .19f, .058f }, send[3] = { .55f, .12f, .9f }; const int ty = k->type - PULSE; const float g = lev[ty] * k->vel, c = 1 - expf(-1 / (.0012f * SR)), cut = 1 - expf(-2 * PI_F * (ty == 1 ? 1500 : 3000 * open * open) / SR);
    for (int i = 0; i < n; i++) {
        const float a = k->age + (float)i / SR; const int fr = a * 60;                         /* one frame of the console's picture: when its sounds change */
        if (fr != k->tab) { k->tab = fr; const float s = fr / 60.f, up = ty == 2 ? clampf(s / 1.6f, 0, 1) : 1, off = s > k->gate ? expf(-(s - k->gate) / (ty == 2 ? .7f : ty ? .05f : .16f)) : 1, w = ty == 1 ? off : ty == 2 ? up * off : (.35f + .65f * expf(-s / .28f)) * off;
            k->ph3 = ty == 1 ? (w > .3f) : floorf(w * 15 + .3f) / 15; const float vib = ty == 0 && s > .35f ? 1 + .0035f * sn(s * 5.2f) : 1; k->d = (ty == 2 ? k->hz[fr / 2 % 3] : k->hz[0]) * vib; if (off < .02f) k->on = 0; }
        float x; if (ty == 1) { const int q = k->ph * 32; x = (q < 16 ? q : 31 - q) / 7.5f - 1; }
        else { float p2 = k->ph + 1 - k->duty; if (p2 >= 1) p2 -= 1; x = (k->ph < k->duty ? 1 : -1) + edge(k->ph, k->d) - edge(p2, k->d) - (2 * k->duty - 1); }
        if ((k->ph += k->d) >= 1) k->ph -= 1; k->lp += (x - k->lp) * cut; k->lp2 += (k->lp - k->lp2) * cut; k->e += (k->ph3 - k->e) * c; const float y = k->lp2 * k->e * g; L[i] += y * k->l; R[i] += y * k->r; rev[i] += y * send[ty];
    }
    k->age += (float)n / SR;
}
/* PIPE: FM at twice the pitch gives only the odd harmonics, like a pipe closed at one end, plus breath: noise that rings at the pitch, loudest as the note starts. BELL: FM at 3.5 times the pitch */
static void air_render(Key *k, float *L, float *R, float *rev, int n, float open)
{
    const int pipe = k->type == PIPE; const float a = k->age, hz = k->hz[0] * SR, want = pipe ? a < k->gate ? 1 : 0 : expf(-a / (2.6f * k->dec)), c = 1 - expf(-1 / ((pipe ? a < k->gate ? .045f : .13f : .002f) * SR)), g = k->vel * (pipe ? .125f : .080f), send = pipe ? .95f : 1.15f;
    const float bend = pipe ? exp2f((-.9f * expf(-a / .035f) + .16f * sn(a * 4.6f) * clampf((a - .45f) / .8f, 0, 1)) / 12) : 1, idx = pipe ? (.10f + .16f * expf(-a / .06f)) * (.6f + .4f * open) : .20f * k->vel * expf(-a / (.9f * k->dec)) * open;
    const float air = pipe ? (.045f + .34f * expf(-a / .055f)) * open : 0, w = 2 * sinf(PI_F * clampf(hz * bend / SR, .001f, .12f)), swell = pipe ? .86f + .14f * sn(a * 4.6f + .25f) * clampf(a - .5f, 0, 1) : 1; k->d = k->hz[0] * bend; k->d2 = k->d * (pipe ? 2 : 3.5f); k->d3 = k->hz[0] * 1.003f;
    for (int i = 0; i < n; i++) {
        float x = sn(k->ph + idx * sn(k->ph2)); if (pipe) { k->lp += w * k->lp2; const float hp = frnd() - k->lp - .12f * k->lp2; k->lp2 += w * hp; x = x * swell + air * k->lp2; } else x = .6f * x + .4f * sn(k->ph3);
        if ((k->ph += k->d) >= 1) k->ph -= 1; if ((k->ph2 += k->d2) >= 1) k->ph2 -= 1; if ((k->ph3 += k->d3) >= 1) k->ph3 -= 1;
        k->e += (want - k->e) * c; const float y = x * k->e * g; L[i] += y * k->l; R[i] += y * k->r; rev[i] += y * send;
    }
    k->age += (float)n / SR; if (k->age > .5f && k->e < .0004f) k->on = 0;
}
static void syn_render(Key *k, float *L, float *R, float *rev, int n, float open), metal_render(Key *k, float *L, float *R, float *rev, int n, float open);
static void render(Key *k, float *L, float *R, float *rev, int n, float open)
{
    static const float lev[6] = { .19f, .13f, .21f, .145f, .062f, .21f }, send[6] = { .75f, 1.0f, .85f, 1.15f, .9f, .25f }; float o[CH]; const float a = k->age; float want, sm; if (k->type == SYN) { syn_render(k, L, R, rev, n, open); return; } if (k->type == METAL) { metal_render(k, L, R, rev, n, open); return; } if (k->type >= PIPE) { air_render(k, L, R, rev, n, open); return; } if (k->type >= PULSE) { chip_render(k, L, R, rev, n, open); return; }
    switch (k->type) {
        case EP: want = .75f * expf(-a / (1.5f * k->dec)) + .25f * expf(-a / (4 * k->dec)); sm = .006f; break; case GLASS: want = expf(-a / (2.4f * k->dec)); sm = .003f; break;
        case PIANO: want = .55f * expf(-a / (.7f * k->dec)) + .45f * expf(-a / (3.6f * k->dec)); sm = .008f; break; case BASS: want = expf(-a / 3.2f); sm = .06f; break;
        case SING: want = a < k->gate ? 1 : 0; sm = a < k->gate ? .9f : 1.5f; break; default: want = a < k->gate ? 1 : 0; sm = a < k->gate ? 1.6f : 2.4f; }
    const float c = 1 - expf(-1 / (sm * SR)), g = lev[k->type] * k->vel;
    if (k->type == EP || k->type == GLASS) { const float idx = (k->type == EP ? .05f + .17f * k->vel * expf(-a / .5f) : .16f * expf(-a / .35f)) * (.7f + .5f * open), tine = k->d3 ? .07f * k->vel * expf(-a / .09f) * open : 0;
        for (int i = 0; i < n; i++) { o[i] = sn(k->ph + idx * sn(k->ph2)) + tine * sn(k->ph3); if ((k->ph += k->d) >= 1) k->ph -= 1; if ((k->ph2 += k->d2) >= 1) k->ph2 -= 1; if ((k->ph3 += k->d3) >= 1) k->ph3 -= 1; } }
    else if (k->type == PIANO || k->type == SING) { const float *t = voice_tab[k->tab], vib = k->type == SING ? 1 + .0022f * sn(a * 4.3f + k->ph2 * .1f) * clampf(a - 1, 0, 1) : 1, cut = 1 - expf(-2 * PI_F * (k->type == PIANO ? 350 + 2600 * k->vel * expf(-a / .6f) : 1500) * open / SR);
        for (int i = 0; i < n; i++) { float x = look(t, 1024, k->ph); if (k->type == SING) x = .5f * (x + look(t, 1024, k->ph2)); k->lp += (x - k->lp) * cut; k->lp2 += (k->lp - k->lp2) * cut; o[i] = k->lp2 * 1.3f; if ((k->ph += k->d * vib) >= 1) k->ph -= 1; if ((k->ph2 += k->d2 * vib) >= 1) k->ph2 -= 1; } }
    else for (int i = 0; i < n; i++) { o[i] = sn(k->ph) + (k->type == PAD ? .16f * open : .10f) * sn(k->ph2); if ((k->ph += k->d) >= 1) k->ph -= 1; if ((k->ph2 += k->d2) >= 1) k->ph2 -= 1; }
    for (int i = 0; i < n; i++) { k->e += (want - k->e) * c; const float y = o[i] * k->e * g; L[i] += y * k->l; R[i] += y * k->r; rev[i] += y * send[k->type]; }
    k->age += (float)n / SR; if (k->age > .5f && k->e < .0004f) k->on = 0;
}

/* ------------------------------------------------------------------ the notes */
static const int MAJ[7] = { 0, 2, 4, 5, 7, 9, 11 }, FIVE[5] = { 0, 2, 4, 7, 9 };
static int five(int d) { int o = 0; while (d < 0) d += 5, o--; while (d > 4) d -= 5, o++; return FIVE[d] + 12 * o; }
static int maj(int d) { return MAJ[d % 7] + 12 * (d / 7); }
static int fold(int n, int lo) { while (n < lo) n += 12; while (n >= lo + 12) n -= 12; return n; }
static int mode, chd, prog, phr[32], rounds, breath; static float bz[4], wind_, windto, wlp[4];
static struct { int len, at, note, need, two, three; } tape[10];
static void heard(int t, int note, int vel) { amb_loop[t == T_SYN2 ? 0 : t == T_SYN1 ? 2 : 3].dot[tick % 64] = 1; if (amb_heard) amb_heard(t, tune(note), vel); }
static void name(const int *n_) { const int n[4] = { tune(n_[0]), tune(n_[1]), tune(n_[2]), tune(n_[3]) }; static const char *const nn[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }; snprintf(amb_chord, sizeof amb_chord, "%s %s %s %s", nn[n[0] % 12], nn[n[1] % 12], nn[n[2] % 12], nn[n[3] % 12]); }

static void phrase(void)                                       /* two bars. -1 = nothing, else a place in the five-note scale. It walks more than it leaps, and comes to rest on the key note or the fifth */
{
    static const char *const R[8] = { "x...x.x...x.....", "x.....x.x...x...", "..x...x...x.x...", "x...x.....x.....", "x.x...x.....x...", "....x.x.x.......", "x.......x.x.....", "..x.x...x......." };
    const char *r[2] = { R[pick(8)], R[pick(8)] }; int d = 3 + pick(4), last = 0; static const int go[8] = { -1, 1, -1, 1, -2, 2, 1, -1 };
    for (int i = 0; i < 32; i++) { phr[i] = -1; if (r[i / 16][i % 16] == 'x') { phr[i] = d; last = i; d += go[pick(8)]; if (d < 2) d = 3; if (d > 9) d = 7; } }
    phr[last] = phr[last] >= 6 ? (chance(50) ? 5 : 8) : (chance(50) ? 5 : 3);
}
static void tape_new(int i) { static const int hi[8] = { 0, 4, 7, 9, 11, 12, 14, 16 }; static const int deep[4] = { 0, 7, 7, 9 }; tape[i].note = i < 2 ? deep[pick(4)] - 12 : i < 7 ? hi[pick(8)] + (i > 4 ? 12 : 0) : 12 + five(pick(6)); tape[i].two = five(3 + pick(5)) + 12; tape[i].three = five(2 + pick(5)); tape[i].need = i < 3 ? 0 : pick(75); }
void still_new(uint32_t seed)
{
    if (!ready) tables(); rng ^= seed * 2654435761u; if (!rng) rng = 7; for (int i = 0; i < 9; i++) rnd();
    static const int len[10] = { 71, 79, 83, 97, 103, 113, 127, 67, 91, 149 }; tick = 0; rounds = 0; prog = pick(4); chd = 0; phrase();
    for (int i = 0; i < 10; i++) { tape[i].len = len[i]; tape[i].at = i < 2 ? i * 9 : pick(len[i]); tape_new(i); }
}
static void pacific(int busy)
{
    static const int PR[4][4] = { { 0, 3, 0, 4 }, { 0, 3, 5, 3 }, { 3, 0, 1, 0 }, { 0, 2, 3, 3 } }, PACE[4] = { 32, 64, 128, 256 }; const int root = key_(), pace = PACE[PJ.g[G_APACE]] / 2, sp = tick % 32, base = fold(root, 51); const float st = step_len() / SR;
    if (tick % pace == 0) { const int c = PR[prog][chd++ % 4]; const int v[4] = { fold(root + maj(c), 48), fold(root + maj(c + 2), 55), fold(root + maj(c + 4), 60), fold(root + maj(c + (c == 2 ? 6 : 8)), 64) }; name(v);
        for (int i = 0; i < 4; i++) play(PAD, v[i], .8f, pace * st * .9f, i & 1 ? .5f : -.5f); play(BASS, fold(v[0], 34), .8f, 0, 0); heard(T_SYN1, fold(v[0], 34), 80); if (chd % 16 == 0) prog = pick(4); }
    if (sp == 0 && tick) { rounds++; breath = rounds % 4 == 3 && chance(60); if (chance(45)) { for (int k = 0; k < 9; k++) { const int i = pick(32); if (phr[i] >= 0) { phr[i] += chance(50) ? 1 : -1; if (phr[i] < 2) phr[i] = 3; if (phr[i] > 9) phr[i] = 8; break; } } } if (rounds % 24 == 0) phrase(); }
    if (phr[sp] >= 0 && !(breath && sp > 7) && (int)(rnd() % 100) < 35 + busy) { const float v = (sp % 8 ? .55f : .7f) + (rnd() % 100) * .002f; const int n = base + five(phr[sp]); play(EP, n, v, 0, .25f * frnd()); heard(T_SYN2, n, v * 100); if (chance(busy / 5)) { play(GLASS, n + 12, .35f, 0, .7f * frnd()); } }
    if (breath && sp == 20) { const int n = base + 12 + five(pick(4)); play(GLASS, n, .6f, 0, .5f); heard(T_SYN2, n, 60); }      /* a drop of water in the gap */
    if (tick % 48 == 0) { windto = .25f + rnd() % 100 / 130.f; heard(T_NOISE, 60, 50); }
}
static const int CH8[6][4][4] = {                                /* four chords of two bars each, in half-notes above the key. The odd ones borrow from the minor key, as game tunes love to */
    { { 0, 4, 7, 11 }, { 10, 14, 17, 21 }, { 5, 9, 12, 16 }, { 0, 4, 7, 14 } }, { { 9, 12, 16, 19 }, { 5, 9, 12, 16 }, { 0, 4, 7, 14 }, { 7, 11, 14, 17 } }, { { 0, 4, 7, 14 }, { 4, 7, 11, 14 }, { 5, 9, 12, 16 }, { 5, 8, 12, 14 } },
    { { 0, 4, 7, 11 }, { 8, 12, 15, 19 }, { 10, 14, 17, 21 }, { 0, 4, 7, 14 } }, { { 5, 9, 12, 16 }, { 7, 11, 14, 17 }, { 4, 7, 11, 14 }, { 9, 12, 16, 19 } }, { { 0, 4, 7, 14 }, { 2, 6, 9, 12 }, { 5, 9, 12, 16 }, { 0, 4, 7, 11 } } };
static int suit(int n, const int *c, int root, int strong)     /* the note, moved to one of the chord's if it is on a strong beat or would rub against one */
{
    int best = n, q = 99; for (int d = -4; d <= 4; d++) for (int i = 0; i < 4; i++) if ((n + d - root - c[i] + 240) % 12 == 0 && abs(d) * 2 + (d > 0) < q) q = abs(d) * 2 + (d > 0), best = n + d; return strong || q <= 3 ? best : n;
}
static void bits(int busy)
{
    static const int PACE[4] = { 32, 64, 128, 256 }, ROLL[4][8] = { { 0, 1, 2, 3, 4, 3, 2, 1 }, { 0, 2, 1, 3, 2, 4, 3, 1 }, { 4, 3, 2, 1, 0, 1, 2, 3 }, { 0, 2, 4, 2, 1, 3, 4, 3 } }; static const float DUTY[3] = { .125f, .25f, .5f }; static int roll, tone, back[4], at_[4];
    const int root = key_(), pace = PACE[PJ.g[G_APACE]] / 2, sp = tick % 32, base = fold(root, 60); const float st = step_len() / SR; if (tick == 0) { prog = pick(6); roll = pick(4); tone = pick(2); for (int i = 0; i < 4; i++) back[i] = 0; }
    if (tick % pace == 0) { if (chd && chd % 8 == 0) { prog = pick(6); roll = pick(4); tone = pick(2); } chd++; const int *c = CH8[prog][(chd - 1) % 4]; const int v[4] = { fold(root + c[0], 48), fold(root + c[1], 55), fold(root + c[2], 60), fold(root + c[3], 64) }; name(v);
        Key *k = chip(CHORD, v[1], .9f, pace * st - .5f, chd & 1 ? .45f : -.45f, .5f); k->hz[1] *= exp2f((tune(v[2]) - tune(v[1])) / 12.f); k->hz[2] *= exp2f((tune(v[3]) - tune(v[1])) / 12.f); }
    const int *c = CH8[prog][(chd - 1) % 4], low = fold(root + c[0], 33);
    if (sp == 0 || sp == 16 || (sp == 14 && chance(busy)) || (sp == 28 && chance(busy / 2))) { const int n = sp == 28 ? low + 7 + (c[2] - c[0] == 7 ? 0 : -1) : sp == 14 ? low + 12 : low; chip(TRI, n, .9f, st * (sp == 0 ? 11 : sp == 16 ? 9 : 1.6f), 0, 0); if (sp % 16 == 0) heard(T_SYN1, n, 80); }
    if (sp == 0 && tick) { rounds++; breath = rounds % 4 == 3; if (chance(45)) { for (int k = 0; k < 9; k++) { const int i = pick(32); if (phr[i] >= 0) { phr[i] += chance(50) ? 1 : -1; if (phr[i] < 2) phr[i] = 3; if (phr[i] > 9) phr[i] = 8; break; } } } if (rounds % 12 == 0) phrase(); }
    const float swell = .5f - .5f * cosf(2 * PI_F * (tick % 256) / 256.f);                     /* the broken chord comes and goes over eight bars */
    if (!(tick & 1) || chance(busy - 15)) { const int i = ROLL[roll][tick % 8]; const int n = fold(root + c[i % 4], 60) + (i > 3 ? 12 : 0) + (i == 3 ? 12 : 0); chip(PULSE, n, .22f + .30f * swell, st * .6f, .6f * sn(tick / 48.f), DUTY[tone]); if (tick % 4 == 0 && chance(40)) heard(T_SYN2, n, 40); }
    for (int i = 0; i < 4; i++) if (back[i] && tick == at_[i]) { chip(PULSE, back[i], .26f, st * 1.2f, .55f, .25f); back[i] = 0; }      /* the echo */
    if (phr[sp] >= 0 && !(breath && sp > 3) && (int)(rnd() % 100) < 40 + busy) { const int n = suit(base + five(phr[sp]), c, root, sp % 8 == 0); int len = 1; while (len < 6 && sp + len < 32 && phr[sp + len] < 0) len++;
        chip(PULSE, n, .72f + (rnd() % 100) * .002f, st * (len - .3f), -.15f, tone ? .5f : .25f); heard(T_SYN2, n, 90); for (int i = 0; i < 4; i++) if (!back[i]) { back[i] = n; at_[i] = tick + 3; break; } }
    if (breath && sp >= 20 && sp < 24) { const int n = suit(base + 12 + five(sp - 20), c, root, 1); chip(PULSE, n, .34f, st * .7f, .3f, .125f); heard(T_SYN2, n, 60); }      /* a coin, somewhere far off */
    if (tick % 64 == 0) { windto = chance(50) ? .3f + rnd() % 100 / 160.f : .05f; heard(T_NOISE, 60, 50); }
}
static void pipes_new(void)                                    /* the pipes' line: two bars, few notes, mostly steps, long ones to end on */
{
    static const char *const R[6] = { "x.....x.x.......", "x...x.......x.x.", "..x.x...x.......", "x.......x...x...", "x..x..x.........", "....x.x.x...x..." }; static const int go[8] = { 1, -1, 1, -1, 1, 2, -2, -1 };
    const char *r[2] = { R[pick(6)], R[pick(6)] }; int d = 5 + pick(3), last = 0; for (int i = 0; i < 32; i++) { phr[i] = -1; if (r[i / 16][i % 16] == 'x' && i < 28) { phr[i] = d; last = i; d += go[pick(8)]; if (d < 3) d = 4; if (d > 10) d = 8; } } phr[last] = phr[last] > 6 ? 8 : 5;
}
static void newage(int busy)
{
    static const int CHN[5][4][4] = { { { 0, 7, 14, 16 }, { 5, 12, 16, 19 }, { 9, 12, 16, 19 }, { 7, 12, 14, 19 } }, { { 0, 7, 11, 16 }, { 2, 9, 12, 16 }, { 5, 9, 14, 16 }, { 7, 12, 14, 19 } }, { { 9, 16, 19, 23 }, { 5, 12, 16, 19 }, { 0, 7, 14, 16 }, { 7, 11, 14, 21 } },
        { { 5, 12, 16, 21 }, { 0, 7, 14, 16 }, { 2, 9, 12, 16 }, { 7, 12, 14, 19 } }, { { 0, 7, 14, 16 }, { 10, 14, 17, 21 }, { 5, 9, 12, 19 }, { 0, 7, 12, 14 } } }, PACE[4] = { 32, 64, 128, 256 }, HARP[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
    const int root = key_(), pace = PACE[PJ.g[G_APACE]] / 2, sp = tick % 32, base = fold(root, 58); const float st = step_len() / SR; if (tick == 0) { prog = pick(5); rounds = pick(2); pipes_new(); }
    if (tick % pace == 0) { if (chd && chd % 8 == 0) prog = pick(5); const int *c = CHN[prog][chd++ % 4]; const int v[4] = { fold(root + c[0], 46), fold(root + c[1], 53), fold(root + c[2], 58), fold(root + c[3], 63) }; name(v);
        for (int i = 0; i < 4; i++) play(PAD, v[i], .95f, pace * st * .95f, i & 1 ? .6f : -.6f); play(SING, v[2], .24f, pace * st * .8f, -.4f); play(SING, v[3], .22f, pace * st * .8f, .4f); play(BASS, fold(v[0], 34), .75f, 0, 0); heard(T_SYN1, fold(v[0], 34), 80); }
    const int *c = CHN[prog][(chd + 3) % 4]; if (sp == 0 && tick) { rounds++; if (rounds % 2 == 0 && chance(35)) pipes_new(); }
    if (tick % 2 == 0 && (tick % 4 == 0 || chance(busy))) { const int i = HARP[tick / 2 % 8]; play(EP, fold(root + c[i % 4], 58) + (i == 4 ? 12 : 0) + (i == 3 ? 12 : 0), .20f + .10f * (tick % 8 == 0), 0, .5f * sn(tick / 32.f)); }      /* a quiet harp underneath */
    if (rounds % 2 == 0) { if (phr[sp] >= 0 && (int)(rnd() % 100) < 50 + busy) { int len = 1; while (len < 11 && sp + len < 32 && phr[sp + len] < 0) len++; const int n = suit(base + five(phr[sp]), c, root, sp % 16 == 0); play(PIPE, n, .72f + (rnd() % 100) * .002f, st * (len - .25f), -.12f); last_->hz[0] = last_->d; heard(T_SYN2, n, 90); } }
    else if (sp % 4 == (rounds & 2) && chance(20 + busy)) { const int n = suit(base + 12 + five(pick(6)), c, root, 1); play(BELL, n, .45f + (rnd() % 100) * .003f, 0, .7f * frnd()); last_->hz[0] = last_->d; heard(T_SYN2, n, 70); }
    if (rounds % 4 == 3 && sp >= 24) { const int n = base + 24 + five(31 - sp); play(BELL, n, .16f + .015f * (sp - 24), 0, (sp - 27.5f) * .2f); last_->hz[0] = last_->d; if (sp % 3 == 0) heard(T_SYN2, n, 40); }      /* chimes, brushed from the top down */
    if (tick % 48 == 0) { windto = .15f + rnd() % 100 / 200.f; heard(T_NOISE, 60, 50); }
}
static void tapes(int busy)
{
    const int root = fold(key_(), 48); const float st = step_len() / SR; int new_ = 0; static int now[4];
    for (int i = 0; i < 10; i++) { const int p = (tick + tape[i].len - tape[i].at) % tape[i].len; if (tape[i].need > busy + 20) continue; int n = -1;
        if (i < 7) { if (p == 0) { n = root + tape[i].note; play(SING, n, .75f, st * (12 + tape[i].len % 9), (i % 2 ? .6f : -.6f) * (1 - i * .08f)); heard(T_SYN1, n, 70); now[i & 3] = n; new_ = 1; if (chance(12)) tape_new(i); } }
        else if (i < 9) { n = p == 0 ? root + tape[i].note : p == 3 ? root + tape[i].two : p == 9 ? root + tape[i].three + 12 : -1; if (n >= 0) { play(PIANO, n, .5f + rnd() % 100 * .002f, 0, i == 7 ? -.35f : .35f); heard(T_SYN2, n, 60); } if (p == 10 && chance(15)) tape_new(i); }
        else if (p == 0) { play(PIANO, root - 12, .55f, 0, 0); play(BASS, root - 12, .4f, 0, 0); heard(T_SYN1, root - 12, 60); } }
    if (tick == 0) for (int i = 0; i < 4; i++) now[i] = root + tape[i].note + 12; if (new_ || tick == 0) name(now); windto = 0;
}
#include "more.h"
#include "studio.h"
void still_clear(void) { memset(key, 0, sizeof key); memset(echo_b, 0, sizeof echo_b); memset(tape_b, 0, sizeof tape_b); e_on = 0; wind_ = wow_ = dust_ = hiss_ = 0; }
void still_step(void)
{
    static int odd; slow_ = still_song && PJ.g[G_BPM] > 116; if (slow_ && (odd ^= 1)) return;
    if (mode != PJ.g[G_AMOOD]) { mode = PJ.g[G_AMOOD]; tick = 0; chd = 0; } memset(&want_, 0, sizeof want_); want_.steps = 3; want_.fb = .5f; sweep = 1; for (int i = 0; i < 4; i++) { amb_loop[i].len = 64; amb_loop[i].pos = tick % 64; if (tick % 64 == 0) memset(amb_loop[i].dot, 0, 64); }
    const int busy = PJ.g[G_ABUSY] * 100 / 127; if (mode > 8) more[mode - 9](busy); else if (mode == 5) pacific(busy); else if (mode == 7) bits(busy); else if (mode == 8) newage(busy); else tapes(busy); tick++;
}
void still_render(float *L_, float *R_, float *rev_, int n)
{
    float L[CH] = { 0 }, R[CH] = { 0 }, rev[CH] = { 0 };
    const float open = clampf(1 + EV.cx * .8f, .25f, 1.8f); const int here = PJ.g[G_AMB] && EV.playing && PJ.g[G_AMOOD] >= 5; for (int i = 0; i < KEYS; i++) if (key[i].on) { if (!here && key[i].gate > key[i].age) key[i].gate = key[i].age; render(&key[i], L, R, rev, n, open); }
    wind_ += ((here && (!still_song || eng_audible(T_NOISE)) ? windto : 0) - wind_) * (1 - expf(-n / (3.5f * SR))); if (wind_ > .002f) { const float c1 = 1 - expf(-2 * PI_F * (450 + 900 * wind_) * open / SR), c2 = 1 - expf(-2 * PI_F * 260 / SR); for (int i = 0; i < n; i++) { const float a = frnd(), b = frnd(); wlp[0] += (a - wlp[0]) * c1; wlp[1] += (wlp[0] - wlp[1]) * c2; wlp[2] += (b - wlp[2]) * c1; wlp[3] += (wlp[2] - wlp[3]) * c2; const float g = wind_ * .05f; L[i] += (wlp[0] - wlp[1]) * g; R[i] += (wlp[2] - wlp[3]) * g; rev[i] += (wlp[0] - wlp[1]) * g * .5f; } }
    bus(L, R, rev, n, here); for (int i = 0; i < n; i++) L_[i] += L[i], R_[i] += R[i], rev_[i] += rev[i];
}
void amb_play(int note, int vel)                               /* a note from a person or a square, in the sound and the key of the mood */
{
    if (PJ.g[G_AMOOD] < 5) { eng_trigger(T_SYN2, scale_snap(note, 1), vel, .6f); return; }
    if (!ready) tables(); if (PJ.g[G_AMOOD] >= 7) note += 7; const int md = PJ.g[G_AMOOD], *const sc = md == 10 ? PEL : md == 9 || md == 11 || md == 13 || md == 14 || md == 16 ? MIN5 : FIVE; for (int i = 0; i < 12; i++) { const int d = (note + 120 - key_()) % 12; int in = 0; for (int k = 0; k < 5; k++) in |= d == sc[k]; if (in) break; note++; }
    const float ve = vel / 100.f, pan = .3f * frnd(); static const int voice[18] = { [9] = NLEAD, [11] = NPLUCK, [12] = LLEAD, [13] = JTWK, [14] = SPING, [15] = CREED, [16] = RTONE }; if (md == 10) { const int d = (note + 120 - key_()) % 12; for (int k = 0; k < 5; k++) if (PEL[k] == d) metal(BAR, note - d + PELT[k], .3f + .5f * ve, pan); return; } if (md == 17) { metal(HARPS, note, .35f + .5f * ve, pan); return; } if (md > 8) { syn(voice[md], note, .35f + .6f * ve, md == 9 || md == 12 || md == 15 ? .35f : .08f, pan); return; } if (PJ.g[G_AMOOD] == 7) { chip(PULSE, note, .35f + vel / 220.f, .22f, .3f * frnd(), .25f); return; } if (PJ.g[G_AMOOD] == 8) { play(PIPE, note, .4f + vel / 220.f, .7f, .3f * frnd()); last_->hz[0] = last_->d; return; } play(PJ.g[G_AMOOD] == 5 ? EP : PIANO, note, .3f + vel / 200.f, 0, .3f * frnd());
}
