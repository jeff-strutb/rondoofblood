/*
 * driver.h: the sound driver's own types, shared by the files of audio/ that make it (not for the rest of the game:
 * audio.h is what the game sees).
 *
 * The driver is the original's sound driver (src/rondo/audio/sound_driver.c) as music code: it runs on the audio thread
 * (npce_music, one tick for each of the original's frames) and calls the PSG's voices and the sample voice of
 * NativePCE. It keeps its own state in one `Driver` that only the audio thread touches; it never waits, locks,
 * allocates or reads a file. The game reaches it only through messages (audio.h).
 */
#ifndef RONDO_AUDIO_DRIVER_H
#define RONDO_AUDIO_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#include "data/audio_tables.h"
#include "data/stage_id.h"
#include "npce/npce.h"

#define DRIVER_CHANNELS 8               /* the driver's channels: 0 to 5 the PSG's, 6 and 7 effects on voices 4 and 5 */
#define PSG_CHANNELS 6
#define EFFECT_SHARED_FIRST 4           /* PSG channels 4 and 5 give way to the effects on 6 and 7 */
#define EFFECT_CHANNEL_A 6
#define EFFECT_CHANNEL_B 7
#define VOICE_COMMANDS_FIRST 0x62       /* the driver's commands from here are ADPCM voices (SoundStartVoice) */
#define VOICE_COMMANDS_END 0xFC         /* the voices' last command is the one before: $FC up are the balance tables and the stop */

/* The whole part of an 8.8 value the channel keeps (tempo, slide, ramp, pan, vibrato depth, modulation phase, pitch): its
   integer, as arithmetic on the whole value. */
static inline uint8_t fixed_whole(uint16_t value)
{
    return (uint8_t)(value >> 8);
}

/* An 8.8 value with its whole part replaced, its fraction kept (a command that writes the integer the game keeps the run-time
   fraction of). */
static inline uint16_t fixed_with_whole(uint16_t value, uint8_t whole)
{
    return (uint16_t)(whole * 256u + value % 256u);
}

/* An 8.8 value with its fraction replaced, its whole part kept. */
static inline uint16_t fixed_with_fraction(uint16_t value, uint8_t fraction)
{
    return (uint16_t)(value / 256u * 256u + fraction);
}

/* A loop of a sequence: A and B are two, each with the volume and the detune it adds while it runs. */
typedef struct Loop {
    SongPos start;                      /* where the loop's first command is */
    uint8_t passes;                     /* passes made */
    int8_t volume_add;                  /* added to the volume while the loop runs (signed) */
    int16_t detune;                     /* added to every note: signed, in the pitch's 8.8 (the note in the high byte) */
} Loop;

typedef struct Channel {
    SongPos sequence;                   /* the place in the channel's sequence */
    uint8_t command;                    /* the command playing on the channel; 0 none */
    uint8_t priority;                   /* the priority of what plays on it */

    /* time */
    uint16_t tempo;                     /* the tempo in the high byte, added to the phase each frame; below it the fraction */
    uint8_t tempo_phase;                /* the tempo's whole part summed each frame, less 256 when it reaches 256: that is a tick */
    uint8_t tempo_slide_by;             /* 0 none */
    uint8_t tempo_target;
    uint8_t note_length;                /* ticks of the note left */
    uint8_t last_length;                /* the length a note with none given takes */
    uint8_t gate;                       /* the share of the length the note sounds, in sixteenths; 0 all */
    uint8_t gate_set;                   /* the gate as the sequence set it */
    uint8_t gate_timer;                 /* frames the note sounds before its release */
    bool resting;

    /* volume */
    uint8_t volume_base;                /* the volume before every attenuation; 0 none */
    uint8_t volume_default;             /* the volume a note takes when it gives none */
    uint16_t slide;                     /* the sliding attenuation: whole part in the high byte */
    int16_t slide_step;                 /* signed: negative when the slide goes down in attenuation */
    uint8_t slide_target;
    uint16_t ramp;                      /* the ramp after the gate, whole part in the high byte */
    uint8_t ramp_by;                    /* 0 none */
    uint8_t tremolo_phase, tremolo_wait, tremolo_depth, tremolo_speed, tremolo_delay;
    Loop loop_a, loop_b;

    /* the envelope: levels are attenuations, 0 the loudest and $1F silent */
    uint8_t env_phase;                  /* 0 off, 1 start, 2 attack, 3 decay, 4 release */
    uint8_t env_timer, env_level;
    uint8_t attack_rate, attack_level, decay_rate, release_rate, sustain_level;

    /* pan */
    uint16_t pan;                       /* the pan, whole part in the high byte; picks the balance */
    int16_t pan_step;                   /* signed, as the slide's step */
    uint8_t pan_target, pan_set;

    /* pitch: 16 bits, the note in the high byte and the fine part in the low */
    uint16_t pitch;
    int8_t transpose;                   /* signed, added to the note in a byte */
    int8_t fine_tune;                   /* signed: the low part of the pitch's 8.8 below the note */
    uint8_t glide_frames, glide_delay, glide_frames_set, glide_delay_set;
    bool glide_from_last;
    int16_t glide_step;                 /* signed: the pitch's step a frame, negative when the glide goes down */
    uint16_t glide_target, glide_offset;
    uint8_t vibrato_wait, vibrato_phase, vibrato_depth_max, vibrato_delay, vibrato_speed;
    uint16_t vibrato_depth, vibrato_grow;
    uint16_t modulation_phase;          /* the table step in the high byte */
    uint8_t modulation_speed;
    uint16_t modulation_mask;

    /* what the sequence's commands keep */
    uint8_t wave;                       /* the waveform; $FF noise */
    uint8_t repeat_state;               /* a marked section's repeat: 0 marked, 1 first pass, 2 repeating */
    SongPos repeat_mark, repeat_return;
    SongPos call_return;                /* where a called sequence returns to; 0 none */
} Channel;

/* The ADPCM voices the driver plays (commands $62 up): the unit the original had one of. */
typedef struct VoiceUnit {
    uint8_t priority;                   /* of the voice playing; 0 none */
    bool second_set;                    /* the voice is of the second set (the original's flag bit 7) */
    bool waiting;                       /* a voice waits to play, the unit having been busy (the original's flag bit 0) */
    uint8_t index;                      /* the voice within its set */
    uint8_t character;                  /* which character plays, as the last voice command saw it (bit 0) */
} VoiceUnit;

typedef enum VoiceVerdict {
    VOICE_DROPPED,                      /* a lower priority than the one playing: not started */
    VOICE_PLAY                          /* stop what plays and play this */
} VoiceVerdict;

typedef struct VoicePlay {
    uint32_t start;                     /* in ADPCM codes, two a byte */
    uint32_t length;
    uint8_t rate;                       /* the unit's rate code */
} VoicePlay;

/* The driver's decision on a voice command ($62 up), the same on both threads: the audio thread plays it, the game
   thread counts its length in updates (audio.c). `playing` is whether the unit is playing now. (SoundStartVoice) */
VoiceVerdict voice_request(VoiceUnit *unit, bool playing, uint8_t command, StageId stage, uint8_t character,
                           VoicePlay *play);
/* The voice waiting to play, asked for again (SoundDriverTick). */
VoicePlay voice_retry(const VoiceUnit *unit);
/* How long a play lasts, in updates of `update_hz`, rounded up (conversion guide section 6). */
uint32_t play_updates(uint32_t codes, uint32_t rate_mhz, uint32_t update_hz);
/* The frames a voice holds the unit for, by the original's frames: the whole ones it plays through; the frame it ends
   in is free (SoundStartVoice's priority, the game's intent rather than where in that frame the game's logic ran). */
uint32_t voice_frames(uint32_t codes, uint32_t rate_mhz);
/* The rate a rate code plays at, in thousandths of a hertz. */
uint32_t adpcm_rate_mhz(uint8_t rate);
/* The rate code itself, which the unit takes in four bits: is a fault (system/fault.h) for one over ADPCM_RATE_CODE_MAX. */
#define ADPCM_RATE_CODE_MAX 15
uint8_t adpcm_rate_code(uint8_t rate);

/* What the game sends the driver (audio.c sends, driver.c takes), one way and in order. */
typedef enum MessageKind {
    MSG_RESET,                          /* the driver as at power-on: all of its state cleared (what the original's RAM was at start) */
    MSG_INIT,                           /* SoundInit */
    MSG_COMMAND,                        /* a command of the driver (SoundCommand): `command`, with the stage and character */
    MSG_MUSIC_FADE,                     /* the driver's music fades out, a step every `on` frames */
    MSG_PAUSE,                          /* the game's pause went on or off: `on` */
    MSG_SOUND_LOADED,                   /* the sound the game loaded for the voices is the sample `sample` */
    MSG_VOICE_PLAY,                     /* play `sample` whole at rate code `rate` (ad_cplay) */
    MSG_VOICE_STOP,                     /* ad_stop */
    MSG_VOICE_FADE,                     /* take the sample voice's volume to `volume` over `ms` (cd_fade of the ADPCM) */
    MSG_VOICE_RESTORE,                  /* the sample voice's volume back to full (cd_fade 0) */
    MSG_STATE_SAVE,                     /* a save state (system/dev_state.c): the driver's state copied to driver_shared */
    MSG_STATE_LOAD                      /* a loaded state: the driver's state taken from driver_shared, the chip and voice set from it */
} MessageKind;

typedef struct AudioMessage {
    uint8_t kind;
    uint8_t command;
    StageId stage;                      /* the game's stage as it is (the driver ignores the secret flag itself) */
    uint8_t character;                  /* bit 0 the character */
    uint8_t on;
    uint8_t rate;
    uint8_t volume;
    uint32_t sample;
    uint32_t ms;
} AudioMessage;

#define SOUND_BYTES 0x10000u            /* a loaded sound's bytes: each fills the unit's 64 KB, so a voice's 16-bit place is in it */
#define ADPCM_VOICE 0                   /* the sample voice the ADPCM plays on */

#define FADE_STEPS 19                   /* the steps in which the music fades out */

typedef struct Driver {
    Channel ch[DRIVER_CHANNELS];
    uint8_t channels_on;                /* a bit for each channel that plays */
    uint8_t last_command;               /* the last command taken that started something (SoundCommandIn) */
    uint8_t fading;                     /* 0 not fading; 1 up while the music fades */
    uint8_t fade_step;                  /* the frames to its next step, */
    uint8_t fade_step_frames;           /* of so many each */
    bool paused;                        /* the game's pause as the driver last saw it */
    bool pause_asked;                   /* the game's pause now: the driver follows it at its next frame */
    bool second_balance;                /* the second balance table: command $FD */
    VoiceUnit voice;
    uint32_t ticks;                     /* the driver's frames, counted */
    uint32_t voice_over;                /* the frame from which the voice playing no longer holds the unit (voice_frames) */
    npce_sample sound;                  /* the sample the voices play: the sound the game last loaded */
} Driver;

/* psg.c: the PSG's six voices, as the driver sets them (a voice's level and balance are kept, as the chip's registers
   were, so a write of one leaves the other) */
void psg_set_level(unsigned voice, uint8_t level);          /* level 0 turns the voice off */
void psg_set_balance(unsigned voice, uint8_t balance);      /* left in the high four bits, right in the low four */
void voice_silence(unsigned voice);                               /* off, and its balance cleared */
void psg_set_period(unsigned voice, uint16_t period);
void psg_noise(unsigned voice, bool on, uint8_t rate);
void psg_load_wave(unsigned voice, uint8_t wave);           /* the voice off and silent, its waveform given */
void psg_main_volume(bool full);
void psg_lfo_off(void);

/* The chip's registers as the driver last wrote them (psg.c keeps them for save states: the engine's voices cannot be read). */
typedef struct PsgVoice {
    uint8_t level, balance;
    uint16_t period;
    uint8_t noise_on, noise_rate;
    uint8_t steps[32];
} PsgVoice;
typedef struct PsgState {
    PsgVoice voice[PSG_CHANNELS];
    uint8_t main_level;
} PsgState;
void psg_state_read(PsgState *out);
void psg_state_restore(const PsgState *in);     /* the registers taken and every one written to the engine's voices again */

/* A save state's part of the audio thread (development aid, system/dev_state.c): the driver, the chip and the sample voice's
   play. The game thread asks with MSG_STATE_SAVE and reads it once driver_shared_state is DRIVER_SHARED_READY; it fills it and
   sends MSG_STATE_LOAD to give one back. */
typedef struct VoiceNow {
    uint32_t sample, start, length;     /* the play last started (length 0: to the sample's end) */
    uint8_t rate;
    uint8_t playing;                    /* at the save: whether it still played, and the codes it had left */
    uint32_t left;
} VoiceNow;
typedef struct DriverShared {
    Driver driver;
    PsgState psg;
    VoiceNow voice;
} DriverShared;
enum { DRIVER_SHARED_IDLE, DRIVER_SHARED_ASKED, DRIVER_SHARED_READY };
extern DriverShared driver_shared;
int driver_shared_state(void);          /* DRIVER_SHARED_*, read with acquire */
void driver_shared_set(int state);      /* written with release */

/* channel.c: a channel's frame */
unsigned channel_voice(unsigned channel);                   /* the PSG voice a channel sounds on */
bool effect_holds(const Driver *d, unsigned channel);       /* an effect plays on the voice of PSG channel 4 or 5 */
void channel_silence(Driver *d, unsigned channel);          /* SoundSilenceChannel */
void channel_load_wave(Driver *d, unsigned channel, uint8_t wave);
void channel_start(Channel *c);                             /* SoundStartChannel */
void channel_set_pan(Channel *c, uint8_t pan);
void channel_start_envelope(Channel *c);
void channel_tick(Driver *d, unsigned channel);             /* SoundChannelTick */
void channel_start_note(Driver *d, unsigned channel, uint8_t note, uint8_t length, uint8_t gate, uint8_t volume);
void channel_rest(Driver *d, unsigned channel, uint8_t length);
void channel_set_length(Channel *c, uint8_t length, uint8_t gate);
void channel_glide_setup(Channel *c, uint16_t pitch);       /* aims the glide at a pitch, the note in the high byte of its 8.8 */

/* sequence.c: reading a sequence */
#define GLIDE_TO_COMMAND 0xF3           /* the sequence command the glide's lookahead takes */
bool sequence_read(Driver *d, unsigned channel, SongPos *pos);  /* SoundReadSequence; true when the sequence ended */
/* SoundReadCommand: the command at *pos with its typed arguments, *pos moved past them. A caller that only
   looks (SoundPeekCommand) gives a copy of its place. */
const SongCommand *sequence_read_command(SongPos *pos);

/* driver.c */
void music_tick(void);                                      /* the audio thread's frame: npce_music's tick */

#endif
