/*
 * audio_tables.h: the sound driver's data as typed readers (docs/rondo/native/PLAN.md section 3, "The sound driver"), over the
 * tables tools/tablegen writes (audio_data.h).
 *
 * A song is a list of commands, the driver's sequence commands. Each command the driver can reach is held decoded, numbered: a
 * `SongPos` is a command's number, and every place the original's data named (the command after one, a jump's or call's target,
 * a channel's start) is a number. 0 is "none" (a return with nothing to return to); reading it gives a note 0 holding 0 that
 * leads to itself, what the original read at its place 0.
 *
 * The tables never change, so the audio thread may read them while the game thread does too.
 */
#ifndef RONDO_AUDIO_TABLES_H
#define RONDO_AUDIO_TABLES_H

#include <stdbool.h>
#include <stdint.h>

typedef uint16_t SongPos;

/* ---- songs (the sequences the driver reads, SoundReadSequence) ---- */
typedef struct SongCommand {
    uint8_t op;                 /* the command: a note's number (below $60) without its bit 7, else the command's byte */
    bool reuse_length;          /* a note that takes the channel's last length for its argument (the original's bit 7 of the note) */
    uint8_t kept;               /* how many argument bytes it read into the driver's three (the rest keep what they held) */
    uint8_t args[3];
    SongPos next;               /* the command after it; 0 after a jump or a return */
    SongPos target;             /* a jump's or call's ($FD, $FE) target */
} SongCommand;
const SongCommand *song_command(SongPos at);

/* ---- the pitch and the voices' shape (SoundSetFrequency, SoundModulate, SoundScaledOffset, SoundSetControl) ---- */
/* The PSG's period of a note, 0 to 128 (note 128 is read only for the step of note 127). */
uint16_t period_word(unsigned note);
/* The modulation word at a whole step of the phase, 0 to 255 (SoundModulate): the table's two bytes from that step, the
   steps overlapping a byte apart. */
uint16_t modulation_word(unsigned step);
uint8_t vibrato_offset_scale(unsigned entry);   /* the 64 offsets SoundScaledOffset scales (entry 0 to 63) */
#define BALANCE_SETS 2
#define BALANCES_PER_SET 16
/* The PSG balance byte (left in the high four bits, right in the low four) for a pan (a byte); `second` is the table the
   driver's commands $FD and $FC choose. */
uint8_t pan_balance(bool second, unsigned pan);

/* ---- the envelope's presets (SoundCommandEnvelope) ---- */
typedef struct AttackPreset {
    uint8_t rate, level;
} AttackPreset;
AttackPreset attack_preset(unsigned preset);    /* preset 0 to 15: the attack's rate and level (gen_audio.c refuses a command $FA past it) */
uint8_t decay_rate_preset(unsigned index);      /* the rates the decay and the release are picked from, 0 to 25 */

/* ---- waveforms: 32 steps each, the five-bit values the PSG's voice plays ---- */
void wave_steps(uint8_t wave, uint8_t steps[32]);

/* ---- what a command starts ---- */
typedef struct EffectEntry {
    uint8_t priority;           /* the least priority an effect may replace one of (a lower one is not started) */
    SongPos first;              /* its sequence on the effect channel it is given */
    SongPos second;             /* from $3D: its sequence on the second effect channel; 0 below */
} EffectEntry;
EffectEntry effect_entry(unsigned command);     /* command below $55 */

/* The six PSG channels' sequences of music command `music` (0 for the first, the driver's $55, to 12); `channel` 0 to 5. */
SongPos music_sequence(unsigned music, unsigned channel);

typedef struct VoiceEntry {
    uint8_t priority;
    uint16_t start;             /* where the sound starts in the loaded sound, in bytes */
    uint16_t length;            /* its length, in bytes */
    uint8_t rate;               /* the rate code the ADPCM unit was given */
} VoiceEntry;
/* The voice `index` (the command less the set's first) of the first or the second set (SoundVoicesFirst/Second). */
VoiceEntry voice_entry(bool second, unsigned index);

#endif
