/* GROOVE-36 - dsp.h : small sound building blocks shared by the engine files. GPL-3.0-or-later. */
#ifndef DSP_H
#define DSP_H
#include <math.h>
#include <stdint.h>
#define PI_F 3.14159265f
#define CH 16                    /* sound is made in chunks of up to 16 samples */
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"

static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float softclip(float x) { x = clampf(x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }
static uint32_t rng = 0x1234567;
static inline uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static inline float frnd(void) { return (int32_t)rnd() * (1.f / 2147483648.f); }
static inline float time_of(int v) { const float x = v / 127.f; return 0.001f + x * x * x * 6.f; }   /* 1 ms .. 6 s */
static inline float decay_coef(float sec) { return expf(-1.f / (sec * SR)); }

/* A state-variable filter (Zavalishin's "TPT" form): stable even when the cutoff moves fast. */
typedef struct { float a, b; } Svf;
typedef struct { float g, k, a1, a2, a3; } SvfC;
static SvfC svf_coef(float hz, float k)
{
    SvfC c; c.g = tanf(PI_F * clampf(hz, 16, SR * .45f) / SR); c.k = k;
    c.a1 = 1 / (1 + c.g * (c.g + k)); c.a2 = c.g * c.a1; c.a3 = c.g * c.a2; return c;
}
static inline float svf(Svf *s, const SvfC *c, float x, int type)     /* 0 low, 1 band, 2 high */
{
    const float v3 = x - s->b, v1 = c->a1 * s->a + c->a2 * v3, v2 = s->b + c->a2 * s->a + c->a3 * v3;
    s->a = 2 * v1 - s->a; s->b = 2 * v2 - s->b;
    return type == 0 ? v2 : type == 1 ? v1 * c->k : x - c->k * v1 - v2;
}

static inline float blep(float t, float dt)                    /* smooths the jumps of saw and square: no aliasing */
{
    if (dt <= 0) return 0;
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
}
static inline float osc(int w, float ph, float dt, float pw)
{
    switch (w) {
    case 0: return 1 - 2 * ph + blep(ph, dt);
    case 1: pw = .5f; /* fall through */
    case 4: { float q = ph + 1 - pw; if (q >= 1) q -= 1; return (ph < pw ? 1.f : -1.f) + blep(ph, dt) - blep(q, dt); }
    case 2: return 4 * fabsf(ph - .5f) - 1;
    default: { const float x = 2 * ph - 1; const float y = 4 * x * (1 - fabsf(x)); return -(.775f * y + .225f * y * fabsf(y)); }
    }
}

#endif
