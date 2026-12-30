/* Instruments of the old samplers. GPL-3.0-or-later.
 *
 * An old sampler held one recording for every few keys and played the notes between by running it faster or slower. So do we, but the "recordings"
 * are worked out here, from sine and saw waves. What makes them sound like a 1990 record is what is done next: push them too hard, keep only 22,050
 * readings a second, and only 8 bits for each.
 *
 *   piano    rows of sine waves for each string, the high ones dying away first; three strings to a note, and a knock from the hammer
 *   arpeggio two buzzing waves a hair apart, plucked, so the bright part goes first
 *   organ    a few pure waves (the 1st, 2nd, 3rd...) with a click at the front: hollow and bouncy
 *   stab     a whole minor-seventh chord in one sample, hit hard and moved up and down
 *   orch     strings, brass and a drum over five octaves, all at once
 *   hoover   a crowd of detuned saws with a wavering square wave below; it swoops up into its notes
 *   choir    a buzz shaped by the mouth's three resonances for "aah", four singers, each with a slightly different wobble
 *   siren    a soft square wave whose pitch swings up and down, sent mostly to the echo
 *
 * One file for two programs, GROOVE-36 and X3 Wrapper: see oldskool.h.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "oldskool.h"
#define SR 44100
#define OSR 22050
#define NV 24
static const struct { short base, gap, zones; float secs, gain, delay, reverb; int loop; } IN[OS_N] = {       /* lowest sample, keys between samples, how many; its length; how loud, and how much goes to the echo and the reverb */
    { 42, 6, 7, 2, 1, .16f, .30f, 0 }, { 42, 6, 7, 2, 1.7f, .42f, .22f, 0 }, { 36, 8, 6, 1.6f, .52f, .10f, .16f, 1 }, { 46, 6, 4, .9f, 1.6f, .24f, .30f, 0 },
    { 44, 6, 3, 1.8f, 1.35f, .12f, .50f, 0 }, { 34, 8, 6, 2.2f, 1, .22f, .28f, 1 }, { 46, 9, 4, 3.6f, .85f, .15f, .70f, 1 }, { 62, 12, 1, 1, 1, .85f, .35f, 1 } };
static float *volatile smp[OS_N][8]; float os_level = 1; volatile int os_quit;
static struct voice { const float *s; int len, lp0; float pos, step, amp, l, r, lp, lpk, env, rel, up, ds, rs, bend, bendk, wob, wobd, wobp; int left, on; } vo[NV];

static float noise(void) { static unsigned r = 1234; r = r * 1664525u + 1013904223u; return (int)r / 2147483648.f; }
static float blep(float p, float d) { if (p < d) { p /= d; return p + p - p * p - 1; } if (p > 1 - d) { p = (p - 1) / d; return p * p + p + p + 1; } return 0; }      /* rounds the corner of a saw or square, or it would whistle */
static float saw(float *p, float d) { *p += d; if (*p >= 1) *p -= 1; return 2 * *p - 1 - blep(*p, d); }
static float hz(float note) { return 440 * powf(2, (note - 69) / 12); }
static void crush(float *o, int n, float push, float bits, int in, int out)
{
    float pk = 1e-6f; for (int i = 0; i < n; i++) if (fabsf(o[i]) > pk) pk = fabsf(o[i]);
    for (int i = 0; i < n; i++) o[i] = roundf(tanhf(o[i] / pk * push) / tanhf(push) * .97f * (i < in ? i / (float)in : 1) * (out && i > n - out ? (n - i) / (float)out : 1) * bits) / bits;
}
static void ring(float *o, int n, float f, float phase, float a, float t)      /* add a sine wave that dies away: a second-order recurrence, far quicker than calling sin() */
{
    if (f > OSR * .47f) return; const double w = 6.283185307 * f / OSR, c = 2 * cos(w); double y1 = sin(phase - w), y2 = sin(phase - 2 * w); const float d = expf(-1 / (t * OSR)); float e = a;
    for (int i = 0; i < n; i++) { const double y = c * y1 - y2; y2 = y1; y1 = y; o[i] += (float)y * e; e *= d; }
}
static void piano(float *o, int n, int note)
{
    const float f0 = hz(note), B = .00012f * powf(2, (note - 42) / 9.f); static const float det[3] = { -.00055f, 0, .00075f };
    for (int st = 0; st < 3; st++) for (int k = 1; k <= 28; k++) { const float f = k * f0 * (1 + det[st]) * sqrtf(1 + B * k * k), a = (fabsf(sinf(3.14159f * k / 7.6f)) + .12f) * powf(k, -.85f) * (k == 1 ? .8f : 1), t = (note < 60 ? 1.7f : 1.25f) / (1 + .22f * k) + .06f;       /* where the hammer hits decides which overtones ring */
        ring(o, n, f, st * 1.3f + k * .7f, .45f * a, t); ring(o, n / 2, f, st * 1.3f + k * .7f, .55f * a, t * .25f); }      /* a slow fall, and a quick one on top */
    float n1 = 0; for (int i = 0; i < OSR / 25; i++) { n1 += (noise() - n1) * .35f; o[i] += n1 * 1.6f * expf(-i / (OSR * .006f)); }
    crush(o, n, 3.4f, 110, 12, 2000);
}
static void arp(float *o, int n, int note) { for (int st = 0; st < 2; st++) for (int k = 1; k <= 24; k++) if (k * hz(note) < 7000) ring(o, n, k * hz(note) * (st ? 1.0035f : .9975f), st * 2.1f, (k % 2 ? 1 : .55f) / k, .05f + .42f / (1 + .35f * k)); crush(o, n, 1.4f, 120, 40, 400); }
static void organ(float *o, int n, int note)
{
    static const float h[7] = { 1, .55f, .75f, .22f, .10f, .16f, .05f }; for (int k = 0; k < 7; k++) { ring(o, n, hz(note) * (k + 1), k * .5f, h[k], 60); ring(o, n, hz(note) * (k + 1) * 1.0008f, k, h[k] * .5f, k ? .10f : .25f); }
    for (int i = 0; i < 300; i++) o[i] += noise() * .5f * expf(-i / 40.f); crush(o, n, 1.9f, 100, 10, 0);
}
static void stab(float *o, int n, int note)
{
    static const int ch[6] = { 0, 3, 7, 10, 12, -12 }; float ph[6][3] = { { 0 } }, l1 = 0, l2 = 0; for (int i = 0; i < 18; i++) ph[i / 3][i % 3] = fabsf(noise());
    for (int i = 0; i < n; i++) { const float t = (float)i / OSR; float x = 0; for (int v = 0; v < 6; v++) for (int d = 0; d < 3; d++) x += saw(&ph[v][d], hz(note + ch[v]) * (1 + (d - 1) * .006f) / OSR) * (v == 5 ? .8f : 1);
        const float k = .06f + .42f * expf(-t * 7); l1 += (x - l1) * k; l2 += (l1 - l2) * k; o[i] = (l2 + noise() * 1.2f * expf(-t * 90)) * expf(-t * 4.2f); }
    crush(o, n, 2.6f, 80, 20, 1500);
}
static void orch(float *o, int n, int note)
{
    static const int ch[9] = { -24, -12, -5, 0, 3, 7, 12, 19, 24 }; float ph[9][3], l = 0, l2 = 0, b = 0; for (int i = 0; i < 27; i++) ph[i / 3][i % 3] = fabsf(noise());
    for (int i = 0; i < n; i++) { const float t = (float)i / OSR, sag = 1 + .012f * expf(-t * 14); float x = 0; for (int v = 0; v < 9; v++) for (int d = 0; d < 3; d++) x += saw(&ph[v][d], hz(note + ch[v]) * sag * (1 + (d - 1) * .0045f) / OSR);
        const float k = .10f + .5f * expf(-t * 5); l += (x - l) * k; l2 += (l - l2) * k; b += 6.2832f * (hz(note - 24) + 60 * expf(-t * 30)) / OSR; o[i] = l2 * (.75f * expf(-t * 3.4f) + .25f * expf(-t * 1.6f)) + sinf(b) * 9 * expf(-t * 6) + noise() * 6 * expf(-t * 38); }
    crush(o, n, 2.4f, 70, 16, 4000);
}
static void hoover(float *o, int n, int note)
{
    static float line[1024]; memset(line, 0, sizeof line); static const float mul[6] = { .5f, .5012f, 1, 1.0085f, .9915f, 2.003f }, am[6] = { .9f, .7f, 1, .9f, .9f, .35f }; float ph[6], q = 0, l = 0; for (int i = 0; i < 6; i++) ph[i] = fabsf(noise());
    for (int i = 0; i < n; i++) { const float t = (float)i / OSR; float x = 0; for (int v = 0; v < 6; v++) x += saw(&ph[v], hz(note) * mul[v] / OSR) * am[v];
        const float d = hz(note) / OSR, w = .5f + .34f * sinf(t * 6.2832f * 5.5f); q += d; if (q >= 1) q -= 1; float e = q + 1 - w; if (e >= 1) e -= 1; x += (q < w ? 1.f : -1.f) * .8f + (blep(q, d) - blep(e, d)) * .8f;       /* the square's width wavers */
        line[i & 1023] = x; const float dl = 170 + 90 * sinf(t * 6.2832f * 1.1f), f = i - dl; const int a = (int)floorf(f); const float c = a < 0 ? 0 : line[a & 1023] + (line[(a + 1) & 1023] - line[a & 1023]) * (f - a); l += (x + c * .8f - l) * .42f; o[i] = l; }      /* a thick chorus */
    crush(o, n, 1.5f, 100, 60, 0);
}
static void choir(float *o, int n, int note)
{
    static float tab[2049]; if (!tab[512]) for (int i = 0; i <= 2048; i++) tab[i] = sinf(i * 6.283185f / 2048);
    static const float F[4] = { 720, 1150, 2700, 3400 }, W[4] = { 110, 130, 220, 300 }, G[4] = { 1, .62f, .20f, .10f }, vr[4] = { 4.7f, 5.3f, 5.0f, 5.8f }, dt[4] = { -.006f, .0045f, -.0015f, .008f }; float br = 0, br2 = 0;
    for (int v = 0; v < 4; v++) { float am[40]; const float f0 = hz(note) * (1 + dt[v]); int kn = 0; for (int k = 1; k <= 40 && k * f0 < 4200; k++) { float a = .05f / k; for (int j = 0; j < 4; j++) { const float u = (k * f0 - F[j]) / W[j]; a += G[j] / (1 + u * u); } am[kn++] = a / powf(k, .35f); }
        float p = .17f * v; for (int i = 0; i < n; i++) { p += f0 * (1 + .006f * sinf(i * 6.2832f * vr[v] / OSR + v)) / OSR; if (p >= 1) p -= 1; float x = 0; for (int k = 0; k < kn; k++) x += tab[(int)(p * (k + 1) * 2048 + k * 311) & 2047] * am[k]; o[i] += x; } }
    for (int i = 0; i < n; i++) { br += (noise() - br) * .25f; br2 += (br - br2) * .02f; o[i] += (br - br2) * .35f; } crush(o, n, 1.1f, 60, 0, 0);
}
static void siren(float *o, int n, int note) { for (int k = 1; k < 8; k += 2) ring(o, n, roundf(hz(note)) * k, 0, 1.f / (k * k * .7f), 1000); crush(o, n, 1.2f, 127, 0, 0); }

void os_init(void)
{
    static void (*const make[OS_N])(float *, int, int) = { piano, arp, organ, stab, orch, hoover, choir, siren };
    for (int k = 0; k < OS_N; k++) for (int z = 0; z < IN[k].zones && !os_quit; z++) { const int n = IN[k].secs * OSR; float *o = calloc(n + 1, sizeof *o); if (!o || smp[k][z]) { free(o); continue; } make[k](o, n, IN[k].base + z * IN[k].gap);
        if (IN[k].loop && k != OS_SIREN) { const int f = n / 4; for (int i = 0; i < f; i++) { const float w = i / (float)f, a = o[n - f + i], b = o[n / 2 - f + i]; o[n - f + i] = a * sqrtf(1 - w) + b * sqrtf(w); } } o[n] = IN[k].loop ? o[k == OS_SIREN ? 0 : n / 2] : 0; smp[k][z] = o; }      /* to go round: the end melts into the middle, where it starts again */
}
static int start(struct voice *v, int inst, int note, float vel, float pan, float secs)      /* sets a note up; 0 = its instrument is not ready */
{
    int z = (note - IN[inst].base + IN[inst].gap / 2) / IN[inst].gap; if (z < 0 || note < IN[inst].base) z = 0; if (z >= IN[inst].zones) z = IN[inst].zones - 1; const float *s = smp[inst][z]; if (!s) return 0;
    const int n = IN[inst].secs * OSR; *v = (struct voice){ .s = s, .len = n, .lp0 = IN[inst].loop ? (inst == OS_SIREN ? 0 : n / 2) : -1, .step = powf(2, (note - IN[inst].base - z * IN[inst].gap) / 12.f) * OSR / SR, .amp = (.06f + .94f * vel * vel) * IN[inst].gain, .l = pan > 0 ? 1 - pan : 1, .r = pan < 0 ? 1 + pan : 1,
        .lpk = .16f + .34f * vel, .env = 1, .rel = .9992f, .up = 1, .left = secs * SR, .on = 1, .ds = IN[inst].delay, .rs = IN[inst].reverb, .bend = 1, .bendk = .001f };
    if (inst == OS_ARP) { v->lpk = .05f + .32f * vel; v->amp = (.35f + .5f * vel) * IN[inst].gain; }
    if (inst == OS_HOOVER) { v->bend = secs > .25f ? .70f : .84f; v->bendk = secs > .25f ? .00035f : .0009f; v->lpk = .10f + .22f * vel; v->rel = .9990f; }          /* swoops up from a fifth or so below */
    if (inst == OS_CHOIR) { v->env = .001f; v->up = .00005f; v->rel = .99994f; v->lpk = .35f; } if (inst == OS_ORCH) v->lpk = .5f;
    if (inst == OS_SIREN) { v->wob = 1.6f; v->wobd = .26f; v->env = .001f; v->up = .00015f; v->rel = .9996f; v->lpk = .13f; }
    return 1;
}
void os_note(int inst, int note, float vel, float pan, float secs)
{
    struct voice w, *v = &vo[0]; if (!start(&w, inst, note, vel, pan, secs)) return;
    for (int i = 0; i < NV; i++) { if (!vo[i].on) { v = &vo[i]; break; } if (vo[i].env * vo[i].amp < v->env * v->amp) v = &vo[i]; } *v = w;
}
void os_stop(void) { for (int i = 0; i < NV; i++) if (vo[i].on && vo[i].left > 0) { vo[i].left = 0; vo[i].rel = .9992f; } }
void os_render(float *L, float *R, float *delay, float *reverb, int n)
{
    static float lev; for (int k = 0; k < NV; k++) { struct voice *v = &vo[k]; if (!v->on) continue; float lv = lev;
        if (v->wob) { v->wobp += v->wob * n / SR; v->bend = powf(2, sinf(v->wobp * 6.2832f) * v->wobd * 1.6f); }
        for (int i = 0; i < n; i++) { int p = (int)v->pos; if (p >= v->len) { if (v->lp0 < 0) { v->on = 0; break; } v->pos -= v->len - v->lp0; p = (int)v->pos; } lv += (os_level - lv) * .002f;
            const float f = v->pos - p, x = f < .5f ? v->s[p] : v->s[p] + (v->s[p + 1] - v->s[p]) * (f * 2 - 1);      /* half holding each reading, half gliding: some of the grit, not all of it */
            v->lp += (x - v->lp) * v->lpk; if (v->left-- <= 0) { if ((v->env *= v->rel) < .003f) { v->on = 0; break; } } else if (v->env < 1) { v->env += v->up; if (v->env > 1) v->env = 1; }
            if (!v->wob) v->bend += (1 - v->bend) * v->bendk; const float y = v->lp * v->amp * v->env * lv; L[i] += y * v->l; R[i] += y * v->r; delay[i] += y * v->ds; reverb[i] += y * v->rs; v->pos += v->step * v->bend; } }
    for (int i = 0; i < n; i++) lev += (os_level - lev) * .002f;
}

/* ---- the same instruments for a track of GROOVE-36 */
#define NB 14
static struct bus { struct voice v; float e; int stage; } bus_[OS_BUS][NB];      /* stage: 0 attack, 1 decay and sustain, 2 let go */

void os_bus_note(int b, int inst, int note, float vel, float pan, int gate)
{
    struct bus *u = &bus_[b][0]; for (int i = 0; i < NB; i++) { struct bus *w = &bus_[b][i]; if (!w->v.on) { u = w; break; } if (w->e * w->v.amp * (w->stage == 2 ? .3f : 1) < u->e * u->v.amp * (u->stage == 2 ? .3f : 1)) u = w; }
    struct voice w; if (!start(&w, inst, note, vel, pan, (float)gate / SR)) return; u->v = w; u->v.left = gate;
    u->e = 0; u->stage = 0;
}
void os_bus_off(int b) { for (int i = 0; i < NB; i++) bus_[b][i].v.left = 0; }
void os_bus_clear(int b) { memset(bus_[b], 0, sizeof bus_[b]); }
int os_bus_render(int b, float *L, float *R, int n, const OsEnv *e, float bend)
{
    int live = 0; memset(L, 0, n * sizeof *L); memset(R, 0, n * sizeof *R);
    for (int k = 0; k < NB; k++) { struct bus *u = &bus_[b][k]; struct voice *v = &u->v; if (!v->on) continue; const float step = v->step * bend;
        if (v->wob) { v->wobp += v->wob * n / SR; v->bend = powf(2, sinf(v->wobp * 6.2832f) * v->wobd * 1.6f); }
        for (int i = 0; i < n; i++) { int p = (int)v->pos; if (p >= v->len) { if (v->lp0 < 0) { v->on = 0; break; } v->pos -= v->len - v->lp0; p = (int)v->pos; }
            const float f = v->pos - p, x = f < .5f ? v->s[p] : v->s[p] + (v->s[p + 1] - v->s[p]) * (f * 2 - 1);
            v->lp += (x - v->lp) * v->lpk; if (v->left-- <= 0) u->stage = 2;
            if (u->stage == 0) { if ((u->e += e->att) >= 1) { u->e = 1; u->stage = 1; } } else if (u->stage == 1) u->e = e->sus + (u->e - e->sus) * e->dec; else u->e *= e->rel;
            if (u->stage && u->e < .003f) { v->on = 0; break; }
            const float y = v->lp * v->amp * u->e; L[i] += y * v->l; R[i] += y * v->r; if (!v->wob) v->bend += (1 - v->bend) * v->bendk; v->pos += step * v->bend; }
        live += v->on; }
    return live;
}
