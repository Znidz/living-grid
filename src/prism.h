/* The light of PRISM, shared by the program and the browser (preview/glue.c). GPL-3.0-or-later.
 * Every living square is a block of glass, glued together from two halves of different glass along one of its diagonals. A beam is
 * a bundle of rays of every colour. They travel together, as white light, until they meet a living square, and there each is bent at
 * every surface it meets by Snell's law: on the way in, at the diagonal, and on the way out. The second glass bends violet more than red,
 * so the colours part, and where they go follows from the angle and the place at which the beam met the square. A ray that meets
 * a surface too flat is thrown back, as in a real prism. They bend again in the next square they meet.
 * A square that is being born or dying is thin glass: it bends the light a little, so nothing ever jumps.
 * All in squares: one is 1 x 1. Out come triangles, six numbers to a corner: x, y, across the ray (-1 to 1), colour (0 red to 1 violet, 2 white), how white it still is, strength. */
#include <math.h>
#define PRISM_LIGHT 2.0f
#define PRISM_MAX 30000                                       /* corners */
typedef struct { float x, y, dx, dy, far, bent, str; int glass; } Ray;
static float prism_v[PRISM_MAX * 6]; static int prism_n;
static float pr_soft(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static int prism_cut(int x, int y) { return (x * x + y * 3 + x * y / 3) & 1; }      /* which diagonal the square is glued along. The picture works it out the same way */
static void pr_bar(const Ray *r, float len, float col, float wide, float spread, float s)
{
    const int parts = spread > 0 && len > 3 ? (int)(len / 3) + 1 : 1; const float white = 1 - pr_soft(0, .6f, r->bent), fan = spread * pr_soft(0, .5f, r->bent);
    for (int i = 0; i < parts; i++) {
        float c[2][2], w[2], k[2]; for (int j = 0; j < 2; j++) { const float l = len * (i + j) / parts, d = r->far + (r->glass ? l : 0); w[j] = wide + fan * d; k[j] = PRISM_LIGHT * s * r->str * powf(wide / w[j], .5f) * (r->glass ? (.55f + 1.15f * pr_soft(.2f, 3, d) * pr_soft(.1f, .8f, r->bent)) * expf(-.07f * d) : .55f)      /* as the colours part, each is helped a little, or the rainbow would be too faint to see */; c[j][0] = r->x + r->dx * l; c[j][1] = r->y + r->dy * l; }
        if (prism_n + 6 > PRISM_MAX) return; static const signed char o[6][2] = { { 0, -1 }, { 0, 1 }, { 1, -1 }, { 1, -1 }, { 0, 1 }, { 1, 1 } };
        for (int q = 0; q < 6; q++) { const int j = o[q][0], u = o[q][1]; float *v = prism_v + 6 * prism_n++; v[0] = c[j][0] - r->dy * w[j] * u; v[1] = c[j][1] + r->dx * w[j] * u; v[2] = u; v[3] = col; v[4] = white; v[5] = k[j]; }
    }
}
/* bends r at a surface whose normal is (nx, ny), from glass a into glass b. 0: thrown back instead */
static int pr_bend(Ray *r, float nx, float ny, float a, float b)
{
    float c = -(r->dx * nx + r->dy * ny); if (c < 0) c = -c, nx = -nx, ny = -ny; const float e = a / b, k = 1 - e * e * (1 - c * c); if (k <= 0) { r->dx += 2 * c * nx; r->dy += 2 * c * ny; return 0; }
    const float m = e * c - sqrtf(k); r->dx = e * r->dx + m * nx; r->dy = e * r->dy + m * ny; return 1;
}
/* the next living square in the ray's way. Gives how far off it is, or -1, and how far the edge of the world is */
static float pr_next(const Ray *r, const float *alive, int W, int H, int *cx, int *cy, int *side, float *end)
{
    const float R = .465f, M = 3; float t = 0, e = 99; if (r->dx > 1e-5f) e = fminf(e, (W + M - r->x) / r->dx); if (r->dx < -1e-5f) e = fminf(e, (-M - r->x) / r->dx); if (r->dy > 1e-5f) e = fminf(e, (H + M - r->y) / r->dy); if (r->dy < -1e-5f) e = fminf(e, (-M - r->y) / r->dy); *end = e;
    const float ix = fabsf(r->dx) > 1e-6f ? 1 / r->dx : 1e6f, iy = fabsf(r->dy) > 1e-6f ? 1 / r->dy : 1e6f; int x = (int)floorf(r->x + r->dx * 1e-4f), y = (int)floorf(r->y + r->dy * 1e-4f);
    for (int n = 0; n < 96 && t < e; n++) {
        if (x >= 0 && y >= 0 && x < W && y < H && alive[y * W + x] > .22f) { const float a = (x + .5f - (ix > 0 ? R : -R) - r->x) * ix, b = (y + .5f - (iy > 0 ? R : -R) - r->y) * iy, c = (x + .5f + (ix > 0 ? R : -R) - r->x) * ix, d = (y + .5f + (iy > 0 ? R : -R) - r->y) * iy, in = fmaxf(a, b); if (in > 1e-4f && in < fminf(c, d) - 1e-4f) { *cx = x; *cy = y; *side = a > b; return in; } }
        const float a = (x + (ix > 0) - r->x) * ix, b = (y + (iy > 0) - r->y) * iy; if (a < b) { t = a; x += ix > 0 ? 1 : -1; } else { t = b; y += iy > 0 ? 1 : -1; }
    }
    return -1;
}
static void pr_go(Ray *r, float len) { r->x += r->dx * len; r->y += r->dy * len; if (r->glass) r->far += len; }
/* beam: 4 times from x, y, to x, y, strength. alive: how alive each square is, 0 to 1. few: fewer rays, for a slow machine */
static int prism_light(const float *beam, const float *alive, int W, int H, int few)
{
    const int across = few ? 3 : 5, colours = few ? 7 : 9; prism_n = 0;
    for (int b = 0; b < 4; b++, beam += 5) {
        float dx = beam[2] - beam[0], dy = beam[3] - beam[1]; const float l = sqrtf(dx * dx + dy * dy) + 1e-6f; dx /= l; dy /= l;
        for (int i = 0; i < across; i++) {
            const float o = ((i + .5f) / across - .5f) * .17f, wide = few ? .078f : .066f; Ray w = { beam[0] - dy * o, beam[1] + dx * o, dx, dy, 0, 0, beam[4], 0 }; int cx, cy, side; float end, in = pr_next(&w, alive, W, H, &cx, &cy, &side, &end);
            pr_bar(&w, in < 0 ? end : in, 2, wide, 0, 1.f / across); if (in < 0) continue; pr_go(&w, in);
            for (int k = 0; k < colours; k++) {
                const float col = (k + (i + .5f) / across) / colours, s = 1.f / (across * colours); Ray r = w; int x = cx, y = cy, sd = side;
                for (int hops = 0; hops < 5; hops++) {
                    const float g = pr_soft(.22f, .66f, alive[y * W + x]), n[2] = { 1 + .50f * g, 1 + (.56f + .38f * col) * g }; const int cut = prism_cut(x, y); const float mx = x + .5f, my = y + .5f, gx = cut ? .70711f : -.70711f, gy = .70711f;      /* the diagonal goes through the middle; g is its normal */
                    int h = (r.x - mx) * gx + (r.y - my) * gy > 0; r.glass++; pr_bend(&r, sd ? 1 : 0, sd ? 0 : 1, 1, n[h]); if (g > r.bent) r.bent = g; int out = 0;
                    for (int j = 0; j < 6 && !out; j++) {
                        const float a = r.dx > 1e-6f ? (mx + .465f - r.x) / r.dx : r.dx < -1e-6f ? (mx - .465f - r.x) / r.dx : 9, c = r.dy > 1e-6f ? (my + .465f - r.y) / r.dy : r.dy < -1e-6f ? (my - .465f - r.y) / r.dy : 9, q = r.dx * gx + r.dy * gy, p = (r.x - mx) * gx + (r.y - my) * gy, f = fabsf(q) > 1e-6f ? -p / q : 9, e = fmaxf(fminf(a, c), 0);
                        const int glue = f > 1e-4f && f < e; const float len = glue ? f : e; pr_bar(&r, len, col, wide, .010f, s * (1 + .2f * g)); pr_go(&r, len);
                        if (glue) { if (pr_bend(&r, gx, gy, n[h], n[!h])) h = !h; } else { sd = a < c; out = pr_bend(&r, sd ? 1 : 0, sd ? 0 : 1, n[h], 1); }
                    }
                    if (!out) break; r.str *= 1 - .22f * g; const float nx = pr_next(&r, alive, W, H, &x, &y, &sd, &end); pr_bar(&r, nx < 0 ? end : nx, col, wide, .010f, s); if (nx < 0) break; pr_go(&r, nx);
                }
            }
        }
    }
    return prism_n;
}
