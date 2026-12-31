/* Living Grid - studio.h : three moods from the days when electronic music was patched, spliced and dubbed by hand. Part of still.c, which includes it. GPL-3.0-or-later.
 *
 * MODULAR (15): in the style of Wendy Carlos. Baroque counterpoint for a wall of analogue synths: two voices hand one figure back and forth over a walking bass, and warm
 *   horns take over when they rest.
 * RADIOPHONIC (16): in the style of the BBC Radiophonic Workshop. Loops of tape, each with a few test tones, twangs and rings on it and each of its own length, under a
 *   wavering oscillator that slides from note to note, and lampshades that swell instead of ringing.
 * DAWN CASSETTE (17): in the style of the home-made new age tapes that Sounds of the Dawn collects. A hum that never stops, a string machine that hardly moves, zither strings
 *   brushed from low to high, a stream and a few birds, all on a slightly worn cassette. No pipes, bells or tune: that is NEW AGE.
 * All of it is composed here by dice and rules. */

static void slide_(Key *k, int from) { if (from && k->hz[0] > 0) k->slide = clampf((from - k->note) / 12.f, -1.2f, 1.2f); }      /* the voice starts on its last note and slides to the new one */

/* ------------------------------------------------------------------ MODULAR */
static int fig[8];                                              /* eight half-beats, as steps of the scale above the root of the chord. 99: silence */
static void figure(void)
{
    static const int STEP[4] = { 0, 2, 4, 7 }; int s[5], at = pick(3); for (int i = 0; i < 5; i++) { s[i] = STEP[at]; at += chance(50) ? 1 : -1; if (at < 0) at = 1; if (at > 3) at = 2; }
    for (int i = 0; i < 4; i++) { fig[i * 2] = s[i]; const int gap = s[i + 1] - s[i]; fig[i * 2 + 1] = abs(gap) == 2 ? s[i] + gap / 2 : chance(40) ? 99 : s[i + 1] + (gap > 0 ? -1 : 1); }      /* chord notes on the beats, the steps between them off the beats */
    if (chance(60)) fig[0] = 99; if (chance(35)) fig[7] = 99; if (chance(35)) fig[5] = 99;
}
static int deg_(int d) { int o = 0; while (d < 0) d += 7, o--; return maj(d) + 12 * o; }
static void modular(int busy)
{
    static const int PR[5][8] = { { 0, 3, 6, 2, 5, 1, 4, 0 }, { 0, 4, 5, 2, 3, 0, 3, 4 }, { 0, 5, 3, 1, 4, 2, 3, 4 }, { 5, 1, 4, 0, 3, 1, 4, 5 }, { 0, 2, 5, 3, 1, 4, 0, 0 } };
    const int root = key_(), len = pace_() / 2, sp = tick % 16; const float st = step_len() / SR; static int from[2], v[4]; if (tick == 0) { prog = pick(5); figure(); from[0] = from[1] = 0; rounds = 0; }
    if (tick % len == 0) { if (chd && chd % 8 == 0) { rounds++; if (chance(60)) prog = pick(5); if (chance(70)) figure(); } const int d = PR[prog][chd++ % 8]; v[0] = fold(root + deg_(d), 48); v[1] = fold(root + deg_(d + 2), 53); v[2] = fold(root + deg_(d + 4), 58); v[3] = fold(root + deg_(d), 62); name(v); }
    const int c = PR[prog][(chd + 7) % 8], cc[4] = { deg_(c), deg_(c + 2), deg_(c + 4), deg_(c) }, d = c > 3 ? c - 7 : c, rest = rounds % 4 == 3, bar = tick / 16; want_.steps = 3; want_.fb = .32f; sweep = .8f + .45f * swell_(384, 0);
    if (sp % 8 == 0 || (sp % 4 == 0 && !rest && chance(35 + busy / 2))) { const int w = sp == 4 ? 2 : sp == 12 ? 1 : sp == 8 && chance(50) ? 4 : 0, n = fold(root + deg_(c + w), 36); syn(CBASS, n, sp ? .62f : .8f, st * (rest ? 7 : 3), 0); if (sp == 0) heard(T_SYN1, n, 80); }      /* the bass walks through the chord */
    if (tick % len == 0) for (int i = 0; i < 3; i++) syn(CHORN, v[i], rest ? .85f : .42f, len * st * .9f, (i - 1) * .5f);
    if (sp % 2 == 0) for (int w = 0; w < 2; w++) {                                              /* the figure goes to one voice, and the other holds long notes against it */
        const int lead = (bar & 1) == w, base = root + (w ? 60 : 72) - (root > 5 ? 12 : 0); int n = 0; float g = 1.7f, ve = .55f;
        if (rest) { if (w == 0 && sp == 8 && chance(30 + busy / 2)) n = suit(base + deg_(d + 4), cc, root, 1), g = 7; }
        else if (lead) { const int f = fig[sp / 2]; if (f != 99 && chance(52 + busy / 2)) n = base + deg_(d + f), ve = sp % 4 ? .5f : .68f; if (fig[(sp / 2 + 1) % 8] == 99) g = 3.4f; }
        else if (sp == 0 || (sp == 8 && chance(busy))) n = base + deg_(d + (sp ? 4 : 2)), g = 6.5f, ve = .42f;
        if (n) { Key *k = syn(w ? CREED : CFLUTE, n, ve + (rnd() % 100) * .001f, st * g, w ? .38f : -.38f); if (g > 3 && !w) slide_(k, from[w]); from[w] = k->note; if (lead || rest || sp == 0) heard(T_SYN2, n, ve * 120); } }
    windto = rest ? .22f : .04f;
}
/* ------------------------------------------------------------------ RADIOPHONIC */
static struct { int len, at[4], note[4], snd[4], on; } reel[3];
static void reel_new(int i) { static const int LN[6] = { 14, 20, 28, 36, 22, 44 }; reel[i].len = LN[i * 2 + pick(2)]; for (int k = 0; k < 4; k++) { reel[i].at[k] = k < 2 + pick(3) ? pick(reel[i].len / 2) * 2 : -1; reel[i].note[k] = low5(pick(8)); reel[i].snd[k] = pick(3); } reel[i].at[0] = 0; }
static void radio(int busy)
{
    static const int C[4][4] = { { 0, 7, 10, 14 }, { 5, 9, 12, 19 }, { 0, 3, 10, 17 }, { 10, 14, 17, 21 } }, SW[6] = { 0, 1, 2, 3, 5, 7 }; const int root = key_(), sp = tick % 32, pace = pace_() * 2; const float st = step_len() / SR; static int v[4], from, next;
    if (tick == 0) { for (int i = 0; i < 3; i++) { reel_new(i); reel[i].on = i < 2; } from = 0; next = 12; prog = 0; } want_.steps = 4; want_.fb = .55f; want_.wow = .45f; want_.hiss = .7f; want_.dust = .12f; sweep = .8f + .5f * swell_(300, .2f);
    if (tick % pace == 0) { prog = chd++ % 2 ? 1 + pick(3) : 0; voicing(v, C[prog], root, 50); for (int i = 0; i < 4; i++) syn(RPAD, v[i], .8f, pace * st * .85f, i & 1 ? .6f : -.6f); const int n = fold(v[0], 33); syn(RBASS, n, .8f, st * 5, 0); heard(T_SYN1, n, 80);
        if (chd > 1) { const int i = pick(3); reel[i].on ^= 1; if (!(reel[0].on | reel[1].on | reel[2].on)) reel[(i + 1) % 3].on = 1; if (chance(45)) reel_new(i); } }      /* now and then somebody stops a tape, or threads another */
    for (int i = 0; i < 3; i++) if (reel[i].on) for (int k = 0; k < 4; k++) if (tick % reel[i].len == reel[i].at[k] && chance(60 + busy / 3)) { const float pan = (i - 1) * .55f; const int n = suit(fold(root, i ? 60 : 48) + reel[i].note[k], C[prog], root, 0);
        if (i == 0) { syn(RPLUCK, n - (n > 55 ? 12 : 0), .7f, .05f, pan); if (k == 0) heard(T_SYN1, n, 60); } else if (reel[i].snd[k] == 0) { metal(RING, n, .55f, pan); heard(T_SYN2, n, 60); } else { syn(RTONE, n + (reel[i].snd[k] == 2 && i == 2 ? 12 : 0), .55f, .07f, pan); heard(T_SYN2, n, 60); } }
    if (tick == next) { const int n = suit(fold(root, 64) + low5(SW[pick(6)]), C[prog], root, 1), l = 8 + 4 * pick(3); Key *k = syn(RSWOOP, n, .62f, st * (l - 1), .15f); slide_(k, from); from = chance(22) ? 0 : k->note; heard(T_SYN2, n, 90); next += from ? l : l + 24 + pick(24); }      /* the wavering oscillator: a few long notes joined together, then a rest */
    if (tick % 88 == 60) { const int n = suit(fold(root, 52) + low5(pick(5)), C[prog], root, 1); metal(SHADE, n, .8f, .5f * frnd()); heard(T_SYN2, n, 60); } if (sp == 0) windto = chance(30) ? .35f : .05f; if (tick % 96 == 0) heard(T_NOISE, 60, 40);
}
/* ------------------------------------------------------------------ DAWN CASSETTE */
static void brush(int from, int n, int root, const int *c, float vel, float gap, float pan) { for (int i = 0; i < n; i++) { const int s = suit(fold(root, 50) + five(from + i), c, root, 0); Key *k = metal(HARPS, s, vel * (.55f + .45f * i / n), clampf(pan + .7f * ((float)i / n - .5f), -1, 1)); k->age = -gap * i * (1 - .02f * i); if (i % 3 == 0) heard(T_SYN2, s, 60); } }      /* a thumb drawn slowly across the strings */
static void cassette(int busy)
{
    static const int C[5][4] = { { 0, 7, 14, 16 }, { 5, 12, 16, 19 }, { 0, 7, 11, 16 }, { 9, 12, 16, 19 }, { 2, 9, 12, 16 } }; const int root = key_(), pace = pace_() * 4; const float st = step_len() / SR; static int v[4], next, bird, at; if (tick == 0) { prog = 0; next = 10; bird = 0; }
    want_.steps = 6; want_.fb = .45f; want_.wow = .28f; want_.hiss = 1; sweep = .75f + .6f * swell_(560, 0);
    if (tick % (pace / 2) == 0) { if (tick % pace == 0) prog = chd++ % 2 ? 1 + pick(4) : 0; voicing(v, C[prog], root, 50); for (int i = 0; i < 4; i++) syn(WSTR, v[i], .9f, pace / 2 * st * .97f, i & 1 ? .75f : -.75f); const int n = fold(root, 33); syn(WHUM, n, .9f, pace / 2 * st, -.2f); syn(WHUM, n + 7, .5f, pace / 2 * st, .3f); syn(WHUM, n + 12, .4f, pace / 2 * st, 0); play(SING, v[2], .22f, pace / 2 * st * .7f, .3f); heard(T_SYN1, n, 80); }
    if (tick == next) { if (chance(45)) { brush(pick(4), 7 + pick(5), root, C[prog], .55f, .085f + .05f * (rnd() % 100) / 100, .1f * frnd()); next += 28 + pick(36 - busy / 5); } else { const int n = suit(fold(root, 62) + five(pick(7)), C[prog], root, chance(60)); metal(HARPS, n, .6f, .45f * frnd()); heard(T_SYN2, n, 85); next += 6 + pick(18 - busy / 10); } }
    if (!bird && chance(1 + busy / 60)) bird = 2 + pick(3), at = pick(9); if (bird && tick % 2 == 0) { bird--; Key *k = syn(WBIRD, 92 + at + pick(3), .5f + (rnd() % 100) * .005f, .05f, .8f * frnd()); k->slide = chance(60) ? .22f : -.2f; if (!bird) heard(T_NOISE, 60, 40); }
    if (chance(24)) { Key *k = syn(SBUB, 62 + pick(24), .05f + (rnd() % 100) * .0012f, .03f, .9f * frnd()); k->age = -st * (rnd() % 100) / 100; } windto = .30f + .14f * swell_(210, .3f);      /* the stream */
}
static void (*const more[9])(int) = { dub, gamelan, drive, lost, jungle, sea, modular, radio, cassette };
