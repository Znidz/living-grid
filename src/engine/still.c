/* Living Grid - still.c : two quiet moods, added to GROOVE-36's ambient mode. GPL-3.0-or-later.
 *
 * PACIFIC (mood 5): clean Japanese environmental music. A short phrase in the five-note major scale comes round and round on a soft
 *   electric piano, and a note or two of it changes now and then. Open chords, a round bass and a breeze.
 * TAPES (mood 6): long loops of tape. Seven sung notes and two scraps of soft piano each come round in their own time, 17 to 32 seconds,
 *   so they meet differently every time. The chords are whatever happens to overlap.
 * Everything is composed here by dice and rules; nothing is taken from a recording.
 *
 * evolve.c calls still_step() and still_render() in place of its own when the mood is 5 or 6. */
#include "engine.h"
#include "dsp.h"
#include "still.h"
#include <stdio.h>
#include <string.h>
void (*amb_heard)(int t, int note, int vel);
static float sine[2049], voice_tab[4][1025]; static int ready;
enum { EP, GLASS, PIANO, SING, PAD, BASS };
typedef struct { int on, type, tab; float ph, ph2, ph3, d, d2, d3, age, gate, e, vel, l, r, rev, lp, lp2, dec; } Key; static Key key[24];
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

static void play(int type, int note, float vel, float gate, float pan)
{
    int b = 0; float q = 1e9f; for (int i = 0; i < 24; i++) { const float w = key[i].on ? key[i].e + (key[i].age < .5f ? 9 : 0) : -1; if (w < q) q = w, b = i; }      /* a free one, or the quietest */
    Key *k = &key[b]; memset(k, 0, sizeof *k); const float hz = 440 * exp2f((note - 69) / 12.f); k->on = 1; k->type = type; k->d = hz / SR; k->d2 = k->d * (type == EP ? 1.0012f : type == GLASS ? 4.001f : type == SING ? 1.0045f : 2); k->d3 = hz * 9 < 9000 ? hz * 9 / SR : 0;
    k->gate = gate; k->vel = vel; k->l = 1 - pan * .7f; k->r = 1 + pan * .7f; k->tab = type == PIANO ? 3 : hz < 170 ? 0 : hz < 290 ? 1 : 2; k->ph2 = type == SING ? rnd() % 1000 / 1000.f : 0; k->dec = exp2f((60 - note) / 20.f);
}
static void render(Key *k, float *L, float *R, float *rev, int n, float open)
{
    static const float lev[6] = { .19f, .13f, .21f, .145f, .062f, .21f }, send[6] = { .75f, 1.0f, .85f, 1.15f, .9f, .25f }; float o[CH]; const float a = k->age; float want, sm;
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
static int tick, mode, chd, prog, phr[32], rounds, breath; static float bz[4], wind_, windto, wlp[4];
static struct { int len, at, note, need, two, three; } tape[10];
static void heard(int t, int note, int vel) { if (amb_heard) amb_heard(t, note, vel); }
static void name(const int *n) { static const char *const nn[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }; snprintf(amb_chord, sizeof amb_chord, "%s %s %s %s", nn[n[0] % 12], nn[n[1] % 12], nn[n[2] % 12], nn[n[3] % 12]); }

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
    static const int PR[4][4] = { { 0, 3, 0, 4 }, { 0, 3, 5, 3 }, { 3, 0, 1, 0 }, { 0, 2, 3, 3 } }, PACE[4] = { 32, 64, 128, 256 }; const int root = PJ.g[G_ROOT], pace = PACE[PJ.g[G_APACE]] / 2, sp = tick % 32, base = fold(root, 51); const float st = eng_step_len() / SR;
    if (tick % pace == 0) { const int c = PR[prog][chd++ % 4]; const int v[4] = { fold(root + maj(c), 48), fold(root + maj(c + 2), 55), fold(root + maj(c + 4), 60), fold(root + maj(c + (c == 2 ? 6 : 8)), 64) }; name(v);
        for (int i = 0; i < 4; i++) play(PAD, v[i], .8f, pace * st * .9f, i & 1 ? .5f : -.5f); play(BASS, fold(v[0], 34), .8f, 0, 0); heard(T_SYN1, fold(v[0], 34), 80); if (chd % 16 == 0) prog = pick(4); }
    if (sp == 0 && tick) { rounds++; breath = rounds % 4 == 3 && chance(60); if (chance(45)) { for (int k = 0; k < 9; k++) { const int i = pick(32); if (phr[i] >= 0) { phr[i] += chance(50) ? 1 : -1; if (phr[i] < 2) phr[i] = 3; if (phr[i] > 9) phr[i] = 8; break; } } } if (rounds % 24 == 0) phrase(); }
    if (phr[sp] >= 0 && !(breath && sp > 7) && (int)(rnd() % 100) < 35 + busy) { const float v = (sp % 8 ? .55f : .7f) + (rnd() % 100) * .002f; const int n = base + five(phr[sp]); play(EP, n, v, 0, .25f * frnd()); heard(T_SYN2, n, v * 100); if (chance(busy / 5)) { play(GLASS, n + 12, .35f, 0, .7f * frnd()); } }
    if (breath && sp == 20) { const int n = base + 12 + five(pick(4)); play(GLASS, n, .6f, 0, .5f); heard(T_SYN2, n, 60); }      /* a drop of water in the gap */
    if (tick % 48 == 0) { windto = .25f + rnd() % 100 / 130.f; heard(T_NOISE, 60, 50); }
}
static void tapes(int busy)
{
    const int root = fold(PJ.g[G_ROOT], 48); const float st = eng_step_len() / SR; int new_ = 0; static int now[4];
    for (int i = 0; i < 10; i++) { const int p = (tick + tape[i].len - tape[i].at) % tape[i].len; if (tape[i].need > busy + 20) continue; int n = -1;
        if (i < 7) { if (p == 0) { n = root + tape[i].note; play(SING, n, .75f, st * (12 + tape[i].len % 9), (i % 2 ? .6f : -.6f) * (1 - i * .08f)); heard(T_SYN1, n, 70); now[i & 3] = n; new_ = 1; if (chance(12)) tape_new(i); } }
        else if (i < 9) { n = p == 0 ? root + tape[i].note : p == 3 ? root + tape[i].two : p == 9 ? root + tape[i].three + 12 : -1; if (n >= 0) { play(PIANO, n, .5f + rnd() % 100 * .002f, 0, i == 7 ? -.35f : .35f); heard(T_SYN2, n, 60); } if (p == 10 && chance(15)) tape_new(i); }
        else if (p == 0) { play(PIANO, root - 12, .55f, 0, 0); play(BASS, root - 12, .4f, 0, 0); heard(T_SYN1, root - 12, 60); } }
    if (tick == 0) for (int i = 0; i < 4; i++) now[i] = root + tape[i].note + 12; if (new_ || tick == 0) name(now); windto = 0;
}
void still_step(void)
{
    if (mode != PJ.g[G_AMOOD]) { mode = PJ.g[G_AMOOD]; tick = 0; chd = 0; } amb_loop[0].len = 64; amb_loop[0].pos = tick % 64;
    const int busy = PJ.g[G_ABUSY] * 100 / 127; if (mode == 5) pacific(busy); else tapes(busy); tick++;
}
void still_render(float *L, float *R, float *rev, int n)
{
    const float open = clampf(1 + EV.cx * .8f, .25f, 1.8f); const int here = PJ.g[G_AMB] && EV.playing && PJ.g[G_AMOOD] >= 5; for (int i = 0; i < 24; i++) if (key[i].on) { if (!here && key[i].gate > key[i].age) key[i].gate = key[i].age; render(&key[i], L, R, rev, n, open); }
    wind_ += ((here ? windto : 0) - wind_) * (1 - expf(-n / (3.5f * SR))); if (wind_ > .002f) { const float c1 = 1 - expf(-2 * PI_F * (450 + 900 * wind_) * open / SR), c2 = 1 - expf(-2 * PI_F * 260 / SR); for (int i = 0; i < n; i++) { const float a = frnd(), b = frnd(); wlp[0] += (a - wlp[0]) * c1; wlp[1] += (wlp[0] - wlp[1]) * c2; wlp[2] += (b - wlp[2]) * c1; wlp[3] += (wlp[2] - wlp[3]) * c2; const float g = wind_ * .05f; L[i] += (wlp[0] - wlp[1]) * g; R[i] += (wlp[2] - wlp[3]) * g; rev[i] += (wlp[0] - wlp[1]) * g * .5f; } }
}
void amb_play(int note, int vel)                               /* a note from a person or a square, in the sound and the key of the mood */
{
    if (PJ.g[G_AMOOD] < 5) { eng_trigger(T_SYN2, scale_snap(note, 1), vel, .6f); return; }
    if (!ready) tables(); for (int i = 0; i < 12; i++) { const int d = (note + 120 - PJ.g[G_ROOT]) % 12; if (d == 0 || d == 2 || d == 4 || d == 7 || d == 9) break; note++; } play(PJ.g[G_AMOOD] == 5 ? EP : PIANO, note, .3f + vel / 200.f, 0, .3f * frnd());
}
