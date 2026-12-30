/* GROOVE-36 - song.h : presets, demo songs, dice, files. GPL-3.0-or-later. */
#ifndef SONG_H
#define SONG_H
#include "engine.h"
#define MAXFOLD 256
#define MAXFILE 1024
typedef struct { char path[256], name[64]; } Entry;
extern void (*audio_lock)(int on);                       /* set by main.c */

void step_default(int t, Step *s);
void project_new(void);
enum { NDEMO = 10 };
extern const char *const demo_name[NDEMO];
void project_demo(int n);

int  preset_count(int t);
const char *preset_name(int t, int i);
void preset_apply(int t, int i);
int  preset_next(int t, int i);                          /* the one that comes after i when browsing */

void dice_pattern(int t, int density, int amount);       /* density, amount: 0..100 */
void dice_sound(int t, int amount);
const char *dice_bleep(int t);                           /* a new random bleep; returns its kind */
void dice_fx(int amount);
void dice_glitch(int density, int amount);
void dice_kit(const uint8_t *locked);

int  scan_folders(Entry *out, int max);
int  scan_files(const char *dir, Entry *out, int max);
int  load_sample(int slot, const char *path);            /* 0 = could not read it */
int  load_kit(const char *dir);                          /* number of tracks filled */
void reload_samples(void);
int  is_loop(const char *path);                          /* does the name say loop, break or BPM? */
void track_name(int t, char *out);                       /* up to 9 letters */

int  project_save(const char *path);
int  project_load(const char *path);
int  export_wav(const char *path, void (*progress)(float));
#endif
