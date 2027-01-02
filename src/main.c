/* LIVING GRID (working title): squares that live and die to ambient music that makes itself. GPL-3.0-or-later.
 *
 *   src/engine/   GROOVE-36's sound engine, plus ten moods of its own (still.c, more.h) (still.c). build.sh compiles evolve.c so that every note it plays also comes through grid_voice() here.
 *   src/shaders.h the looks and the effects
 *   src/main.c    the squares, the buttons, the menu and the log
 *
 * The sound runs in SDL's own thread. Anything that touches the engine from here must hold lock(1). */
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine/song.h"
#include "engine/still.h"
#include "warmth.h"
#include "font_data.h"
#include "shaders.h"
#include "moods.h"
#include "prism.h"
#define VERSION "0.12"
#define SITE "MEGALITHICENTERPRISES.UK"
#define SUPPORT "BUYMEACOFFEE.COM/ZNIDZ"
#include <unistd.h>
#ifdef __ANDROID__
#define ANDROID_ 1
#else
#define ANDROID_ 0
#endif
static float cl(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float rf(void) { return rand() / (RAND_MAX + 1.f); }
static int ri(int n) { return rand() % n; }

/* ---------------------------------------------------------------- settings */
enum { O_LOOK, O_MOOD, O_LEAD, O_GRID, O_BLOOM, O_TRAIL, O_RAINBOW, O_SCAN, O_TUBE, O_NOISE, O_BEAT, O_WANDER, O_SLEEP, O_CLOCK, O_COUNT, M_UPDATE = O_COUNT + !ANDROID_, M_ABOUT, M_LINK, M_QUIT, M_COUNT, M_TEST = ANDROID_ ? 99 : O_COUNT };      /* the speed test writes a file, which nobody can reach on Android */
static const char *const *const n_mood = mood_name, *const n_lead[] = { "MUSIC", "SQUARES" }, *const n_grid[] = { "64 SQUARES", "FILL SCREEN" }, *const n_amt[] = { "OFF", "LOW", "MEDIUM", "HIGH" }, *const n_on[] = { "OFF", "ON" }, *const n_sleep[] = { "OFF", "15 MIN", "30 MIN", "60 MIN" }, *const n_clock[] = { "OFF", "TIME", "WITH DATE" };
static struct { const char *key, *name; const char *const *names; int n, v; } O[O_COUNT] = {
    { "look", "LOOK", look_name, LOOKS, 0 }, { "mood", "MOOD", mood_name, MOODS, 5 }, { "lead", "WHO LEADS", n_lead, 2, 0 }, { "grid", "GRID", n_grid, 2, 1 },
    { "bloom", "BLOOM", n_amt, 4, 3 }, { "trails", "TRAILS", n_amt, 4, 3 }, { "rainbow", "RAINBOW", n_amt, 4, 3 }, { "scanlines", "SCANLINES", n_amt, 4, 2 }, { "tube", "CRT TUBE", n_amt, 4, 1 }, { "noise", "NOISE", n_amt, 4, 1 }, { "heartbeat", "HEARTBEAT", n_amt, 4, 1 },
    { "wander", "CHANGE BY ITSELF", n_on, 2, 1 }, { "sleep", "SLEEP TIMER", n_sleep, 4, 0 }, { "clock", "CLOCK", n_clock, 3, 0 } };
static float amt(int o) { static const float a[4] = { 0, .4f, .75f, 1.1f }; return a[O[o].v]; }
static int first = 1;                                           /* the first start: nobody has been told yet where the settings are */
static void opts(int save)
{
    static const int fresh[O_COUNT] = { [O_GRID] = 1, 3, 3, 3, 2, 1, 1, 1 }; int same = !save;
    FILE *f = fopen("settings.txt", save ? "w" : "r"); char k[24]; int v; if (!f) return;
    if (save) { fprintf(f, "told 1\n"); for (int i = 0; i < O_COUNT; i++) if (i != O_SLEEP) fprintf(f, "%s %d\n", O[i].key, O[i].v); }
    else while (fscanf(f, "%23s %d", k, &v) == 2) if (!strcmp(k, "told")) first = 0; else for (int i = 0; i < O_COUNT; i++) if (!strcmp(k, O[i].key) && v >= 0 && v < O[i].n) O[i].v = v;
    for (int i = O_BLOOM; i <= O_BEAT; i++) same &= O[i].v == 2; if (same && first) for (int i = O_GRID; i <= O_BEAT; i++) O[i].v = fresh[i];      /* saved by 0.6 or before and never touched: those were its defaults, so take the new ones */
    fclose(f);
}

/* ---------------------------------------------------------------- sound */
static SDL_AudioDeviceID adev; static void lock(int on) { if (adev) { if (on) SDL_LockAudioDevice(adev); else SDL_UnlockAudioDevice(adev); } }
static struct { int t, note; } ev[64]; static int nev;          /* notes since the last picture */
static double a_busy, a_worst; static int a_n, a_late, a_len = 1024; static Uint64 a_last;      /* how hard the sound works, for the log */
void eng_voice(int t, int note, int vel, int gate, int slide);
void grid_voice(int t, int note, int vel, int gate, int slide) { if (nev < 64) { ev[nev].t = t; ev[nev++].note = note; } eng_voice(t, note, vel, gate, slide); }
static void heard(int t, int note, int vel) { (void)vel; if (nev < 64) { ev[nev].t = t; ev[nev++].note = note; } }
static float vol = 0, volto = 1;
static void audio_cb(void *u, Uint8 *s, int len)
{
    (void)u; static float b[8192]; int16_t *o = (int16_t *)s; int n = len / 4; const Uint64 t0 = SDL_GetPerformanceCounter(), fr = SDL_GetPerformanceFrequency(); const double per = (double)n / SR;
    if (a_last && (double)(t0 - a_last) / fr > per * 2.2) a_late++; a_last = t0;      /* asked for much later than it should be: the last piece ran out */
    while (n > 0) { const int k = n > 4096 ? 4096 : n; eng_render(b, k); warmth(b, k); for (int i = 0; i < k * 2; i++) { if (!(i & 63)) vol += (volto - vol) * .0015f; const float x = b[i] * vol * 1.2f; *o++ = 32767 * (x > 1 ? 1 : x < -1 ? -1 : x); } n -= k; }
    const double w = (double)(SDL_GetPerformanceCounter() - t0) / fr / per; a_busy += w; a_n++; if (w > a_worst) a_worst = w;
}

/* ---------------------------------------------------------------- the squares */
#define MAXC 512
static int W = 8, H = 8, curx = 3, cury = 4; static float curt; static unsigned char al[MAXC], ct[MAXC * 4]; static float en[MAXC], hu[MAXC], fl[MAXC], id_[MAXC]; static int age[MAXC], nc;
static float chd[4] = { .75f, 0, .33f, .6f };                  /* the four notes of the chord, 0..1 round the octave */
static float L[2], R[2], stick[4]; static int frozen, paused;
static int at(int x, int y) { return (y + H) % H * W + (x + W) % W; }
static float colour(void) { return (chd[nc++ & 3] - .4f) * .5f; }
static void born(int i, float c) { al[i] = 1; age[i] = 0; hu[i] = c; id_[i] = rf(); }
static float ring[8][4]; static int nring;      /* RIPPLES: a ring for each note: where, how far out, how strong */
static struct Beam { float x, y, X, Y, p, s, q; } beam[4] = { { 7, 3, 7, 3, .3f, 0 }, { 9, 5, 9, 5, .3f, 9 }, { 5, 4, 5, 4, .3f, 18 }, { 10, 4, 10, 4, .3f, 27 } }; static int nbeam;      /* PRISM: left, right, top and bottom take turns. Each is aimed at the tile of a note, and flares with it */
static float md[4] = { 5, 0, 0, 0 }, mt[2];      /* MANDALA: which one, how much of it is drawn, how far it and the last one have turned, and how fast each turns (about half do) */
static float turn(void) { return rf() < .5f ? 0 : (rf() < .5f ? -1 : 1) * (.012f + .02f * rf()); }
static void hit(int x, int y, float c, int n) { if (n) { struct Beam *b = &beam[nbeam++ & 3]; b->X = x + .5f; b->Y = y + .5f; b->q = .6f; if (O[O_LOOK].v == 10) md[1] += .0022f; } if (n || rf() < .25f) { float *r = ring[nring++ & 7]; r[0] = x + .5f; r[1] = y + .5f; r[2] = 0; r[3] = n > 2 ? 1.3f : 1; } const int i = at(x, y); born(i, c); fl[i] = 1; while (n--) { const int j = at(x + ri(3) - 1, y + ri(3) - 1); if (!al[j]) born(j, c + .03f); } }
static int sw = 640, sh = 480;                                 /* the screen, in pixels: any shape */
static void grid_size(int *w, int *h)                          /* filling the screen: 9 squares across the short side (12 if it is nearly square), as many as fit along the long one */
{
    const float a = sw > sh ? (float)sw / sh : (float)sh / sw; const int s = a < 1.5f ? 12 : 9, l = cl(s * a + .5f, s, 32); *w = *h = 8; if (O[O_GRID].v) { *w = sw > sh ? l : s; *h = sw > sh ? s : l; }
}
static void grid_new(void) { grid_size(&W, &H); memset(ring, 0, sizeof ring); memset(al, 0, sizeof al); memset(en, 0, sizeof en); memset(fl, 0, sizeof fl); for (int i = 0; i < W * H; i++) if (rf() < .3f) born(i, rf() * .3f); curx = W / 2 - 1; cury = H / 2; }
static void sing(int x, int y, int vel) { amb_play(52 + x * 28 / W + (y >= H / 2 ? 12 : 0), vel); }
static struct { int x, y, wait; } song[3]; static int nsong;
static void live(void)                                         /* Conway's rules, on a grid whose edges join, plus old age so that nothing stands still */
{
    unsigned char nx[MAXC]; float c[MAXC]; int nb = 0, pop = 0, list[MAXC];
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int n = 0; float s = 0; const int i = at(x, y); for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) if (a || b) { const int j = at(x + a, y + b); if (al[j]) n++, s += hu[j]; } nx[i] = al[i] ? (n == 2 || n == 3) && age[i] < 9 : n == 3; c[i] = n ? s / n + .025f : 0; }
    for (int i = 0; i < W * H; i++) { if (nx[i] && !al[i]) born(i, c[i]), list[nb++] = i; else if (!nx[i]) al[i] = 0; age[i]++; pop += al[i]; }
    if (!O[O_LEAD].v) return;
    nsong = 0; for (int k = 0; k < 3 && nb; k++) { const int j = ri(nb), i = list[j]; list[j] = list[--nb]; song[nsong].x = i % W; song[nsong].y = i / W; song[nsong++].wait = k * (ri(2) ? 11 : 22); }
    if (pop < W * H * .16f) for (int k = 0; k < 2; k++) hit(ri(W), ri(H), colour(), 4);
}

/* ---------------------------------------------------------------- heartbeat: it moves on the engine's own steps (sixteenth notes) */
static float bt, btto;      /* bt: the heartbeat, 0 to 1, which the glow, trails and rainbow follow */ static const float beatk[4] = { 0, .18f, .35f, .5f }; static int tick;
static void tock(void)
{
    tick++;
    if (O[O_BEAT].v) { if (tick % 4 == 0) btto = tick % 16 ? .85f : 1; if (tick % 4 == 1) btto = fmaxf(btto, .6f); }      /* lub, dub */
}

/* ---------------------------------------------------------------- graphics */
#define GLF(X) X(GLuint,CreateShader,(GLenum)) X(void,ShaderSource,(GLuint,GLsizei,const char*const*,const GLint*)) X(void,CompileShader,(GLuint)) X(void,GetShaderiv,(GLuint,GLenum,GLint*)) X(void,GetShaderInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
 X(GLuint,CreateProgram,(void)) X(void,AttachShader,(GLuint,GLuint)) X(void,BindAttribLocation,(GLuint,GLuint,const char*)) X(void,LinkProgram,(GLuint)) X(void,GetProgramiv,(GLuint,GLenum,GLint*)) X(void,UseProgram,(GLuint)) X(GLint,GetUniformLocation,(GLuint,const char*)) \
 X(void,Uniform1i,(GLint,GLint)) X(void,Uniform1f,(GLint,float)) X(void,Uniform2f,(GLint,float,float)) X(void,Uniform3f,(GLint,float,float,float)) X(void,Uniform4f,(GLint,float,float,float,float)) X(void,Uniform4fv,(GLint,GLsizei,const float*)) X(void,UniformMatrix3fv,(GLint,GLsizei,GLboolean,const float*)) \
 X(void,GenTextures,(GLsizei,GLuint*)) X(void,BindTexture,(GLenum,GLuint)) X(void,ActiveTexture,(GLenum)) X(void,TexParameteri,(GLenum,GLenum,GLint)) X(void,TexImage2D,(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*)) X(void,PixelStorei,(GLenum,GLint)) \
 X(void,DeleteFramebuffers,(GLsizei,const GLuint*)) X(void,DeleteTextures,(GLsizei,const GLuint*)) X(void,GenFramebuffers,(GLsizei,GLuint*)) X(void,BindFramebuffer,(GLenum,GLuint)) X(void,FramebufferTexture2D,(GLenum,GLenum,GLenum,GLuint,GLint)) X(GLenum,CheckFramebufferStatus,(GLenum)) X(void,Viewport,(GLint,GLint,GLsizei,GLsizei)) X(void,ClearColor,(float,float,float,float)) X(void,Clear,(GLbitfield)) \
 X(void,VertexAttribPointer,(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)) X(void,EnableVertexAttribArray,(GLuint)) X(void,DisableVertexAttribArray,(GLuint)) X(void,DrawArrays,(GLenum,GLint,GLsizei)) X(void,Enable,(GLenum)) X(void,Disable,(GLenum)) X(void,BlendFunc,(GLenum,GLenum)) X(void,ReadPixels,(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*)) X(const GLubyte*,GetString,(GLenum))
#define X(r,n,a) static r (GL_APIENTRY *g##n) a;
GLF(X)
#undef X
static SDL_Window *win; static SDL_GLContext ctx; static float VW = 640, VH = 480; static int unit = 1;      /* text is laid out on a sheet of VW x VH, which has the shape of the screen. unit: how many pixels make one dot of the old screen */
enum { F_SCENE, F_T0, F_T1, F_G0, F_G1, F_SKY, F_OUT, NFB }; static struct { GLuint t, f; int w, h; } fb[NFB]; static GLuint p_look[LOOKS][2], p_trail, p_bright, p_blur, p_mix[32], p_sky, p_copy, p_txt, p_rays, t_cells, t_hi, t_past, t_font; static int quality, tr;      /* quality: 0 everything, 1 squares drawn smaller and simpler, 2 and the glow and rainbow simpler too */
static GLuint shader(GLenum k, const char *def, const char *src) { const char *s[2] = { def, src }; GLuint h = gCreateShader(k); gShaderSource(h, 2, s, 0); gCompileShader(h); GLint ok; gGetShaderiv(h, GL_COMPILE_STATUS, &ok); if (!ok) { char l[900]; gGetShaderInfoLog(h, 900, 0, l); printf("shader: %s\n", l); } return h; }
static GLuint prog(const char *vs, const char *def, const char *fs)
{
    GLuint p = gCreateProgram(); gAttachShader(p, shader(GL_VERTEX_SHADER, "", vs)); gAttachShader(p, shader(GL_FRAGMENT_SHADER, def, fs)); gBindAttribLocation(p, 0, "p"); gBindAttribLocation(p, 1, "w"); gLinkProgram(p); GLint ok; gGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) printf("shader link failed\n");
    gUseProgram(p); static const char *n[] = { "cur", "prev", "trail", "glow", "sky", "hi", "past" }; for (int i = 0; i < 7; i++) gUniform1i(gGetUniformLocation(p, n[i]), i); gUniform1i(gGetUniformLocation(p, "cells"), 0); return p;
}
static GLuint texture(int w, int h, GLenum f, const void *d, int q)
{
    GLuint t; gGenTextures(1, &t); gBindTexture(GL_TEXTURE_2D, t); gTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, q); gTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, q); gTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); gTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gTexImage2D(GL_TEXTURE_2D, 0, f, w, h, 0, f, GL_UNSIGNED_BYTE, d); return t;
}
static void targets(void)
{
    const float k = fminf(sw / 440.f, sh / 480.f); VW = sw / k; VH = sh / k; unit = (sw < sh ? sw : sh) / 480.f + .5f; if (unit < 1) unit = 1; gActiveTexture(GL_TEXTURE0);
    /* the short side of each picture. The squares are drawn 270 lines high whatever the screen, and stretched: an old television had no more, and it is a small part of the work.
     * The television itself (scanlines, colour dots) is drawn with one dot for each of its own, then stretched too. Only the words have every dot of the screen */
    const int m = sw < sh ? sw : sh, lo = quality ? 200 : 270, q = m > lo ? lo : m, t = m / 2 > 270 ? 270 : m / 2, g = m / 4 > 135 ? 135 : m / 4, side[NFB] = { q, t, t, g, g, g, unit > 1 ? m / unit : 16 }; int sz[NFB][2]; for (int i = 0; i < NFB; i++) { sz[i][0] = (float)sw * side[i] / m + .5f; sz[i][1] = (float)sh * side[i] / m + .5f; }
    for (int i = 0; i < NFB; i++) { if (fb[i].t) { gDeleteFramebuffers(1, &fb[i].f); gDeleteTextures(1, &fb[i].t); } fb[i].w = sz[i][0]; fb[i].h = sz[i][1]; fb[i].t = texture(fb[i].w, fb[i].h, GL_RGBA, 0, GL_LINEAR); gGenFramebuffers(1, &fb[i].f); gBindFramebuffer(GL_FRAMEBUFFER, fb[i].f); gFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fb[i].t, 0);
        if (gCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) printf("framebuffer %d incomplete\n", i); gClear(GL_COLOR_BUFFER_BIT); }
}
static struct { GLuint p; const char *n; GLint at; } known[2048]; static void gl_things(void);
static int gl_init(int windowed)
{
    SDL_SetHint("SDL_OPENGL_ES_DRIVER", "1");                     /* handhelds have GLES, not desktop OpenGL */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    win = SDL_CreateWindow("Living Grid", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, sw, sh, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | (windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    if (!win || !(ctx = SDL_GL_CreateContext(win))) { printf("graphics: %s\n", SDL_GetError()); return 0; }
#define X(r,n,a) if (!(g##n = (void *)SDL_GL_GetProcAddress("gl" #n))) { printf("graphics: no gl" #n "\n"); return 0; }
    GLF(X)
#undef X
    SDL_GL_GetDrawableSize(win, &sw, &sh); printf("graphics: %s, %s, screen %d x %d\n", gGetString(GL_RENDERER), gGetString(GL_VERSION), sw, sh);
    if (SDL_GL_SetSwapInterval(1)) printf("no screen sync: %s\n", SDL_GetError());
    SDL_ShowCursor(0); gl_things(); return 1;
}
static void gl_things(void)                                    /* everything we keep in the graphics chip. Android can throw it away while the app is in the background, so this can run again */
{
    memset(fb, 0, sizeof fb); memset(p_mix, 0, sizeof p_mix); memset(p_look, 0, sizeof p_look); memset(known, 0, sizeof known);
    gPixelStorei(GL_UNPACK_ALIGNMENT, 1); gClearColor(0, 0, 0, 1); gEnableVertexAttribArray(0);
    static unsigned char px[96 * 8 * 16]; for (int c = 0; c < 95; c++) for (int y = 0; y < 16; y++) for (int x = 0; x < 8; x++) px[y * 768 + c * 8 + x] = rx_font16[c][y] & 0x80 >> x ? 255 : 0; t_font = texture(768, 16, GL_LUMINANCE, px, sh == 480 ? GL_NEAREST : GL_LINEAR); t_cells = texture(8, 8, GL_RGBA, 0, GL_NEAREST); t_hi = texture(17, 17, GL_RGBA, 0, GL_LINEAR); t_past = texture(8, 64, GL_RGBA, 0, GL_NEAREST);
    p_trail = prog(VS, "", FS_TRAIL); p_bright = prog(VS, "", FS_BRIGHT); p_blur = prog(VS, "", FS_BLUR); p_txt = prog(VS_TXT, "", FS_TXT);
    p_sky = prog(VS, "", FS_SKY); p_copy = prog(VS, "", FS_COPY); p_rays = prog("precision highp float;\n" RAYS_VS, "", HEAD RAYS);
    targets();
}
static GLuint mixer(int i) { if (!p_mix[i]) { char d[120]; snprintf(d, sizeof d, "%s%s%s%s%s", i & 1 ? "#define TRAILS\n" : "", i & 2 ? "#define RAINBOW\n" : "", i & 4 ? "#define TUBE\n" : "", i & 8 ? "#define NOISE\n" : "", i & 16 ? "#define SKY\n" : ""); p_mix[i] = prog(VS, d, FS_MIX); } return p_mix[i]; }      /* made when first needed */
static GLuint looker(int i, int few) { if (!i) few = 0; if (!p_look[i][few]) p_look[i][few] = prog(VS, few ? "#define RINGS 5\n#define SHEETS 5\n#define ECHOES 4\n" : "#define RINGS 8\n#define SHEETS 7\n#define ECHOES 7\n", FS_LOOK[i]); return p_look[i][few]; }
static float now_[K_N]; static struct Rip { float x, y, r; } rip[4]; static int nrip;      /* the look of the mood, on its way from one to the next (moods.h) */
static double T; static float hue = .08f, bass, lit = .9f, menu_in;
static GLint U(GLuint p, const char *n)                       /* asking the driver where a setting lives is slow, so ask once */
{
    unsigned h = ((unsigned)(uintptr_t)n * 31 + p * 7) & 2047; for (int k = 0; k < 2048; k++, h = (h + 1) & 2047) { if (known[h].n == n && known[h].p == p) return known[h].at; if (!known[h].n) { known[h].n = n; known[h].p = p; return known[h].at = gGetUniformLocation(p, n); } } return gGetUniformLocation(p, n);
}
static void use(GLuint p, int to)
{
    gBindFramebuffer(GL_FRAMEBUFFER, to < 0 ? 0 : fb[to].f); gViewport(0, 0, to < 0 ? sw : fb[to].w, to < 0 ? sh : fb[to].h); gClear(GL_COLOR_BUFFER_BIT); gUseProgram(p);
    const float a = (float)sw / sh; gUniform1f(U(p, "t"), fmod(T, 3600)); gUniform1f(U(p, "asp"), a); gUniform1f(U(p, "h"), hue - floorf(hue)); gUniform1f(U(p, "lit"), lit * (1 - .55f * menu_in)); gUniform1f(U(p, "space"), cl(R[1], -.5f, 1)); gUniform1f(U(p, "bass"), bass); gUniform2f(U(p, "dim"), W, H); const float *k = now_; gUniform2f(U(p, "tone"), k[K_CLEAN], k[K_SOFT]); gUniform4f(U(p, "form"), k[K_BIT], k[K_CRYS], k[K_NEON], k[K_JELLY]); gUniform3f(U(p, "air"), k[K_SKY], k[K_SUN], k[K_WOB]); gUniform1f(U(p, "own"), k[K_OWN]);
    static const char *const cn[6] = { "c0", "c1", "c2", "s0", "s1", "s2" }; for (int i = 0; i < 6; i++) { const float *c = k + (i < 3 ? K_C0 + 3 * i : K_S0 + 3 * i - 9); if (i < 3 || p == p_sky) gUniform3f(U(p, cn[i]), c[0], c[1], c[2]); }
}
static void bind(int u, GLuint t) { gActiveTexture(GL_TEXTURE0 + u); gBindTexture(GL_TEXTURE_2D, t); }
static void quad(void) { static const float q[] = { 0, 0, 1, 0, 0, 1, 1, 1 }; gVertexAttribPointer(0, 2, GL_FLOAT, 0, 0, q); gDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
static float vb[6000][4]; static int vn;                       /* text and boxes */
static void rect(float x, float y, float w, float h, float u, float v, float tu, float tv) { if (vn > 5990) return; const float p[4][4] = { { x, y, u, v }, { x + w, y, u + tu, v }, { x, y + h, u, v + tv }, { x + w, y + h, u + tu, v + tv } }; static const int o[6] = { 0, 1, 2, 1, 3, 2 }; for (int i = 0; i < 6; i++, vn++) { vb[vn][0] = p[o[i]][0] / VW; vb[vn][1] = p[o[i]][1] / VH; vb[vn][2] = p[o[i]][2]; vb[vn][3] = p[o[i]][3]; } }
static void ink(float r, float g, float b, float a) { if (vn) { gUniform2f(U(p_txt, "off"), 0, 0); gUniform4f(U(p_txt, "col"), r, g, b, a); gVertexAttribPointer(0, 4, GL_FLOAT, 0, 0, vb); gDrawArrays(GL_TRIANGLES, 0, vn); } vn = 0; }
static void text(float x, float y, float m, const char *s) { for (; *s; s++, x += 8 * m) { const int c = *s - 32; if (c > 0 && c < 95) rect(x + .25f * m, y, 7.5f * m, 16 * m, (c + .03125f) / 96.f, 0, .9375f / 96.f, 1); } }
static void osd(float a)                                        /* what text() laid out, as a camcorder prints it on the tape: thick white letters with a black edge, the colours a little out of line, and not quite still */
{
    static const float pass[][6] = { { -1.3f, 0 }, { 2.1f, 0 }, { .4f, -1.3f }, { .4f, 1.3f }, { 1.6f, 1.5f }, { -.9f, 0, 1, .10f, .25f, .6f }, { 1.6f, 0, .05f, .65f, 1, .6f }, { 0, 0, .96f, .97f, 1, 1 }, { .7f, 0, .96f, .97f, 1, 1 } };
    if (!vn) return; const float wob = .35f * sinf(T * 7.3) * sinf(T * 1.7); gVertexAttribPointer(0, 4, GL_FLOAT, 0, 0, vb);
    const int fine = sh > 480; for (int i = 0; i < 8 + fine; i++) { const float *p = pass[i]; gUniform2f(U(p_txt, "off"), (p[0] + wob) / VW, p[1] / VH); gUniform4f(U(p_txt, "col"), p[2], p[3], p[4], (i < 5 ? .55f : p[5]) * a); gDrawArrays(GL_TRIANGLES, 0, vn); } vn = 0;
}

/* ---------------------------------------------------------------- UPDATE in the menu: press once to look for a newer version on GitHub, once more to get it. Nothing goes over the network before that */
static char u_text[24] = "CHECK NOW"; static int quit, u_again;      /* u_again: start the new version when this one has ended */
#ifdef __ANDROID__
#include <jni.h>
static void update(int pressed)                                /* the work is done in Update.java. 0: only ask what to show */
{
    JNIEnv *j = SDL_AndroidGetJNIEnv(); jobject a = SDL_AndroidGetActivity(); if (!j || !a) return; jclass c = (*j)->GetObjectClass(j, a); jmethodID m = (*j)->GetMethodID(j, c, "update", "(Z)Ljava/lang/String;");
    jstring s = m ? (*j)->CallObjectMethod(j, a, m, (jboolean)!!pressed) : 0; if ((*j)->ExceptionCheck(j)) (*j)->ExceptionClear(j); else if (s) { const char *t = (*j)->GetStringUTFChars(j, s, 0); if (t) { snprintf(u_text, sizeof u_text, "%s", t); (*j)->ReleaseStringUTFChars(j, s, t); } (*j)->DeleteLocalRef(j, s); } (*j)->DeleteLocalRef(j, c); (*j)->DeleteLocalRef(j, a);
}
#else
static char u_new[16]; static SDL_atomic_t u_busy, u_done; static int u_code;
static int newer(const char *a, const char *b) { while (*a || *b) { const int x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10); if (x != y) return x > y; if (*a == '.') a++; else if (*a) return 0; if (*b == '.') b++; else if (*b) return 0; } return 0; }
static int u_work(void *get)                                   /* on a thread of its own: update.sh can take a minute */
{
    char b[80] = ""; if (get) snprintf(b, sizeof b, "bash ./update.sh get %s", u_new); FILE *f = popen(get ? b : "bash ./update.sh look", "r"); if (!f) { u_code = 1; goto end; } b[0] = 0; if (!fgets(b, sizeof b, f)) b[0] = 0; u_code = pclose(f); if (!get && !u_code) { b[strcspn(b, "\n")] = 0; snprintf(u_new, sizeof u_new, "%s", b); }
end: printf("update: %s %s, %d\n", get ? "get" : "look", u_new, u_code); SDL_AtomicSet(&u_done, get ? 2 : 1); return 0;
}
static void update(int pressed)
{
    const int d = SDL_AtomicGet(&u_done); if (d) { SDL_AtomicSet(&u_done, 0); SDL_AtomicSet(&u_busy, 0); if (u_code) { snprintf(u_text, sizeof u_text, d == 2 && u_code >> 8 > 1 ? "NOT INSTALLED" : "NO CONNECTION"); u_new[0] = 0; } else if (d == 2) { u_again = quit = 1; } else if (newer(u_new, VERSION)) snprintf(u_text, sizeof u_text, "GET %s", u_new); else { snprintf(u_text, sizeof u_text, "UP TO DATE"); u_new[0] = 0; } }
    if (!pressed || SDL_AtomicGet(&u_busy)) return; SDL_AtomicSet(&u_busy, 1); snprintf(u_text, sizeof u_text, u_new[0] ? "LOADING" : "CHECKING"); SDL_Thread *t = SDL_CreateThread(u_work, "update", u_new[0] ? u_new : 0); if (t) SDL_DetachThread(t); else SDL_AtomicSet(&u_busy, 0);
}
#endif

/* ---------------------------------------------------------------- what is on the screen besides the squares */
static char said[64]; static float said_t; static void say(const char *s) { snprintf(said, sizeof said, "%s", s); said_t = 2.6f; }
#define TESTS (2 + 2 * LOOKS)
static int menu, about, pick, row, test = -1; static float test_t; static double t_frame, t_worst; static int t_n, t_slow; static float slow_for;
static int touch_ui, tv; static float bar_t;                    /* a phone or tablet; a television. bar_t: how long the buttons on the screen stay */
static const char *const n_bar[5] = { "MENU", "MOOD", "LOOK", "NEW", "FREEZE" };
static struct { int cols, rows; float rh, x, y, w, h, cw, m; } box;   /* the menu: one column, or two on a phone held sideways, with room for fingers where there is any. m: how big the letters are */
static void menu_box(void) { box.m = touch_ui ? 1.4f : sh > 480 ? M_COUNT > 17 ? 1.15f : 1.25f : 1; box.cw = 290 * box.m; box.cols = touch_ui && VW >= 2 * box.cw ? 2 : 1; box.rows = (M_COUNT + box.cols - 1) / box.cols; box.rh = cl((VH - 150) / box.rows, 16 * box.m + 2, touch_ui ? 40 : 26); box.w = box.cw * box.cols; box.h = box.rows * box.rh; box.x = (VW - box.w) / 2; box.y = (VH - box.h) / 2 + 8; }
enum { LINKS = 8 };      /* the line of ABOUT with the first of its two links */
static float line_h(void) { return cl(box.rh, 16 * box.m + 2, touch_ui ? 34 : 26); }
static int menu_at(float x, float y) { menu_box(); const int c = floorf((x - box.x) / box.cw), r = floorf((y - box.y) / box.rh); return c < 0 || c >= box.cols || r < 0 || r >= box.rows || c * box.rows + r >= M_COUNT ? -1 : c * box.rows + r; }
static float bar_x(int i) { return VW / 2 - 212 + i * 86; }
static const char *row_name(int i) { return i < O_COUNT ? O[i].name : i == M_TEST ? "SPEED TEST" : i == M_UPDATE ? "UPDATE" : i == M_ABOUT ? "ABOUT" : i == M_LINK ? SITE : "QUIT"; }
static const char *row_value(int i) { return i < O_COUNT ? O[i].names[O[i].v] : i == M_TEST ? "2 MINUTES" : i == M_UPDATE ? u_text : i == M_ABOUT ? "VERSION " VERSION : ""; }
static void words(void)
{
    const int ck = O[O_CLOCK].v && !menu && test < 0; if (!menu && said_t <= 0 && test < 0 && bar_t <= 0 && !ck) return; gUseProgram(p_txt); bind(0, t_font); gEnable(GL_BLEND); gBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (menu) {
        menu_box(); const float m = box.m, big = m * 1.6f; rect(0, 0, VW, VH, -1, -1, 0, 0); ink(.01f, .03f, .38f, .50f * menu_in);      /* the blue of a video recorder's menu, with the squares still showing through */
        const unsigned sec = SDL_GetTicks() / 1000; char b[48]; snprintf(b, sizeof b, "SP %u:%02u:%02u", sec / 3600, sec / 60 % 60, sec % 60); const float hy = box.y - 16 * big - 8; text(box.x + 6, hy, big, about ? "> ABOUT" : "> MENU"); text(box.x + box.w - 6 - strlen(b) * 8 * m, hy + 16 * (big - m) / 2, m, b);
        if (about) {
            static const char *const l[] = { "LIVING GRID " VERSION, "", "AMBIENT MUSIC THAT MAKES ITSELF,", "AND SQUARES THAT LIVE AND DIE", "TO IT. LEAVE IT RUNNING.", "", "BY ZNIDZ. FREE SOFTWARE, GPL 3", "GITHUB.COM/ZNIDZ/LIVING-GRID", SITE, "SUPPORT ME: " SUPPORT, "", "THANKS TO JOHN CONWAY FOR THE", "GAME OF LIFE, AND TO REPLICANTX0X,", "SDL AND TERMINUS FONT" };
            const int at = LINKS + pick; for (int i = 0; i < 14; i++) if (i != at) text(box.x + 6, box.y + i * line_h() + (line_h() - 16 * m) / 2, m, l[i]);
            osd(1); rect(box.x, box.y + at * line_h(), box.w - 2, line_h(), -1, -1, 0, 0); ink(.94f, .95f, 1, .92f); for (int k = 0; k < 1 + (sh > 480); k++) text(box.x + 6 + k * .7f, box.y + at * line_h() + (line_h() - 16 * m) / 2, m, l[at]); ink(.02f, .05f, .45f, 1); }      /* the two links: one is picked, as a line of the menu is */
        else {
            for (int i = 0; i < M_COUNT; i++) { const float x = box.x + i / box.rows * box.cw, y = box.y + i % box.rows * box.rh, ty = y + (box.rh - 16 * m) / 2; if (i == row) continue; text(x + 6, ty, m, row_name(i)); text(x + 6 + 144 * m, ty, m, row_value(i)); }
            osd(1); { const int i = row; const float x = box.x + i / box.rows * box.cw, y = box.y + i % box.rows * box.rh, ty = y + (box.rh - 16 * m) / 2; rect(x, y, box.cw - 2, box.rh, -1, -1, 0, 0); ink(.94f, .95f, 1, .92f); for (int k = 0; k < 1 + (sh > 480); k++) { text(x + 6 + k * .7f, ty, m, row_name(i)); text(x + 6 + 144 * m + k * .7f, ty, m, row_value(i)); } ink(.02f, .05f, .45f, 1); } }
        const char *f = about ? touch_ui ? "TAP A LINK, OR ELSEWHERE TO GO BACK" : tv ? "OK: OPEN   BACK: MENU" : "A: OPEN   B: MENU" : touch_ui ? "TAP TO CHANGE, OUTSIDE TO CLOSE" : tv ? "< > CHANGE  OK CHOOSE  BACK CLOSE" : "< > CHANGE   A OK   SELECT CLOSE"; text(box.x + 6, box.y + box.h + 10, m, f); osd(1); }
    else {
        if (ck) {                                             /* the clock: small, bottom right, like a television's own. Above the buttons on a phone, and a little to one side every minute, so that it never burns into a screen */
            const time_t now = time(0); const struct tm *t = localtime(&now); char b[32]; const float m = touch_ui ? 1.5f : sh > 480 ? 1.25f : 1; const int k = now / 60 % 8;
            if (t) { strftime(b, sizeof b, O[O_CLOCK].v == 2 ? "%a %e %b  %H:%M" : "%H:%M", t); int n = 0; for (const char *c = b; *c; c++) if (*c != ' ' || c[1] != ' ' || c[2] != ' ') { if (*c == ' ' && c[1] == ' ' && c[2] > '0' && c[2] <= '9' && n == 3) continue; b[n++] = *c >= 'a' && *c <= 'z' ? *c - 32 : *c; } b[n] = 0;
                text(VW * .945f - 4 - n * 8 * m - (k < 4 ? k : 8 - k) * 2, VH - (touch_ui ? 88 : VH * .055f + 4) - 16 * m - now / 480 % 4 * 2, m, b); osd(sh > 480 ? .85f : 1); static int told; if (!told++) { strftime(b, sizeof b, "%H:%M", t); printf("clock %s\n", b); } } }
        if (bar_t > 0) { const float a = cl(bar_t * 2, 0, 1); for (int i = 0; i < 5; i++) rect(bar_x(i), VH - 70, 80, 44, -1, -1, 0, 0); ink(.01f, .03f, .25f, .42f * a); for (int i = 0; i < 5; i++) text(bar_x(i) + 40 - strlen(n_bar[i]) * 5, VH - 58, 1.25f, n_bar[i]); osd(a); }
        if (said_t > 0 || test >= 0) { char b[80]; if (test >= 0) snprintf(b, sizeof b, "SPEED TEST %d OF %d", test + 1, TESTS); text(VW * .055f + 6, VH * .055f + (touch_ui && VH > VW ? 20 : 4), touch_ui ? 1.6f : sh > 480 ? 1.75f : 2, test >= 0 ? b : said); osd(test >= 0 ? 1 : cl(said_t * 2, 0, 1)); } }      /* top left, where a camcorder says what it is doing */
    gDisable(GL_BLEND);
}
static float cell(void) { const float a = (float)sw / sh; return (a / W < 1.f / H ? a / W : 1.f / H) * (O[O_GRID].v ? 1 : .94f); }      /* the size of a square: 1 is the height of the screen */
static void smooth(void)                                       /* the squares at twice the size plus one, each new dot the average of its neighbours: what PLASMA and MOSAIC look at */
{
    static unsigned char b[65 * 65 * 4]; const int w = 2 * W + 1, h = 2 * H + 1; unsigned char *o = b;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++, o += 4) { const int X = x / 2, Y = y / 2, l[4] = { at(X, Y), at(X + (x & 1), Y), at(X, Y + (y & 1)), at(X + (x & 1), Y + (y & 1)) }; int a = 0, c = 0, m = l[0]; for (int i = 0; i < 4; i++) { a += ct[l[i] * 4]; c += ct[l[i] * 4 + 2]; if (ct[l[i] * 4] > ct[m * 4]) m = l[i]; } o[0] = a / 4; o[1] = ct[m * 4 + 1]; o[2] = c / 4; o[3] = 255; }
    bind(5, t_hi); gTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, b);
}
/* what the later looks need besides the squares. Only for the look in use */
static float bm[4][5]; static unsigned char past[32 * 32 * 4 * 8];
static void extras(int look, float dd)
{
    if (look == 6) { const int n = W * H * 4; static int was; static float pt; if (was != n) { was = n; for (int i = 0; i < 8; i++) memcpy(past + i * n, ct, n); } if ((pt += dd) > .14f) { pt = fmodf(pt, .14f); memmove(past + n, past, n * 7); } memcpy(past, ct, n); bind(6, t_past); gTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H * 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, past); }      /* VIDEO FEEDBACK: the last 8 states of the squares */
    if (look == 9) { const float k = 1 / cell(), hx = (float)sw / sh * k / 2 + .4f, hy = k / 2 + .4f, z = dd * .45f, top = dd * .4f, tt = fmod(T, 3600); for (int i = 0; i < 4; i++) { struct Beam *b = &beam[i]; if (b->X > W) b->X = W / 2.f; if (b->Y > H) b->Y = H / 2.f; b->x += cl((b->X - b->x) * z, -top, top); b->y += cl((b->Y - b->y) * z, -top, top); b->q += (.42f - b->q) * cl(dd * .6f, 0, 1); b->p += (b->q - b->p) * cl(dd * 2.2f, 0, 1);
        const float w = sinf(tt * .09f + b->s) * .8f; bm[i][0] = W / 2.f + (i == 0 ? -hx : i == 1 ? hx : w * hx); bm[i][1] = H / 2.f + (i == 2 ? hy : i == 3 ? -hy : w * hy); bm[i][2] = b->x; bm[i][3] = b->y; bm[i][4] = b->p * cl(fminf(tt, 3600 - tt) / 1.5f, 0, 1); } }      /* where each beam comes from and is aimed. Where it goes is up to the glass */
    if (look == 10) { md[1] += dd / 75; md[2] += dd * mt[0]; md[3] += dd * mt[1]; if (md[1] > 1.06f) { md[0] = (int)(md[0] + 1) % 97; md[1] = 0; md[3] = md[2]; md[2] = 0; mt[1] = mt[0]; mt[0] = turn(); } }
}
static void rays(void)                                         /* PRISM: the beams, over the glass */
{
    static float alive[MAXC]; for (int i = 0; i < W * H; i++) alive[i] = cl(en[i], 0, 1); const int n = prism_light(bm[0], alive, W, H, quality > 0); gUseProgram(p_rays); const float *k = now_;
    gUniform1f(U(p_rays, "asp"), (float)sw / sh); gUniform1f(U(p_rays, "h"), hue - floorf(hue)); gUniform1f(U(p_rays, "lit"), lit * (1 - .55f * menu_in)); gUniform1f(U(p_rays, "cell"), cell()); gUniform2f(U(p_rays, "dim"), W, H); gUniform2f(U(p_rays, "tone"), k[K_CLEAN], k[K_SOFT]); gUniform4f(U(p_rays, "form"), k[K_BIT], k[K_CRYS], k[K_NEON], k[K_JELLY]); gUniform1f(U(p_rays, "own"), k[K_OWN]); gUniform3f(U(p_rays, "c0"), k[K_C0], k[K_C0 + 1], k[K_C0 + 2]); gUniform3f(U(p_rays, "c1"), k[K_C0 + 3], k[K_C0 + 4], k[K_C0 + 5]); gUniform3f(U(p_rays, "c2"), k[K_C0 + 6], k[K_C0 + 7], k[K_C0 + 8]);
    gEnable(GL_BLEND); gBlendFunc(GL_ONE_MINUS_DST_COLOR, GL_ONE);      /* light on light levels off instead of burning out */
    gEnableVertexAttribArray(1); gVertexAttribPointer(0, 4, GL_FLOAT, 0, 24, prism_v); gVertexAttribPointer(1, 2, GL_FLOAT, 0, 24, prism_v + 4); gDrawArrays(GL_TRIANGLES, 0, n); gDisableVertexAttribArray(1); gDisable(GL_BLEND);
}
static void draw(float d)
{
    for (int i = 0; i < W * H; i++) { ct[i * 4] = cl(en[i] + fl[i] * .3f, 0, 1) * 255; ct[i * 4 + 1] = (hu[i] - floorf(hu[i])) * 255; ct[i * 4 + 2] = fl[i] * 255; ct[i * 4 + 3] = id_[i] * 255; }
    bind(0, t_cells); gTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, ct); const int look = O[O_LOOK].v; if (look == 2 || look == 4) smooth(); extras(look, d * (1 + R[0] * .7f)); GLuint p = looker(look, quality > 0); use(p, F_SCENE); if (look) { const float s = fmod(T, 3600), k = lit * (1 - .55f * menu_in) * cl(fminf(s, 3600 - s) / 1.5f, 0, 1); gUniform1f(U(p, "lit"), k); gUniform4fv(U(p, "ring"), 8, ring[0]); if (look == 10) gUniform4fv(U(p, "md"), 1, md); }      /* the clock starts again once an hour: dip to dark, so nobody sees the jump */ bind(0, t_cells); const float a = (float)sw / sh; gUniform1f(U(p, "cell"), cell()); gUniform3f(U(p, "cursor"), curx, cury, cl(curt, 0, 1)); quad(); if (look == 9) rays();
    int src = F_SCENE; const int trails = O[O_TRAIL].v > 0;
    const float bk = beatk[O[O_BEAT].v], bg = 1 - .5f * bk + 1.7f * bk * bt;      /* dims between beats, swells on them */
    const float pale = fmaxf(now_[K_CLEAN], now_[K_SKY]); if (trails) { p = p_trail; use(p, F_T0 + !tr); gUniform1f(U(p, "beat"), bk * bt); bind(0, fb[F_SCENE].t); bind(1, fb[F_T0 + tr].t); gUniform1f(U(p, "keep"), powf((look == 9 ? .90f : 1) * (.945f + .03f * cl(R[1], -1, 1) + .022f * now_[K_SMEAR] * (1 - cl(R[1], 0, 1))), d * 60)); const float an = (O[O_RAINBOW].v ? .05f * d * 60 : .008f) * (1 - fmaxf(pale, .85f * now_[K_OWN])), c = cosf(an), s = sinf(an), k = (1 - c) / 3, q = .57735f * s, m[9] = { c + k, k + q, k - q, k - q, c + k, k + q, k + q, k - q, c + k }; gUniformMatrix3fv(U(p, "hue"), 1, 0, m); quad(); tr = !tr; src = F_T0 + tr; }
    if (O[O_BLOOM].v) { p = p_bright; use(p, F_G0); bind(0, fb[src].t); gUniform2f(U(p, "px"), 1.f / fb[src].w, 1.f / fb[src].h); quad(); p = p_blur; for (int k = 0; k < (quality > 1 ? 1 : 2); k++) { use(p, F_G1); bind(0, fb[F_G0].t); gUniform2f(U(p, "px"), (1.f + k) / fb[F_G0].w, 0); quad(); use(p, F_G0); bind(0, fb[F_G1].t); gUniform2f(U(p, "px"), 0, (1.f + k) / fb[F_G0].h); quad(); } }
    const int sky = pale > .01f; if (sky) { use(p_sky, F_SKY); quad(); }
    const float rb = quality > 1 ? 0 : amt(O_RAINBOW) * (1 - .8f * pale); p = mixer(trails | (rb > 0) << 1 | (O[O_TUBE].v > 0) << 2 | (O[O_NOISE].v > 0) << 3 | sky << 4); const int half = unit > 1, un = half ? 1 : unit, ow = half ? fb[F_OUT].w : sw, oh = half ? fb[F_OUT].h : sh; use(p, half ? F_OUT : -1); if (sky) bind(4, fb[F_SKY].t); bind(0, fb[F_SCENE].t); bind(2, fb[F_T0 + tr].t); bind(3, fb[F_G0].t); gUniform2f(U(p, "px"), un, (float)oh / (3 * un)); if (ANDROID_ || tv) gViewport(2 * un * sinf(T / 61), 2 * un * cosf(T / 83), ow, oh);      /* on phones and TVs the picture creeps a few pixels about, so nothing burns in */
    gUniform4f(U(p, "fx"), amt(O_BLOOM) * 1.3f * (1 - .5f * pale) * bg, amt(O_TRAIL) * (1 - .4f * pale) * (1 - .45f * bk + 1.1f * bk * bt), rb * (1 - .3f * bk + 1.2f * bk * bt), amt(O_SCAN)); gUniform1f(U(p, "tube"), amt(O_TUBE)); gUniform1f(U(p, "noise"), amt(O_NOISE) * (1 - .4f * pale) * (1 + .5f * now_[K_WOB])); quad(); if (half) { use(p_copy, -1); bind(0, fb[F_OUT].t); quad(); } gViewport(0, 0, sw, sh); words();
}

/* ---------------------------------------------------------------- buttons */
static void site(int support)                                         /* opens the maker's site where there is a browser. A television or a handheld may have none, so the address is shown as well */
{
    menu = about = 0; opts(1);
#ifdef __ANDROID__
    printf("site: %d\n", SDL_OpenURL(support ? "https://buymeacoffee.com/znidz" : "https://megalithicenterprises.uk"));
#endif
    say(support ? "VISIT " SUPPORT : "VISIT " SITE); said_t = 8;
}
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L1, B_R1, B_L2, B_R2, B_SEL, B_START, B_N };
static int held[B_N], sel_used; static float idle, away; static SDL_GameController *gc; static SDL_Joystick *js; static int root = 9;
static void mood(int m) { O[O_MOOD].v = m; lock(1); PJ.g[G_AMOOD] = m; lock(0); }
static void piece(void) { static const int up[5] = { 2, 3, 5, 7, 8 }; root = (root + up[ri(5)]) % 12; lock(1); PJ.g[G_ROOT] = root; amb_new(rand()); lock(0); }
static void log_line(const char *what)                          /* one line about the last few seconds */
{
    if (t_n < 2) return; lock(1); const double load = a_n ? a_busy / a_n * 100 : 0, worst = a_worst * 100; const int late = a_late; a_busy = a_worst = 0; a_n = a_late = 0; lock(0);
    printf("%-9s %-12s %-14s quality %d: %5.1f pictures a second, slowest %4.0f ms, %d slow | sound uses %3.0f%% of its time, worst %3.0f%%, %d gaps\n", what, look_name[O[O_LOOK].v], n_mood[O[O_MOOD].v], quality, t_n / t_frame, t_worst * 1000, t_slow, load, worst, late); fflush(stdout); t_frame = t_worst = 0; t_n = t_slow = 0;
}
static int keep_[O_COUNT], keepq, lookq[LOOKS];      /* lookq: the quality each look turned out to need, plus one */
static void test_step(void)                                     /* TILES at its best, with and without the old television, then every look at the two lighter qualities. 5 seconds each */
{
    if (test >= 0) log_line(test == 1 ? "plain" : "old tv"); else { for (int i = 0; i < O_COUNT; i++) keep_[i] = O[i].v; keepq = quality; log_line("before"); printf("speed test\n"); }
    if (++test == TESTS) { test = -1; for (int i = 0; i < O_COUNT; i++) O[i].v = keep_[i]; quality = keepq; targets(); printf("speed test done\n"); fflush(stdout); say("DONE. SEE LOG.TXT"); return; }
    O[O_LOOK].v = test < 2 ? 0 : test / 2 - 1; quality = test < 2 ? 0 : 1 + test % 2; for (int i = O_BLOOM; i <= O_NOISE; i++) O[i].v = 2; if (test == 1) O[O_SCAN].v = O[O_TUBE].v = O[O_NOISE].v = 0; targets(); test_t = 0;
}
static void change(int o, int by)
{
    if (o == O_LOOK && test < 0) log_line("ran");      /* so the log has every look that was on, however briefly */
    O[o].v = (O[o].v + by + O[o].n) % O[o].n; if (o == O_LOOK && lookq[O[o].v] && lookq[O[o].v] != quality + 1) quality = lookq[O[o].v] - 1, targets(); if (o == O_MOOD) mood(O[o].v); if (o == O_GRID) grid_new(); if (o == O_SLEEP) { lock(1); PJ.g[G_ASLEEP] = O[o].v; lock(0); }
}
static void press(int b)
{
    idle = 0; char s[64]; if (test >= 0) { test = TESTS - 1; test_t = 9; return; }
    if (b == B_SEL) { sel_used = 0; return; }
    if (held[B_SEL]) { sel_used = 1; if (b == B_START) quit = 1; return; }
    if (menu && about) { if (b == B_UP || b == B_DOWN) pick = !pick; if (b == B_A) site(pick); if (b == B_B) about = 0; return; }
    if (menu) {
        if (b == B_UP) row = (row + M_COUNT - 1) % M_COUNT; if (b == B_DOWN) row = (row + 1) % M_COUNT; if (b == B_B) { menu = 0; opts(1); }
        if ((b == B_LEFT || b == B_RIGHT || b == B_A) && row < O_COUNT) change(row, b == B_LEFT ? -1 : 1);
        if (b == B_A && row == M_TEST) { menu = 0; opts(1); test_step(); } if (b == B_A && row == M_UPDATE) update(1); if (b == B_A && row == M_ABOUT) about = 1, pick = 0; if (b == B_A && row == M_LINK) site(0); if (b == B_A && row == M_QUIT) quit = 1; return; }
    switch (b) {
        case B_UP: cury = (cury + 1) % H; curt = 3; break; case B_DOWN: cury = (cury + H - 1) % H; curt = 3; break; case B_LEFT: curx = (curx + W - 1) % W; curt = 3; break; case B_RIGHT: curx = (curx + 1) % W; curt = 3; break;
        case B_A: lock(1); sing(curx, cury, 95); lock(0); hit(curx, cury, colour(), 3); curt = 3; break;
        case B_B: frozen = !frozen; printf("freeze %d\n", frozen); say(frozen ? "FROZEN" : "MOVING AGAIN"); break;
        case B_X: piece(); say("NEW PIECE"); break; case B_Y: mood((O[O_MOOD].v + 1) % MOODS); say(n_mood[O[O_MOOD].v]); break;
        case B_L1: case B_R1: change(O_LOOK, b == B_L1 ? -1 : 1); say(look_name[O[O_LOOK].v]); break;
        case B_L2: case B_R2: change(O_LEAD, 1); snprintf(s, sizeof s, "%s LEAD%s", n_lead[O[O_LEAD].v], O[O_LEAD].v ? "" : "S"); say(s); break;
        case B_START: paused = !paused; volto = paused ? 0 : 1; say(paused ? "PAUSE ||" : "PLAY >"); break; }
}
static void button(int b, int down) { if (b < 0 || held[b] == down) return; if (down) press(b); held[b] = down; if (!down && b == B_SEL && !sel_used) { if (menu && about) { about = 0; return; } menu = !menu; idle = 0; printf("menu %s\n", menu ? "open" : "shut"); if (!menu) opts(1); } }
static int gc_btn(int b) { if (ANDROID_) { if (b <= SDL_CONTROLLER_BUTTON_Y) { static const int m[] = { B_A, B_B, B_X, B_Y }; return b < 0 ? -1 : m[b]; } }      /* pads for Android have A at the bottom */
    switch (b) { case SDL_CONTROLLER_BUTTON_DPAD_UP: return B_UP; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return B_DOWN; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return B_LEFT; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return B_RIGHT; case SDL_CONTROLLER_BUTTON_B: return B_A; case SDL_CONTROLLER_BUTTON_A: return B_B; case SDL_CONTROLLER_BUTTON_Y: return B_X; case SDL_CONTROLLER_BUTTON_X: return B_Y; case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return B_L1; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return B_R1; case SDL_CONTROLLER_BUTTON_BACK: return B_SEL; case SDL_CONTROLLER_BUTTON_START: return B_START; } return -1; }      /* the same as GROOVE-36 */
static int js_btn(int b) { static const int m[] = { B_A, B_B, B_Y, B_X, B_L1, B_R1, B_L2, B_R2, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_SEL, B_START }; return b >= 0 && b < 14 ? m[b] : -1; }
static int key_btn(int k) { switch (k) { case SDLK_UP: return B_UP; case SDLK_DOWN: return B_DOWN; case SDLK_LEFT: return B_LEFT; case SDLK_RIGHT: return B_RIGHT; case SDLK_x: return B_A; case SDLK_z: return B_B; case SDLK_s: return B_X; case SDLK_a: return B_Y; case SDLK_q: return B_L1; case SDLK_w: return B_R1; case SDLK_1: return B_L2; case SDLK_2: return B_R2; case SDLK_BACKSPACE: return B_SEL; case SDLK_RETURN: return ANDROID_ || tv ? B_A : B_START; case SDLK_SELECT: case SDLK_KP_ENTER: return B_A; case SDLK_AC_BACK: case SDLK_MENU: case SDLK_ESCAPE: return B_SEL; case SDLK_AUDIOPLAY: case SDLK_SPACE: return B_START; } return -1; }      /* the last few: a TV remote */

/* fingers: a touch plays the square under it. Drag one finger: the left stick; two: the right stick */
static struct { SDL_FingerID id; int on, used; float x0, y0, x, y; } fg[2];
static void tap(float x, float y)
{
    const float t = amt(O_TUBE), dx = x / VW - .5f, dy = .5f - y / VH, k = (1 + (dx * dx + dy * dy) * .22f * t) * (1 + .02f * t), c = cell(); const int gx = floorf(dx * k * sw / sh / c + W * .5f), gy = floorf(dy * k / c + H * .5f);      /* the same bend as the picture has */
    if (gx < 0 || gy < 0 || gx >= W || gy >= H) return; curx = gx; cury = gy; press(B_A); curt = 0;
}
static void finger(int what, SDL_FingerID id, float x, float y)      /* what: 0 down, 1 moved, 2 up */
{
    int f = -1; x *= VW; y *= VH; idle = 0; for (int i = 0; i < 2; i++) if (fg[i].on && fg[i].id == id) f = i;
    if (what == 0) {
        if (getenv("GRID_debug") || !access("debug", 0)) printf("touch at %.0f, %.0f of %.0f x %.0f, menu %d, buttons %.1f\n", x, y, VW, VH, menu, bar_t);
        for (int i = 0; i < 2 && f < 0; i++) if (!fg[i].on) f = i; if (f < 0) return; fg[f].id = id; fg[f].on = 1; fg[f].used = 0; fg[f].x0 = fg[f].x = x; fg[f].y0 = fg[f].y = y;
        if (menu && about) { fg[f].used = 1; menu_box(); const int l = floorf((y - box.y) / line_h()) - LINKS; if (x >= box.x && x < box.x + box.w && (l == 0 || l == 1)) site(pick = l); else about = 0; return; } if (menu) { fg[f].used = 1; const int m = menu_at(x, y); if (m >= 0) { row = m; press(B_A); } else if (x < box.x || y < box.y || x > box.x + box.w || y > box.y + box.h) { menu = 0; opts(1); } return; }
        if (bar_t > .2f && y > VH - 76 && y < VH - 20) for (int i = 0; i < 5; i++) if (x >= bar_x(i) - 3 && x < bar_x(i) + 83) { fg[f].used = 1; bar_t = 5; if (i == 0) { menu = 1; row = 0; } else press(i == 1 ? B_Y : i == 2 ? B_R1 : i == 3 ? B_X : B_B); return; }
        bar_t = 5; if (paused) press(B_START); else tap(x, y); return; }
    if (f < 0) return; fg[f].x = x; fg[f].y = y;
    if (what == 2) { fg[f].on = 0; if (fg[!f].on) fg[!f].used = 1; }      /* the finger that stays down does nothing more */
    for (int i = 0; i < 4; i++) stick[i] = 0;
    float dx = 0, dy = 0; int n = 0; for (int i = 0; i < 2; i++) if (fg[i].on && !fg[i].used) { dx += fg[i].x - fg[i].x0; dy += fg[i].y - fg[i].y0; n++; }
    if (n) { bar_t = 5; stick[n * 2 - 2] = cl(dx / n / 110, -1, 1); stick[n * 2 - 1] = cl(dy / n / 110, -1, 1); }
}
static void events(void)
{
    SDL_Event e; while (SDL_PollEvent(&e)) switch (e.type) {
        case SDL_QUIT: quit = 1; break;
        case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) { int w, h, a = W, b = H; SDL_GL_GetDrawableSize(win, &w, &h); if (w > 0 && h > 0 && (w != sw || h != sh)) { sw = w; sh = h; printf("screen now %d x %d\n", sw, sh); targets(); grid_size(&w, &h); if (w != a || h != b) grid_new(); } } break;      /* the phone was turned, or the window changed shape */
        case SDL_RENDER_DEVICE_RESET: printf("the graphics were thrown away: making them again\n"); gl_things(); break;
        case SDL_APP_WILLENTERBACKGROUND: opts(1); memset(fg, 0, sizeof fg); memset(stick, 0, sizeof stick); break;
        case SDL_FINGERDOWN: case SDL_FINGERMOTION: case SDL_FINGERUP: if (touch_ui) finger(e.type == SDL_FINGERDOWN ? 0 : e.type == SDL_FINGERMOTION ? 1 : 2, e.tfinger.fingerId, e.tfinger.x, e.tfinger.y); break; case SDL_KEYDOWN: if (!e.key.repeat) button(key_btn(e.key.keysym.sym), 1); break; case SDL_KEYUP: button(key_btn(e.key.keysym.sym), 0); break;
        case SDL_JOYDEVICEADDED: { const int i = e.jdevice.which; if (SDL_IsGameController(i)) { if ((ANDROID_ || !gc) && (gc = SDL_GameControllerOpen(i))) printf("controller: %s\n", SDL_GameControllerName(gc)); } else if (!js && (js = SDL_JoystickOpen(i))) printf("joystick without a mapping: %s, %d buttons\n", SDL_JoystickName(js), SDL_JoystickNumButtons(js)); break; }
        case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP: button(gc_btn(e.cbutton.button), e.type == SDL_CONTROLLERBUTTONDOWN); break;
        case SDL_CONTROLLERAXISMOTION: { const float v = e.caxis.value / 32767.f; if (e.caxis.axis < 4) stick[e.caxis.axis] = v; else button(e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? B_L2 : B_R2, v > .4f); break; }
        case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP: if (!gc) button(js_btn(e.jbutton.button), e.type == SDL_JOYBUTTONDOWN); break;
        case SDL_JOYAXISMOTION: if (!gc && e.jaxis.axis < 4) stick[e.jaxis.axis] = e.jaxis.value / 32767.f; break;
        case SDL_JOYHATMOTION: if (!gc) { const int h = e.jhat.value; button(B_UP, !!(h & SDL_HAT_UP)); button(B_DOWN, !!(h & SDL_HAT_DOWN)); button(B_LEFT, !!(h & SDL_HAT_LEFT)); button(B_RIGHT, !!(h & SDL_HAT_RIGHT)); } break; }
}

/* ---------------------------------------------------------------- one picture's worth of life */
static void step(float d)
{
    static int warm_; float *s[4] = { &L[0], &L[1], &R[0], &R[1] };
    for (int i = 0; i < 4; i++) { float a = fabsf(stick[i]), v = a < .2f ? 0 : cl((a - .2f) / .8f, 0, 1) * (stick[i] < 0 ? -1 : 1); if (i & 1) v = -v; if (v) idle = 0; const float k = fabsf(v) > fabsf(*s[i]) || v * *s[i] < 0 ? 8 : v ? 3 : .2f; *s[i] += (v - *s[i]) * cl(d * k, 0, 1); }      /* let go, and it drifts back over some seconds */
    struct { int t, note; } e[64]; int n; char ch[24]; static char was[24]; const int lead = O[O_LEAD].v;
    lock(1); PJ.g[G_ABUSY] = lead ? 0 : cl(60 + L[1] * (L[1] > 0 ? 64 : 52), 4, 127); PJ.g[G_BPM] = cl(mood_look[O[O_MOOD].v][K_BPM] + R[0] * (R[0] > 0 ? 50 : 32), 28, 150); PJ.g[G_SHIMMER] = cl(R[1] * 90, 0, 110); PJ.g[G_FREEZE] = frozen; EV.cx = L[0]; EV.sx = L[0] * (L[0] < 0 ? .55f : .3f); EV.sy = R[1] > .1f ? -R[1] : 0;
    n = nev; memcpy(e, ev, sizeof e); nev = 0; memcpy(ch, amb_chord, sizeof ch); const int on = EV.playing, pos = amb_loop[0].pos;
    if (!paused && !frozen) for (int i = 0; i < nsong; i++) if (song[i].wait-- == 0) { sing(song[i].x, song[i].y, 55 + ri(30)); fl[at(song[i].x, song[i].y)] = .8f; } lock(0);
    if (!on) { printf("sleep timer: goodnight\n"); quit = 1; }
    if (strcmp(ch, was)) { strcpy(was, ch); static const int pc[7] = { 9, 11, 0, 2, 4, 5, 7 }; int k = 0; for (const char *q = ch; *q && k < 4; q++) if (*q >= 'A' && *q <= 'G') chd[k++] = (pc[*q - 'A'] + (q[1] == '#')) / 12.f; }
    static int waspos; if (pos != waspos) { waspos = pos; if (!paused && !frozen) tock(); }
    { static float ut; if ((ut -= d) < 0 && menu) ut = .2f, update(0); }
    said_t -= d; curt -= d; if (!fg[0].on) bar_t -= d; menu_in += ((menu ? 1 : 0) - menu_in) * cl(d * 8, 0, 1); if (paused) return;
    for (int i = 0; i < n; i++) { const float c = colour(); if (e[i].t == T_SYN2) hit(cl((e[i].note - 48) / 40.f, 0, .999f) * W, ri(H), c, 2); else if (e[i].t == T_SYN1) { bass = 1; const int x = ri(W), y = ri(H); for (int k = 0; k < 4; k++) hit(x + k % 2, y + k / 2, c, 0); if (now_[K_RIP] > .5f) rip[nrip++ & 3] = (struct Rip) { x + .5f, y + .5f, .01f }; } else for (int k = 0; k < 3; k++) hit(ri(W), ri(H), c + .15f, 0); }
    look_step(now_, O[O_MOOD].v, warm_ ? cl(d * .9f, 0, 1) : 1); warm_ = 1; const float dd = d * (1 + R[0] * .7f); static float life; T += dd; bass *= expf(-d / 2.2f); bt += (btto - bt) * cl(d * 22, 0, 1); btto *= expf(-d * 4.5f); for (int i = 0; i < 8; i++) ring[i][2] += dd * 2.1f, ring[i][3] *= expf(-dd * .42f); lit += ((.95f + L[0] * (L[0] < 0 ? .65f : .35f)) - lit) * cl(d * 5, 0, 1); hue += (mood_look[O[O_MOOD].v][K_HUE] + (root - 9) * .06f + chd[0] * .25f + (float)fmod(T * .004, 1000) - hue) * cl(d * .6f, 0, 1);
    if (!frozen && (life += dd * (1 + L[1] * (L[1] > 0 ? 1.6f : .75f))) > mood_look[O[O_MOOD].v][K_SLOW]) { life = 0; live(); }
    for (int k = 0; k < 4; k++) if (rip[k].r > 0) { rip[k].r += dd * 3.2f; for (int i = 0; i < W * H; i++) { const float q = fabsf(hypotf(i % W - rip[k].x, i / W - rip[k].y) - rip[k].r); if (q < .8f) fl[i] = fmaxf(fl[i], .8f * (1 - q / .8f) * expf(-rip[k].r * .16f)); } if (rip[k].r > 40) rip[k].r = 0; }      /* rings that run outwards from a gong */
    for (int i = 0; i < W * H; i++) { const float w = al[i] ? .72f + .28f * sinf(fmod(T, 6283.185) * .7f + i * 2.3f) : 0; en[i] += (w - en[i]) * cl(d * (al[i] ? 2.6f : .9f), 0, 1); fl[i] *= expf(-d * 2.4f); }
    idle += d; if (O[O_WANDER].v && idle > 240 && !frozen && (away += d) > 240) { away = 0; const int k = ri(4); if (k == 0) change(O_LOOK, 1); else if (k == 1) mood(ri(MOODS)); else piece(); } if (idle < 1) away = 0;
}

int main(int argc, char **argv)
{
    int windowed = ANDROID_, frames = 0; const char *shot = 0; for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "--window")) windowed = 1; if (!strcmp(argv[i], "--phone")) touch_ui = 1; if (!strcmp(argv[i], "--tv")) tv = 1; if (!strcmp(argv[i], "--size") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &sw, &sh); if (!strcmp(argv[i], "--shot") && i + 2 < argc) frames = atoi(argv[++i]), shot = argv[++i]; }      /* for testing: --shot N FILE, a picture after N frames; --size 1080x2400; --phone or --tv, to act like one */
#ifdef __ANDROID__
    if (SDL_AndroidGetInternalStoragePath() && !chdir(SDL_AndroidGetInternalStoragePath())) freopen("log.txt", "w", stdout); tv = SDL_IsAndroidTV(); touch_ui = !tv;
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1"); SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
#endif
    if (touch_ui) SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    setvbuf(stdout, 0, _IOLBF, 0); printf("Living Grid %s\n", VERSION); srand(getenv("SEED") ? atoi(getenv("SEED")) : time(0)); opts(0); O[O_LOOK].v = ri(LOOKS); O[O_MOOD].v = ri(MOODS); md[0] = ri(97); mt[0] = turn(); for (int i = 0; i < O_COUNT; i++) { char k[32]; snprintf(k, sizeof k, "GRID_%s", O[i].key); if (getenv(k)) O[i].v = abs(atoi(getenv(k))) % O[i].n; }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) { printf("SDL: %s\n", SDL_GetError()); return 1; }
    if (!gl_init(windowed)) return 1;
    audio_lock = lock; amb_heard = heard; project_new(); eng_init(); PJ.g[G_AMB] = 1; PJ.g[G_ADRUM] = 0; PJ.g[G_APACE] = 1; PJ.g[G_ASLEEP] = 0; PJ.g[G_AMOOD] = O[O_MOOD].v; root = ri(12); PJ.g[G_ROOT] = root; amb_new(rand()); eng_play(0); grid_new(); if (getenv("SHOW")) menu = 1, about = getenv("SHOW")[0] == 'a'; if (getenv("QUALITY")) { quality = atoi(getenv("QUALITY")); targets(); }
    SDL_AudioSpec want = { .freq = SR, .format = AUDIO_S16SYS, .channels = 2, .samples = 1024, .callback = audio_cb }, got; adev = SDL_OpenAudioDevice(0, 0, &want, &got, 0); if (!adev) { printf("sound: %s\n", SDL_GetError()); say("NO SOUND DEVICE"); } else { a_len = got.samples; printf("sound: %d Hz, buffer %d, %s\n", got.freq, a_len, SDL_GetCurrentAudioDriver()); SDL_PauseAudioDevice(adev, 0); char m_[64]; snprintf(m_, sizeof m_, "%s, %s", look_name[O[O_LOOK].v], n_mood[O[O_MOOD].v]); say(!first ? m_ : touch_ui ? "SETTINGS: TOUCH, THEN MENU" : tv ? "SETTINGS: PRESS BACK" : "SETTINGS: PRESS SELECT"); said_t = first ? 9 : 5; if (touch_ui) bar_t = said_t; printf("starts with %s%s\n", m_, first ? ", and says where the settings are" : ""); if (first && !shot) opts(1); first = 0; }
    Uint64 last = SDL_GetPerformanceCounter(); const double fr = SDL_GetPerformanceFrequency(); float since = 0; int nf = 0, warm = 0;
    while (!quit) {
        events(); const Uint64 now = SDL_GetPerformanceCounter(); const double real = (now - last) / fr; last = now; const float d = cl(real, .001f, .1f);
        if (++warm > 30) { t_frame += real; t_n++; if (real > t_worst) t_worst = real; if (real > .025) t_slow++; since += real; }
        step(d); draw(d);
        if (shot && ++nf == frames) { unsigned char *b = malloc(sw * sh * 4); gReadPixels(0, 0, sw, sh, GL_RGBA, GL_UNSIGNED_BYTE, b); FILE *f = fopen(shot, "wb"); if (f) { fprintf(f, "P6 %d %d 255\n", sw, sh); for (int y = sh - 1; y >= 0; y--) for (int x = 0; x < sw; x++) fwrite(b + (y * sw + x) * 4, 1, 3, f); fclose(f); } free(b); quit = 1; }
        SDL_GL_SwapWindow(win);
        if (test >= 0) { if ((test_t += real) > 5) test_step(); }
        else { slow_for = real > .022 ? slow_for + real : slow_for > 0 ? slow_for - real * .5f : 0; if (warm > 120 && slow_for > 4 && quality < 2) { log_line("too slow"); quality++; slow_for = 0; targets(); lookq[O[O_LOOK].v] = quality + 1; } if (since > (warm < 4000 ? 10 : 120)) { since = 0; log_line("running"); } }      /* often at first, then every two minutes, so the card is not kept busy */
    }
    if (!shot) opts(1); log_line("at the end"); volto = 0; if (adev && !shot) SDL_Delay(350); if (adev) SDL_CloseAudioDevice(adev); SDL_Quit(); if (u_again) { fflush(stdout); execl("./livinggrid", "./livinggrid", (char *)0); } return 0;
}
