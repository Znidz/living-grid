/* still.h : see still.c. GPL-3.0-or-later. */
#ifndef STILL_H
#define STILL_H
extern void (*amb_heard)(int t, int note, int vel);      /* told of every note the two still moods play */
extern int still_song;                                  /* 1 in GROOVE-36, where the moods follow the song: its key and scale, its mutes and its levels */
void still_clear(void); void still_new(uint32_t seed); void still_step(void); void still_render(float *L, float *R, float *rev, int n);
void amb_play(int note, int vel);
#endif
