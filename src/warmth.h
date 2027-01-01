/* The bottom of the sound, laid under every mood after the engine has played: one slow, soft bass that holds the lowest note of the chord, and a gentle
 * lift of the lows that are there already. The bass has quiet overtones, so that a phone or a television too small for the deep note still gives its warmth.
 * One file for the app and the web page. GPL-3.0-or-later. */
#include <math.h>
#include <string.h>
static const float w_floor[32] = {                              /* how loud the slow bass is in each mood, Calm to Dawn Cassette: least where the mood has a bass line of its own */
    .145f, .09f, .125f, .11f, .08f, .105f, .10f, .065f, .12f, .05f, .125f, .10f, .105f, .10f, .11f, .095f, .11f, .105f };
static int w_note(void)                                         /* 0 to 11, C to B: the first name in the chord. Tapes has no chords, only loops that meet, so there it is the key */
{
    static const signed char pc[7] = { 9, 11, 0, 2, 4, 5, 7 }; const char *c = amb_chord; if (PJ.g[G_AMOOD] == 6 || c[0] < 'A' || c[0] > 'G') return PJ.g[G_ROOT] % 12; return (pc[c[0] - 'A'] + (c[1] == '#')) % 12;
}
static void warmth(float *b, int n)                             /* n frames, left and right in turn */
{
    static struct { float ph, hz, e; int pc; } v[2] = { { 0, 50, 0, -1 }, { 0, 50, 0, -1 } }; static int on, wait; static float lvl, lp[2][2], t; const float sr = 44100;
    const int pc = w_note(), play = PJ.g[G_AMB] && EV.playing, m = PJ.g[G_AMOOD] & 31; lvl += ((play ? w_floor[m] : 0) - lvl) * (1 - expf(-n / (1.5f * sr)));
    if (wait > 0) wait -= n; if (pc != v[on].pc && wait <= 0) { on ^= 1; v[on].pc = pc; v[on].hz = 440 * exp2f(((pc + 8) % 12 + 28 - 69) / 12.f); v[on].e = 0; v[on].ph = 0; wait = 1.2f * sr; }      /* E1 to D#2. The old note sinks while the new one rises */
    t += n / sr; if (t > 1000) t -= 1000; const float up = 1 - expf(-1 / (.55f * sr)), down = 1 - expf(-1 / (.8f * sr)), c = 1 - expf(-2 * 3.14159265f * 130 / sr), breath = .86f + .14f * sinf(t * 6.2831853f / 12.5f);
    for (int i = 0; i < n; i++) {
        float s = 0; for (int k = 0; k < 2; k++) { v[k].e += ((k == on) - v[k].e) * (k == on ? up : down); if (v[k].e < .0005f) continue; const float a = v[k].ph * 6.2831853f, x = sinf(a), y = cosf(a); s += v[k].e * (x + .36f * 2 * x * y + .13f * x * (3 - 4 * x * x)); if ((v[k].ph += v[k].hz / sr) >= 1) v[k].ph -= 1; }
        s *= lvl * breath; for (int j = 0; j < 2; j++) { float x = b[2 * i + j]; lp[j][0] += (x - lp[j][0]) * c; lp[j][1] += (lp[j][0] - lp[j][1]) * c; x = (x + .6f * lp[j][1] + s) * .92f; const float a = fabsf(x); if (a > .6f) x = copysignf(.6f + .22f * tanhf((a - .6f) / .22f), x); b[2 * i + j] = x; }      /* .6: the top is rounded off before the app's own ceiling */
    }
}
