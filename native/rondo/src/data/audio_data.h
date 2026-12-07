/*
 * audio_data.h: the sound driver's tables and songs as the game holds them: the schema of gen/audio_data.c, which tools/tablegen
 * writes from the disc (gen_audio.c says how the songs are decoded). data/audio_tables.c reads them for the driver.
 */
#ifndef RONDO_AUDIO_DATA_H
#define RONDO_AUDIO_DATA_H

#include <stdint.h>

#include "data/audio_tables.h"

#define AUDIO_PERIODS 129u              /* the note 0 to 127, and note 128 that the step of note 127 reads */
#define AUDIO_MODULATION_WORDS 256u     /* a word at each whole step of the phase, 0 to 255 */
#define AUDIO_OFFSET_SCALES 64u
#define AUDIO_BALANCE_BYTES 32u         /* two sets of 16 (ram.h:679); the pan of a song is 0 to 15 (gen_audio.c checks every $E3 and $F8) */
#define AUDIO_ATTACK_PRESETS 16u        /* 0x8D31 to 0x8D51, a pair each (ram.h:736-737); a song's $FA preset is 0 to 15 (gen_audio.c checks) */
#define AUDIO_DECAY_RATES 10u           /* ram.h:737 "ten rates": the tens and the units of a $FA rate below 100 (gen_audio.c checks) */
#define AUDIO_WAVES 90u                 /* $BD11 to $C850, 32 bytes each; the disc holds $FF after it to the end of the block (verified against track02.bin sector $4D) */
#define AUDIO_EFFECTS 0x55u             /* the commands below music */
#define AUDIO_MUSICS 13u                /* commands $55 to $61 */
#define AUDIO_MUSIC_CHANNELS 6u
#define AUDIO_VOICES_FIRST 0x9Au        /* voice commands $62 to $FB less $62 */
#define AUDIO_VOICES_SECOND 0x8Au       /* less $72 */

typedef struct AudioData {
    const SongCommand *song_commands;
    uint16_t song_command_count;
    uint16_t periods[AUDIO_PERIODS];
    uint16_t modulation[AUDIO_MODULATION_WORDS];
    uint8_t offset_scales[AUDIO_OFFSET_SCALES];
    uint8_t balances[AUDIO_BALANCE_BYTES];
    AttackPreset attack_presets[AUDIO_ATTACK_PRESETS];
    uint8_t decay_rates[AUDIO_DECAY_RATES];
    uint8_t waves[AUDIO_WAVES][32];
    EffectEntry effects[AUDIO_EFFECTS];
    SongPos music[AUDIO_MUSICS][AUDIO_MUSIC_CHANNELS];
    VoiceEntry voices_first[AUDIO_VOICES_FIRST];
    VoiceEntry voices_second[AUDIO_VOICES_SECOND];
} AudioData;

extern const AudioData audio_data;

#endif
