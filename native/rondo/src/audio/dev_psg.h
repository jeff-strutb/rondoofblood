/*
 * dev_psg.h: a record of the PSG as the sound driver leaves it each tick, for a comparison with the original's (RONDO_DEV_PSG=FILE;
 * tools/rondo/psgcompare). Not part of the game: off unless the environment names the file. psg.c tells it each setting; music_tick
 * writes a snapshot once the tick's messages are taken, before the driver's frame, which is where the original's SoundFrameTick
 * begins (its commands were taken as the game gave them, between its ticks).
 */
#ifndef RONDO_AUDIO_DEV_PSG_H
#define RONDO_AUDIO_DEV_PSG_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"

#ifdef RONDO_DEV
void dev_psg_level(unsigned voice, uint8_t level);
void dev_psg_balance(unsigned voice, uint8_t balance);
void dev_psg_period(unsigned voice, uint16_t period);
void dev_psg_noise(unsigned voice, bool on, uint8_t rate);
void dev_psg_wave(unsigned voice, const uint8_t steps[32]);
void dev_psg_main(uint8_t balance);
void dev_psg_lfo(uint8_t freq, uint8_t control);
void dev_psg_command(uint8_t command);
void dev_psg_voice(uint16_t start, uint16_t length, uint8_t rate);
void dev_psg_tick(void);
/* The replay: true once the driver takes the original's commands (the game's first command starts it; RONDO_DEV_PSG_REPLAY); the
   original's commands due on this tick into out, how many, with the stage and character the original's driver had for them. */
bool dev_psg_replay_owns(void);
unsigned dev_psg_replay_due(uint8_t *out, unsigned max, StageId *stage, uint8_t *character);
#else
static inline void dev_psg_level(unsigned voice, uint8_t level) { (void)voice; (void)level; }
static inline void dev_psg_balance(unsigned voice, uint8_t balance) { (void)voice; (void)balance; }
static inline void dev_psg_period(unsigned voice, uint16_t period) { (void)voice; (void)period; }
static inline void dev_psg_noise(unsigned voice, bool on, uint8_t rate) { (void)voice; (void)on; (void)rate; }
static inline void dev_psg_wave(unsigned voice, const uint8_t steps[32]) { (void)voice; (void)steps; }
static inline void dev_psg_main(uint8_t balance) { (void)balance; }
static inline void dev_psg_lfo(uint8_t freq, uint8_t control) { (void)freq; (void)control; }
static inline void dev_psg_command(uint8_t command) { (void)command; }
static inline void dev_psg_voice(uint16_t start, uint16_t length, uint8_t rate) { (void)start; (void)length; (void)rate; }
static inline void dev_psg_tick(void) {}
static inline bool dev_psg_replay_owns(void) { return false; }
static inline unsigned dev_psg_replay_due(uint8_t *out, unsigned max, StageId *stage, uint8_t *character)
{
    (void)out; (void)max; (void)stage; (void)character;
    return 0;
}
#endif

#endif
