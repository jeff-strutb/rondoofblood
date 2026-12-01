/*
 * sequence.c: a channel's sequence of commands (audio thread).
 *
 * A sequence is bytes of song data: a note (0 to $5F, with bit 7 set to take the last length), then $60 to $6F to set
 * the gate and $70 to $7F the volume of the notes that follow, $E0 a rest, $E1 a length, and from $E2 the commands that
 * set a channel's waveform, pan, vibrato, modulation, loops, tempo, tremolo, volume, glides, repeats and envelope, or
 * jump, call and return. SoundCommandLengths (audio_tables.h) says how many argument bytes each command from $E0 takes.
 * Reading goes on to the next note, rest or length, which is what a tick of the channel plays (channel.c).
 */
#include "audio/driver.h"

#define NOTES_END 0x60
#define NOTE_REUSE_LENGTH 0x80
#define COMMANDS_LONG_FIRST 0xE0
#define COMMANDS_FIRST 0xE2
#define COMMAND_REST 0xE0
#define COMMAND_LENGTH 0xE1
#define COMMAND_VOLUME_FIRST 0x70
#define VOLUME_STEPS 0x0F
#define RATE_TENS 10

#define HI(v) ((uint8_t)((v) >> 8))
#define LO(v) ((uint8_t)(v))

/*
 * @routine 0053:6F1 SoundCommandLength
 * @routine 0053:6A3 SoundReadCommand
 * @routine 0053:6C6 SoundPeekCommand
 * WHAT IT DOES: Reads the channel's next sequence command and its arguments, moving the place on (or, for a caller
 * that gives a copy of its place, looking without moving it). Below $60 a note takes one argument, unless its bit 7
 * says to reuse the channel's last length, which goes into the arguments with none read; $60 up none, except the
 * commands from $E0 up, whose counts are a table.
 */
uint8_t sequence_read_command(Driver *d, unsigned channel, SongPos *pos)
{
    uint8_t command = song_byte(*pos);
    uint8_t count;
    uint8_t left;
    unsigned read = 0;

    (*pos)++;
    if ((command & 0x7F) < NOTES_END) {
        if (command < NOTE_REUSE_LENGTH) {
            count = 1;
        } else {
            command &= 0x7F;
            d->args[0] = d->ch[channel].last_length;
            count = 0;
        }
    } else if (command < COMMANDS_LONG_FIRST) {
        count = 0;
    } else {
        count = sequence_argument_count(command - COMMANDS_LONG_FIRST);
    }
    /* the count is taken down until it goes negative, so above $80 it reads none */
    for (left = count; (int8_t)(left = (uint8_t)(left - 1)) >= 0; read++) {
        if (read < sizeof d->args)
            d->args[read] = song_byte(*pos);
        (*pos)++;
    }
    return command;
}

/* ---- the commands from $E2 up, each as the command's own routine ---- */

/* A slide's start by a step toward a target, down when the target is below the value now (SoundCommandPanSlide and
   SoundCommandVolumeSlide). */
static void slide_start(uint16_t *step, uint8_t *target, uint8_t aim, uint8_t from, uint8_t by)
{
    *step = by;
    *target = aim;
    if (aim < from)
        *step = (uint16_t)(0xFF00 | (uint8_t)(0 - by));
}

/* A loop's end: after its passes, on with what it added cleared; otherwise the volume and the detune moved by the
   arguments (the detune's sixteenths signed) and back to its start. 0 passes loops for ever. */
static void loop_end(const uint8_t *args, Loop *loop, SongPos *pos)
{
    uint8_t passes = args[0];

    if (passes != 0 && ++loop->passes == passes) {
        loop->volume_add = 0;
        loop->detune = 0;
        return;
    }
    loop->volume_add = (uint8_t)(loop->volume_add + args[1]);
    loop->detune = (uint16_t)(loop->detune + (int16_t)((int16_t)(int8_t)args[2] * 16));
    *pos = loop->start;
}

static void loop_start(Loop *loop, SongPos pos)
{
    loop->start = pos;
    loop->passes = 0;
    loop->volume_add = 0;
    loop->detune = 0;
}

/*
 * @routine 004E:4FA SoundCommandRepeat
 * WHAT IT DOES: Command $F7, met three times: the first goes on; the second keeps its place and goes back to the
 * mark, playing the section again; the third goes back to where the second was, and the next pass goes on again.
 */
static void repeat(Channel *c, SongPos *pos)
{
    switch (c->repeat_state) {
    case 0:
        c->repeat_state = 1;
        break;
    case 1:
        c->repeat_state = 2;
        c->repeat_return = *pos;
        *pos = c->repeat_mark;
        break;
    case 2:
        c->repeat_state = 1;
        *pos = c->repeat_return;
        break;
    default:
        break;
    }
}

/*
 * @routine 004E:55B SoundCommandEnvelope
 * WHAT IT DOES: Command $FA: the channel's envelope: its attack from a preset, its decay and release rates from the
 * tens and units of the second argument, its sustain level.
 */
static void envelope(Channel *c, const uint8_t *args)
{
    uint8_t preset = (uint8_t)(args[0] << 1);
    uint8_t rate = args[1];
    uint8_t tens = 0;

    c->attack_rate = attack_preset_byte(preset);
    c->attack_level = attack_preset_byte((uint8_t)(preset + 1));
    while (rate >= RATE_TENS) {
        rate = (uint8_t)(rate - RATE_TENS);
        tens++;
    }
    c->decay_rate = decay_rate_preset(tens);
    c->release_rate = decay_rate_preset(rate);
    c->sustain_level = args[2];
}

/*
 * @routine 0053:765 SoundCommandReturn
 * WHAT IT DOES: Command $FF: back from a called sequence; with none to go back to, the end of the channel's sequence:
 * it is silenced, the main volume off while the sound is paused, the channel's command cleared from 4 up, and from 6 up
 * its priority too and the waveform given back to the PSG voice it shared. Says whether the sequence ended.
 */
static bool command_return(Driver *d, unsigned channel, SongPos *pos)
{
    Channel *c = &d->ch[channel];

    if (c->call_return != 0) {
        *pos = c->call_return;
        c->call_return = 0;
        return false;
    }
    channel_silence(d, channel);
    if (d->paused)
        psg_main_volume(false);
    if (channel >= EFFECT_SHARED_FIRST)
        c->command = 0;
    if (channel >= PSG_CHANNELS) {
        c->priority = 0;
        channel_load_wave(d, channel, d->ch[channel - 2].wave);
    }
    return true;
}

/* A command from $E2 up, run by its handler; true when it ended the channel's sequence. */
static bool run_command(Driver *d, unsigned channel, uint8_t command, SongPos *pos)
{
    Channel *c = &d->ch[channel];
    const uint8_t *a = d->args;

    switch (command) {
    case 0xE2:                                  /* SoundCommandWave: the channel's waveform, loaded */
        c->wave = a[0];
        channel_load_wave(d, channel, c->wave);
        break;
    case 0xE3:                                  /* SoundCommandPan: the channel's pan, unless it is 0 */
        if (a[0] != 0)
            channel_set_pan(c, a[0]);
        break;
    case 0xE4:                                  /* SoundCommandVibrato: delay, speed, the depth it grows to a whole step a frame */
        c->vibrato_delay = a[0];
        c->vibrato_speed = a[1];
        c->vibrato_depth_max = a[2];
        c->vibrato_grow = (uint16_t)(a[2] << 8 | LO(c->vibrato_grow));
        c->vibrato_depth = (uint16_t)(c->vibrato_depth & 0xFF00);
        break;
    case 0xE5:                                  /* SoundCommandModulation: the speed and the two masks, from the start */
        c->modulation_speed = a[0];
        c->modulation_mask = (uint16_t)(a[1] << 8 | a[2]);
        c->modulation_phase = 0;
        break;
    case 0xE6:                                  /* SoundCommandLoopA */
        loop_start(&c->loop_a, *pos);
        break;
    case 0xE7:                                  /* SoundCommandLoopAEnd */
        loop_end(a, &c->loop_a, pos);
        break;
    case 0xE8:                                  /* SoundCommandLoopB */
        loop_start(&c->loop_b, *pos);
        break;
    case 0xE9:                                  /* SoundCommandLoopBEnd */
        loop_end(a, &c->loop_b, pos);
        break;
    case 0xEA:                                  /* SoundCommandTempo: the tempo, its fraction kept */
        c->tempo = (uint16_t)(a[0] << 8 | LO(c->tempo));
        break;
    case 0xEB:                                  /* SoundCommandTempoSlide: a step to a target tempo, from no fraction */
        c->tempo_slide_by = a[0];
        c->tempo = (uint16_t)(c->tempo & 0xFF00);
        c->tempo_target = a[1];
        break;
    case 0xEC:                                  /* SoundCommandTranspose */
        c->transpose = a[0];
        break;
    case 0xED:                                  /* SoundCommandTremolo: delay, speed, depth */
        c->tremolo_delay = a[0];
        c->tremolo_speed = a[1];
        c->tremolo_depth = a[2];
        break;
    case 0xEE:                                  /* SoundCommandVolume: 0 to $0F, as the slide's attenuation $0F less it */
        c->slide = (uint16_t)((uint8_t)(VOLUME_STEPS - a[0]) << 8);
        break;
    case 0xEF:                                  /* SoundCommandVolumeSlide: down in attenuation when the target is below */
        slide_start(&c->slide_step, &c->slide_target, (uint8_t)(VOLUME_STEPS - a[1]), HI(c->slide), a[0]);
        break;
    case 0xF0:                                  /* SoundCommandGlideFromLast: from the last note, with no delay */
        c->glide_from_last = true;
        c->glide_delay_set = 0;
        c->glide_frames_set = a[0];
        break;
    case 0xF1:                                  /* SoundCommandGlideFromBelow: after a delay, from notes below the note */
        c->glide_from_last = false;
        c->glide_delay_set = a[0];
        c->glide_frames_set = a[1];
        c->glide_offset = (uint16_t)(a[2] << 8);
        break;
    case 0xF2:                                  /* SoundCommandFineTune */
        c->fine_tune = a[0];
        break;
    case 0xF6:                                  /* SoundCommandRepeatMark: the start of a section to be played twice */
        c->repeat_mark = *pos;
        c->repeat_state = 0;
        break;
    case 0xF7:                                  /* SoundCommandRepeat */
        repeat(c, pos);
        break;
    case 0xF8:                                  /* SoundCommandPanSlide */
        slide_start(&c->pan_step, &c->pan_target, a[1], c->pan_set, a[0]);
        break;
    case 0xF9:                                  /* SoundCommandVibratoGrow: sixteenths a frame */
        c->vibrato_grow = (uint16_t)(a[0] << 4);
        break;
    case 0xFA:
        envelope(c, a);
        break;
    case 0xFB:                                  /* SoundCommandRamp: the ramp's step */
        c->ramp_by = a[0];
        break;
    case 0xFD:                                  /* SoundCommandJump */
        *pos = (SongPos)(a[0] | a[1] << 8);
        break;
    case 0xFE:                                  /* SoundCommandCall: one level only */
        c->call_return = *pos;
        *pos = (SongPos)(a[0] | a[1] << 8);
        break;
    case 0xFF:
        return command_return(d, channel, pos);
    default:                                    /* SoundCommandNothing: $F3, $F4, $F5 and $FC */
        break;
    }
    return false;
}

/*
 * @routine 0053:645 SoundReadSequence
 * WHAT IT DOES: Reads a channel's sequence on to its next note, rest or length: commands $E2 up run their handlers, $60
 * to $6F set the gate notes take and $70 to $7F their volume, and the channel's place is kept. Says whether the
 * sequence ended.
 */
bool sequence_read(Driver *d, unsigned channel, SongPos *pos)
{
    Channel *c = &d->ch[channel];

    for (;;) {
        uint8_t command = sequence_read_command(d, channel, pos);

        if (command >= COMMANDS_FIRST) {
            if (run_command(d, channel, command, pos))
                return true;
        } else if (command == COMMAND_REST) {
            channel_rest(d, channel, d->args[0]);
            break;
        } else if (command == COMMAND_LENGTH) {
            channel_set_length(c, d->args[0], d->args[1]);
            break;
        } else if (command >= COMMAND_VOLUME_FIRST) {
            c->volume_default = command & 0x0F;
        } else if (command >= NOTES_END) {
            c->gate_set = command & 0x0F;
        } else {
            c->resting = false;
            d->args[1] = c->gate_set;
            d->args[2] = c->volume_default;
            channel_start_note(d, channel, command, d->args[0], d->args[1], d->args[2]);
            break;
        }
    }
    c->sequence = *pos;
    return false;
}
