/*
 * sound.h: the stage 4 voice-event check's shared types (sound_check.c, sound_record.c, sound_native.c). No header of
 * the record or of native/rondo/src is included here, so each side can include its own.
 *
 * What is compared after every tick: the PSG's effective state (per voice: on, level 0-31, balance left and right,
 * 12-bit period, noise on and rate, the 32 wave steps; the chip's main balance and whether the modulation is on), and
 * the ADPCM events of that tick (a play with its start and length in ADPCM codes and its rate; a stop). The order of
 * independent register writes inside one tick is not compared (the note's difference d): the state at the end of the
 * tick is, and the events in order.
 */
#ifndef UNIT_SOUND_H
#define UNIT_SOUND_H

#include <stdint.h>
#include <stdio.h>

#define SOUND_VOICES 6
#define SOUND_EVENTS_MAX 16

typedef struct SVoice {
    uint8_t on;                         /* sounding: on with a level above 0 */
    uint8_t level, left, right;
    uint16_t period;
    uint8_t noise_on, noise_rate;
    uint8_t wave[32];
} SVoice;

typedef struct SState {
    SVoice v[SOUND_VOICES];
    uint8_t main_left, main_right;
    uint8_t lfo_on;
} SState;

enum { AD_EVENT_PLAY = 1, AD_EVENT_STOP = 2 };

typedef struct AdEvent {
    uint8_t kind;
    uint32_t start, length;             /* ADPCM codes, two a byte */
    uint8_t rate;
} AdEvent;

typedef struct STick {
    SState state;
    unsigned events;
    AdEvent event[SOUND_EVENTS_MAX];
} STick;

/* The ADPCM unit as the case says it is: each side has its own flag (sound_ad_playing the record's) and the declared
   answer (sound_ad_force) is common. Set by a play, cleared by a stop and by the case's end. */
extern int sound_ad_playing;
extern int sound_ad_force;              /* the case's declared answer to the ADPCM status: 0 as the plays and stops leave it,
                                           1 idle (not playing), 2 playing; changed per tick by the scenario */
extern int sound_ad_playing_nat;        /* the native side's own tracked flag: the record runs its command before the native tick, so one
                                           shared flag would show the native driver the record's play */
int sound_ad_answer(int native);        /* what a side's status query returns: the declared answer, else that side's flag */
extern int sound_active;
extern unsigned sound_tick;             /* the tick being run, stamped on the recordings */
extern FILE *sound_rec_log;             /* the record's PSG writes as npce-check `writes` reads them, or NULL */
extern FILE *sound_nat_log;             /* the native driver's calls as npce-check `compare` reads them, or NULL */                /* the record's ADPCM card calls answer only while this is set */

/* record side (sound_record.c): the record's driver, SoundInit and its entry points, on the machine */
int rec_sound_begin(uint8_t stage, uint8_t character);          /* 0, or -1 with rec_sound_error() */
void rec_sound_command(uint8_t command);
void rec_sound_tick(int paused, STick *out);                    /* one frame; the reach text in rec_sound_error() */
int rec_sound_failed(void);
const char *rec_sound_error(void);

/* native side (sound_native.c): the native driver's music_tick, fed messages by a stub of the engine */
void nat_sound_load(void);                                       /* the driver's tables, once */
void nat_sound_begin(uint8_t stage, uint8_t character);
void nat_sound_command(uint8_t command);
void nat_sound_tick(int paused, STick *out);

#endif
