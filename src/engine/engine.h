/* GROOVE-36 - engine.h : the song data and the sound engine. GPL-3.0-or-later.
 *
 * The program is split in two halves:
 *   engine.c  makes sound. It knows nothing about screens or buttons.
 *   main.c    draws the screens and reads the buttons. It edits "Project".
 * They share one Project: the screen side changes it, the engine reads it. */
#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>

#define SR       44100
#define NDRUM    8              /* tracks 0-7  : drums / samples            */
#define T_SYN1   8              /* track  8    : synth 1                    */
#define T_SYN2   9              /* track  9    : synth 2                    */
#define T_NOISE  10             /* track  10   : noise                      */
#define NTRK     11
#define NPAT     32
#define NSTEP    64
#define NSONG    64
#define ACCENT_VEL 115           /* steps this loud count as accents      */
#define NPREV    1              /* one extra sample slot to preview files   */

/* Every sound setting of a track. The table PI[] (engine.c) describes them. */
enum { P_TUNE, P_START, P_REVERSE, P_CHOKE,
       P_OSC1, P_OSC2, P_INTERVAL, P_DETUNE, P_MIX, P_SUB, P_PW, P_GLIDE, P_COLOUR,
       P_ENGINE, P_SIDWAVE, P_SIDMOD, P_CHIP, P_HIT, P_PWM, P_PWMRATE, P_ARP, P_ARPSPD, P_ACWAVE, P_ACCENT, P_DIST,
       P_BWAVE, P_BSWEEP, P_BSWTIME, P_BJUMP, P_BJTIME, P_BFM, P_BRATIO, P_BWARB, P_BWSPD, P_BREP, P_CHAOS,
       P_RAVE, P_CHORD, P_DOUBLE, P_WIDTH, P_ARPRATE, P_ARPWAY, P_ARPOCT, P_ARPGATE, P_ARPSWELL,
       P_BRK, P_SLICES, P_BARS, P_FIT, P_RUN,
       P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE,
       P_VCF, P_CUTOFF, P_RESO, P_FENV, P_FDECAY, P_DRIVE, P_CRUSH,
       P_LWAVE, P_LRATE, P_LDEPTH, P_LDEST, P_DELAY, P_REVERB,
       P_LEVEL, P_PAN, P_COUNT };

/* Settings of the whole project. */
enum { G_DTIME, G_DFB, G_DTONE, G_DPING, G_DWOB, G_DLEVEL,
       G_RSIZE, G_RDAMP, G_RPRE, G_RWIDTH, G_RLOCUT, G_RLEVEL,
       G_FILTER, G_DRIVE, G_COMP, G_DUCK, G_CRUSH, G_VOLUME,
       G_BPM, G_SWING, G_STEPS, G_SCALE, G_ROOT, G_CLICK,
       G_GLON, G_GLTO, G_GLAUTO, G_GLMIX,
       G_EVON, G_EVERY, G_EVNOTE, G_EVSOUND, G_EVSTRAY,
       G_AMB, G_AMOOD, G_ABUSY, G_APACE, G_ADRUM, G_ASLEEP, G_SHIMMER, G_FREEZE, G_COUNT };

enum { F_NUM, F_PCT, F_SIGNED, F_SEMI, F_HZ, F_TIME, F_ENUM, F_PAN, F_DECAY };

typedef struct { const char *name; int16_t min, max, def; uint8_t fmt; const char *const *names; const char *help; } ParamInfo;
extern const ParamInfo PI[P_COUNT], GI[G_COUNT];

typedef struct {
    uint8_t on;                 /* 1 = play a note here                     */
    uint8_t note;               /* MIDI note; 60 = a drum's normal pitch    */
    uint8_t vel;                /* 1..127                                   */
    uint8_t len;                /* synth, noise: length in steps            */
    uint8_t slide;              /* synth: glide here from the last note     */
    uint8_t prob;               /* chance to play, percent                  */
    uint8_t ratch;              /* 1..4 quick repeats inside the step       */
    uint8_t cut;                /* break tracks: which slice, from 0        */
    uint8_t rev;                /* break tracks: play it backwards          */
} Step;

/* The glitch effects: one lane each, run in this order. */
enum { L_RETRIG, L_TAPE, L_REVERSE, L_SHUFFLE, L_STRETCH, L_GATE, L_CRUSH, L_FILTER, NLANE };
#define NLP 4                    /* settings per lane; the last one is always MIX */
extern const char *const lane_name[NLANE], *const lane_help[NLANE];
extern const ParamInfo LI[NLANE][NLP];

typedef struct { Step s[NTRK][NSTEP]; uint8_t len;
                 uint8_t gl[NLANE][16];   /* glitch blocks: length in steps where one starts, else 0 */
               } Pattern;

typedef struct {
    Pattern pat[NPAT];
    int16_t p[NTRK][P_COUNT];
    int16_t g[G_COUNT];
    int16_t lp[NLANE][NLP];     /* settings of the glitch lanes             */
    uint8_t mute[NTRK], solo[NTRK];
    int8_t  song[NSONG];        /* pattern numbers, -1 = end                */
    uint8_t songmode;
    char    smp[NDRUM][256];    /* sample file of each drum track           */
} Project;

typedef struct { float *d; int frames, ch; float rate;      /* rate: file rate / SR */
                 int cut[33];        /* for breaks: where 32 equal pieces begin, moved onto the nearest hit */
                 float beats;        /* how long the loop is, as far as we can tell */
                 uint8_t view[184];  /* its outline, to draw */
               } Sample;

typedef struct {                /* what the screen may look at / ask for    */
    volatile int playing, pos, pat, songpos, queued;   /* queued: next pattern or -1 */
    volatile float meter[NTRK], mL, mR;
    volatile float sx, sy;      /* stick: DJ filter, delay throw / stutter  */
    volatile float cx, cy;      /* stick: cutoff and resonance of track ltrk */
    volatile float lx, ly;      /* stick: LFO depth and pitch of track ltrk */
    volatile int ltrk;
    uint8_t lock[NTRK];         /* tracks that dice and evolve leave alone  */
    volatile int glive;         /* glitch lanes held by hand, one bit each  */
    volatile int glnow;         /* glitch lanes sounding now                */
    volatile float sleep_left;  /* seconds, <0 = no timer                   */
    volatile int scope_w; float scope[1024];
} EngineView;

extern Project PJ;
extern EngineView EV;

void eng_init(void);
void eng_reset_fx(void);
void eng_render(float *out, int frames);                 /* interleaved stereo */
/* Hold the audio lock while calling these. */
void eng_play(int songmode);
void eng_stop(void);
void eng_trigger(int track, int note, int vel, float seconds);
void eng_set_sample(int slot, Sample s);                 /* 0-7, NDRUM = preview; frees the old one */
void eng_preview(void);
void eng_cut(int track, int slice, int rev);             /* the slice the next trigger plays */
int  is_break(int track);
int  brk_slices(int track);                              /* 8, 16 or 32 */
float brk_steps(int track);                              /* length of the break in steps */
const Sample *eng_sample(int slot);
float eng_song_seconds(void);

/* glitch.c */
void glitch_reset(void);
void glitch_clear(void);                                 /* and forget everything it has heard */
void glitch_step(int step);                              /* a new step begins */
float glitch_run(float *L, float *R, int n);             /* returns how wet the sound is, 0..1 */

/* evolve.c */
typedef struct { int len, pos; uint8_t dot[64]; } AmbLoop; /* for the picture: dot = a note lives here */
extern AmbLoop amb_loop[4];
extern char amb_chord[24];
void evo_reset(void);                                    /* forget all changes */
void evo_step(int step);
const Step *eng_cell(int pat, int t, int k);             /* the step as it sounds now */
int  evo_changes(int pat);
int  evo_key(int *root);                                 /* the key changes are made in: returns the scale, sets the root */
int  key_fits(int t, int note);                          /* does all that this synth plays on the note fit the key? */
int  evo_key_guessed(void);                              /* 1 = worked out from the notes, not from the setting */
int  key_near(int note);                                 /* the closest note in that key */
void evo_keep(void);                                     /* write the changes into the song */
void evo_params(int16_t dst[NTRK][P_COUNT]);
void amb_new(uint32_t seed);
void amb_step(void);
void amb_render(float *L, float *R, float *rev, int n);
/* engine.c, for the two files above */
#define E_RAVE  4                                         /* the engine that plays oldskool.c */
#define ARP_KEY 9                                         /* from here on, chords made of notes of the key */
extern const int8_t arps[11][4]; extern const uint8_t arpn[11];
int  chord_of(int t, int kind, int note, int *out);      /* the notes of a chord on this note; returns how many */
void eng_voice(int t, int note, int vel, int gate, int slide);
int  eng_audible(int t);
float eng_step_len(void);
/* song.c */
void preset_to(int16_t *p, int t, int i);

void defaults_to(int16_t *p, int t);
void track_defaults(int t);
int  track_has(int t, int p);
int  snap_key(int scale, int root, int note, int dir);
int  snap_in(int scale, int note, int dir);
int  scale_snap(int note, int dir);                      /* next allowed note */
#endif
