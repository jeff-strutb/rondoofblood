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
 * that gives a copy of its place, looking without moving it). The command comes back with its typed arguments (audio_tables.h
 * SongArgs, decoded by the generator from the counts the original reads: below $60 a note takes one, unless its bit 7 says to
 * reuse the channel's last length, which the caller takes; $60 up none, except the commands from $E0 up, whose counts are a table).
 */
const SongCommand *sequence_read_command(SongPos *pos)
{
    const SongCommand *c = song_command(*pos);

    *pos = c->next;
    return c;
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
static void loop_end(const SongLoopEndArgs *args, Loop *loop, SongPos *pos)
{
    uint8_t passes = args->passes;

    if (passes != 0 && ++loop->passes == passes) {
        loop->volume_add = 0;
        loop->detune = 0;
        return;
    }
    /* the arguments are signed (the volume step and the detune's sixteenths); the sums wrap in the original's 8 and 16 bits */
    loop->volume_add = (int8_t)(loop->volume_add + args->volume_step);
    loop->detune = (int16_t)(loop->detune + args->detune_sixteenths * 16);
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
static void envelope(Channel *c, const SongEnvelopeArgs *args)
{
    /* the original indexes the presets by the argument doubled in a byte; the generator refuses an argument past 15
       (gen_audio.c check_domains), so the preset is the argument */
    AttackPreset preset = attack_preset(args->preset);
    uint8_t rate = args->rate;
    uint8_t tens = 0;

    c->attack_rate = preset.rate;
    c->attack_level = preset.level;
    while (rate >= RATE_TENS) {
        rate = (uint8_t)(rate - RATE_TENS);
        tens++;
    }
    c->decay_rate = decay_rate_preset(tens);
    c->release_rate = decay_rate_preset(rate);
    c->sustain_level = args->sustain;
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
/* `cmd` is the command read, whose target a jump or call takes. */
static bool run_command(Driver *d, unsigned channel, const SongCommand *cmd, SongPos *pos)
{
    Channel *c = &d->ch[channel];
    const SongArgs *a = &cmd->args;

    switch (cmd->op) {
    case 0xE2:                                  /* SoundCommandWave: the channel's waveform, loaded */
        c->wave = a->wave.wave;
        channel_load_wave(d, channel, c->wave);
        break;
    case 0xE3:                                  /* SoundCommandPan: the channel's pan, unless it is 0 */
        if (a->pan.pan != 0)
            channel_set_pan(c, a->pan.pan);
        break;
    case 0xE4:                                  /* SoundCommandVibrato: delay, speed, the depth it grows to a whole step a frame */
        c->vibrato_delay = a->vibrato.delay;
        c->vibrato_speed = a->vibrato.speed;
        c->vibrato_depth_max = a->vibrato.depth_max;
        /* run-time state the original keeps: the grow's fraction is what SoundCommandVibratoGrow ($F9, a[0] << 4) gave it, the
           depth's whole part is the running depth (SoundCommandVibrato writes SoundVibratoGrowHi and SoundVibratoDepthLo only) */
        c->vibrato_grow = fixed_with_whole(c->vibrato_grow, a->vibrato.depth_max);
        c->vibrato_depth = fixed_with_fraction(c->vibrato_depth, 0);
        break;
    case 0xE5:                                  /* SoundCommandModulation: the speed and the two masks, from the start */
        c->modulation_speed = a->modulation.speed;
        c->modulation_mask = a->modulation.mask;
        c->modulation_phase = 0;
        break;
    case 0xE6:                                  /* SoundCommandLoopA */
        loop_start(&c->loop_a, *pos);
        break;
    case 0xE7:                                  /* SoundCommandLoopAEnd */
        loop_end(&a->loop_end, &c->loop_a, pos);
        break;
    case 0xE8:                                  /* SoundCommandLoopB */
        loop_start(&c->loop_b, *pos);
        break;
    case 0xE9:                                  /* SoundCommandLoopBEnd */
        loop_end(&a->loop_end, &c->loop_b, pos);
        break;
    case 0xEA:                                  /* SoundCommandTempo: the tempo, its fraction kept */
        /* run-time state the original keeps: the fraction is what a running tempo slide (SoundCommandTempoSlide's step added each
           tick) left in SoundTempoLo; SoundCommandTempo writes SoundTempo (the whole part) only */
        c->tempo = fixed_with_whole(c->tempo, a->tempo.tempo);
        break;
    case 0xEB:                                  /* SoundCommandTempoSlide: a step to a target tempo, from no fraction */
        c->tempo_slide_by = a->tempo_slide.by;
        c->tempo = fixed_with_fraction(c->tempo, 0);        /* the whole part is the running tempo (SoundTempoLo cleared only) */
        c->tempo_target = a->tempo_slide.target;
        break;
    case 0xEC:                                  /* SoundCommandTranspose */
        c->transpose = a->transpose.steps;
        break;
    case 0xED:                                  /* SoundCommandTremolo: delay, speed, depth */
        c->tremolo_delay = a->tremolo.delay;
        c->tremolo_speed = a->tremolo.speed;
        c->tremolo_depth = a->tremolo.depth;
        break;
    case 0xEE:                                  /* SoundCommandVolume: 0 to $0F, as the slide's attenuation $0F less it */
        c->slide = (uint16_t)((uint8_t)(VOLUME_STEPS - a->volume.volume) << 8);
        break;
    case 0xEF:                                  /* SoundCommandVolumeSlide: down in attenuation when the target is below */
        slide_start(&c->slide_step, &c->slide_target, (uint8_t)(VOLUME_STEPS - a->volume_slide.volume), fixed_whole(c->slide), a->volume_slide.by);
        break;
    case 0xF0:                                  /* SoundCommandGlideFromLast: from the last note, with no delay */
        c->glide_from_last = true;
        c->glide_delay_set = 0;
        c->glide_frames_set = a->glide_last.frames;
        break;
    case 0xF1:                                  /* SoundCommandGlideFromBelow: after a delay, from notes below the note */
        c->glide_from_last = false;
        c->glide_delay_set = a->glide_below.delay;
        c->glide_frames_set = a->glide_below.frames;
        c->glide_offset = (uint16_t)(a->glide_below.offset << 8);
        break;
    case 0xF2:                                  /* SoundCommandFineTune */
        c->fine_tune = a->fine_tune.sixteenths;
        break;
    case 0xF6:                                  /* SoundCommandRepeatMark: the start of a section to be played twice */
        c->repeat_mark = *pos;
        c->repeat_state = 0;
        break;
    case 0xF7:                                  /* SoundCommandRepeat */
        repeat(c, pos);
        break;
    case 0xF8:                                  /* SoundCommandPanSlide */
        slide_start(&c->pan_step, &c->pan_target, a->pan_slide.pan, c->pan_set, a->pan_slide.by);
        break;
    case 0xF9:                                  /* SoundCommandVibratoGrow: sixteenths a frame */
        c->vibrato_grow = (uint16_t)(a->vibrato_grow.sixteenths << 4);
        break;
    case 0xFA:
        envelope(c, &a->envelope);
        break;
    case 0xFB:                                  /* SoundCommandRamp: the ramp's step */
        c->ramp_by = a->ramp.by;
        break;
    case 0xFD:                                  /* SoundCommandJump */
        *pos = cmd->target;
        break;
    case 0xFE:                                  /* SoundCommandCall: one level only */
        c->call_return = *pos;
        *pos = cmd->target;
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
        const SongCommand *cmd = sequence_read_command(pos);
        uint8_t command = cmd->op;

        if (command >= COMMANDS_FIRST) {
            if (run_command(d, channel, cmd, pos))
                return true;
        } else if (command == COMMAND_REST) {
            channel_rest(d, channel, cmd->args.length.length);
            break;
        } else if (command == COMMAND_LENGTH) {
            channel_set_length(c, cmd->args.set_length.length, cmd->args.set_length.gate);
            break;
        } else if (command >= COMMAND_VOLUME_FIRST) {
            c->volume_default = command & 0x0F;
        } else if (command >= NOTES_END) {
            c->gate_set = command & 0x0F;
        } else {
            uint8_t length = cmd->reuse_length ? c->last_length : cmd->args.length.length;

            c->resting = false;
            channel_start_note(d, channel, command, length, c->gate_set, c->volume_default);
            break;
        }
    }
    c->sequence = *pos;
    return false;
}
