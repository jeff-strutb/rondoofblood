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
#define AUDIO_BALANCE_BYTES 272u        /* the second set's 16 plus a pan byte */
#define AUDIO_ATTACK_PRESETS 128u       /* the preset doubled in a byte */
#define AUDIO_DECAY_RATES 26u           /* the tens of a byte's rate, 0 to 25, and its units */
#define AUDIO_WAVES 256u
#define AUDIO_EFFECTS 0x55u             /* the commands below music */
#define AUDIO_MUSICS 13u                /* commands $55 to $61 */
#define AUDIO_MUSIC_CHANNELS 6u
#define AUDIO_VOICES_FIRST 0x9Au        /* voice commands $62 to $FB less $62 */
#define AUDIO_VOICES_SECOND 0x8Au       /* less $72 */

typedef struct AttackPreset {
    uint8_t rate, level;
} AttackPreset;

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
