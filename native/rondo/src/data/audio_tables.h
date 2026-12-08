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
/* The arguments of each command, typed as the command's own routine uses them (sound_driver.c SoundCommand*); the generator
   (tools/tablegen/gen_audio.c) decodes them from the song's bytes. The command's op says which member is the one set. */
typedef struct SongLengthArgs { uint8_t length; } SongLengthArgs;       /* a note (when it does not reuse the last length) and $E0 a rest */
typedef struct SongSetLengthArgs { uint8_t length, gate; } SongSetLengthArgs;                   /* $E1 */
typedef struct SongWaveArgs { uint8_t wave; } SongWaveArgs;                                     /* $E2: a waveform number, or $FF for noise */
typedef struct SongPanArgs { uint8_t pan; } SongPanArgs;                                        /* $E3: 0 leaves it, else 1 to 15 */
typedef struct SongVibratoArgs { uint8_t delay, speed, depth_max; } SongVibratoArgs;            /* $E4 */
typedef struct SongModulationArgs { uint8_t speed; uint16_t mask; } SongModulationArgs;         /* $E5: the two mask bytes as one word, high byte first on the disc */
typedef struct SongLoopEndArgs { uint8_t passes; int8_t volume_step; int8_t detune_sixteenths; } SongLoopEndArgs;   /* $E7, $E9: 0 passes for ever */
typedef struct SongTempoArgs { uint8_t tempo; } SongTempoArgs;                                  /* $EA */
typedef struct SongTempoSlideArgs { uint8_t by, target; } SongTempoSlideArgs;                   /* $EB */
typedef struct SongTransposeArgs { int8_t steps; } SongTransposeArgs;                           /* $EC */
typedef struct SongTremoloArgs { uint8_t delay, speed, depth; } SongTremoloArgs;                /* $ED */
typedef struct SongVolumeArgs { uint8_t volume; } SongVolumeArgs;                               /* $EE: 0 to 15 */
typedef struct SongVolumeSlideArgs { uint8_t by, volume; } SongVolumeSlideArgs;                 /* $EF: the step, the volume aimed at */
typedef struct SongGlideLastArgs { uint8_t frames; } SongGlideLastArgs;                         /* $F0 */
typedef struct SongGlideBelowArgs { uint8_t delay, frames, offset; } SongGlideBelowArgs;        /* $F1: the offset's whole part */
typedef struct SongGlideToArgs { uint8_t delay, frames, note; } SongGlideToArgs;                /* $F3: taken by the glide's lookahead */
typedef struct SongFineTuneArgs { int8_t sixteenths; } SongFineTuneArgs;                        /* $F2 */
typedef struct SongPanSlideArgs { uint8_t by, pan; } SongPanSlideArgs;                          /* $F8: the step, the pan aimed at */
typedef struct SongVibratoGrowArgs { uint8_t sixteenths; } SongVibratoGrowArgs;                 /* $F9 */
typedef struct SongEnvelopeArgs { uint8_t preset, rate, sustain; } SongEnvelopeArgs;            /* $FA */
typedef struct SongRampArgs { uint8_t by; } SongRampArgs;                                       /* $FB */

typedef union SongArgs {
    SongLengthArgs length;              /* a note (op below $60) and $E0 */
    SongSetLengthArgs set_length;
    SongWaveArgs wave;
    SongPanArgs pan;
    SongVibratoArgs vibrato;
    SongModulationArgs modulation;
    SongLoopEndArgs loop_end;
    SongTempoArgs tempo;
    SongTempoSlideArgs tempo_slide;
    SongTransposeArgs transpose;
    SongTremoloArgs tremolo;
    SongVolumeArgs volume;
    SongVolumeSlideArgs volume_slide;
    SongGlideLastArgs glide_last;
    SongGlideBelowArgs glide_below;
    SongGlideToArgs glide_to;
    SongFineTuneArgs fine_tune;
    SongPanSlideArgs pan_slide;
    SongVibratoGrowArgs vibrato_grow;
    SongEnvelopeArgs envelope;
    SongRampArgs ramp;
} SongArgs;                             /* the commands with none (and a jump's and call's target, in SongCommand) set nothing */

typedef struct SongCommand {
    uint8_t op;                 /* the command: a note's number (below $60) without its bit 7, else the command's byte */
    bool reuse_length;          /* a note that takes the channel's last length for its length (the original's bit 7 of the note) */
    SongArgs args;              /* the member the op names */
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
