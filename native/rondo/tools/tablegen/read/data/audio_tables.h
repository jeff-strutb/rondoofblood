/*
 * audio_tables.h: the sound driver's data as typed readers (docs/rondo/native/PLAN.md section 3, "The sound driver").
 *
 * The original's sound driver kept its tables and every song in the second block of the kernel, which it mapped into
 * its own three banks (src/rondo/audio/sound_driver.c, the head of the file). This reads that block once, from the
 * package the asset extractor wrote, and gives each table by what it holds. The place of a table in the block is
 * written only in audio_tables.c; the music code sees pitches, balances, rates, effects, voices and the bytes of
 * songs, never a bank or an address.
 *
 * A song is a list of commands read byte by byte (the driver's sequence commands). Its own jumps, calls, loops and
 * the lists of each channel's start are written in the data as positions in the song data: `SongPos`, the value the
 * data itself holds. The music code carries a position, moves it on by whole bytes and replaces it by one the data
 * names; it never makes one.
 *
 * Read only after audio_tables_load(); after that the tables never change, so the audio thread may read them while
 * the game thread does too. Each reader returns 0 for a place outside the data, as the driver's reads of an unmapped
 * place found nothing it used.
 */
#ifndef RONDO_AUDIO_TABLES_H
#define RONDO_AUDIO_TABLES_H

#include <stdbool.h>
#include <stdint.h>

typedef uint16_t SongPos;

/* Once, on the game thread, after data_load(); ends the run with a message when the block is missing or short. */
void audio_tables_load(void);

/* ---- songs (the sequences the driver reads, SoundReadSequence) ---- */
uint8_t song_byte(SongPos at);
SongPos song_word(SongPos at);                  /* the position the data holds at `at`: low byte first */

/* ---- the pitch and the voices' shape (SoundSetFrequency, SoundModulate, SoundScaledOffset, SoundSetControl) ---- */
/* The PSG's periods by note, a word each, as the table's bytes: byte `index` of the table (the driver reads the low
   bytes of two neighbouring notes, so an index may run on into the table after it). */
uint8_t period_byte(unsigned index);
uint8_t modulation_byte(unsigned index);        /* the modulation words, one step a byte apart (SoundModulate) */
uint8_t vibrato_offset_scale(unsigned entry);   /* the 64 offsets SoundScaledOffset scales (entry 0 to 63) */
#define BALANCE_SETS 2
#define BALANCES_PER_SET 16
/* The PSG balance byte (left in the high four bits, right in the low four) for a pan; `second` is the table the
   driver's commands $FD and $FC choose. */
uint8_t pan_balance(bool second, unsigned pan);

/* ---- the envelope's presets (SoundCommandEnvelope) ---- */
uint8_t attack_preset_byte(unsigned index);     /* a pair each: the attack's rate, then its level */
uint8_t decay_rate_preset(unsigned index);      /* ten rates the decay and the release are picked from */

/* ---- the commands of a sequence ---- */
uint8_t sequence_argument_count(unsigned command_less_e0);      /* argument bytes of the commands $E0 and up */

/* ---- waveforms: 32 steps each, the five-bit values the PSG's voice plays ---- */
void wave_steps(uint8_t wave, uint8_t steps[32]);

/* ---- what a command starts ---- */
typedef struct EffectEntry {
    uint8_t priority;           /* the least priority an effect may replace one of (a lower one is not started) */
    SongPos list;               /* where the effect's sequences' places are listed, a pair for each channel it uses */
} EffectEntry;
EffectEntry effect_entry(unsigned command);

/* The six PSG channels' sequences of music command `music` (0 for the first, the driver's $55); `channel` 0 to 5. */
SongPos music_sequence(unsigned music, unsigned channel);

typedef struct VoiceEntry {
    uint8_t priority;
    uint16_t start;             /* where the sound starts in ADPCM memory, in bytes */
    uint16_t length;            /* its length, in bytes */
    uint8_t rate;               /* the rate code the ADPCM unit was given */
} VoiceEntry;
/* The voice `index` (the command less the set's first) of the first or the second set (SoundVoicesFirst/Second). */
VoiceEntry voice_entry(bool second, unsigned index);

#endif
