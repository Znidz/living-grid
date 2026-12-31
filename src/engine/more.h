/* Living Grid - more.h : six more moods, and the two sound makers they share. Part of still.c, which includes it. GPL-3.0-or-later.
 *
 * DUB (9): minor chords cut short, which dissolve into an echo, over deep bass and vinyl crackle.
 * GAMELAN (10): bronze bars and gongs. A slow tune, two players sharing one fast line between them, and a gong round every cycle. Five notes, tuned
 *   near pelog, and every bar has a partner tuned a little higher, so they shimmer.
 * NIGHT DRIVE (11): slow analogue synths: a soft pulse, a bass in eighths, an arpeggio with echo and now and then a long lead.
 * LOST BROADCAST (12): a half-remembered tune from an old educational film. Everything goes through a worn tape that wobbles.
 * JUNGLE DAWN (13): the airy pads and rolling sub-bass of atmospheric jungle, without its drums.
 * DEEP SEA (14): very low drones, sonar, bubbles and something large a long way off. */

/* ------------------------------------------------------------------ SYN: up to four oscillators, a filter that opens and closes, and a pitch that slides into place */
typedef struct Patch_ { int wave; float det, cut, env, envt, res, at, dc, su, rl, lev, rev, echo, gl, gt, vib; } Patch;      /* wave: 0 saw 1 square 2 triangle 3 sine. env: octaves the filter opens, falling away over envt seconds. gl: octaves away from the note at the start, over gt seconds */
enum { DSTAB, DSUB, THUD, NPAD, NBASS, NPLUCK, NLEAD, LLEAD, LKEYS, LBASS, LBOX, JPAD, JSUB, JTWK, SDRONE, SPING, SBUB, SWHALE, CFLUTE, CREED, CBASS, CHORN, RTONE, RPLUCK, RSWOOP, RBASS, RPAD, WSTR, WHUM, WBIRD };
static const Patch patch[] = {
    [DSTAB]  = { 0, 0,      420, 2.3f, .16f, .9f,  .004f, .16f, .10f, .20f, .165f, .5f,  .95f },
    [DSUB]   = { 2, 0,      420, .5f,  .2f,  1.4f, .015f, 2.5f, .6f,  .12f, .20f,  .03f },
    [THUD]   = { 3, 0,      220, 1,    .05f, 1.4f, .003f, .13f, 0,    .08f, .26f,  .06f, 0,    1.5f, .03f },
    [NPAD]   = { 0, .006f,  520, .7f,  2.5f, 1.2f, 1.3f,  4,    .8f,  1.6f, .044f, .9f },
    [NBASS]  = { 0, .004f,  260, 1.5f, .12f, 1.1f, .006f, .22f, .35f, .07f, .135f, .06f },
    [NPLUCK] = { 0, .003f,  700, 2.0f, .13f, .9f,  .003f, .22f, .05f, .18f, .098f, .5f,  .6f },
    [NLEAD]  = { 1, .005f,  1100, .6f, .8f,  1.2f, .12f,  3,    .8f,  .6f,  .062f, .9f,  .5f, -.17f, .09f, .10f },
    [LLEAD]  = { 2, .003f,  1500, .5f, .3f,  1.4f, .03f,  .9f,  .5f,  .2f,  .150f, .5f,  0,   -.05f, .05f, .16f },
    [LKEYS]  = { 1, .004f,  600, 1.4f, .25f, 1.3f, .005f, .5f,  .1f,  .25f, .062f, .5f },
    [LBASS]  = { 2, 0,      420, .6f,  .2f,  1.4f, .012f, .7f,  .3f,  .12f, .20f,  .1f },
    [LBOX]   = { 3, 0,      5000, 0,   1,    1.4f, .002f, .6f,  0,    .5f,  .085f, .8f },
    [JPAD]   = { 0, .008f,  900, 1.1f, 4,    1.3f, 1.6f,  6,    .8f,  2.2f, .043f, 1.1f },
    [JSUB]   = { 2, 0,      400, .4f,  .3f,  1.4f, .03f,  3,    .7f,  .2f,  .20f,  .03f, 0,   -.12f, .06f },
    [JTWK]   = { 3, .003f,  6000, 0,   1,    1.4f, .003f, .5f,  0,    .6f,  .092f, .9f,  .8f },
    [SDRONE] = { 0, .003f,  150, .5f,  6,    1.1f, 3,     9,    .9f,  4,    .125f,  .35f },
    [SPING]  = { 3, 0,      5000, 0,   1,    1.4f, .004f, .7f,  0,    .8f,  .125f, 1.1f, .9f, .015f, .3f },
    [SBUB]   = { 3, 0,      6000, 0,   1,    1.4f, .006f, .035f, 0,   .05f, .085f, .8f,  .25f, -1.0f, .05f },
    [SWHALE] = { 2, .004f,  700, .4f,  1,    1.2f, .7f,   4,    .7f,  1.4f, .115f, 1.2f, .7f, -.55f, .9f, .22f },
    [CFLUTE] = { 1, .0025f, 750, 1.0f, .30f, 1.0f, .045f, .9f,  .6f,  .32f, .096f, .55f, .12f, -.02f, .03f, .07f },
    [CREED]  = { 0, .003f,  520, 1.7f, .20f, .75f, .012f, .55f, .28f, .26f, .106f, .5f,  .12f },
    [CBASS]  = { 0, .003f,  210, 1.3f, .20f, .8f,  .014f, .7f,  .40f, .22f, .150f, .12f },
    [CHORN]  = { 0, .005f,  330, 1.2f, 1.6f, 1.1f, .55f,  3,    .7f,  .9f,  .040f, .8f },
    [RTONE]  = { 3, .002f,  5000, 0,   1,    1.4f, .005f, .28f, 0,    .20f, .110f, .5f,  .6f, .04f, .03f },
    [RPLUCK] = { 0, 0,      480, 2.2f, .06f, .8f,  .002f, .16f, 0,    .10f, .130f, .3f,  .4f },
    [RSWOOP] = { 2, .003f,  1300, 0,   1,    1.3f, .16f,  4,    .85f, .6f,  .088f, .9f,  .6f, 0,    .09f, .17f },
    [RBASS]  = { 2, .003f,  360, .8f,  .10f, 1.2f, .010f, .5f,  .2f,  .18f, .235f, .08f, .1f, -.08f, .05f },
    [RPAD]   = { 1, .007f,  380, .7f,  5,    1.1f, 2.6f,  8,    .8f,  2.6f, .036f, 1.0f },
    [WSTR]   = { 0, .006f,  620, .9f,  6,    1.2f, 3.2f,  9,    .85f, 3.8f, .040f, 1.0f },
    [WHUM]   = { 2, 0,       300, .3f,  5,    1.3f, 2.5f,  9,    .9f,  3.5f, .105f, .25f },
    [WBIRD]  = { 3, 0,      9000, 0,   1,    1.4f, .012f, .06f, 0,    .04f, .020f, 1.4f, .3f, .22f, .03f } };
static float to_echo[CH], sweep = 1;
static Key *syn(int p, int note, float vel, float gate, float pan) { const int fx = p == THUD || p == SBUB || p == WBIRD; row_ = p == SBUB || p == WBIRD ? T_NOISE : p == DSUB || p == THUD || p == NBASS || p == LBASS || p == JSUB || p == SDRONE || p == CBASS || p == RBASS || p == WHUM ? T_SYN1 : T_SYN2; if (p == NPAD || p == JPAD || p == DSTAB || p == LKEYS || p == CHORN || p == RPAD || p == WSTR) amb_loop[1].dot[tick % 64] = 1; note = fx ? note : tune(note); play(SYN, note, vel, gate, pan); Key *k = last_; k->p = &patch[p]; k->slide = k->p->gl; k->note = note; k->hz[0] = k->d = 440 * exp2f((note - 69) / 12.f) / SR; k->nh = 1; if (k->p->det) k->hz[k->nh++] = k->d * (1 + k->p->det); k->at[1] = rnd() % 1000 / 1000.f; return k; }
static void also(Key *k, int by) { if (k->nh < 4) k->hz[k->nh] = k->hz[0] * exp2f((tune(k->note + by) - k->note) / 12.f), k->nh++; }      /* one more note in the same key, so that a chord shares one filter */
static void syn_render(Key *k, float *L, float *R, float *rev, int n, float open)
{
    const Patch *p = k->p; const float a = k->age, sec = (float)n / SR; k->age += sec; if (a < 0) return;
    const int up = a < p->at * 3; const float want = a < k->gate ? up ? 1.05f : p->su + (1 - p->su) * expf(-(a - p->at * 3) / p->dc) : 0, sm = a < k->gate ? up ? p->at : fminf(p->at, .05f) : p->rl, c = 1 - expf(-1 / ((sm < .002f ? .002f : sm) * SR)), g = p->lev * k->vel;
    const float bend = exp2f((k->slide ? k->slide * expf(-a / p->gt) : 0) + (p->vib ? p->vib / 12 * sn(a * 4.9f) * clampf((a - .25f) / .8f, 0, 1) : 0)); const SvfC f = svf_coef(p->cut * exp2f(p->env * expf(-a / p->envt)) * open * open * sweep, p->res); float d[4]; for (int i = 0; i < k->nh; i++) d[i] = k->hz[i] * bend;
    for (int i = 0; i < n; i++) { float x = 0; for (int j = 0; j < k->nh; j++) { x += osc(p->wave, k->at[j], d[j], .5f); if ((k->at[j] += d[j]) >= 1) k->at[j] -= 1; }
        x = svf(&k->f, &f, x, 0); k->e += (want - k->e) * c; const float y = x * k->e * g; L[i] += y * k->l; R[i] += y * k->r; rev[i] += y * p->rev; to_echo[i] += y * p->echo; }
    if (a > .1f && a > p->at * 3 && k->e < .0004f) k->on = 0;
}
/* ------------------------------------------------------------------ METAL: struck bronze, as four tones that are not in tune with each other, and the partner that beats with the first */
enum { BAR, POT, GONG, HARPS, RING, SHADE };      /* HARPS: a zither's string, in tune with itself. RING: two test tones multiplied. SHADE: a struck metal lampshade with its strike cut off the tape, so that it swells */
static Key *metal(int kind, float note, float vel, float pan) { if (still_song && PJ.g[G_SCALE]) note = tune(floorf(note + .3f)); row_ = kind == GONG ? T_SYN1 : T_SYN2; play(METAL, 60, vel, 0, pan); Key *k = last_; const float hz = 440 * exp2f((note - 69) / 12); k->tab = kind; k->dec = kind == GONG ? 1 : exp2f((64 - note) / 24.f); static const float r[6][4] = { { 1, 2.74f, 5.38f, 8.9f }, { 1, 1.51f, 2.63f, 4.2f }, { 1, 1.49f, 2.01f, 2.67f }, { 1, 2.002f, 3.006f, 4.015f }, { 1, 1.414f, 2.41f, 3.83f }, { 1, 2.09f, 3.36f, 4.71f } }; for (int i = 0; i < 4; i++) k->hz[i] = hz * r[kind][i] / SR; k->d2 = (hz + (kind == GONG ? 1.3f : kind == HARPS ? .9f : kind == RING ? 3 : kind == SHADE ? 1.7f : 5.5f)) / SR; return k; }
static void metal_render(Key *k, float *L, float *R, float *rev, int n, float open)
{
    static const float am[6][4] = { { 1, .34f, .16f, .05f }, { 1, .42f, .22f, .08f }, { 1, .45f, .5f, .22f }, { 1, .75f, .55f, .35f }, { .8f, .5f, .25f, .12f }, { 1, .30f, .16f, .06f } }, de[6][4] = { { 2.2f, .7f, .16f, .05f }, { 1.0f, .5f, .2f, .06f }, { 5.5f, 3.2f, 1.8f, .8f }, { 2.0f, 1.2f, .7f, .35f }, { 1.5f, 1.1f, .6f, .3f }, { 3.6f, 2.4f, 1.5f, .9f } }, lev[6] = { .185f, .14f, .19f, .135f, .075f, .12f }, send[6] = { .75f, .7f, .55f, .9f, 1.0f, 1.1f }, att[6] = { .0015f, .0015f, .012f, .0012f, .004f, .45f };
    if (k->age < 0) { k->age += (float)n / SR; return; } const float a = k->age, g = k->vel * lev[k->tab], c = 1 - expf(-1 / (att[k->tab] * SR)); float v[4]; for (int i = 0; i < 4; i++) v[i] = k->hz[i] > .4f ? 0 : am[k->tab][i] * expf(-a / (de[k->tab][i] * k->dec)) * (i ? clampf(open * (.5f + .6f * k->vel), 0, 1.4f) : .6f);
    int m = 4; while (m > 1 && v[m - 1] < .002f) m--;      /* the high tones die first, and then cost nothing */
    for (int i = 0; i < n; i++) { float x = v[0] * (sn(k->at[0]) + .8f * sn(k->ph2)); for (int j = 1; j < m; j++) { x += v[j] * sn(k->at[j]); if ((k->at[j] += k->hz[j]) >= 1) k->at[j] -= 1; } if ((k->at[0] += k->hz[0]) >= 1) k->at[0] -= 1; if ((k->ph2 += k->d2) >= 1) k->ph2 -= 1;
        k->e += (1 - k->e) * c; const float y = x * k->e * g; L[i] += y * k->l; R[i] += y * k->r; rev[i] += y * send[k->tab]; }
    k->age += (float)n / SR; if (k->age > 1 && v[0] * k->vel < .0012f) k->on = 0;
}

/* ------------------------------------------------------------------ what the whole mood goes through: echo, worn tape, dust */
static struct { float steps, fb, wow, dust, hiss; } want_; static float echo_b[2][65536], tape_b[3][2048], e_len, e_lp[2], e_hp[2], wow_, dust_, hiss_, drop_ = 1, click_, t_lp[3], t_hp[2], h_lp[2]; static int e_at, t_at, e_on; static double wt;
static void bus(float *L, float *R, float *rev, int n, int here)
{
    float in = 0; for (int i = 0; i < n; i++) in += fabsf(to_echo[i]); if (in > 1e-5f) e_on = SR * 12;
    if (e_on > 0) { e_on -= n; const float len = clampf(want_.steps * step_len(), 2000, 65000); if (!e_len) e_len = len;
        for (int i = 0; i < n; i++, e_at = (e_at + 1) & 65535) { e_len += (len - e_len) * .00006f; const float p = e_at - e_len + 65536; const int q = p; float y[2]; for (int s = 0; s < 2; s++) { const float r = echo_b[s][q & 65535] + (echo_b[s][(q + 1) & 65535] - echo_b[s][q & 65535]) * (p - q); e_lp[s] += (r - e_lp[s]) * .26f; e_hp[s] += (e_lp[s] - e_hp[s]) * .022f; y[s] = e_lp[s] - e_hp[s]; }
            echo_b[0][e_at] = softclip(to_echo[i] + y[1] * want_.fb); echo_b[1][e_at] = softclip(y[0] * want_.fb); L[i] += y[0] * .8f; R[i] += y[1] * .8f; rev[i] += (y[0] + y[1]) * .22f; } }
    memset(to_echo, 0, sizeof to_echo); const float c = 1 - expf(-n / (.8f * SR)); wow_ += ((here ? want_.wow : 0) - wow_) * c; dust_ += ((here ? want_.dust : 0) - dust_) * c; hiss_ += ((here ? want_.hiss : 0) - hiss_) * c;
    if (wow_ > .002f) { wt += (double)n / SR; if (wt > 4000) wt -= 4000; const float t = wt, d0 = 700 + 270 * sn(t * .53f) + 110 * sn(t * .19f + .3f) + 4 * sn(t * 6.1f), nx = t + (float)n / SR, d1 = 700 + 270 * sn(nx * .53f) + 110 * sn(nx * .19f + .3f) + 4 * sn(nx * 6.1f); static float dt = 1; if (rnd() % (SR * 5 / n) == 0) dt = .35f; else if (rnd() % (SR / 4 / n) == 0) dt = 1; drop_ += (dt - drop_) * (1 - expf(-n / (.05f * SR)));
        float *b[3] = { L, R, rev }; for (int s = 0; s < 3; s++) for (int i = 0; i < n; i++) { const int w = (t_at + i) & 2047; tape_b[s][w] = b[s][i]; const float p = w - (d0 + (d1 - d0) * i / n) + 2048; const int q = p; const float r = tape_b[s][q & 2047] + (tape_b[s][(q + 1) & 2047] - tape_b[s][q & 2047]) * (p - q); t_lp[s] += (r - t_lp[s]) * .42f; b[s][i] += (t_lp[s] * 1.15f * drop_ - b[s][i]) * wow_; }
        t_at = (t_at + n) & 2047; }
    if (dust_ > .002f || hiss_ > .002f) for (int i = 0; i < n; i++) { if (rnd() % (SR / 9) == 0) click_ = frnd() * frnd() * 1.2f; click_ *= .80f; h_lp[0] += (frnd() - h_lp[0]) * .3f; h_lp[1] += (frnd() - h_lp[1]) * .3f; const float k = click_ * dust_ * .09f, h = .0045f * (hiss_ + .5f * dust_); L[i] += k + h_lp[0] * h; R[i] += k * .7f + h_lp[1] * h; rev[i] += k * .3f; }
}

/* ------------------------------------------------------------------ the notes */
static const int MIN5[5] = { 0, 3, 5, 7, 10 }, PEL[5] = { 0, 1, 3, 7, 8 }; static const float PELT[5] = { 0, 1.2f, 2.75f, 6.9f, 7.95f };
static int low5(int d) { int o = 0; while (d < 0) d += 5, o--; while (d > 4) d -= 5, o++; return MIN5[d] + 12 * o; }
static int pace_(void) { static const int P[4] = { 16, 32, 64, 128 }; return P[PJ.g[G_APACE]]; }
static void voicing(int *v, const int *c, int root, int lo) { v[0] = fold(root + c[0], lo); v[1] = fold(root + c[1], lo + 5); v[2] = fold(root + c[2], lo + 9); v[3] = fold(root + c[3], lo + 14); name(v); }
static const int MIN4[4][4][4] = { { { 0, 3, 7, 10 }, { 8, 12, 15, 19 }, { 3, 7, 10, 14 }, { 10, 14, 17, 21 } }, { { 0, 7, 10, 15 }, { 5, 8, 12, 15 }, { 8, 12, 15, 19 }, { 10, 14, 17, 21 } }, { { 0, 3, 7, 14 }, { 10, 14, 17, 21 }, { 8, 12, 15, 19 }, { 5, 8, 12, 19 } }, { { 0, 3, 7, 10 }, { 3, 7, 10, 14 }, { 5, 8, 12, 15 }, { 8, 12, 15, 19 } } };
static int st_i[8], line[8]; static float swell_(int len, float at) { return .5f - .5f * cosf(2 * PI_F * ((float)(tick % len) / len + at)); }

static void dub(int busy)
{
    static const char *const S[5] = { "..x..x..........", "..x.......x.....", "...x..x.......x.", "......x.........", "..x..x....x....." }, *const B[4] = { "x.......x.x.....", "x.....x.........", "x..x......x.....", "x.........x..x.." }; const int root = key_(), sp = tick % 16, pace = pace_() * 2; const float st = step_len() / SR;
    if (tick % 64 == 0) { st_i[0] = pick(5); st_i[1] = pick(4); if (tick % 256 == 0) prog = pick(4); } static int v[4]; if (tick % pace == 0) { voicing(v, MIN4[prog][chd++ % 2], root, 50); st_i[2] = pick(3); } want_.steps = 3; want_.fb = .70f; want_.dust = 1; sweep = .55f + 1.3f * swell_(224, 0);
    if (S[st_i[0]][sp] == 'x' && chance(45 + busy)) { Key *k = syn(DSTAB, v[0] + (st_i[2] == 2 ? 12 : 0), .7f + .3f * swell_(96, 0), st * 1.3f, .15f * frnd()); for (int i = 1; i < 4; i++) also(k, v[i] - v[0]); for (int i = 1; i < 4; i += 2) heard(T_SYN2, v[i] + 12, 80); }
    if (B[st_i[1]][sp] == 'x') { const int n = fold(v[0], 33) + (sp > 8 && chance(35) ? (chance(50) ? 7 : 10) : 0); syn(DSUB, n, .9f, st * (sp ? 2 : 4), 0); if (sp == 0) heard(T_SYN1, n, 80); }
    if (sp % 4 == 0 && swell_(512, 0) > .35f) syn(THUD, 31, .75f, .1f, 0); if (tick % 128 == 90 && chance(busy)) { static const int M[4] = { 4, 3, 1, 2 }; for (int i = 0; i < 3; i++) { Key *k = syn(NLEAD, fold(root, 60) + low5(M[i] + 1), .42f, st * 2.4f, .3f); k->age = -i * st * 3; heard(T_SYN2, fold(root, 60) + low5(M[i] + 1), 60); } }      /* someone plays three notes in another room */
    windto = .12f;
}
static void gam(int kind, int deg, int lo, float vel, float pan, int t) { int o = 0, d = deg; while (d < 0) d += 5, o--; while (d > 4) d -= 5, o++; const int r = fold(key_(), lo); metal(kind, r + PELT[d] + 12 * o, vel, pan); if (t) heard(t, r + PEL[d] + 12 * o, vel * 110); else amb_loop[1].dot[tick % 64] = 1; }
static void gamelan(int busy)
{
    static const int K[4][8] = { { 0, 1, 2, 1, 0, 1, 2, 0 }, { 2, 1, 0, 2, 1, 0, 1, 2 }, { 0, 2, 1, 0, 2, 1, 0, 1 }, { 1, 0, 1, 2, 1, 2, 0, 1 } }; const int sp = tick % 64, cyc = tick / 64;
    if (tick == 0) { int d = 0; for (int i = 0; i < 8; i++) { line[i] = d; d += (chance(50) ? 1 : -1) * (chance(25) ? 2 : 1); d = d < -1 ? 1 : d > 5 ? 3 : d; } line[0] = 0; st_i[0] = pick(4); } else if (sp == 0) { line[1 + pick(7)] = pick(6); if (cyc % 4 == 0) st_i[0] = pick(4); }
    const int d = line[sp / 8]; if (sp == 0) { const int r = fold(key_(), 48), v[4] = { r, r + 3, r + 7, r + 13 }; name(v); }
    if (sp == 0) gam(GONG, 0, 31, .95f, 0, T_SYN1); if (sp == 32) gam(GONG, 3, 31, .5f, .2f, T_SYN1); if (sp == 48 && chance(70)) gam(GONG, 0, 43, .35f, -.3f, 0);
    if (sp % 16 == 0) gam(BAR, d, 43, .75f, -.2f, 0); if (sp % 8 == 0) gam(BAR, d, 55, .70f, .2f, T_SYN2); if (sp % 8 == 4 && chance(30 + busy / 2)) gam(POT, d + (chance(50) ? 1 : 0), 55, .45f, -.4f, 0);
    const float sw = .25f + .75f * swell_(256, .1f); const int k = K[st_i[0]][tick % 8]; if (chance(35 + busy)) { const int n = d + k; if (k != 2) gam(BAR, n, 67, (tick & 1 ? .22f : .28f) * sw + .06f, -.65f, tick % 4 == 2 ? T_SYN2 : 0); if (k != 0 && chance(80)) gam(BAR, n, 67, .22f * sw + .05f, .65f, 0); }      /* the fast line: one player has the lower two notes, the other the upper two */
    windto = .08f;
}
static void drive(int busy)
{
    static const int UP[4][8] = { { 0, 1, 2, 3, 2, 1, 2, 3 }, { 0, 2, 1, 3, 0, 2, 1, 3 }, { 3, 2, 1, 0, 1, 2, 3, 2 }, { 0, 1, 2, 0, 1, 2, 3, 1 } }; const int root = key_(), sp = tick % 32, pace = pace_(); const float st = step_len() / SR; static int v[4];
    if (tick % (pace * 8) == 0) { prog = pick(4); st_i[0] = pick(4); } if (tick % pace == 0) { voicing(v, MIN4[prog][chd++ % 4], root, 50); if (tick % (pace * 4) == 0) rounds++; for (int i = 0; i < 4; i++) syn(NPAD, v[i], .9f, pace * st * .9f, i & 1 ? .7f : -.7f); heard(T_SYN1, fold(v[0], 33), 80); }
    want_.steps = 3; want_.fb = .45f; sweep = .7f + .9f * swell_(256, 0); const int low = fold(root + MIN4[prog][(chd + 3) % 4][0], 33);
    if (tick % 2 == 0) syn(NBASS, low + (sp == 30 && chance(50) ? 12 : 0), tick % 4 ? .85f : .55f, st * 1.4f, 0); if (tick % 4 == 0) syn(THUD, 33, .6f, .1f, 0);
    if (chance(tick & 1 ? busy : 55 + busy)) { const int i = UP[st_i[0]][tick % 8], n = v[i] + 12; syn(NPLUCK, n, .35f + .5f * swell_(192, .25f), st * .9f, .4f * sn(tick / 24.f)); if (tick % 4 == 0) heard(T_SYN2, n, 60); }
    if (rounds % 3 == 2 && (sp == 0 || sp == 12 || sp == 20) && chance(60 + busy)) { const int n = suit(fold(root, 62) + low5(2 + pick(5)), MIN4[prog][(chd + 3) % 4], root, 1); syn(NLEAD, n, .75f, st * (sp == 0 ? 10 : sp == 12 ? 7 : 11), -.1f); heard(T_SYN2, n, 95); } windto = .1f;
}
static void lost(int busy)
{
    static const int C[4][4][4] = { { { 0, 4, 7, 11 }, { 9, 12, 16, 19 }, { 2, 5, 9, 12 }, { 7, 11, 14, 17 } }, { { 0, 4, 7, 14 }, { 2, 6, 9, 12 }, { 5, 9, 12, 16 }, { 0, 4, 7, 11 } }, { { 5, 9, 12, 16 }, { 5, 8, 12, 14 }, { 0, 4, 7, 11 }, { 7, 11, 14, 17 } }, { { 0, 4, 7, 11 }, { 4, 7, 11, 14 }, { 5, 9, 12, 16 }, { 5, 8, 12, 14 } } };
    const int root = key_(), sp = tick % 32, pace = pace_(), base = fold(root, 60); const float st = step_len() / SR; static int v[4]; want_.wow = 1; want_.hiss = 1; want_.dust = .35f; if (tick == 0) { prog = pick(4); phrase(); }
    if (tick % pace == 0) { if (chd && chd % 8 == 0) prog = pick(4); voicing(v, C[prog][chd++ % 4], root, 50); for (int i = 1; i < 4; i++) play(PAD, v[i], .55f, pace * st * .9f, i & 1 ? .4f : -.4f); }
    const int *c = C[prog][(chd + 3) % 4]; if (sp == 0 && tick) { rounds++; breath = rounds % 4 == 3; if (rounds % 8 == 0) phrase(); }
    if (sp % 16 == 0 || (sp % 16 == 10 && chance(busy))) { const int n = fold(root + c[0], 38) + (sp % 16 ? 7 : 0); syn(LBASS, n, .85f, st * 3, 0); if (sp == 0) heard(T_SYN1, n, 80); } if (tick % 4 == 2 || (tick % 4 == 0 && chance(busy))) { const int i = tick / 2 % 4; syn(LKEYS, v[i], .5f, st * 1.5f, .3f); }
    if (phr[sp] >= 0 && !breath && chance(48 + busy / 2)) { int len = 1; while (len < 7 && sp + len < 32 && phr[sp + len] < 0) len++; const int n = suit(base + five(phr[sp]), c, root, sp % 8 == 0); syn(LLEAD, n, .8f, st * (len - .3f), -.1f); heard(T_SYN2, n, 90); }      /* it forgets a note here and there */
    if (breath && sp % 3 == 0 && sp < 19) { const int n = suit(base + 12 + five(6 - sp / 3), c, root, 0); syn(LBOX, n, .7f, .05f, .35f); heard(T_SYN2, n, 60); } windto = 0;
}
static void jungle(int busy)
{
    static const int C[4][4][5] = { { { 0, 3, 7, 10, 14 }, { 8, 12, 15, 19, 22 }, { 5, 8, 12, 15, 19 }, { 10, 14, 17, 21, 24 } }, { { 0, 7, 10, 14, 15 }, { 3, 7, 10, 14, 17 }, { 8, 12, 15, 19, 22 }, { 5, 8, 12, 15, 19 } }, { { 5, 8, 12, 15, 19 }, { 0, 3, 7, 10, 14 }, { 8, 12, 15, 19, 22 }, { 3, 7, 10, 14, 17 } }, { { 0, 3, 7, 10, 17 }, { 8, 12, 15, 19, 22 }, { 0, 3, 7, 10, 14 }, { 5, 8, 12, 15, 19 } } };
    const int root = key_(), sp = tick % 32, pace = pace_() * 2; const float st = step_len() / SR; static int v[4]; if (tick == 0) prog = pick(4); want_.steps = 3; want_.fb = .55f; sweep = .6f + 1.2f * swell_(320, .1f);
    if (tick % pace == 0) { if (chd && chd % 8 == 0) prog = pick(4); voicing(v, C[prog][chd++ % 4] + 1, root, 55); for (int i = 0; i < 4; i++) syn(JPAD, v[i], .95f, pace * st * .93f, i & 1 ? .8f : -.8f); play(SING, v[2], .30f, pace * st * .8f, -.3f); play(SING, v[3], .30f, pace * st * .8f, .3f); }
    const int *c = C[prog][(chd + 3) % 4], low = fold(root + c[0], 31); if (sp == 0 || sp == 11 || (sp == 22 && chance(60)) || (sp == 28 && chance(busy))) { const int n = low + (sp == 22 ? 7 : sp == 28 ? 10 : 0); syn(JSUB, n, .9f, st * (sp == 28 ? 2.5f : 7), 0); if (sp == 0) heard(T_SYN1, n, 80); }
    if (sp == 0) { st_i[0] = chance(busy + 25) ? 2 + pick(8) * 2 : -1; st_i[1] = 9 + pick(4); st_i[2] = chance(50) ? 3 : 2; } if (st_i[0] >= 0 && sp >= st_i[0] && sp < st_i[0] + 4 * st_i[2] && (sp - st_i[0]) % st_i[2] == 0) { const int n = suit(fold(root, 57) + low5(st_i[1] - (sp - st_i[0]) / st_i[2]), c, root, 0); syn(JTWK, n, .75f, .06f, .5f * frnd()); heard(T_SYN2, n, 85); }      /* four drops, falling */
    if (tick % 48 == 0) { windto = .45f + rnd() % 100 / 180.f; heard(T_NOISE, 60, 50); }
}
static void sea(int busy)
{
    static const int C[5][4] = { { 0, 7, 10, 15 }, { 5, 12, 15, 20 }, { 0, 7, 12, 14 }, { 8, 15, 19, 24 }, { 3, 10, 14, 19 } }; const int root = key_(), pace = pace_() * 2; const float st = step_len() / SR; static int v[4], bub, next; want_.steps = 3; want_.fb = .62f; sweep = .7f + .8f * swell_(400, 0);
    if (tick == 0) { next = 6; bub = 0; } if (tick % pace == 0) { voicing(v, C[chd++ % 2 ? pick(5) : 0], root, 48); const int n = fold(v[0], 28); syn(SDRONE, n, 1, pace * st, -.3f); syn(SDRONE, n + 7, .6f, pace * st, .4f); play(BASS, n + 12, .45f, 0, 0); for (int i = 0; i < 4; i++) play(PAD, v[i], .55f, pace * st * .8f, i & 1 ? .7f : -.7f); play(SING, v[1], .34f, pace * st * .7f, -.4f); play(SING, v[2], .3f, pace * st * .7f, .4f); heard(T_SYN1, n, 80); }
    if (tick == next) { next += 16 + pick(40 - busy / 4); const int n = fold(root, 74) + (chance(70) ? 0 : 7); syn(SPING, n, .9f, .05f, .5f * frnd()); heard(T_SYN2, n, 95); }
    if (tick % 72 == 40 && chance(55)) { const int n = suit(fold(root, 52) + low5(pick(5)), C[0], root, 1); syn(SWHALE, n, .8f, st * 7, .8f * frnd()); heard(T_SYN2, n, 70); }
    if (chance(3 + busy / 12)) bub = 3 + pick(5); if (bub > 0) { bub--; for (int i = 0; i < 1 + pick(3); i++) { Key *k = syn(SBUB, 64 + pick(22), .3f + (rnd() % 100) * .006f, .04f, .8f * frnd()); k->age = -st * (rnd() % 100) / 100; } if (chance(35)) heard(T_NOISE, 60, 40); } windto = .22f + .15f * swell_(160, 0);
}
