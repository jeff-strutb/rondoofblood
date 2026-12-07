/*
 * sequence.c: a channel's sequence of commands (audio thread).
 *
 * A sequence is bytes of song data: a note (0 to $5F, with bit 7 set to take the last length), then $60 to $6F to set
 * the gate and $70 to $7F the volume of the notes that follow, $E0 a rest, $E1 a length, and from $E2 the commands that
 * set a channel's waveform, pan, vibrato, modulation, loops, tempo, tremolo, volume, glides, repeats and envelope, or
 * jump, call and return. The songs are held decoded (audio_tables.h): each command with its arguments, the command after
 * it, and a jump's or call's target, by number. Reading goes on to the next note, rest or length, which is what a tick of the channel plays (channel.c).
 */
#include "audio/driver.h"

#define NOTES_END 0x60
#define COMMANDS_FIRST 0xE2
#define COMMAND_REST 0xE0
#define COMMAND_LENGTH 0xE1
#define COMMAND_VOLUME_FIRST 0x70
#define VOLUME_STEPS 0x0F
#define RATE_TENS 10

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
    const SongCommand *c = song_command(*pos);
    uint8_t command = c->op;

    *pos = c->next;
    if (c->reuse_length)
        d->args[0] = d->ch[channel].last_length;
    /* the arguments the command read (tools/tablegen gen_audio.c counts them as the original did); the rest keep theirs */
    for (unsigned i = 0; i < c->kept; i++)
        d->args[i] = c->args[i];
    return command;
}

/* ---- the commands from $E2 up, each as the command's own routine ---- */

/* A slide's start by a step toward a target, down when the target is below the value now (SoundCommandPanSlide and
   SoundCommandVolumeSlide). */
static void slide_start(int16_t *step, uint8_t *target, uint8_t aim, uint8_t from, uint8_t by)
{
    *step = by;
    *target = aim;
    if (aim < from)
        /* the original writes the step's low byte 0 - by and its high byte 0 - 1 = $FF (the high byte was just written 0): as one
           value that is -by for a step of 1 to 255, and $FF00 = -256 for a step of 0 */
        *step = (int16_t)(by != 0 ? -(int)by : -0x100);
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
    /* the arguments are signed bytes (the volume step and the detune's sixteenths); the sums wrap in the original's 8 and 16 bits */
    loop->volume_add = (int8_t)(loop->volume_add + (int8_t)args[1]);
    loop->detune = (int16_t)(loop->detune + (int8_t)args[2] * 16);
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
        /* a state past 2: the original's own default does nothing (sound_driver.c SoundCommandRepeat, its last branch);
           the state is written only 0, 1 and 2 here */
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
    /* the original indexes the presets by the argument doubled in a byte; the generator refuses an argument past 15
       (gen_audio.c check_domains), so the preset is the argument */
    AttackPreset preset = attack_preset(args[0]);
    uint8_t rate = args[1];
    uint8_t tens = 0;

    c->attack_rate = preset.rate;
    c->attack_level = preset.level;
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

/* A command from $E2 up, run by its handler; true when it ended the channel's sequence.
   @routine 004E:2FF SoundCommandWave
   @routine 004E:309 SoundCommandPan
   @routine 004E:31A SoundCommandPanSlide
   @routine 004E:33B SoundCommandVibrato
   @routine 004E:354 SoundCommandVibratoGrow
   @routine 004E:36E SoundCommandModulation
   @routine 004E:387 SoundCommandLoopA
   @routine 004E:39E SoundCommandLoopAEnd
   @routine 004E:3F1 SoundCommandLoopB
   @routine 004E:408 SoundCommandLoopBEnd
   @routine 004E:45B SoundCommandTempo
   @routine 004E:462 SoundCommandTempoSlide
   @routine 004E:472 SoundCommandTranspose
   @routine 004E:479 SoundCommandTremolo
   @routine 004E:48C SoundCommandVolume
   @routine 004E:499 SoundCommandVolumeSlide
   @routine 004E:4BD SoundCommandGlideFromLast
   @routine 004E:4CC SoundCommandGlideFromBelow
   @routine 004E:4E5 SoundCommandFineTune
   @routine 004E:4EC SoundCommandRepeatMark
   @routine 004E:60C SoundCommandRamp
   @routine 004E:613 SoundCommandNothing
   @routine 0053:745 SoundCommandJump
   @routine 0053:750 SoundCommandCall */
/* `at` is the command read (its number), whose target a jump or call takes. */
static bool run_command(Driver *d, unsigned channel, uint8_t command, SongPos at, SongPos *pos)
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
        /* run-time state the original keeps: the grow's fraction is what SoundCommandVibratoGrow ($F9, a[0] << 4) gave it, the
           depth's whole part is the running depth (SoundCommandVibrato writes SoundVibratoGrowHi and SoundVibratoDepthLo only) */
        c->vibrato_grow = fixed_with_whole(c->vibrato_grow, a[2]);
        c->vibrato_depth = fixed_with_fraction(c->vibrato_depth, 0);
        break;
    case 0xE5:                                  /* SoundCommandModulation: the speed and the two masks, from the start */
        c->modulation_speed = a[0];
        c->modulation_mask = (uint16_t)(a[1] * 256u + a[2]);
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
        /* run-time state the original keeps: the fraction is what a running tempo slide (SoundCommandTempoSlide's step added each
           tick) left in SoundTempoLo; SoundCommandTempo writes SoundTempo (the whole part) only */
        c->tempo = fixed_with_whole(c->tempo, a[0]);
        break;
    case 0xEB:                                  /* SoundCommandTempoSlide: a step to a target tempo, from no fraction */
        c->tempo_slide_by = a[0];
        c->tempo = fixed_with_fraction(c->tempo, 0);        /* the whole part is the running tempo (SoundTempoLo cleared only) */
        c->tempo_target = a[1];
        break;
    case 0xEC:                                  /* SoundCommandTranspose */
        c->transpose = (int8_t)a[0];                /* a signed byte */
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
        slide_start(&c->slide_step, &c->slide_target, (uint8_t)(VOLUME_STEPS - a[1]), fixed_whole(c->slide), a[0]);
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
        c->fine_tune = (int8_t)a[0];                /* a signed byte */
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
        *pos = song_command(at)->target;
        break;
    case 0xFE:                                  /* SoundCommandCall: one level only */
        c->call_return = *pos;
        *pos = song_command(at)->target;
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
        SongPos at = *pos;
        uint8_t command = sequence_read_command(d, channel, pos);

        if (command >= COMMANDS_FIRST) {
            if (run_command(d, channel, command, at, pos))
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
