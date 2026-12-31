/* How each mood looks and moves. One table for both the program and the browser preview. GPL-3.0-or-later.
 * The pictures slide from one row to the next when the mood changes. */
enum { K_HUE, K_BPM, K_SLOW,                                    /* where on the colour wheel, tempo, seconds between generations of squares */
       K_CLEAN, K_SOFT, K_OWN, K_C0, K_C1 = K_C0 + 3, K_C2 = K_C1 + 3,      /* Pacific's blue and white, Tapes' muted colours, or three colours of its own: dark, middle, light */
       K_BIT = K_C2 + 3, K_CRYS, K_NEON, K_JELLY,               /* the shape of a square in TILES: pixel block, cut crystal, neon tube, jellyfish */
       K_SKY, K_S0, K_S1 = K_S0 + 3, K_S2 = K_S1 + 3, K_SUN = K_S2 + 3,      /* a sky behind the squares: bottom, middle, top, and the sun */
       K_WOB, K_SMEAR, K_RIP, K_N };                            /* a worn tape's wobble; longer trails; rings that run outwards from each low note */
#define MOODS 18
static const char *const mood_name[MOODS] = { "CALM", "DARK", "SPACE", "RAIN", "MACHINE", "PACIFIC", "TAPES", "8-BIT", "NEW AGE", "DUB", "GAMELAN", "NIGHT DRIVE", "LOST BROADCAST", "JUNGLE DAWN", "DEEP SEA", "MODULAR", "RADIOPHONIC", "DAWN CASSETTE" };
#define OWN(a, b, c, d, e, f, g, h, i) [K_OWN] = 1, [K_C0] = a, b, c, d, e, f, g, h, i
#define SKY(a, b, c, d, e, f, g, h, i, sun) [K_SKY] = 1, [K_S0] = a, b, c, d, e, f, g, h, i, sun
static const float mood_look[MOODS][K_N] = {
    { .08f, 84, 1.5f }, { .95f, 84, 1.5f }, { .22f, 84, 1.5f }, { .15f, 84, 1.5f }, { .58f, 84, 1.5f },
    { .30f, 72, 2.2f, [K_CLEAN] = 1 }, { .12f, 60, 3, [K_SOFT] = 1 }, { .50f, 76, 1.6f, [K_BIT] = 1 },
    { .20f, 66, 2.4f, OWN(.46f, .17f, .58f, .98f, .42f, .50f, 1, .93f, .76f), [K_CRYS] = 1, SKY(1, .74f, .44f, .84f, .42f, .54f, .27f, .19f, .47f, 1) },
    { .10f, 96, 2.2f, OWN(.03f, .20f, .11f, .20f, .46f, .16f, 1, .62f, .12f), [K_SMEAR] = 1 },
    { .10f, 72, 2.0f, OWN(.42f, .10f, .03f, .92f, .50f, .08f, 1, .86f, .46f), [K_RIP] = 1 },
    { .10f, 84, 1.6f, OWN(.06f, .20f, 1, .62f, .10f, .95f, 1, .12f, .55f), [K_NEON] = 1 },
    { .10f, 72, 2.4f, OWN(.26f, .46f, .50f, .86f, .56f, .34f, 1, .94f, .70f), [K_WOB] = 1 },
    { .10f, 80, 2.4f, OWN(.12f, .42f, .27f, .52f, .80f, .56f, .84f, .66f, 1), SKY(.50f, .62f, .46f, .27f, .42f, .40f, .20f, .15f, .34f, 0) },
    { .10f, 50, 3.0f, OWN(.02f, .16f, .48f, .04f, .62f, .74f, .72f, 1, .88f), [K_JELLY] = 1, [K_SMEAR] = .5f },
    { .10f, 66, 2.2f, OWN(.12f, .17f, .38f, .94f, .47f, .14f, 1, .90f, .70f) },
    { .10f, 76, 2.4f, OWN(.05f, .24f, .22f, .36f, .72f, .54f, .92f, 1, .86f), [K_WOB] = .5f },
    { .10f, 60, 3.0f, OWN(.30f, .44f, .66f, .94f, .64f, .46f, 1, .94f, .82f), [K_SMEAR] = .4f, [K_WOB] = .3f, SKY(.94f, .64f, .46f, .40f, .50f, .60f, .10f, .13f, .32f, .5f) } };
static void look_step(float *now, int mood, float k)            /* a colour that is not in use yet starts as the one it is going to */
{
    const float *to = mood_look[mood]; if (now[K_OWN] < .01f) for (int i = K_C0; i < K_BIT; i++) now[i] = to[i]; if (now[K_SKY] < .01f) for (int i = K_S0; i < K_WOB; i++) now[i] = to[i];
    for (int i = 0; i < K_N; i++) { if ((i >= K_C0 && i < K_BIT && !to[K_OWN]) || (i >= K_S0 && i < K_WOB && !to[K_SKY])) continue; now[i] += (to[i] - now[i]) * k; if (now[i] < .012f && !to[i]) now[i] = 0; }
}
