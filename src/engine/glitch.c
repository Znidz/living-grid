/* GROOVE-36 - glitch.c : the glitch lanes. GPL-3.0-or-later.
 *
 * The first five effects replay the recent past, so each keeps a loop of the last three seconds it heard.
 * A block on a lane switches that effect on for some steps. Effects run one after another, so blocks
 * that overlap are combined. Inspired by the idea of dblue's Glitch; the code is our own. */
#include "engine.h"
#include "dsp.h"
#include <string.h>

const char *const lane_name[NLANE] = { "RETRIGGER", "TAPE STOP", "REVERSE", "SHUFFLE", "STRETCH", "GATE", "CRUSH", "FILTER" };
const char *const lane_help[NLANE] = { "REPEATS THE START OF THE BLOCK, MACHINE-GUN STYLE", "SLOWS DOWN LIKE A TAPE MACHINE SWITCHED OFF", "PLAYS THE LAST MOMENT BACKWARDS",
    "MIXES UP THE LAST FEW SLICES OF THE BEAT", "SMEARS A MOMENT OUT IN TINY GRAINS", "CHOPS THE SOUND INTO PULSES", "LO-FI GRIT", "SWEEPS A FILTER ACROSS THE BLOCK" };
static const char *const nRt[]  = {"1/8","1/16","1/16 T","1/32","1/32 T","1/64","1/128"};
static const char *const nSl[]  = {"1/32","1/16","1/8","1/4","1/2"};
static const char *const nTp[]  = {"STOP","SPIN UP","DIP"};
static const char *const nFt[]  = {"LOW","BAND","HIGH"};
static const char *const nFd[]  = {"DOWN","UP","DOWN-UP"};
#define MIX {"MIX",0,127,127,F_PCT,0,"HOW MUCH OF THIS EFFECT AGAINST THE SOUND BEFORE IT"}
const ParamInfo LI[NLANE][NLP] = {
 {{"RATE",0,6,3,F_ENUM,nRt,"HOW FAST IT REPEATS"},{"SPEED UP",-64,64,0,F_SIGNED,0,"EACH REPEAT GETS SHORTER (+) OR LONGER (-)"},{"PITCH",-12,12,0,F_SEMI,0,"EACH REPEAT CLIMBS OR FALLS BY THIS MUCH"},MIX},
 {{"TIME",10,127,110,F_PCT,0,"HOW MUCH OF THE BLOCK THE STOP TAKES"},{"CURVE",0,127,50,F_PCT,0,"LOW = STOPS EARLY, HIGH = HANGS ON, THEN DROPS"},{"KIND",0,2,0,F_ENUM,nTp,"SLOW DOWN, START UP, OR BOTH"},MIX},
 {{"SLICE",0,4,2,F_ENUM,nSl,"HOW LONG EACH BACKWARDS PIECE IS"},{"PITCH",-12,12,0,F_SEMI,0,"FASTER OR SLOWER WHILE BACKWARDS"},{"FADE",0,127,10,F_PCT,0,"SOFTENS THE EDGES OF EACH PIECE"},MIX},
 {{"SLICE",0,4,1,F_ENUM,nSl,"HOW LONG EACH PIECE IS"},{"REACH",1,12,6,F_NUM,0,"HOW MANY SLICES BACK IT MAY LOOK"},{"CHANCE",0,127,100,F_PCT,0,"HOW OFTEN A SLICE IS SWAPPED"},MIX},
 {{"GRAIN",0,127,45,F_PCT,0,"SMALL = BUZZY AND ROBOTIC, LARGE = SMOOTH"},{"SPEED",0,127,25,F_PCT,0,"0 = FROZEN STILL, 100 = NORMAL SPEED"},{"JITTER",0,127,20,F_PCT,0,"SCATTERS THE GRAINS"},MIX},
 {{"RATE",0,6,1,F_ENUM,nRt,"HOW FAST IT CHOPS"},{"WIDTH",5,122,60,F_PCT,0,"HOW LONG IT STAYS OPEN EACH TIME"},{"SOFT",0,127,15,F_PCT,0,"ROUNDS OFF THE EDGES"},MIX},
 {{"RATE",0,127,70,F_PCT,0,"LOWERS THE SAMPLE RATE"},{"BITS",0,127,70,F_PCT,0,"FEWER BITS: MORE CRUNCH"},{"DRIVE",0,127,40,F_PCT,0,"DISTORTION"},MIX},
 {{"TYPE",0,2,0,F_ENUM,nFt,"WHICH PART OF THE SOUND GETS THROUGH"},{"SWEEP",0,2,0,F_ENUM,nFd,"WHICH WAY THE FILTER MOVES"},{"RESONANCE",0,127,70,F_PCT,0,"EMPHASIS AT THE CUTOFF"},MIX},
};

#define N 131072                 /* about three seconds */
#define NBUF 5
static float buf[NBUF][2][N]; static int64_t w = 1 << 24;      /* the time now, in samples; starts high so that looking back is safe */
typedef struct {
    int on, held; float t, len, env;
    double start, rd;            /* where in time the block began; where we read */
    float seg, ph, rate, first; int rep; float lag;
    double g[2]; float gp;       /* grains */
    float amp, hold[2], cnt; Svf f[2];
} Lane;
static Lane La[NLANE];
static int livewas;

void glitch_reset(void) { for (int l = 0; l < NLANE; l++) { La[l].on = La[l].held = 0; } livewas = 0; EV.glive = 0; EV.glnow = 0; }

void glitch_clear(void) { glitch_reset(); for (int l = 0; l < NLANE; l++) La[l].env = 0; memset(buf, 0, sizeof buf); }

static const float rates[7] = { 2, 1, 2/3.f, .5f, 1/3.f, .25f, .125f }, slices[5] = { .5f, 1, 2, 4, 8 };

static void begin(int l, float steps, int held)
{
    Lane *a = &La[l]; const int16_t *p = PJ.lp[l]; const float sl = eng_step_len();
    a->on = 1; a->held = held; a->t = 0; a->len = steps * sl; a->start = a->rd = (double)w; a->ph = 0; a->rep = 0; a->rate = 1; a->lag = 0; a->cnt = 1; a->amp = 1;
    if (l == L_RETRIG) a->seg = a->first = rates[p[0]] * sl;
    if (l == L_REVERSE || l == L_SHUFFLE) { a->seg = slices[p[0]] * sl; if (a->seg > N / 4) a->seg = N / 4; if (l == L_SHUFFLE) a->ph = a->seg; }
    if (l == L_STRETCH) { a->gp = 0; a->rd = a->start - SR * .21; a->g[0] = a->g[1] = a->rd; }
    memset(a->f, 0, sizeof a->f);
}

void glitch_step(int s)
{
    if (!PJ.g[G_GLON]) return;
    const Pattern *p = &PJ.pat[EV.pat]; int busy = 0;
    for (int l = 0; l < NLANE; l++) { if (p->gl[l][s] && !La[l].held) begin(l, p->gl[l][s], 0); busy |= La[l].on; }
    const int au = PJ.g[G_GLAUTO];
    if (au && !busy && (int)(rnd() % 1000) < au * (s % 2 ? 1 : 2)) { static const uint8_t ln[8] = { 1, 1, 2, 2, 2, 4, 4, 8 }; begin(rnd() % NLANE, ln[rnd() % 8], 0); }
}

static inline float rd(int l, int c, double at)
{
    const int64_t k = (int64_t)at; const float f = at - k; const float *b = buf[l][c];
    const float x = b[k & (N - 1)]; return x + (b[(k + 1) & (N - 1)] - x) * f;
}
static inline float edge(float ph, float len, float fade) { const float a = ph / fade, b = (len - ph) / fade; return clampf(a < b ? a : b, 0, 1); }

static void lane_run(int l, float *L, float *R, int n)
{
    Lane *a = &La[l]; const int16_t *p = PJ.lp[l];
    if (l < NBUF) for (int i = 0; i < n; i++) { const int k = (w + i) & (N - 1); buf[l][0][k] = L[i]; buf[l][1][k] = R[i]; }
    if (!a->on && a->env < .001f) { a->env = 0; return; }
    const float mix = p[3] / 127.f * PJ.g[G_GLMIX] / 127.f, sl = eng_step_len();
    /* things that only need working out once a chunk */
    float r = 1, vol = 1, k1 = 0, k2 = 0, k3 = 0; SvfC c = {0};
    if (l == L_TAPE) { float x = clampf(a->t / (a->len * p[0] / 127.f), 0, 1); if (p[2] == 2) x = fabsf(1 - 2 * x); else if (p[2] == 0) x = 1 - x;
        r = powf(x, 2.2f - 1.9f * p[1] / 127.f); vol = clampf(r * 8, 0, 1); }
    if (l == L_REVERSE) r = powf(2, p[1] / 12.f);
    if (l == L_STRETCH) { k1 = SR * (.012f + .19f * p[0] / 127.f); k2 = p[1] / 127.f; k3 = p[2] / 127.f * SR * .06f; }
    if (l == L_GATE) { k1 = rates[p[0]] * sl; k2 = p[1] / 127.f; k3 = 1 / (20 + p[2] * p[2] * .25f); }
    if (l == L_CRUSH) { k1 = 1.f / (1 + p[0] * p[0] * .004f); k2 = powf(2, 9 - p[1] * .062f); k3 = 1 + p[2] * .08f; }
    if (l == L_FILTER) { float x = clampf(a->t / a->len, 0, 1); x = p[1] == 0 ? 1 - x : p[1] == 1 ? x : fabsf(1 - 2 * x); c = svf_coef(90 * powf(120, x), 2 - 1.8f * p[2] / 127.f); }
    for (int i = 0; i < n; i++) {
        const double now = (double)(w + i); float x = L[i], y = R[i];
        switch (l) {
        case L_RETRIG:
            if (a->ph >= a->seg) { a->ph = 0; a->rep++; a->seg = clampf(a->seg * powf(2, -p[1] / 64.f * .4f), 90, sl * 4); a->rate = clampf(a->rate * powf(2, p[2] / 12.f), .2f, 5); }
            if (a->rep) { double at = a->start + fmodf(a->ph * a->rate, a->first); if (at > now - 1) at = now - 1; const float e = edge(a->ph, a->seg, 40); x = rd(l, 0, at) * e; y = rd(l, 1, at) * e; }
            a->ph += 1; break;
        case L_TAPE: a->rd += r; if (a->rd < now - N + 4000) a->rd = now - N + 4000; if (a->rd > now - 1) a->rd = now - 1; x = rd(l, 0, a->rd) * vol; y = rd(l, 1, a->rd) * vol; break;
        case L_REVERSE:
            if (a->ph >= a->seg) { a->ph = 0; a->start = now; }
            { const double at = a->start - 2 - a->ph * r; const float e = edge(a->ph, a->seg, 40 + p[2] / 127.f * a->seg * .45f); x = rd(l, 0, at) * e; y = rd(l, 1, at) * e; }
            a->ph += 1; break;
        case L_SHUFFLE:
            if (a->ph >= a->seg) { a->ph = 0; a->lag = (int)(rnd() % 127) < p[2] ? (1 + rnd() % p[1]) * a->seg : 0; while (a->lag > N - 4000) a->lag -= a->seg; }
            { const float e = a->lag > 0 ? edge(a->ph, a->seg, 40) : 1; x = rd(l, 0, now - a->lag) * e; y = rd(l, 1, now - a->lag) * e; if (a->lag == 0) { x = L[i]; y = R[i]; } }
            a->ph += 1; break;
        case L_STRETCH: {
            a->rd += k2; if (a->rd < now - N + 20000) a->rd = now - N + 20000;
            const float old = a->gp; a->gp += 1 / k1; if (a->gp >= 1) { a->gp -= 1; a->g[0] = a->rd - (rnd() & 1023) / 1023.f * k3; }
            if (old < .5f && a->gp >= .5f) a->g[1] = a->rd - (rnd() & 1023) / 1023.f * k3;
            const float q = a->gp + (a->gp < .5f ? .5f : -.5f), h = 1 - fabsf(2 * a->gp - 1), e = h * h * (3 - 2 * h);      /* two grains, always adding up to one */
            const double g0 = a->g[0] + a->gp * k1, g1 = a->g[1] + q * k1;
            x = rd(l, 0, g0) * e + rd(l, 0, g1) * (1 - e); y = rd(l, 1, g0) * e + rd(l, 1, g1) * (1 - e); break; }
        case L_GATE: { const float q = fmodf(a->t + i, k1) / k1; a->amp += ((q < k2 ? 1.f : 0.f) - a->amp) * k3; x *= a->amp; y *= a->amp; break; }
        case L_CRUSH: if ((a->cnt += k1) >= 1) { a->cnt -= 1; a->hold[0] = roundf(softclip(x * k3) * k2) / k2; a->hold[1] = roundf(softclip(y * k3) * k2) / k2; } x = a->hold[0] / sqrtf(k3); y = a->hold[1] / sqrtf(k3); break;
        case L_FILTER: x = svf(&a->f[0], &c, x, p[0]); y = svf(&a->f[1], &c, y, p[0]); break;
        }
        a->env += ((a->on ? 1.f : 0.f) - a->env) * .015f;      /* a quick crossfade in and out, so blocks don't click */
        const float m = a->env * mix; L[i] += (x - L[i]) * m; R[i] += (y - R[i]) * m;
    }
    a->t += n; if (a->on && !a->held && a->t >= a->len) a->on = 0;
}

float glitch_run(float *L, float *R, int n)
{
    const int lv = EV.glive; int bits = 0; float wet = 0;
    if (lv != livewas) { for (int l = 0; l < NLANE; l++) { const int b = 1 << l; if (lv & b && !(livewas & b)) begin(l, 4, 1); if (!(lv & b) && livewas & b) La[l].on = La[l].held = 0; } livewas = lv; }
    for (int l = 0; l < NLANE; l++) { lane_run(l, L, R, n); if (La[l].on) bits |= 1 << l; wet = fmaxf(wet, La[l].env); }
    w += n; EV.glnow = bits; return wet;
}
