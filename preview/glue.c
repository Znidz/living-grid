/* Glue for the browser preview: GROOVE-36's engine, with every ambient note reported to the picture. GPL-3.0-or-later. */
#include "engine.h"
#include "song.h"
#include "dsp.h"
#include "still.h"
#include "../src/moods.h"
#include "../src/warmth.h"
#include "../src/prism.h"
#include <string.h>
void eng_voice(int t, int note, int vel, int gate, int slide);
static float out[2 * 4096]; static int ev[4 * 64]; static int nev;
void demo_voice(int t, int note, int vel, int gate, int slide)
{ if (nev < 64) { int *e = ev + 4 * nev++; e[0] = t; e[1] = note; e[2] = vel; e[3] = gate; } eng_voice(t, note, vel, gate, slide); }
static void heard(int t, int note, int vel) { if (nev < 64) { int *e = ev + 4 * nev++; e[0] = t; e[1] = note; e[2] = vel; e[3] = 0; } }
#define X(n) __attribute__((export_name(#n)))
X(init) void init_(int seed, int mood) { amb_heard = heard; project_new(); eng_init(); PJ.g[G_AMB] = 1; PJ.g[G_AMOOD] = mood; PJ.g[G_ADRUM] = 0; PJ.g[G_APACE] = 1; PJ.g[G_BPM] = 84; PJ.g[G_ABUSY] = 60; amb_new(seed); eng_play(0); }
X(render) float *render(int n) { nev = 0; eng_render(out, n); warmth(out, n); return out; }
X(events) int *events(void) { return ev; }
X(count) int count(void) { return nev; }
X(setg) void setg(int k, int v) { static const int m[] = { G_AMOOD, G_ABUSY, G_FREEZE, G_SHIMMER, G_ROOT, G_DLEVEL, G_APACE, G_BPM }; PJ.g[m[k]] = v; }
X(stick) void stick(float cx, float sx, float sy) { EV.cx = cx; EV.sx = sx; EV.sy = sy; }
static float now_[K_N];
X(look) float *look(int mood, float k) { look_step(now_, mood, k); return now_; }
X(piece) void piece(int s) { amb_new(s); }
X(play) void play(int note, int vel) { amb_play(note, vel); }
X(chordname) char *chordname(void) { return amb_chord; }
X(loops) AmbLoop *loops(void) { return amb_loop; }
static float pin[20 + 1024];
X(prismin) float *prismin(void) { return pin; }                 /* four beams, then how alive each square is */
X(prism) int prism(int w, int h, int few) { return prism_light(pin, pin + 20, w, h, few); }
X(prismout) float *prismout(void) { return prism_v; }
