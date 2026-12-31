/* GROOVE-36 - engine.c : sequencer, sampler, synths, noise, filters, LFOs, effects. GPL-3.0-or-later. */
#include "engine.h"
#include "oldskool.h"
#include "dsp.h"
#include "x0x/rx_acid.h"         /* the 303 voice: ReplicantX0X by DanimanX, MIT licence */
#include <math.h>
#include <stdlib.h>
#include <string.h>


Project PJ; EngineView EV;

/* ------------------------------------------------------------------ settings */
static const char *const nOnOff[] = {"OFF","ON"};
static const char *const nOsc[]   = {"SAW","SQUARE","TRI","SINE","PULSE"};
static const char *const nVcf[]   = {"OFF","LOW 12","LOW 24","BAND","HIGH"};
static const char *const nLw[]    = {"SINE","TRI","SAW DN","SAW UP","SQUARE","RANDOM"};
static const char *const nLd[]    = {"OFF","CUTOFF","PITCH","VOLUME","PAN","PULSE W"};
static const char *const nCol[]   = {"WHITE","PINK","BROWN","DIGITAL","METAL","DUST"};
static const char *const nLr[]    = {"4 BARS","2 BARS","1 BAR","1/2","1/4","1/8 D","1/8","1/8 T","1/16","1/16 T","1/32",
                                     "0.1 HZ","0.2 HZ","0.5 HZ","1 HZ","2 HZ","4 HZ","6 HZ","10 HZ","20 HZ","50 HZ"};
static const char *const nDt[]    = {"1/32","1/16 T","1/16","1/8 T","1/16 D","1/8","1/4 T","1/8 D","1/4","1/4 D","1/2"};
static const char *const nEng[]   = {"ANALOG","SID","303","BLEEP","RAVE"};
static const char *const nRav[]   = {"PIANO","PLUCK","ORGAN","RAVE STAB","ORCH HIT","HOOVER","CHOIR","DUB SIREN"};
static const char *const nBw[]    = {"SINE","TRI","SQUARE","SAW"};
static const char *const nAcw[]   = {"SAW","SQUARE"};
static const char *const nDist[]  = {"OFF","RAT","TUBE","HARD","FUZZ","FOLD"};
static const char *const nSid[]   = {"TRI","SAW","PULSE","NOISE","TRI+PUL","SAW+PUL","TRI+SAW"};
static const char *const nMod[]   = {"OFF","RING","SYNC","BOTH"};
static const char *const nChip[]  = {"6581","8580"};
static const char *const nArp[]   = {"OFF","OCTAVE","FIFTH","MINOR","MAJOR","MINOR 7","MAJOR 7","SUS 4","DIM","IN KEY","IN KEY 7"};
static const char *const nArr[]   = {"CHIP","1/32","1/16 T","1/16","1/8 T","1/8","1/4"};
static const char *const nWay[]   = {"UP","DOWN","UP-DOWN","ZIGZAG","ROLLING","PEDAL","RANDOM"};
static const char *const nDbl[]   = {"OFF","LOW","HIGH","BOTH"};
static const char *const nSlc[]   = {"8","16","32"};
static const char *const nBar[]   = {"AUTO","1 BAR","2 BARS","4 BARS","8 BARS"};
static const char *const nFit[]   = {"PITCH","STRETCH","OFF"};
static const char *const nCh[]    = {"OFF","A","B","C"};
static const char *const nSc[]    = {"ALL","MINOR","MAJOR","MIN PENTA","MAJ PENTA","DORIAN","PHRYGIAN","BLUES"};
static const char *const nRoot[]  = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

static const char *const nGto[]   = {"DRUMS","SYNTHS","ALL"};
static const char *const nEvery[] = {"HALF BAR","BAR","2 BARS","4 BARS","8 BARS"};
static const char *const nMood[]  = {"CALM","DARK","SPACE","RAIN","MACHINE","PACIFIC","TAPES","8-BIT","NEW AGE","DUB","GAMELAN","NIGHT DRIVE","LOST BROADCAST","JUNGLE DAWN","DEEP SEA","MODULAR","RADIOPHONIC","DAWN CASSETTE"};
static const char *const nPace[]  = {"2 BARS","4 BARS","8 BARS","16 BARS"};
static const char *const nAdr[]   = {"OFF","SPARSE","PATTERN"};
static const char *const nSleep[] = {"OFF","15 MIN","30 MIN","60 MIN"};

const ParamInfo PI[P_COUNT] = {
 [P_TUNE]={"TUNE",-24,24,0,F_SEMI,0,"PITCH OF THE SOUND IN SEMITONES"}, [P_START]={"START",0,120,0,F_PCT,0,"SKIP THE BEGINNING OF THE SAMPLE"},
 [P_REVERSE]={"REVERSE",0,1,0,F_ENUM,nOnOff,"PLAY THE SAMPLE BACKWARDS"}, [P_CHOKE]={"CHOKE",0,3,0,F_ENUM,nCh,"TRACKS IN THE SAME GROUP CUT EACH OTHER OFF"},
 [P_OSC1]={"OSC 1",0,4,0,F_ENUM,nOsc,"WAVE SHAPE OF THE FIRST OSCILLATOR"}, [P_OSC2]={"OSC 2",0,4,0,F_ENUM,nOsc,"WAVE SHAPE OF THE SECOND OSCILLATOR"},
 [P_INTERVAL]={"INTERVAL",-24,24,0,F_SEMI,0,"OSC 2 PITCH AGAINST OSC 1. 7 = A FIFTH, 12 = AN OCTAVE"}, [P_DETUNE]={"DETUNE",0,127,20,F_PCT,0,"SPREADS THE TWO OSCILLATORS APART: FATTER"},
 [P_MIX]={"OSC MIX",0,127,64,F_PCT,0,"0 = ONLY OSC 1, 100 = ONLY OSC 2"}, [P_SUB]={"SUB",0,127,0,F_PCT,0,"A SINE WAVE ONE OCTAVE BELOW"},
 [P_PW]={"PULSE W",5,122,64,F_PCT,0,"WIDTH OF THE PULSE WAVE"}, [P_GLIDE]={"GLIDE",0,127,50,F_TIME,0,"SLIDE TIME, ON STEPS THAT HAVE SLIDE"},
 [P_COLOUR]={"COLOUR",0,5,0,F_ENUM,nCol,"KIND OF NOISE. DIGITAL AND METAL FOLLOW THE NOTE"},
 [P_ENGINE]={"ENGINE",0,4,0,F_ENUM,nEng,"ANALOG = TWO OSCILLATORS, SID = C64, 303 = ACID, BLEEP = SILLY NOISES, RAVE = OLD SAMPLER"},
 [P_BWAVE]={"WAVE",0,3,0,F_ENUM,nBw,"THE BASIC TONE"}, [P_BSWEEP]={"SWEEP",-64,64,0,F_NUM,0,"PITCH STARTS THIS MANY SEMITONES AWAY AND SLIDES HOME"},
 [P_BSWTIME]={"SWEEP TIME",0,127,40,F_TIME,0,"HOW LONG THE SLIDE TAKES"}, [P_BJUMP]={"JUMP",-24,24,0,F_SEMI,0,"PITCH HOPS PART WAY THROUGH, LIKE PICKING UP A COIN"},
 [P_BJTIME]={"JUMP AT",0,127,40,F_TIME,0,"WHEN THE HOP HAPPENS"}, [P_BFM]={"FM",0,127,0,F_PCT,0,"ONE TONE SHAKES ANOTHER: FROM BELL TO ROBOT TO NOISE"},
 [P_BRATIO]={"FM RATIO",1,32,8,F_NUM,0,"4, 8, 12, 16 SOUND TUNEFUL. OTHERS CLANG"}, [P_BWARB]={"WARBLE",0,127,0,F_PCT,0,"FAST VIBRATO: BIRDS AND BUBBLES"},
 [P_BWSPD]={"WARB SPEED",0,127,60,F_PCT,0,"SPEED OF THE WARBLE"}, [P_BREP]={"REPEAT",0,127,0,F_PCT,0,"RESTARTS THE BLEEP OVER AND OVER. HIGHER = FASTER"},
 [P_CHAOS]={"CHAOS",0,127,0,F_PCT,0,"EVERY NOTE COMES OUT DIFFERENT. HIGHER = STRANGER"},
 [P_ACWAVE]={"303 WAVE",0,1,0,F_ENUM,nAcw,"SAW = BRIGHT AND BUZZY, SQUARE = HOLLOW AND RUBBERY"},
 [P_ACCENT]={"ACCENT",0,127,90,F_PCT,0,"HOW HARD ACCENTED STEPS HIT. A STEP IS ACCENTED AT VELOCITY 115 OR MORE"},
 [P_DIST]={"DIST",0,5,0,F_ENUM,nDist,"DISTORTION PEDAL AFTER THE 303. DRIVE SETS HOW MUCH"},
 [P_SIDWAVE]={"SID WAVE",0,6,2,F_ENUM,nSid,"THE CHIP'S WAVES. TWO AT ONCE GIVES A THIN, HOLLOW SOUND"},
 [P_SIDMOD]={"RING/SYNC",0,3,0,F_ENUM,nMod,"RING = METALLIC (NEEDS TRI). SYNC = TEARING. INTERVAL TUNES IT"},
 [P_CHIP]={"CHIP",0,1,0,F_ENUM,nChip,"6581 = OLD, DARK, GRITTY FILTER. 8580 = LATER, CLEAN"},
 [P_HIT]={"NOISE HIT",0,6,0,F_NUM,0,"BURST OF NOISE AT THE START, IN 1/50 SECONDS. FOR SID DRUMS"},
 [P_PWM]={"PWM",0,127,0,F_PCT,0,"SWEEPS THE PULSE WIDTH: THE CLASSIC MOVING C64 SOUND"},
 [P_PWMRATE]={"PWM RATE",0,127,40,F_PCT,0,"SPEED OF THE PULSE WIDTH SWEEP"},
 [P_ARP]={"ARP",0,10,0,F_ENUM,nArp,"PLAYS A CHORD ONE NOTE AT A TIME. IN KEY = WHATEVER FITS YOUR SONG"},
 [P_ARPSPD]={"ARP TIME",1,12,1,F_NUM,0,"ONLY FOR ARP RATE CHIP. 1 = FASTEST (50 NOTES A SECOND), 12 = SLOW"},
 [P_RAVE]={"SOUND",0,7,0,F_ENUM,nRav,"THE SOUNDS OF 1991. RAVE STAB AND ORCH HIT ARE A WHOLE MINOR CHORD ON EVERY NOTE"},
 [P_CHORD]={"CHORD",0,10,0,F_ENUM,nArp,"ONE STEP PLAYS A WHOLE CHORD. IN KEY = WHATEVER FITS YOUR SONG"},
 [P_DOUBLE]={"DOUBLE",0,3,0,F_ENUM,nDbl,"ADDS THE SAME NOTE AN OCTAVE BELOW, ABOVE, OR BOTH: BIGGER"},
 [P_WIDTH]={"WIDTH",0,127,64,F_PCT,0,"SPREADS THE NOTES BETWEEN LEFT AND RIGHT"},
 [P_ARPRATE]={"ARP RATE",0,6,0,F_ENUM,nArr,"IN TIME WITH THE BEAT. USE LONG STEPS. CHIP = VERY FAST, LIKE A C64"},
 [P_ARPWAY]={"ARP ORDER",0,6,0,F_ENUM,nWay,"WHICH WAY IT RUNS THROUGH THE NOTES"},
 [P_ARPOCT]={"OCTAVES",1,4,1,F_NUM,0,"HOW FAR UP THE ARPEGGIO CLIMBS"},
 [P_ARPGATE]={"ARP GATE",5,127,108,F_PCT,0,"LENGTH OF EACH NOTE. LOW = SHORT AND SPIKY"},
 [P_ARPSWELL]={"SWELL",0,127,0,F_PCT,0,"THE ARPEGGIO RISES AND SINKS OVER EIGHT BARS"},
 [P_BRK]={"BREAK",0,1,0,F_ENUM,nOnOff,"CUTS A DRUM LOOP INTO SLICES. EACH STEP THEN PICKS A SLICE"},
 [P_SLICES]={"SLICES",0,2,1,F_ENUM,nSlc,"HOW MANY PIECES THE LOOP IS CUT INTO"},
 [P_BARS]={"LOOP LEN",0,4,0,F_ENUM,nBar,"HOW LONG THE LOOP IS. AUTO WORKS IT OUT. CHANGE IT IF THE SPEED IS WRONG"},
 [P_FIT]={"FIT",0,2,0,F_ENUM,nFit,"FOLLOWS THE TEMPO: PITCH = LIKE A RECORD, STRETCH = KEEPS THE PITCH"},
 [P_RUN]={"RUN ON",0,1,1,F_ENUM,nOnOff,"ON = THE LOOP PLAYS ON UNTIL THE NEXT STEP. OFF = JUST THE ONE SLICE"},
 [P_ATTACK]={"ATTACK",0,127,0,F_TIME,0,"TIME TO FADE IN"}, [P_DECAY]={"DECAY",0,127,70,F_TIME,0,"TIME TO FALL AFTER THE START"},
 [P_SUSTAIN]={"SUSTAIN",0,127,80,F_PCT,0,"LEVEL WHILE THE NOTE IS HELD"}, [P_RELEASE]={"RELEASE",0,127,35,F_TIME,0,"TIME TO FADE AFTER THE NOTE ENDS"},
 [P_VCF]={"VCF TYPE",0,4,0,F_ENUM,nVcf,"THE FILTER: WHICH FREQUENCIES GET THROUGH"}, [P_CUTOFF]={"CUTOFF",0,127,100,F_HZ,0,"WHERE THE FILTER STARTS TO CUT"},
 [P_RESO]={"RESONANCE",0,127,20,F_PCT,0,"EMPHASIS AT THE CUTOFF. HIGH = SQUELCHY"}, [P_FENV]={"ENV AMT",-64,64,0,F_SIGNED,0,"HOW FAR EACH NOTE SWEEPS THE FILTER"},
 [P_FDECAY]={"ENV DECAY",0,127,60,F_TIME,0,"HOW LONG THAT SWEEP TAKES"}, [P_DRIVE]={"DRIVE",0,127,0,F_PCT,0,"DISTORTION, AFTER THE FILTER"},
 [P_CRUSH]={"CRUSH",0,127,0,F_PCT,0,"LOWERS THE SAMPLE RATE AND BITS: LO-FI"},
 [P_LWAVE]={"LFO WAVE",0,5,0,F_ENUM,nLw,"SHAPE OF THE SLOW WOBBLE"}, [P_LRATE]={"LFO RATE",0,20,4,F_ENUM,nLr,"SPEED: IN TIME WITH THE BEAT, OR FREE (HZ)"},
 [P_LDEPTH]={"LFO DEPTH",0,127,0,F_PCT,0,"HOW STRONG THE WOBBLE IS"}, [P_LDEST]={"LFO TO",0,5,1,F_ENUM,nLd,"WHAT THE LFO MOVES"},
 [P_DELAY]={"DELAY",0,127,0,F_PCT,0,"HOW MUCH GOES TO THE DELAY"}, [P_REVERB]={"REVERB",0,127,0,F_PCT,0,"HOW MUCH GOES TO THE REVERB"},
 [P_LEVEL]={"LEVEL",0,127,96,F_PCT,0,"VOLUME OF THE TRACK"}, [P_PAN]={"PAN",-64,64,0,F_PAN,0,"LEFT OR RIGHT"},
};
const ParamInfo GI[G_COUNT] = {
 [G_DTIME]={"DLY TIME",0,10,7,F_ENUM,nDt,"ECHO SPACING, IN TIME WITH THE BEAT"}, [G_DFB]={"FEEDBACK",0,120,55,F_PCT,0,"HOW MANY ECHOES"},
 [G_DTONE]={"DLY TONE",0,127,70,F_PCT,0,"LOWER = EACH ECHO GETS DARKER"}, [G_DPING]={"PING-PONG",0,1,1,F_ENUM,nOnOff,"ECHOES BOUNCE LEFT AND RIGHT"},
 [G_DWOB]={"WOBBLE",0,127,10,F_PCT,0,"TAPE-LIKE PITCH WOBBLE"}, [G_DLEVEL]={"DLY LEVEL",0,127,90,F_PCT,0,"VOLUME OF THE ECHOES"},
 [G_RSIZE]={"RVB SIZE",0,127,80,F_PCT,0,"SMALL ROOM TO HUGE HALL"}, [G_RDAMP]={"DAMPING",0,127,50,F_PCT,0,"HIGHER = DARKER TAIL"},
 [G_RPRE]={"PRE-DELAY",0,127,10,F_PCT,0,"GAP BEFORE THE REVERB, UP TO 120 MS"}, [G_RWIDTH]={"WIDTH",0,127,127,F_PCT,0,"MONO TO WIDE STEREO"},
 [G_RLOCUT]={"LOW CUT",0,127,40,F_PCT,0,"KEEPS THE BASS OUT OF THE REVERB"}, [G_RLEVEL]={"RVB LEVEL",0,127,80,F_PCT,0,"VOLUME OF THE REVERB"},
 [G_FILTER]={"DJ FILTER",-64,64,0,F_SIGNED,0,"LEFT = LOW PASS, RIGHT = HIGH PASS. ALSO ON THE LEFT STICK"}, [G_DRIVE]={"DRIVE",0,127,20,F_PCT,0,"WARMTH ON THE WHOLE MIX"},
 [G_COMP]={"COMPRESS",0,127,40,F_PCT,0,"EVENS OUT AND GLUES THE MIX"}, [G_DUCK]={"DUCKING",0,127,40,F_PCT,0,"THE KICK PUSHES THE SYNTHS DOWN: PUMPING"},
 [G_CRUSH]={"CRUSH",0,127,0,F_PCT,0,"OLD-SAMPLER GRIT ON THE WHOLE MIX"}, [G_VOLUME]={"VOLUME",0,127,100,F_PCT,0,"MASTER VOLUME"},
 [G_BPM]={"TEMPO",40,240,120,F_NUM,0,"BEATS PER MINUTE"}, [G_SWING]={"SWING",0,75,0,F_NUM,0,"DELAYS EVERY SECOND STEP. 0 = STRAIGHT"},
 [G_STEPS]={"STEPS",1,4,1,F_NUM,0,"LENGTH OF THIS PATTERN IN BARS"}, [G_SCALE]={"SCALE",0,7,1,F_ENUM,nSc,"KEEPS THE SYNTH NOTES IN A SCALE"},
 [G_ROOT]={"KEY",0,11,9,F_ENUM,nRoot,"ROOT NOTE OF THE SCALE"}, [G_CLICK]={"CLICK",0,1,0,F_ENUM,nOnOff,"METRONOME"},
 [G_GLON]={"GLITCH",0,1,1,F_ENUM,nOnOff,"SWITCHES ALL GLITCHES OFF OR ON. B DOES THE SAME ON THIS SCREEN"},
 [G_GLTO]={"APPLIES TO",0,2,0,F_ENUM,nGto,"WHICH TRACKS GET GLITCHED"},
 [G_GLAUTO]={"AUTO",0,127,0,F_PCT,0,"DROPS IN GLITCHES BY ITSELF WHILE YOU PLAY. HIGHER = MORE OFTEN"},
 [G_GLMIX]={"GLITCH MIX",0,127,127,F_PCT,0,"HOW MUCH GLITCH AGAINST THE CLEAN SOUND"},
 [G_EVON]={"EVOLVE",0,1,0,F_ENUM,nOnOff,"SLOWLY CHANGES THE PATTERN AS IT PLAYS. YOUR ORIGINAL IS KEPT SAFE"},
 [G_EVERY]={"EVERY",0,4,1,F_ENUM,nEvery,"HOW OFTEN SOMETHING CHANGES"},
 [G_EVNOTE]={"NOTES",0,127,50,F_PCT,0,"HOW MANY STEPS CHANGE AT A TIME"},
 [G_EVSOUND]={"SOUNDS",0,127,60,F_PCT,0,"HOW FAR FILTERS, PAN AND EFFECTS WANDER"},
 [G_EVSTRAY]={"STRAY",5,127,60,F_PCT,0,"HOW FAR FROM YOUR ORIGINAL IT MAY GET BEFORE IT TURNS BACK"},
 [G_AMB]={"AMBIENT",0,1,0,F_ENUM,nOnOff,"MAKES SLOW MUSIC BY ITSELF, IN THE KEY SET ON EFFECTS"},
 [G_AMOOD]={"MOOD",0,17,0,F_ENUM,nMood,"THE SOUNDS AND THE CHARACTER"},
 [G_ABUSY]={"BUSY",0,127,55,F_PCT,0,"HOW MANY NOTES"},
 [G_APACE]={"CHORDS",0,3,1,F_ENUM,nPace,"HOW LONG EACH CHORD LASTS"},
 [G_ADRUM]={"DRUMS",0,2,0,F_ENUM,nAdr,"SPARSE = A FEW SOFT HITS. PATTERN = YOUR OWN BEAT UNDERNEATH"},
 [G_ASLEEP]={"SLEEP",0,3,0,F_ENUM,nSleep,"FADES OUT AND STOPS AFTER THIS LONG. COUNTS WHILE IT PLAYS"},
 [G_SHIMMER]={"SHIMMER",0,127,0,F_PCT,0,"THE REVERB CLIMBS IN OCTAVES. WORKS ON ANY SONG"},
 [G_FREEZE]={"FREEZE",0,1,0,F_ENUM,nOnOff,"HOLDS THE REVERB FOREVER, LIKE A PHOTOGRAPH OF THE SOUND"},
};

int track_has(int t, int p)
{
    if (p >= P_VCF) return 1;
    if (p == P_ATTACK || p == P_DECAY) return 1;
    if (t < NDRUM) return p <= P_CHOKE || (p >= P_BRK && p <= P_RUN);
    if (p == P_SUSTAIN || p == P_RELEASE) return 1;
    if (t == T_NOISE) return p == P_COLOUR || p == P_TUNE;
    return (p >= P_OSC1 && p <= P_GLIDE) || (p >= P_ENGINE && p <= P_ARPSWELL);
}

void track_defaults(int t) { defaults_to(PJ.p[t], t); }
void defaults_to(int16_t *p, int t)
{
    for (int i = 0; i < P_COUNT; i++) p[i] = PI[i].def;
    if (t < NDRUM) { p[P_DECAY] = 127; if (t == 4 || t == 5) p[P_CHOKE] = 1; }
    else if (t < T_NOISE) { p[P_VCF] = 2; p[P_CUTOFF] = 60; p[P_FENV] = 25; p[P_LEVEL] = 80; }
    else { p[P_VCF] = 4; p[P_CUTOFF] = 90; p[P_DECAY] = 40; p[P_SUSTAIN] = 0; p[P_LEVEL] = 70; }
}

static const uint16_t scales[8] = { 0xFFF, 0x5AD, 0xAB5, 0x4A9, 0x295, 0x6AD, 0x5AB, 0x4E9 };
int scale_snap(int n, int dir) { return snap_in(PJ.g[G_SCALE], n, dir); }
int snap_in(int scale, int n, int dir) { return snap_key(scale, PJ.g[G_ROOT], n, dir); }
int snap_key(int scale, int root, int n, int dir)
{
    const uint16_t m = scales[scale];
    for (int i = 0; i < 12 && !((m >> ((n + 120 - root) % 12)) & 1); i++) n += dir;
    return n < 12 ? 12 : n > 108 ? 108 : n;
}

/* ------------------------------------------------------------------ voices */
/* Settings are read through TP. Normally that is the song itself; with evolve or ambient on it is a
 * copy that evolve.c keeps changing, so the song is never touched. */
static int16_t live_p[NTRK][P_COUNT]; static int16_t (*TP)[P_COUNT] = PJ.p;
typedef struct {
    int on, stage;               /* envelope: 0 attack, 1 decay/sustain, 2 release, 3 quick fade (choke) */
    float env, vel, fenv;
    double pos;                  /* sampler: position in the file */
    int cut, rev, brk, piece; double from, to, rd; float join[2], was[2];      /* break: slice, its ends in the file; STRETCH: piece, place in it, and what smooths the joins */
    float last[2], res[2];       /* what sounded last, and its fading remainder: no click when a hit cuts off the one before */
    float note, target;          /* synth: current and wanted pitch */
    float ph1, ph2, ph3;
    int gate;                    /* samples until note off; <0 = none */
    Svf f[2][2];
    float lfo, lrnd, hold[2], hcnt;
    float nb[3], nhold, nph; uint32_t lfsr;
    float lev;                   /* smoothed level */
    uint32_t acc, acc2, nreg; int arp_t, arp_i, hit; float pwph;    /* SID and arpeggio */
    int bt; float br[4];         /* bleep: time since the start, and this note's luck */
    int rat_left, rat_gap, rat_t, rat_note, rat_vel, rat_gate;
    int ck[4], ckn;              /* the chord in the key, for the fast arpeggio */
    int ar_on, ar_i, ar_note, ar_vel, ar_div, ar_idle; double ar_left, ar_t, ar_at;      /* the arpeggiator: samples left, samples to its next note, steps since it began */
} Voice;
static Voice V[NTRK + NPREV];
static rx_acid_voice acid[2];    /* one for each synth track */
#define ISOS(t) (((t) == T_SYN1 || (t) == T_SYN2) && TP[t][P_ENGINE] == E_RAVE)      /* oldskool.c */
#define IS303(t) (((t) == T_SYN1 || (t) == T_SYN2) && TP[t][P_ENGINE] == 2)
static Sample smp[NDRUM + NPREV];
static float duck;

const Sample *eng_sample(int i) { return &smp[i]; }
void eng_set_sample(int i, Sample s) { V[i < NDRUM ? i : NTRK].on = 0; free(smp[i].d); smp[i] = s; }

int is_break(int t) { return t < NDRUM && PJ.p[t][P_BRK] && smp[t].d; }
int brk_slices(int t) { return 8 << PJ.p[t][P_SLICES]; }
static float brk_beats(int t) { static const float b[5] = { 0, 4, 8, 16, 32 }; const int k = PJ.p[t][P_BARS]; return k ? b[k] : smp[t].beats > 0 ? smp[t].beats : 4; }
float brk_steps(int t) { return brk_beats(t) * 4; }
void eng_cut(int t, int cut, int rev) { V[t].cut = cut; V[t].rev = rev; }

const int8_t arps[11][4] = { {0}, {0,12}, {0,7,12}, {0,3,7}, {0,4,7}, {0,3,7,10}, {0,4,7,11}, {0,5,7}, {0,3,6}, {0}, {0} };      /* the last two follow the key: chord_of */
const uint8_t arpn[11] = { 1, 2, 3, 3, 3, 4, 4, 3, 3, 1, 1 };

int chord_of(int t, int kind, int note, int *o)                /* in the key: every other note of the scale, from this one */
{
    (void)t; if (kind < ARP_KEY) { for (int i = 0; i < arpn[kind]; i++) o[i] = note + arps[kind][i]; return arpn[kind]; }
    int root; const int sc = evo_key(&root), n = kind == ARP_KEY ? 3 : 4; o[0] = note;
    for (int i = 1; i < n; i++) o[i] = snap_key(sc, root, snap_key(sc, root, o[i - 1] + 1, 1) + 1, 1);
    return n;
}
/* The order of the arpeggio: which of len notes comes at place n. of = notes in the chord. The orders are X3 Wrapper's. */
static int arp_order(int way, unsigned n, int of, int oct)
{
    static const int8_t zig[4] = { 0, 2, 1, 3 }, roll[8] = { 0, 1, 2, 0, 1, 2, 0, 3 }; const int len = of * oct;
    switch (way) {
    case 1: return len - 1 - n % len;
    case 2: { if (len < 2) return 0; const int m = n % (2 * len - 2); return m < len ? m : 2 * len - 2 - m; }
    case 3: if (of < 4) { const int m = n % len; return m % 2 ? (m + 1 < len ? m + 1 : m) : m ? m - 1 : 0; } return zig[n % 4] + 4 * (n / 4 % oct);
    case 4: if (of < 4) { const int a = n / 4 % oct * of, m = n % 4; return a + (m == 3 ? 0 : m % of); } return roll[n % 8] + 4 * (n / 8 % oct);
    case 5: return n % 2 ? 0 : n / 2 % len;
    case 6: return rnd() % len;
    default: return n % len; }
}

static void voice_start(int t, int note, int vel, int gate, int slide)
{
    Voice *v = &V[t];
    const int16_t *p = TP[t < NTRK ? t : 0];
    v->vel = vel / 127.f; v->vel *= v->vel * .5f + .5f;
    if (t < NDRUM || t == NTRK) {
        const Sample *s = &smp[t < NDRUM ? t : NDRUM];
        if (!s->d) return;
        const int prev = t == NTRK;
        if (v->on) for (int i = 0; i < 2; i++) v->res[i] += v->last[i];
        v->note = v->target = note; v->pos = prev ? 0 : p[P_START] / 127.0 * s->frames; v->brk = 0;
        if (!prev && p[P_BRK]) { const int n = 8 << p[P_SLICES], k = v->cut % n;
            v->brk = 1; v->from = s->cut[k * 32 / n]; v->to = s->cut[(k + 1) * 32 / n]; if (v->rev ^ p[P_REVERSE]) { v->brk = -1; v->pos = v->to - 2; } else v->pos = v->from;
            v->piece = v->brk > 0 ? k * 32 / n : (k + 1) * 32 / n - 1; v->rd = 0; v->was[0] = v->was[1] = 0; }
        if (!prev && p[P_CHOKE]) for (int i = 0; i < NDRUM; i++)
            if (i != t && TP[i][P_CHOKE] == p[P_CHOKE] && V[i].on) V[i].stage = 3;
        if (t == 0) duck = 1;
        v->gate = -1;
    } else {
        if (ISOS(t)) {                                         /* a step can be a whole chord, and notes ring on over each other */
            const int16_t *p = TP[t]; const int b = t - T_SYN1, in = p[P_RAVE]; int c[4], n = chord_of(t, p[P_ARP] ? 0 : p[P_CHORD], note, c); const float w = p[P_WIDTH] / 64.f, x = vel / 127.f;
            if (p[P_ARP]) os_bus_note(b, in, note, x, (v->ar_on ? v->ar_i % 2 ? .45f : -.45f : 0) * w, gate);
            else for (int i = 0; i < n; i++) os_bus_note(b, in, c[i], x * (i == n - 1 ? 1 : .86f), n > 1 ? clampf((i * .12f - .18f) * w, -.9f, .9f) : 0, gate);
            if (p[P_DOUBLE] & 1) os_bus_note(b, in, note - 12, x * .9f, clampf(-.15f * w, -.9f, .9f), gate * 1.3f);
            if (p[P_DOUBLE] & 2) os_bus_note(b, in, c[n - 1] + 12, x * .72f, clampf(.2f * w, -.9f, .9f), gate);
            v->note = v->target = note; v->gate = -1; v->on = 1; v->stage = 1; v->fenv = v->vel = 1; v->arp_t = v->arp_i = 0; if (p[P_ARP] >= ARP_KEY) v->ckn = chord_of(t, p[P_ARP], note, v->ck); return; }
        if (t != T_NOISE) os_bus_clear(t - T_SYN1);
        v->gate = gate; v->target = note; if (p[P_ARP] >= ARP_KEY) v->ckn = chord_of(t, p[P_ARP], note, v->ck);
        if (IS303(t)) { rx_acid_voice *a = &acid[t - T_SYN1];
            if (!(slide && v->on && v->stage < 2)) rx_acid_all_notes_off(a);
            rx_acid_note_on(a, note, vel >= ACCENT_VEL ? 127 : 80);
            a->stack_note[0] = note; a->stack_n = 1; v->vel = .9f; }
        if (slide && v->on && v->stage < 2) return;            /* legato: only the pitch moves */
        v->note = note;
    }
    v->on = 1; v->stage = 0; v->fenv = 1; v->arp_t = v->arp_i = 0; v->bt = 0; for (int i = 0; i < 4; i++) v->br[i] = frnd(); v->hit = TP[t < NTRK ? t : 0][P_HIT] * (SR / 50);
    if (t < NDRUM || t == NTRK) v->env = 0;
}

/* ---- the arpeggiator: one long step becomes a run of notes in time with the beat */
static const float arp_steps[7] = { 0, .5f, 2/3.f, 1, 4/3.f, 2, 4 };
static int arp_synced(int t) { return (t == T_SYN1 || t == T_SYN2) && TP[t][P_ARP] && TP[t][P_ARPRATE]; }
static double swung(double x)                                  /* where step x lies, in samples: every second step comes late */
{
    const double sw = PJ.g[G_SWING] / 100. * .66, two = floor(x / 2), m = x - two * 2; return (two * 2 + (m < 1 ? m * (1 + sw) : 1 + sw + (m - 1) * (1 - sw))) * SR * 15. / PJ.g[G_BPM];
}
static double arp_span(int t, double from, double len) { const int r = TP[t][P_ARPRATE]; return r == 2 || r == 4 ? len * SR * 15. / PJ.g[G_BPM] : swung(from + len) - swung(from); }
static void arp_play(int t, int slide)
{
    Voice *v = &V[t]; const int16_t *p = TP[t]; int c[4]; const int of = chord_of(t, p[P_ARP], v->ar_note, c), k = arp_order(p[P_ARPWAY], v->ar_i, of, p[P_ARPOCT]);
    int note = c[k % of] + 12 * (k / of); while (note > 98) note -= 12;
    const double len = arp_steps[p[P_ARPRATE]] / v->ar_div, gap = arp_span(t, v->ar_at, len);
    static float swell[2]; float *s = &swell[t - T_SYN1]; if ((*s += len / 128) >= 1) *s -= 1;                                  /* eight bars: up and down again */
    const float down = p[P_ARPSWELL] / 127.f * .58f * (.5f + .5f * cosf(2 * PI_F * *s)), beat = fmod(v->ar_at + .01, 4) < .02 ? 12 : 0; const int vel = clampf((v->ar_vel + beat) * (1 - down), 1, 127);
    voice_start(t, note, v->ar_vel < ACCENT_VEL && vel >= ACCENT_VEL ? ACCENT_VEL - 1 : vel, gap * p[P_ARPGATE] / 127, slide);
    v->ar_at += len; v->ar_t += gap; v->ar_i++;
}
static void arp_begin(int t, int note, int vel, double len, int at, int slide, int div)
{
    Voice *v = &V[t]; const int on = (v->ar_on ? v->ar_left < 64 : v->ar_idle < 64) && v->ar_note == note;       /* straight on from the same note: the run carries on */
    if (!on) v->ar_i = 0;
    v->ar_on = 1; v->ar_note = note; v->ar_vel = vel; v->ar_div = div; v->ar_left = len; v->ar_t = 0; v->ar_at = at; arp_play(t, slide);
}
static void arp_run(int t, int n)
{
    Voice *v = &V[t]; if (!v->ar_on) { if (v->ar_idle < SR) v->ar_idle += n; return; }
    v->ar_t -= n; v->ar_left -= n;
    if (v->ar_left < 1 || !arp_synced(t)) { v->ar_on = 0; v->ar_idle = 0; return; }
    if (v->ar_t < 1 && v->ar_left > 64) arp_play(t, 0);
}

void eng_trigger(int t, int note, int vel, float sec)
{
    if (t < NTRK && arp_synced(t)) { const float s = SR * 120.f / PJ.g[G_BPM]; arp_begin(t, note, vel, s, 0, 0, 1); return; }      /* long enough to hear it run */
    voice_start(t, note, vel, (int)(sec * SR), 0);
}
void eng_preview(void) { V[NTRK].on = 0; voice_start(NTRK, 60, 110, 0, 0); }

static const float lfo_beats[11] = { 16, 8, 4, 2, 1, .75f, .5f, 1/3.f, .25f, 1/6.f, .125f };
static const float lfo_hz[10] = { .1f, .2f, .5f, 1, 2, 4, 6, 10, 20, 50 };

static void lfo_run(int t, int n)
{
    Voice *v = &V[t]; const int r = TP[t][P_LRATE];
    v->lfo += n * (r < 11 ? PJ.g[G_BPM] / (60.f * lfo_beats[r]) : lfo_hz[r - 11]) / SR;
    if (v->lfo >= 1) { v->lfo -= (int)v->lfo; v->lrnd = frnd(); }
}

/* ---- SID-style voice, after the chip's published behaviour: 24-bit phase counters, 12-bit waves cut
 * straight from their bits, a 23-bit noise register, ring modulation and hard sync from a second
 * oscillator. It runs at four times the sample rate and is averaged down to keep aliasing low. */
static inline float sid_wave(Voice *v, int w, uint32_t pw, int ring)
{
    const uint32_t a = v->acc, saw = a >> 12, pul = saw >= pw ? 0xFFF : 0;
    const uint32_t msb = (ring ? a ^ v->acc2 : a) & 0x800000, tri = ((msb ? ~a : a) >> 11) & 0xFFF;
    uint32_t o;
    switch (w) {
    case 0: o = tri; break;
    case 1: o = saw; break;
    case 2: o = pul; break;
    case 3: { const uint32_t r = v->nreg;
        o = ((r >> 20 & 1) << 11) | ((r >> 18 & 1) << 10) | ((r >> 14 & 1) << 9) | ((r >> 11 & 1) << 8)
          | ((r >> 9 & 1) << 7) | ((r >> 5 & 1) << 6) | ((r >> 2 & 1) << 5) | ((r & 1) << 4); break; }
    case 4: o = tri & pul; break;
    case 5: o = saw & pul; break;
    default: o = tri & saw;
    }
    return (int)o * (1 / 2048.f) - 1;
}
static void sid_render(Voice *v, const int16_t *p, float *L, int n, float note, float pw)
{
    const float k = 16777216.f / (SR * 4);
    const uint32_t d1 = clampf(440 * powf(2, (note - 69) / 12), 0, 12000) * k;
    const uint32_t d2 = clampf(440 * powf(2, (note + p[P_INTERVAL] - 69) / 12), 0, 12000) * k;
    const uint32_t ipw = clampf(pw, .02f, .98f) * 4095; const int ring = p[P_SIDMOD] & 1, sync = p[P_SIDMOD] & 2;
    if (!v->nreg) v->nreg = 0x7FFFF8;
    for (int i = 0; i < n; i++) {
        const int hit = v->hit > 0; if (hit) v->hit--;
        const int w = hit ? 3 : p[P_SIDWAVE]; const uint32_t d = hit ? 0x60000 : d1;
        float s = 0;
        for (int o = 0; o < 4; o++) {
            const uint32_t was = v->acc, was2 = v->acc2;
            v->acc = (v->acc + d) & 0xFFFFFF; v->acc2 = (v->acc2 + d2) & 0xFFFFFF;
            if (sync && !hit && !(was2 & 0x800000) && (v->acc2 & 0x800000)) v->acc = 0;
            if (!(was & 0x80000) && (v->acc & 0x80000)) v->nreg = ((v->nreg << 1) | ((v->nreg >> 22 ^ v->nreg >> 17) & 1)) & 0x7FFFFF;
            s += sid_wave(v, w, ipw, ring);
        }
        const float y = s * (w >= 4 ? .22f : .13f); v->nb[0] += (y - v->nb[0]) * .002f; L[i] = y - v->nb[0];   /* keep it centred */
    }
}

/* ---- the bleep and bloop engine: one tone that sweeps, hops, warbles and repeats, with a second tone for FM */
static void bleep_render(Voice *v, const int16_t *p, float *L, int n, float note)
{
    const float ch = p[P_CHAOS] / 127.f, *r = v->br;
    const float rep = p[P_BREP] ? .5f * powf(.03f, p[P_BREP] / 127.f) * (1 + ch * r[3] * .6f) : 0;       /* seconds a turn */
    float t = (float)v->bt / SR; const float t0 = t; if (rep > 0) t = fmodf(t, rep);
    const float sweep = p[P_BSWEEP] + ch * r[0] * 36, stime = time_of(p[P_BSWTIME]) * .3f * powf(4, ch * r[1]);
    float nt = note + sweep * expf(-t / stime);
    if (p[P_BJUMP] && t > time_of(p[P_BJTIME])) nt += p[P_BJUMP];
    const int hop = roundf(ch * r[2] * 12), at = v->target + hop;        /* chaos hops to other notes of the key */
    nt += (hop ? key_near(at) - v->target : 0) + p[P_BWARB] / 127.f * 9 * sinf(2 * PI_F * fmodf(t0 * (2 + p[P_BWSPD] * p[P_BWSPD] * .004f), 1));
    const float d1 = clampf(440 * powf(2, (nt - 69) / 12), 10, 14000) / SR, d2 = clampf(d1 * p[P_BRATIO] / 8.f, 0, .45f);
    const float fm = p[P_BFM] * p[P_BFM] / 16129.f * 1.6f * (1 + ch * r[1]) * (.35f + .65f * v->env);
    const float dip = rep > 0 ? fminf(1, fminf(t * 400, (rep - t) * 400 + .05f)) : 1;    /* a tiny gap between repeats, so they don't click */
    for (int i = 0; i < n; i++) {
        if ((v->ph2 += d2) >= 1) v->ph2 -= 1;
        if ((v->ph1 += d1) >= 1) v->ph1 -= 1;
        float q = v->ph1; if (fm > 0) { q += fm * osc(3, v->ph2, d2, .5f); q -= floorf(q); }
        v->ph3 += (dip - v->ph3) * .05f; if (!(v->ph3 >= 0 && v->ph3 <= 1)) v->ph3 = dip;
        const int w = p[P_BWAVE]; L[i] = osc(w == 0 ? 3 : w == 1 ? 2 : w == 2 ? 1 : 0, q, fm > 0 ? 0 : d1, .5f) * v->ph3 * (w > 1 ? .38f : .6f);
    }
    v->bt += n;
}

static void voice_render(int t, float *L, float *R, int n)     /* adds nothing: writes n samples, before level and pan */
{
    Voice *v = &V[t];
    const int prev = t == NTRK, drum = t < NDRUM || prev, noise = t == T_NOISE;
    static int16_t plain[P_COUNT];
    const int16_t *p = prev ? plain : TP[t];
    if (prev) { plain[P_DECAY] = 127; }

    /* the LFO (lfo_run moves it along) */
    float l = 0; const float ph = v->lfo;
    switch (p[P_LWAVE]) {
    case 0: l = sinf(2 * PI_F * ph); break;
    case 1: l = 1 - 4 * fabsf(ph - .5f); break;
    case 2: l = 1 - 2 * ph; break;
    case 3: l = 2 * ph - 1; break;
    case 4: l = ph < .5f ? 1 : -1; break;
    case 5: l = v->lrnd; break;
    }
    const float dep = clampf(p[P_LDEPTH] / 127.f + (!prev && EV.ltrk == t ? EV.lx : 0), 0, 1); l *= dep;
    const int dest = p[P_LDEST];
    const float lcut = dest == 1 ? l * 48 : 0, lpit = dest == 2 ? l * dep * 12 : 0;
    const float lamp = dest == 3 ? 1 - dep * .5f + l * .5f : 1, lpan = dest == 4 ? l : 0;
    const float lpw = dest == 5 ? l * .45f : 0;
    const int stick = !prev && EV.ltrk == t;
    const float bend = stick ? EV.ly * 12 : 0;

    /* envelope speeds */
    const float att = 1.f / ((p[P_ATTACK] ? time_of(p[P_ATTACK]) : .0007f) * SR);
    const int open = drum && p[P_DECAY] >= 127;
    const float dec = open ? 1 : decay_coef(time_of(p[P_DECAY]) * .35f + .002f);
    const float sus = drum ? 0 : p[P_SUSTAIN] / 127.f;
    const float rel = decay_coef(time_of(p[P_RELEASE]) * .35f + .002f), fade = decay_coef(.004f);

    int stereo = 0;
    float env[CH];
    const int a303 = !prev && IS303(t), os = !prev && ISOS(t);
    if (os) { if (v->stage >= 2) { os_bus_off(t - T_SYN1); v->stage = 1; } for (int i = 0; i < n; i++) env[i] = 1; }       /* each of its notes has an envelope of its own */
    else if (a303) { if (v->gate >= 0 && (v->gate -= n) < 0) { rx_acid_all_notes_off(&acid[t - T_SYN1]); v->stage = 2; }
        if (v->stage == 2 && acid[t - T_SYN1].gate) rx_acid_all_notes_off(&acid[t - T_SYN1]);
        for (int i = 0; i < n; i++) env[i] = 1; }
    else for (int i = 0; i < n; i++) {
        if (v->gate >= 0 && v->gate-- == 0 && v->stage < 2) v->stage = 2;
        if (v->stage == 0) { v->env += att; if (v->env >= 1) { v->env = 1; v->stage = 1; } }
        else if (v->stage == 1) v->env = sus + (v->env - sus) * dec;
        else v->env *= v->stage == 2 ? rel : fade;
        env[i] = v->env;
    }
    if (os) ; else if (a303) { if (!rx_acid_is_active(&acid[t - T_SYN1])) v->on = 0; }
    else if (v->env < .0002f && v->stage > 0) v->on = 0;

    if (drum) {                                                /* sampler */
        const Sample *s = &smp[prev ? NDRUM : t];
        const double inc = s->rate * powf(2, (v->note - 60 + p[P_TUNE] + lpit + bend) / 12);
        stereo = s->ch == 2;
        const int rev = p[P_REVERSE], last = s->frames - 2;
        if (v->brk) {                                          /* a sliced loop */
            const double fit = (double)last / (brk_steps(t) * SR * 15 / PJ.g[G_BPM]);      /* file samples per sample, to last exactly its bars */
            const int st = p[P_FIT] == 1, dir = v->brk; const double go = p[P_FIT] == 2 ? inc : st ? fit : fit * inc / s->rate;
            for (int i = 0; i < n; i++) {
                #define AT(q, c) ({ double z = (q); if (z < 0) z += last; if (z >= last) z -= last; if (z < 0 || z >= last) z = 0; const int k_ = (int)z; const float f_ = z - k_; const float *d_ = s->d + k_ * s->ch; d_[c] + (d_[s->ch + (c)] - d_[c]) * f_; })
                if (st) {                                      /* each of the 32 pieces starts exactly on time, at its real pitch; if it is too short, its tail rocks back and forth */
                    const int k = v->piece, len = s->cut[k + 1] - s->cut[k]; double q = v->rd; const double T = len * .45;
                    if (q > len - 2) { const double m = fmod(q - (len - 2), 2 * T); q = len - 2 - (m < T ? m : 2 * T - m); }
                    if (q < 0) q = 0;
                    const double at = dir > 0 ? s->cut[k] + q : s->cut[k + 1] - 2 - q;
                    for (int c = 0; c < s->ch; c++) { float x = AT(at, c); if (v->rd == 0) v->join[c] = v->was[c] - x; x += v->join[c]; v->join[c] *= .98f; v->was[c] = x; (c ? R : L)[i] = x; }
                    v->rd += inc;
                } else { L[i] = AT(v->pos, 0); if (stereo) R[i] = AT(v->pos, 1); }
                v->pos += go * dir;
                if (st) { if (dir > 0 && v->pos >= s->cut[v->piece + 1]) { v->piece = (v->piece + 1) % 32; v->rd = 0; } else if (dir < 0 && v->pos < s->cut[v->piece] && v->piece > 0) { v->piece--; v->rd = 0; } }
                if (dir > 0) { if (!p[P_RUN] && v->pos >= v->to && v->stage < 3) v->stage = 3; if (v->pos >= last) { v->pos -= last; v->to -= last; } }
                else if (v->pos <= v->from && v->stage < 3) v->stage = 3;
            }
        } else for (int i = 0; i < n; i++) {
            if (v->pos >= last) { v->on = 0; L[i] = R[i] = 0; continue; }
            const double q = rev ? last - v->pos : v->pos;
            const int k = (int)q; const float f = q - k;
            const float *d = s->d + k * s->ch;
            L[i] = d[0] + (d[s->ch] - d[0]) * f;
            if (stereo) R[i] = d[1] + (d[3] - d[1]) * f;
            v->pos += inc;
        }
    } else if (noise) {
        const float hz = 440 * powf(2, (v->note - 69 + p[P_TUNE] + lpit + bend) / 12);
        const float inc = clampf(hz * 16 / SR, 0, 1);
        for (int i = 0; i < n; i++) {
            const float w = frnd(); float x;
            switch (p[P_COLOUR]) {
            case 1: v->nb[0] = .99765f * v->nb[0] + w * .0990460f; v->nb[1] = .963f * v->nb[1] + w * .2965164f;
                    v->nb[2] = .57f * v->nb[2] + w * 1.0526913f; x = (v->nb[0] + v->nb[1] + v->nb[2] + w * .1848f) * .28f; break;
            case 2: v->nb[0] = clampf(v->nb[0] * .995f + w * .06f, -1, 1); x = v->nb[0] * 2.2f; break;
            case 3: v->nph += inc; if (v->nph >= 1) { v->nph -= 1; v->nhold = w; } x = v->nhold; break;
            case 4: v->nph += inc * 2; while (v->nph >= 1) { v->nph -= 1; if (!v->lfsr) v->lfsr = 0x4000;
                        const uint32_t b = (v->lfsr ^ (v->lfsr >> 6)) & 1; v->lfsr = (v->lfsr >> 1) | (b << 14); }
                    x = v->lfsr & 1 ? .7f : -.7f; break;
            case 5: x = (rnd() % 9000) < 1 + hz * .05f ? w * 3 : 0; v->nb[0] = v->nb[0] * .8f + x; x = v->nb[0]; break;
            default: x = w;
            }
            L[i] = x * .7f;
        }
    } else {                                                   /* synth: two oscillators and a sub */
        const float gl = p[P_GLIDE] ? expf(-(float)n / (time_of(p[P_GLIDE]) * .4f * SR)) : 0;
        v->note = v->target + (v->note - v->target) * gl;
        float up = 0; if (p[P_ARP] && !p[P_ARPRATE]) {         /* the fast one, all inside one note */
            if ((v->arp_t += n) >= p[P_ARPSPD] * (SR / 50)) { v->arp_t -= p[P_ARPSPD] * (SR / 50); v->arp_i++; if (p[P_ARPWAY] == 6) v->arp_i = rnd() % 64; }
            const int key = p[P_ARP] >= ARP_KEY && v->ckn, of = key ? v->ckn : arpn[p[P_ARP]], k = arp_order(p[P_ARPWAY] == 6 ? 0 : p[P_ARPWAY], v->arp_i, of, p[P_ARPOCT]); up = (key ? v->ck[k % of] - v->ck[0] : arps[p[P_ARP]][k % of]) + 12 * (k / of); }
        const float nt = v->note + lpit + bend + up, det = p[P_DETUNE] / 127.f * .35f;
        const float d1 = clampf(440 * powf(2, (nt - det - 69) / 12) / SR, 0, .45f);
        const float d2 = clampf(440 * powf(2, (nt + det + p[P_INTERVAL] - 69) / 12) / SR, 0, .45f);
        const float d3 = clampf(440 * powf(2, (nt - 81) / 12) / SR, 0, .45f);
        const float m2 = p[P_MIX] / 127.f, m1 = 1 - m2, ms = p[P_SUB] / 127.f * .8f;
        v->pwph += n * (.05f + p[P_PWMRATE] * p[P_PWMRATE] * .0006f) / SR; if (v->pwph >= 1) v->pwph -= 1;
        const float pw = clampf(p[P_PW] / 127.f + lpw + (2 * fabsf(2 * v->pwph - 1) - 1) * p[P_PWM] / 127.f * .45f, .04f, .96f);
        if (os) { const OsEnv e = { att, dec, sus, rel }; stereo = 1;
            if (!os_bus_render(t - T_SYN1, L, R, n, &e, powf(2, (nt - v->note) / 12))) v->on = 0;
            for (int i = 0; i < n; i++) { L[i] *= .4355f; R[i] *= .4355f; } }                       /* LEVEL 76% is as loud as in X3 Wrapper */
        else if (a303) { rx_acid_voice *a = &acid[t - T_SYN1]; rx_acid_patch q = {{0}};
            q.p[RX_AP_WAVE] = p[P_ACWAVE]; q.p[RX_AP_TUNE] = 12; q.p[RX_AP_RESO] = clampf(p[P_RESO] + (stick ? EV.cy * 90 : 0), 0, 127); q.p[RX_AP_ENVMOD] = p[P_FENV] < 0 ? 0 : p[P_FENV] * 127 / 64;
            q.p[RX_AP_DECAY] = p[P_FDECAY]; q.p[RX_AP_ACCENT] = p[P_ACCENT]; q.p[RX_AP_DIST] = p[P_DIST]; q.p[RX_AP_DRIVE] = p[P_DRIVE]; q.p[RX_AP_TONE] = 76; q.p[RX_AP_DMIX] = 108;
            rx_acid_apply_patch(a, &q);
            a->base_cutoff = 25 + 4475 * powf(clampf(p[P_CUTOFF] + lcut + (stick ? EV.cx * 60 : 0), 0, 127) / 127, 2.857f);
            a->tune_factor = powf(2, (nt - v->note) / 12);     /* arpeggio, LFO and stick */
            for (int i = 0; i < n; i++) L[i] = rx_acid_tick(a) * .62f; }
        else if (p[P_ENGINE] == 1) sid_render(v, p, L, n, nt, pw);
        else if (p[P_ENGINE] == 3) bleep_render(v, p, L, n, nt);
        else
        for (int i = 0; i < n; i++) {
            L[i] = (m1 * osc(p[P_OSC1], v->ph1, d1, pw) + m2 * osc(p[P_OSC2], v->ph2, d2, pw) + (ms > 0 ? ms * osc(3, v->ph3, d3, .5f) : 0)) * .6f;
            if ((v->ph1 += d1) >= 1) v->ph1 -= 1;
            if ((v->ph2 += d2) >= 1) v->ph2 -= 1;
            if ((v->ph3 += d3) >= 1) v->ph3 -= 1;
        }
    }

    /* the filter (VCF) with its own envelope, the LFO and the left stick on the cutoff */
    v->fenv *= expf(-(float)n / ((time_of(p[P_FDECAY]) * .35f + .002f) * SR));
    const float cut = p[P_CUTOFF] + p[P_FENV] * 1.2f * v->fenv + lcut + (stick ? EV.cx * 60 : 0);
    const int type = a303 ? 0 : p[P_VCF] ? p[P_VCF] : stick && EV.cx < -.05f ? 1 : 0;     /* the stick works with the filter off, too */
    const int nc = stereo ? 2 : 1;
    if (type) {
        const int old = !drum && !noise && p[P_ENGINE] == 1 && !p[P_CHIP];
        const float hz = old ? 180 * powf(60, clampf(cut, 0, 127) / 127) : 20 * powf(1000, clampf(cut, 0, 127) / 127), res = clampf(p[P_RESO] / 127.f + (stick ? EV.cy * .7f : 0), 0, 1);
        const SvfC c = svf_coef(hz, 2 - 1.93f * res), c0 = svf_coef(hz, 1.6f - .5f * res);
        const int k = type <= 2 ? 0 : type - 2;
        const float mk = 1 - .35f * res;
        if (old) for (int i = 0; i < n; i++) { const float x = L[i] * 1.7f + .18f; L[i] = (x > 0 ? x / (1 + x * .55f) : x / (1 - x * .2f)) * .75f; }  /* the 6581 bends the signal unevenly */
        for (int q = 0; q < nc; q++) { float *b = q ? R : L;
            for (int i = 0; i < n; i++) {
                float x = svf(&v->f[q][0], &c, b[i] * mk, k);
                if (type == 2) x = svf(&v->f[q][1], &c0, softclip(x), 0);
                b[i] = x;
            } }
    }
    if (p[P_DRIVE] && !a303) { const float g = 1 + p[P_DRIVE] * p[P_DRIVE] * .0014f, o = 1 / sqrtf(g) * 1.1f;
        for (int q = 0; q < nc; q++) { float *b = q ? R : L; for (int i = 0; i < n; i++) b[i] = softclip(b[i] * g) * o; } }
    if (p[P_CRUSH]) { const float st = 1.f / (1 + p[P_CRUSH] * .22f), bits = powf(2, 11 - p[P_CRUSH] * .065f);
        for (int i = 0; i < n; i++) { v->hcnt += st;
            if (v->hcnt >= 1) { v->hcnt -= 1; v->hold[0] = roundf(L[i] * bits) / bits; if (stereo) v->hold[1] = roundf(R[i] * bits) / bits; }
            L[i] = v->hold[0]; if (stereo) R[i] = v->hold[1]; } }

    /* volume envelope and pan */
    const float pan = clampf(p[P_PAN] / 64.f + lpan, -1, 1), gl = pan > 0 ? 1 - pan : 1, gr = pan < 0 ? 1 + pan : 1;
    if (!drum && !noise && p[P_ENGINE] == 1) for (int i = 0; i < n; i++) env[i] = (int)(env[i] * 255 + .5f) / 255.f;      /* the chip's 8-bit envelope */
    for (int i = 0; i < n; i++) {
        const float e = env[i] * v->vel * lamp, a = L[i] * e, b = stereo ? R[i] * e : a;
        L[i] = a * gl; R[i] = b * gr;
        if (drum) { v->last[0] = L[i]; v->last[1] = R[i]; L[i] += v->res[0]; R[i] += v->res[1]; v->res[0] *= .985f; v->res[1] *= .985f; }
    }
}

/* ------------------------------------------------------------------ delay, reverb, master */
#define DLEN 131072
static float dl[2][DLEN]; static int dw; static float dtime, dlp[2], dph;
static const int cl[8] = {1116,1188,1277,1356,1422,1491,1557,1617}, al[4] = {556,441,341,225};
static float cb[2][8][1700], cs[2][8], ab[2][4][600]; static int ci[2][8], ai[2][4];
static float pre[8192]; static int pw_; static float rhp[2];
static Svf mf[2]; static float menv, mduck, djf, mcr[2], mcc;
static float st_buf[2][SR]; static int st_w, st_len, st_pos;   /* stutter */

void eng_reset_fx(void)
{
    glitch_clear();
    for (int t = 0; t < NTRK + NPREV; t++) { V[t].on = V[t].rat_left = 0; V[t].res[0] = V[t].res[1] = 0; V[t].ar_on = 0; V[t].ar_idle = SR; }  os_bus_clear(0); os_bus_clear(1);      /* notes still ringing stop as well */
    memset(dl, 0, sizeof dl); memset(cb, 0, sizeof cb); memset(cs, 0, sizeof cs); memset(ab, 0, sizeof ab);
    memset(pre, 0, sizeof pre); memset(mf, 0, sizeof mf); dlp[0] = dlp[1] = rhp[0] = rhp[1] = menv = duck = 0;
}

static float step_len(void) { return SR * 15.f / PJ.g[G_BPM]; }
static const float dsteps[11] = { .5f, 2/3.f, 1, 4/3.f, 1.5f, 2, 8/3.f, 3, 4, 6, 8 };

static void effects(float *L, float *R, const float *sd, const float *sr, int n)
{
    const int16_t *g = PJ.g;
    float want = dsteps[g[G_DTIME]] * step_len(); if (want > DLEN - 2000) want = DLEN - 2000;
    if (!dtime) dtime = want;
    const float fb = g[G_DFB] / 127.f * 1.02f, dt = .05f + .9f * g[G_DTONE] / 127.f, dv = g[G_DLEVEL] / 127.f, wob = g[G_DWOB] * g[G_DWOB] * .004f;
    const float rf = .7f + .28f * g[G_RSIZE] / 127.f, damp = .05f + .75f * g[G_RDAMP] / 127.f, rv = g[G_RLEVEL] / 127.f * .055f;
    const float wd = g[G_RWIDTH] / 127.f, w1 = .5f + wd * .5f, w2 = .5f - wd * .5f, lc = .001f + .12f * powf(g[G_RLOCUT] / 127.f, 2);
    const int pd = 1 + g[G_RPRE] * 42, frz = g[G_FREEZE];
    float rf_ = rf, damp_ = damp, rv_ = rv;
    if (g[G_AMB]) { if (rf_ < .95f) rf_ = .95f; if (rv_ < .036f) rv_ = .036f; if (damp_ > .5f) damp_ = .5f; }     /* ambient always gets a big room */
    if (frz) { rf_ = 1; damp_ = 0; }
    static float shp[8192], sph, slp, shl; static int shw; const float shim = g[G_SHIMMER] / 127.f, shg = .012f * clampf((1 - rf_) * 20, .3f, 2.5f);
    dph += n * .7f / SR; if (dph > 1) dph -= 1;
    const float wb = wob * (1 + sinf(2 * PI_F * dph));
    for (int i = 0; i < n; i++) {
        /* delay */
        dtime += (want - dtime) * .0004f;
        const float q = dw - dtime - wb + 2 * DLEN; const int k = (int)q; const float f = q - k;
        const float a = dl[0][k & (DLEN-1)] + (dl[0][(k+1) & (DLEN-1)] - dl[0][k & (DLEN-1)]) * f;
        const float b = dl[1][k & (DLEN-1)] + (dl[1][(k+1) & (DLEN-1)] - dl[1][k & (DLEN-1)]) * f;
        dlp[0] += (a - dlp[0]) * dt; dlp[1] += (b - dlp[1]) * dt;
        if (g[G_DPING]) { dl[0][dw] = softclip(sd[i] + dlp[1] * fb); dl[1][dw] = softclip(dlp[0] * fb); }
        else { dl[0][dw] = softclip(sd[i] + dlp[0] * fb); dl[1][dw] = softclip(sd[i] + dlp[1] * fb); }
        dw = (dw + 1) & (DLEN-1);
        L[i] += dlp[0] * dv; R[i] += dlp[1] * dv;
        /* reverb: eight comb filters and four all-passes a side (Jezar's public-domain Freeverb design) */
        pre[pw_] = sr[i] + (dlp[0] + dlp[1]) * .08f; const float x0 = pre[(pw_ - pd) & 8191]; pw_ = (pw_ + 1) & 8191;
        rhp[0] += (x0 - rhp[0]) * lc; float x = x0 - rhp[0];
        if (shim > 0) {                                        /* the tail, an octave up, goes back in: two crossfading read heads at double speed */
            if ((sph += 1.f / 4096) >= 1) sph -= 1;
            const float q2 = sph + .5f >= 1 ? sph - .5f : sph + .5f, g1 = 1 - fabsf(2 * sph - 1);
            const float s1 = shp[(shw - 2 - (int)((1 - sph) * 4096)) & 8191], s2 = shp[(shw - 2 - (int)((1 - q2) * 4096)) & 8191];
            slp += (s1 * g1 + s2 * (1 - g1) - slp) * .35f; shl += (slp - shl) * .05f;      /* no lows in this loop: they would pile up for ever */
            x += softclip((slp - shl) * shg) * shim * .9f; }
        if (frz) x = 0;
        float o[2];
        for (int s = 0; s < 2; s++) { float y = 0;
            for (int c = 0; c < 8; c++) { float *p = &cb[s][c][ci[s][c]]; const float v = *p; y += v;
                cs[s][c] = v * (1 - damp_) + cs[s][c] * damp_; *p = x + cs[s][c] * rf_; if (++ci[s][c] >= cl[c] + s * 23) ci[s][c] = 0; }
            for (int c = 0; c < 4; c++) { float *p = &ab[s][c][ai[s][c]]; const float v = *p; *p = y + v * .5f; y = v - y; if (++ai[s][c] >= al[c] + s * 23) ai[s][c] = 0; }
            o[s] = y; }
        shp[shw] = (o[0] + o[1]) * .5f; shw = (shw + 1) & 8191;
        L[i] += (o[0] * w1 + o[1] * w2) * rv_; R[i] += (o[1] * w1 + o[0] * w2) * rv_;
    }
}

static double slept;                                            /* the sleep timer: a minute's fade, then stop */
static float sleep_gain(int n)
{
    static const int mins[4] = { 0, 15, 30, 60 }; const int m = mins[PJ.g[G_ASLEEP]];
    if (!m || !EV.playing) { if (!m) slept = 0; EV.sleep_left = m ? m * 60 - slept : -1; return 1; }
    slept += (float)n / SR; const float left = m * 60 - slept; EV.sleep_left = left;
    if (left <= 0) { slept = 0; PJ.g[G_ASLEEP] = 0; EV.sleep_left = -1; eng_stop(); eng_reset_fx(); return 0; }
    return left < 60 ? left / 60 * left / 60 : 1;
}
static void master(float *L, float *R, int n)
{
    const int16_t *g = PJ.g;
    /* DJ filter: the setting plus the stick */
    const float want = clampf(g[G_FILTER] / 64.f + EV.sx, -1, 1);
    djf += (want - djf) * .08f;
    if (fabsf(djf) > .02f) {
        const float hz = djf < 0 ? 18000 * powf(.006f, -djf) : 20 * powf(300, djf);
        const SvfC c = svf_coef(hz, .7f);
        for (int i = 0; i < n; i++) { L[i] = svf(&mf[0], &c, L[i], djf < 0 ? 0 : 2); R[i] = svf(&mf[1], &c, R[i], djf < 0 ? 0 : 2); }
    }
    /* stutter: right stick down repeats the last bit of sound; further down = shorter */
    const float sy = EV.sy; const int ln = sy > .85f ? 1 : sy > .3f ? 2 : 0;
    const int len = ln ? clampf(step_len() * (ln == 1 ? .5f : 1), 100, SR - 1) : 0;
    for (int i = 0; i < n; i++) {
        if (!len || st_len < len) { st_buf[0][st_w] = L[i]; st_buf[1][st_w] = R[i]; }
        if (len) {
            if (!st_len) { st_pos = st_w - len; st_len = 0; }
            if (st_len < len) st_len = len;                    /* from now on the buffer is frozen */
            int k = st_pos + (mcc = mcc + 1 >= len ? 0 : mcc + 1); while (k < 0) k += SR; k %= SR;
            L[i] = st_buf[0][k]; R[i] = st_buf[1][k];
        } else { st_len = 0; mcc = 0; if (++st_w >= SR) st_w = 0; }
    }
    if (g[G_CRUSH]) { static float cnt; const float st = 1.f / (1 + g[G_CRUSH] * .12f), bits = powf(2, 12 - g[G_CRUSH] * .055f);
        for (int i = 0; i < n; i++) { cnt += st; if (cnt >= 1) { cnt -= 1; mcr[0] = roundf(L[i] * bits) / bits; mcr[1] = roundf(R[i] * bits) / bits; } L[i] = mcr[0]; R[i] = mcr[1]; } }
    const float am = g[G_COMP] / 127.f, th = 1 - .75f * am, mk = 1 + am * .9f, dr = 1 + g[G_DRIVE] * .02f, od = 1 / powf(dr, .7f), vol = powf(g[G_VOLUME] / 127.f, 1.5f) * 1.1f * sleep_gain(n);
    float pl = 0, pr = 0;
    for (int i = 0; i < n; i++) {
        const float a = fmaxf(fabsf(L[i]), fabsf(R[i])); menv += (a - menv) * (a > menv ? .01f : .00015f);
        const float gr = menv > th ? powf(th / menv, .7f) : 1;
        const float k = gr * mk * dr;
        L[i] = softclip(L[i] * k) * od * vol; R[i] = softclip(R[i] * k) * od * vol;
        L[i] = clampf(L[i], -.99f, .99f); R[i] = clampf(R[i], -.99f, .99f);
        pl = fmaxf(pl, fabsf(L[i])); pr = fmaxf(pr, fabsf(R[i]));
        EV.scope[EV.scope_w & 1023] = (L[i] + R[i]) * .5f; EV.scope_w = (EV.scope_w + 1) & 1023;
    }
    EV.mL = fmaxf(pl, EV.mL * .995f); EV.mR = fmaxf(pr, EV.mR * .995f);
}

/* ------------------------------------------------------------------ sequencer */
static double next_step; static int cur; static float click;

void eng_play(int songmode)
{
    PJ.songmode = songmode; EV.songpos = songmode && EV.songpos < NSONG && PJ.song[EV.songpos] >= 0 ? EV.songpos : 0;
    if (songmode) { if (PJ.song[0] < 0) PJ.songmode = 0; else EV.pat = PJ.song[EV.songpos]; }
    for (int t = 0; t < NTRK; t++) V[t].lfo = 0;               /* LFOs start with the bar */
    cur = -1; next_step = 0; slept = 0; EV.playing = 1; glitch_reset();
}
void eng_stop(void)
{
    EV.playing = 0; EV.pos = 0; EV.queued = -1; glitch_reset();
    for (int t = 0; t < NTRK; t++) { V[t].rat_left = 0; V[t].ar_on = 0; V[t].ar_idle = SR; if (V[t].on && V[t].stage < 2) V[t].stage = t < NDRUM ? 3 : 2; }
}

static int audible(int t);
int eng_audible(int t) { return audible(t); }
void eng_voice(int t, int note, int vel, int gate, int slide) { voice_start(t, note, vel, gate, slide); }
float eng_step_len(void) { return step_len(); }
static int audible(int t)
{
    int any = 0; for (int i = 0; i < NTRK; i++) any |= PJ.solo[i];
    return any ? PJ.solo[t] : !PJ.mute[t];
}

static void do_step(void)
{
    const int len = PJ.pat[EV.pat].len * 16;
    if (++cur >= len) {                                        /* end of the pattern: what comes next? */
        cur = 0;
        if (PJ.songmode) { int k = EV.songpos + 1; if (k >= NSONG || PJ.song[k] < 0) k = 0;
            EV.songpos = k; if (PJ.song[k] >= 0) EV.pat = PJ.song[k]; }
        else if (EV.queued >= 0) { EV.pat = EV.queued; EV.queued = -1; }
    }
    EV.pos = cur;
    evo_step(cur); glitch_step(cur % 16);
    if (PJ.g[G_AMB]) amb_step();
    if (PJ.g[G_CLICK] && cur % 4 == 0) click = cur % 16 ? .5f : 1;
    const float sl = step_len();
    for (int t = 0; t < NTRK; t++) {
        if (PJ.g[G_AMB] && (t >= NDRUM || PJ.g[G_ADRUM] < 2)) continue;       /* ambient plays these itself */
        const Step *s = eng_cell(EV.pat, t, cur);
        if (!s->on || !audible(t) || (s->prob < 100 && rnd() % 100 >= s->prob)) continue;
        if (t < NDRUM) eng_cut(t, s->cut, s->rev);
        const int rat = s->ratch < 1 ? 1 : s->ratch;
        /* does the next note slide in? then hold this one until it comes */
        int hold = 0; if (t >= NDRUM) { const int e = cur + s->len; if (e < len && eng_cell(EV.pat, t, e)->on && eng_cell(EV.pat, t, e)->slide) hold = 1; }
        if (arp_synced(t)) { V[t].rat_left = 0; arp_begin(t, s->note, s->vel, arp_span(t, cur, s->len), cur, s->slide, rat); continue; }
        V[t].ar_on = 0;
        const int gate = rat > 1 ? sl / rat * .6f : sl * (s->len - (hold ? -.6f : .3f));
        voice_start(t, s->note, s->vel, gate, s->slide);
        V[t].rat_left = rat - 1; V[t].rat_gap = V[t].rat_t = sl / rat; V[t].rat_note = s->note; V[t].rat_vel = s->vel; V[t].rat_gate = gate;
    }
}

void eng_render(float *out, int frames)
{
    while (frames > 0) {
        int n = frames > CH ? CH : frames;
        if (!PJ.g[G_EVON] && !PJ.g[G_AMB]) TP = PJ.p;          /* before the step: it must not start with what evolve left behind */
        if (EV.playing) {
            if (next_step < 1) {
                do_step();
                const float sw = PJ.g[G_SWING] / 100.f * .66f;  /* even steps last longer, odd ones shorter */
                next_step += step_len() * (cur & 1 ? 1 - sw : 1 + sw);
            }
            if (next_step >= 1 && n > (int)next_step) n = (int)next_step;
        }
        for (int t = 0; t < NTRK; t++) if (V[t].rat_left && V[t].rat_t > 0 && n > V[t].rat_t) n = V[t].rat_t;
        for (int t = T_SYN1; t <= T_SYN2; t++) if (V[t].ar_on && V[t].ar_t >= 1 && n > (int)V[t].ar_t) n = (int)V[t].ar_t;
        if (PJ.g[G_EVON] || PJ.g[G_AMB]) { evo_params(live_p); TP = live_p; } else TP = PJ.p;
        float mL[CH] = {0}, mR[CH] = {0}, sd[CH] = {0}, sr[CH] = {0}, L[CH], R[CH];
        /* tracks that get glitched are mixed on a bus of their own first */
        const int gon = PJ.g[G_GLON], gto = PJ.g[G_GLTO]; float bL[CH] = {0}, bR[CH] = {0}, bd[CH] = {0}, br[CH] = {0};
        duck *= expf(-n / (.09f * SR)); mduck += (duck - mduck) * .5f;
        const float dg = 1 - mduck * PJ.g[G_DUCK] / 127.f * .95f, thr = EV.sy < -.1f ? -EV.sy : 0;
        for (int t = 0; t < NTRK; t++) {
            Voice *v = &V[t];
            float pk = 0; const int gb = gon && (gto == 2 || (gto == 0) == (t < NDRUM));
            float *oL = gb ? bL : mL, *oR = gb ? bR : mR, *od = gb ? bd : sd, *or_ = gb ? br : sr;
            lfo_run(t, n);
            if (v->on) {
                voice_render(t, L, R, n);
                const float want = powf(TP[t][P_LEVEL] / 96.f, 2) * .62f * (audible(t) ? 1 : 0) * (t >= NDRUM ? dg : 1);
                const float d = TP[t][P_DELAY] / 127.f + thr * .8f, r = TP[t][P_REVERB] / 127.f, dl_ = (want - v->lev) / n;
                for (int i = 0; i < n; i++) { v->lev += dl_;
                    const float a = L[i] * v->lev, b = R[i] * v->lev, m = (a + b) * .5f;
                    oL[i] += a; oR[i] += b; od[i] += m * d; or_[i] += m * r; pk = fmaxf(pk, fabsf(m)); }
            }
            EV.meter[t] = fmaxf(pk, EV.meter[t] * .9985f);
            if (v->rat_left) { v->rat_t -= n; if (v->rat_t <= 0) { v->rat_left--; v->rat_t += v->rat_gap; voice_start(t, v->rat_note, v->rat_vel * .85f, v->rat_gate, 0); } }
            if (t == T_SYN1 || t == T_SYN2) arp_run(t, n);
        }
        if (PJ.g[G_AMB]) { const int gb = gon && gto; amb_render(gb ? bL : mL, gb ? bR : mR, gb ? br : sr, n); }
        if (gon) {
            /* the glitched sound feeds the delay and reverb too, as strongly as the clean one did on average */
            static float eb, ed, er; for (int i = 0; i < n; i++) { eb += (fabsf(bL[i] + bR[i]) * .5f - eb) * .001f; ed += (fabsf(bd[i]) - ed) * .001f; er += (fabsf(br[i]) - er) * .001f; }
            const float w = glitch_run(bL, bR, n), kd = clampf(ed / (eb + 1e-5f), 0, 1.5f) * w, kr = clampf(er / (eb + 1e-5f), 0, 1.5f) * w;
            for (int i = 0; i < n; i++) { const float m = (bL[i] + bR[i]) * .5f; mL[i] += bL[i]; mR[i] += bR[i]; sd[i] += bd[i] * (1 - w) + m * kd; sr[i] += br[i] * (1 - w) + m * kr; }
        }
        effects(mL, mR, sd, sr, n);
        if (V[NTRK].on) { voice_render(NTRK, L, R, n); for (int i = 0; i < n; i++) { mL[i] += L[i] * .7f; mR[i] += R[i] * .7f; } }
        if (click > .001f) for (int i = 0; i < n; i++) { static float cp; cp += (click > .45f ? .04f : .03f); const float c = sinf(cp * 6.28f) * click * .4f; mL[i] += c; mR[i] += c; click *= .997f; }
        master(mL, mR, n);
        for (int i = 0; i < n; i++) { *out++ = mL[i]; *out++ = mR[i]; }
        frames -= n; if (EV.playing) next_step -= n;
    }
}

float eng_song_seconds(void)
{
    int st = 0;
    if (PJ.g[G_AMB]) return 180;                               /* ambient has no end: three minutes */
    if (PJ.songmode) { for (int i = 0; i < NSONG && PJ.song[i] >= 0; i++) st += PJ.pat[PJ.song[i]].len * 16; }
    else st = PJ.pat[EV.pat].len * 64;
    return st * step_len() / SR;
}

void eng_init(void) { EV.queued = -1; EV.ltrk = -1; memset(V, 0, sizeof V); rx_acid_init(&acid[0], SR); rx_acid_init(&acid[1], SR); eng_reset_fx(); glitch_reset(); evo_reset(); amb_new(1); }
