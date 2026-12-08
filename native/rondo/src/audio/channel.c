/*
 * channel.c: one channel of the sound driver, a frame at a time (audio thread).
 *
 * A channel plays a sequence of notes (sequence.c). Each frame its tempo is added to a phase; a carry is a tick, and on
 * a tick the note counts down and, at its end, the sequence is read on. Between ticks a sounding note only has its
 * volume and pitch run. What a note sounds like is the channel's volume (a base, less an envelope, a slide, a ramp, a
 * tremolo and the music's fade) and its pitch (a note, with transpose, fine tune, detunes, a glide, a vibrato and a
 * modulation). Each frame ends in calls on the PSG's voice (psg.c).
 *
 * Every figure is the original's, in the original's width: a byte wraps where the original's byte wrapped, and a value
 * the original kept as a low and a high byte is one 16-bit value with its whole part in the high byte.
 */
#include "audio/driver.h"

#define LEVEL_SILENT 0x1F               /* the envelope's attenuation at its quietest */
#define VOLUME_LIMIT 0x20               /* the chip's volume is five bits */
#define WAVE_NOISE 0xFF
#define NOISE_RATE_MASK 0x1F
#define PERIOD_MASK 0x0FFF              /* the chip's period is twelve bits */
#define OFFSET_NEGATIVE 0x40
#define OFFSET_ENTRIES 0x40
#define PAN_START 0x08
#define VOLUME_START 0x1F
#define TEMPO_START 0x01
#define PHASE_FULL 0xFF
#define TEMPO_PHASE_TOP 0x80
#define TEMPO_TICK 0x100                /* the phase at which a frame is a tick; the phase keeps what is over */

/* The PSG voice a channel sounds on: the effect channels 6 and 7 take over voices 4 and 5. */
unsigned channel_voice(unsigned channel)
{
    return channel < PSG_CHANNELS ? channel : channel - 2;
}

/* PSG channels 4 and 5 are left alone while an effect plays on their voices. */
bool effect_holds(const Driver *d, unsigned channel)
{
    return channel >= EFFECT_SHARED_FIRST && channel < PSG_CHANNELS && d->ch[channel + 2].command != 0;
}

/*
 * @routine 004E:6E5 SoundSetControl
 * WHAT IT DOES: Sets the channel's PSG voice's volume, on when not 0, and its balance by the channel's pan; channels
 * 4 and 5 are left alone while an effect plays on them.
 */
static void set_control(const Driver *d, unsigned channel, uint8_t volume)
{
    unsigned voice = channel_voice(channel);

    if (effect_holds(d, channel))
        return;
    psg_set_level(voice, volume);
    psg_set_balance(voice, pan_balance(d->second_balance, fixed_whole(d->ch[channel].pan)));
}

/*
 * @routine 004E:635 SoundSilenceChannel
 * WHAT IT DOES: Silences a channel: its envelope's level to $1F and its phase off, and the PSG voice's volume and
 * balance cleared, unless it is 4 or 5 and an effect plays on it.
 */
void channel_silence(Driver *d, unsigned channel)
{
    Channel *c = &d->ch[channel];

    c->env_level = LEVEL_SILENT;
    c->env_phase = 0;
    if (!effect_holds(d, channel))
        voice_silence(channel_voice(channel));
}

/*
 * @routine 004E:654 SoundLoadWave
 * WHAT IT DOES: Loads a waveform into the channel's PSG voice: the voice off, its waveform given. $FF loads none, and
 * channels 4 and 5 are left alone while an effect plays on them.
 */
void channel_load_wave(Driver *d, unsigned channel, uint8_t wave)
{
    if (wave == WAVE_NOISE || effect_holds(d, channel))
        return;
    psg_load_wave(channel_voice(channel), wave);
}

/*
 * @routine 004E:310 SoundSetPan
 * WHAT IT DOES: Sets a channel's pan outright, as set and as it plays, with no fraction.
 */
void channel_set_pan(Channel *c, uint8_t pan)
{
    c->pan_set = pan;
    c->pan = (uint16_t)(pan << 8);
}

/*
 * @routine 004E:62D SoundStartEnvelope
 * WHAT IT DOES: Starts a channel's envelope from its first phase.
 */
void channel_start_envelope(Channel *c)
{
    c->env_phase = 1;
}

/*
 * @routine 004D:4EE SoundStartChannel
 * WHAT IT DOES: Starts a channel from nothing: every effect off, its note due on the next tick, a length of 1, the
 * slide, envelope, loops and returns cleared, the volume base $1F, the pan 8, the tempo 1 with its phase full so the
 * first frame ticks. What the original left as it was (the tempo's fraction, the glide's set values, the vibrato's and
 * tremolo's speeds, the repeat marks) stays.
 */
void channel_start(Channel *c)
{
    /* The original clears the mask's low byte only (SoundStartChannel's list). The whole mask is cleared here, and the old high
       byte is not read afterwards: the mask is read only in modulate (channel.c), after its `modulation_speed == 0` return;
       modulation_speed is cleared further down in this routine and is assigned nowhere else but sequence.c's case $E5, which
       writes the speed and the whole mask together. */
    c->modulation_mask = 0;
    c->gate_timer = 0;
    c->last_length = 0;
    c->gate = 0;
    c->loop_a.passes = 0;
    c->loop_b.passes = 0;
    c->loop_a.volume_add = 0;
    c->loop_b.volume_add = 0;
    c->loop_a.detune = 0;
    c->loop_b.detune = 0;
    c->slide_step = 0;
    /* run-time state the original keeps: SoundPanStepLo is cleared, SoundPanStepHi stays - 0 or $FF, the sign of the last pan
       slide's step (slide_start); a $FF there is a step of -256 that slide_on runs until the pan reaches its target */
    c->pan_step = (int16_t)fixed_with_fraction((uint16_t)c->pan_step, 0);
    c->glide_frames_set = 0;
    /* run-time state the original keeps: SoundVibratoDepthLo is cleared, the depth's whole part stays (pitch_tick_plain reads
       the depth with no check of the maximum; the next note start, note_pitch, clears it) */
    c->vibrato_depth = fixed_with_fraction(c->vibrato_depth, 0);
    c->vibrato_depth_max = 0;
    c->vibrato_grow = 0;
    c->tremolo_depth = 0;
    c->wave = 0;
    c->transpose = 0;
    c->fine_tune = 0;
    c->ramp_by = 0;
    c->resting = false;
    c->modulation_speed = 0;

    c->note_length = 1;
    c->slide = 0;
    c->env_level = 0;
    c->attack_rate = 0;
    c->attack_level = 0;
    c->sustain_level = 0;
    c->env_phase = 0;
    c->volume_base = VOLUME_START;
    channel_set_pan(c, PAN_START);
    c->tempo_phase = PHASE_FULL;
    c->decay_rate = 0;
    c->release_rate = 0;
    /* The original writes SoundTempo only and keeps SoundTempoLo. The whole value is written here, and the old fraction is not
       read afterwards: the fraction changes the tempo only in tempo_slide_step, which returns while tempo_slide_by is 0;
       tempo_slide_by is cleared below and is assigned nowhere else but sequence.c's case $EB, whose next statement clears the
       fraction. */
    c->tempo = (uint16_t)(TEMPO_START * 256u);
    c->tempo_slide_by = 0;
    c->gate_set = 0;
    c->volume_default = 0;
    c->call_return = 0;
}

/* ---- pitch ---- */

/*
 * @routine 004E:69E SoundSetFrequency
 * WHAT IT DOES: Sets the channel's PSG voice's pitch for a note: the note's period less a fine share of the step to
 * the next note; on a channel whose waveform is noise, the noise frequency instead. Channels 4 and 5 are left alone
 * while an effect plays on them.
 */
static void set_frequency(const Driver *d, unsigned channel, uint16_t pitch)
{
    unsigned voice = channel_voice(channel);
    uint8_t note = (uint8_t)(pitch / 256u);
    uint8_t fine = (uint8_t)(pitch % 256u);
    unsigned entry = note & 0x7Fu;              /* the original indexed its period words by the note doubled in a byte */
    uint8_t step, share;

    if (effect_holds(d, channel))
        return;
    if (d->ch[channel].wave == WAVE_NOISE) {
        psg_noise(voice, true, (uint8_t)((note - 1) & NOISE_RATE_MASK));
        return;
    }
    /* the step is the original's byte (sound_driver.c SoundSetFrequency: `step = (uint8_t)(first - second)`, the two periods'
       low bytes), which is the low byte of the difference. The difference of entries 0 to 126 is 0 to 255 (the periods table
       in gen/audio_data.c); entry 127's neighbour is the first modulation word, so the byte wrap is reachable there and kept. */
    step = (uint8_t)(period_word(entry) - period_word(entry + 1u));
    share = (uint8_t)((step * fine) >> 8);
    psg_noise(voice, false, 0);
    /* the period less the share (a byte), wrapping in sixteen bits as the original's low and high subtract did, then the chip's
       twelve bits */
    psg_set_period(voice, (uint16_t)((uint16_t)(period_word(entry) - share) & PERIOD_MASK));
}

/*
 * @routine 004E:0FF SoundScaledOffset
 * @routine 004E:746 SoundMultiply
 * @routine 004E:768 SoundMultiplyNibble
 * WHAT IT DOES: A signed offset: an entry of the offset table times the channel's vibrato depth, negated when bit 6
 * of the byte is set.
 */
static int scaled_offset(const Channel *c, uint8_t byte)
{
    uint8_t entry = byte & 0x7F;
    int offset = vibrato_offset_scale(entry & (OFFSET_ENTRIES - 1)) * fixed_whole(c->vibrato_depth);

    return entry >= OFFSET_NEGATIVE ? -offset : offset;
}

/* The vibrato's phase moved on, and its offset for that phase. */
static int vibrato_offset(Channel *c)
{
    c->vibrato_phase = (uint8_t)(c->vibrato_phase + c->vibrato_speed);
    return scaled_offset(c, c->vibrato_phase);
}

/*
 * @routine 004E:1F2 SoundModulate
 * WHAT IT DOES: Adds a channel's modulation to a pitch offset: a table word at its phase, masked by channel; the
 * phase moves on by the channel's speed.
 */
static int modulate(Channel *c, int offset)
{
    uint16_t word = modulation_word(fixed_whole(c->modulation_phase));

    if (c->modulation_speed == 0)
        return offset;
    c->modulation_phase = (uint16_t)(c->modulation_phase + c->modulation_speed);
    return offset + (word & c->modulation_mask);
}

/*
 * @routine 004E:02A SoundPitchTick
 * WHAT IT DOES: A frame of a channel's pitch: its glide, after its delay, a step toward the target note and at the end
 * onto it; its vibrato, after its delay, growing to its depth; its modulation; then the PSG frequency for the pitch
 * with those offsets.
 */
static void pitch_tick(Driver *d, unsigned channel)
{
    Channel *c = &d->ch[channel];
    int offset = 0;

    if (c->glide_frames != 0) {
        if (c->glide_delay != 0) {
            c->glide_delay--;
        } else {
            c->glide_frames--;
            if (c->glide_frames == 0)
                c->pitch = c->glide_target;
            else
                c->pitch = (uint16_t)(c->pitch + c->glide_step);        /* the step is signed; the pitch wraps in sixteen bits */
        }
    }
    if (c->vibrato_depth_max != 0) {
        if (c->vibrato_wait != c->vibrato_delay) {
            c->vibrato_wait++;
        } else {
            if (fixed_whole(c->vibrato_depth) < c->vibrato_depth_max)
                c->vibrato_depth = (uint16_t)(c->vibrato_depth + c->vibrato_grow);
            offset = vibrato_offset(c);
        }
    }
    offset = modulate(c, offset);
    set_frequency(d, channel, (uint16_t)(c->pitch + offset));
}

/*
 * @routine 004E:159 SoundPitchTickPlain
 * WHAT IT DOES: A frame of a channel's pitch between ticks: the vibrato at its depth with no growing and no counting
 * of its wait; the pitch; the glide's step scaled by the tempo's phase and added, or taken off when it goes down; the
 * modulation; then the PSG frequency.
 * HOW: The step is shifted down one place for each bit of the tempo's phase above its highest set bit, and one more: a
 * power of two near the share of the tick gone. A phase of 0 (which the original loops on for ever) shifts by 9.
 */
static void pitch_tick_plain(Driver *d, unsigned channel)
{
    Channel *c = &d->ch[channel];
    int word = 0;

    if (c->vibrato_depth != 0 && c->vibrato_wait == c->vibrato_delay)
        word = vibrato_offset(c);
    word += c->pitch;
    if (c->glide_frames != 0 && c->glide_delay == 0) {
        bool down = c->glide_step < 0;
        unsigned step = down ? (unsigned)-c->glide_step : (unsigned)c->glide_step;
        unsigned shifts = 1;

        for (uint8_t phase = c->tempo_phase; phase != 0 && !(phase & TEMPO_PHASE_TOP); phase = (uint8_t)(phase << 1))
            shifts++;
        if (c->tempo_phase == 0)
            shifts = 9;
        step >>= shifts;
        word = down ? word - (int)step : word + (int)step;
    }
    word = modulate(c, word);
    set_frequency(d, channel, (uint16_t)word);
}

/*
 * @routine 004E:710 SoundDivide
 * WHAT IT DOES: Divides a word by a byte, sixteen steps of shift and subtract. Where the remainder's low byte is
 * under the divisor but its high byte is not 0, the high byte is taken down once before the subtract and again by
 * its borrow; the quotient keeps that, as the original's does.
 * HOW: This is the original's own algorithm and not a plain division: for a divisor over 128 the remainder reaches 256
 * with its low byte under the divisor, and the original then takes 256 off more (sound_driver.c SoundDivide, the
 * `division.took` branch at `fine != 0`, which also takes the high byte down), so its quotient differs from the true
 * one there. No plain division gives the same result on every input, so the steps are kept; the remainder is the
 * original's two bytes held as one 16-bit word.
 */
static uint16_t divide(uint16_t dividend, uint8_t divisor)
{
    uint16_t remainder = 0;             /* the original's two bytes, shifted on as one word */
    uint16_t quotient = 0;

    for (int step = 0; step < 16; step++) {
        remainder = (uint16_t)(remainder << 1 | dividend >> 15);
        dividend = (uint16_t)(dividend << 1);
        quotient = (uint16_t)(quotient << 1);
        if ((remainder & 0x00FFu) >= divisor) {
            /* the low byte is not under the divisor: it is taken off, with no borrow */
            remainder = (uint16_t)(remainder - divisor);
            quotient++;
        } else if (remainder >= 0x0100u) {
            /* the low byte is under it and the high byte is not 0: the high byte down once, then down again by the low
               byte's borrow, the low byte wrapping: the divisor and a whole high step off the word */
            remainder = (uint16_t)(remainder - divisor - 0x0100u);
            quotient++;
        }
    }
    return quotient;
}

/*
 * @routine 004D:6F6 SoundGlideSetup
 * WHAT IT DOES: Aims a channel's glide at a pitch: the target kept, and the step a frame that gets there from the
 * pitch it has now in the glide's frames. Nothing without a glide.
 */
void channel_glide_setup(Channel *c, uint16_t pitch)
{
    int16_t distance;

    if (c->glide_frames == 0)
        return;
    c->glide_target = pitch;
    distance = (int16_t)(c->glide_target - c->pitch);   /* the pitch's difference in sixteen bits, signed */
    if (distance < 0)
        c->glide_step = (int16_t)-(int)divide((uint16_t)-distance, c->glide_frames);
    else
        c->glide_step = (int16_t)divide((uint16_t)distance, c->glide_frames);
}

/* The pitch of a note with the transpose (the note wraps in a byte) and the signed fine tune below it, in sixteen bits: the
   original takes the note down one when the fine tune's sign is set, which is adding the signed fine tune to the 8.8. */
static uint16_t pitch_of(uint8_t note, const Channel *c)
{
    return (uint16_t)((uint8_t)(note + c->transpose) * 256 + c->fine_tune);
}

/*
 * @routine 004D:655 SoundNotePitch
 * WHAT IT DOES: Starts a channel's note at the pitch of the command: the note with the transpose, the signed fine tune
 * and both detunes; the vibrato from the start; a glide to it, from an offset below it or from the last note; the
 * frequency, the envelope from its start, the tremolo and the ramp from the start; then a frame of the pitch.
 */
static void note_pitch(Driver *d, unsigned channel, uint8_t note)
{
    Channel *c = &d->ch[channel];
    uint16_t last = c->pitch;
    uint16_t target = (uint16_t)(pitch_of(note, c) + c->loop_a.detune + c->loop_b.detune);

    c->pitch = target;
    c->vibrato_phase = 0;
    c->vibrato_wait = 0;
    c->vibrato_depth = 0;
    c->glide_frames = c->glide_frames_set;
    if (c->glide_frames != 0) {
        c->glide_delay = c->glide_delay_set;
        c->pitch = c->glide_from_last ? last : (uint16_t)(target - c->glide_offset);
        channel_glide_setup(c, target);
    }
    set_frequency(d, channel, c->pitch);
    channel_start_envelope(c);
    c->tremolo_phase = 0;
    c->tremolo_wait = 0;
    c->ramp = 0;
    pitch_tick(d, channel);
}

/* ---- volume ---- */

/*
 * @routine 004E:590 SoundEnvelopeStep
 * WHAT IT DOES: One frame of a channel's volume envelope. Start: the attack's level and timer, or straight to the
 * decay with no attack. Attack: a step louder each time its timer runs out, to the decay at full volume. Decay: a step
 * quieter, to the release at the sustain level. Release: a step quieter each time, without end. Off, and past the
 * release, nothing.
 */
static void envelope_step(Channel *c)
{
    switch (c->env_phase) {
    case 1:
        c->env_phase = 2;
        c->env_level = c->attack_level;
        if (c->attack_rate != 0) {
            c->env_timer = c->attack_rate;
        } else {
            c->env_phase++;
            c->env_timer = c->decay_rate;
        }
        break;
    case 2:
        if (--c->env_timer != 0)
            break;
        if (--c->env_level == 0) {
            c->env_phase++;
            c->env_timer = c->decay_rate;
        } else {
            c->env_timer = c->attack_rate;
        }
        break;
    case 3:
        if (--c->env_timer != 0)
            break;
        c->env_level++;
        if (c->env_level == c->sustain_level) {
            c->env_phase++;
            c->env_timer = c->release_rate;
        } else {
            c->env_timer = c->decay_rate;
        }
        break;
    case 4:
        if (--c->env_timer != 0)
            break;
        c->env_level++;
        c->env_timer = c->release_rate;
        break;
    default:
        break;
    }
}

/*
 * @routine 004E:27A SoundApplyVolume
 * WHAT IT DOES: A frame of the channel's envelope, then its PSG volume: the base, less the envelope, the slide, the
 * ramp and what is given, less the fade on the six PSG channels, plus the two additions; below 0 it is 0, above $1F
 * it is $1F.
 */
static void apply_volume(Driver *d, unsigned channel, uint8_t less)
{
    Channel *c = &d->ch[channel];
    uint8_t volume;

    envelope_step(c);
    volume = (uint8_t)(c->volume_base - c->env_level - fixed_whole(c->slide) - fixed_whole(c->ramp) - less);
    if (channel < PSG_CHANNELS)
        volume = (uint8_t)(volume - d->fading);
    volume = (uint8_t)(volume + c->loop_a.volume_add + c->loop_b.volume_add);
    /* the sum is a byte, as the original's (sound_driver.c SoundApplyVolume: `if (a & 0x80) a = 0`): the envelope level, the slide
       and the loops' additions can carry it past a signed range, so the byte's sign is the test and no whole-value form gives
       the same result on every input */
    if (volume & 0x80)
        volume = 0;
    else if (volume >= VOLUME_LIMIT)
        volume = VOLUME_LIMIT - 1;
    set_control(d, channel, volume);
}

/*
 * @routine 004E:21C SoundRampStep
 * WHAT IT DOES: Moves a channel's ramp on by its step, once the note's gate is over and only while the volume less
 * the slide is still at least the ramp.
 */
static void ramp_step(Channel *c)
{
    if (c->gate_timer != 0 || c->ramp_by == 0)
        return;
    if ((uint8_t)(c->volume_base - fixed_whole(c->slide)) < fixed_whole(c->ramp))
        return;
    c->ramp = (uint16_t)(c->ramp + c->ramp_by);
}

/*
 * @routine 004D:76F SoundVolumeTick
 * WHAT IT DOES: A frame of a channel's volume: its ramp, then, with a volume at all, its PSG volume, less its tremolo
 * once the tremolo's wait is over. Says whether the tremolo is still waiting.
 */
static bool volume_tick(Driver *d, unsigned channel)
{
    Channel *c = &d->ch[channel];
    uint8_t less = 0;

    ramp_step(c);
    if (c->volume_base == 0)
        return false;
    if (c->tremolo_depth != 0) {
        uint8_t phase, swing;

        if (c->tremolo_wait != c->tremolo_delay) {
            apply_volume(d, channel, 0);
            return true;
        }
        phase = (uint8_t)(c->tremolo_phase + c->tremolo_speed);
        c->tremolo_phase = phase;
        swing = (phase & 0x80) ? (uint8_t)(0 - phase) : phase;
        /* the swing shifted up by the depth, its top byte kept: depth places of its top bits (a depth of 16 or more leaves 0) */
        less = (uint8_t)(((unsigned)swing << (c->tremolo_depth < 16 ? c->tremolo_depth : 16)) >> 8);
    }
    apply_volume(d, channel, less);
    return false;
}

/* A slide on by its step until its whole part reaches the target; used by the volume and the pan.
   @routine 004D:743 SoundSlideStep
   @routine 004D:7CC SoundPanSlideStep */
static void slide_on(int16_t *step, uint16_t *value, uint8_t target)
{
    if (*step == 0)
        return;
    if (fixed_whole(*value) == target) {
        *step = 0;
        return;
    }
    *value = (uint16_t)(*value + *step);
}

/*
 * @routine 004E:245 SoundTempoSlideStep
 * WHAT IT DOES: Moves a channel's tempo toward its target by its step, as 8.8, and ends the slide when it gets there.
 */
static void tempo_slide_step(Channel *c)
{
    if (c->tempo_slide_by == 0)
        return;
    if (c->tempo_target == fixed_whole(c->tempo))
        c->tempo_slide_by = 0;
    else if (c->tempo_target > fixed_whole(c->tempo))
        c->tempo = (uint16_t)(c->tempo + c->tempo_slide_by);
    else
        c->tempo = (uint16_t)(c->tempo - c->tempo_slide_by);
}

/*
 * @routine 004E:129 SoundGlideLookahead
 * WHAT IT DOES: With no glide going, looks at the channel's next command: a $F3 is a glide to its note, after its
 * delay, over its frames, from the pitch now; it is taken and the glide aimed.
 */
static void glide_lookahead(Driver *d, unsigned channel, SongPos *pos)
{
    Channel *c = &d->ch[channel];
    SongPos next = *pos;
    const SongCommand *glide;

    if (c->glide_frames != 0)
        return;
    glide = sequence_read_command(&next);
    if (glide->op != GLIDE_TO_COMMAND)
        return;
    *pos = next;
    c->glide_delay = glide->args.glide_to.delay;
    c->glide_frames = glide->args.glide_to.frames;
    channel_glide_setup(c, pitch_of(glide->args.glide_to.note, c));
}

/* ---- notes ---- */

/* The gate's timer from the length: that many sixteenths of it, at least one frame (SoundMultiplyNibble, its product
   shifted down four places). */
static uint8_t gate_frames(uint8_t gate, uint8_t length)
{
    uint8_t frames = (uint8_t)(((gate & 0x0F) * length) >> 4);

    return frames == 0 ? 1 : frames;
}

/*
 * @routine 004D:7F8 SoundGateStep
 * WHAT IT DOES: A frame of the note's gate: while it sounds, its timer counts down; when it is over, the ramp moves on
 * while the volume less the slide is still at least the ramp, and the channel is silenced once it is not, or at once
 * with no ramp. Then a frame of the pitch.
 */
static void gate_step(Driver *d, unsigned channel)
{
    Channel *c = &d->ch[channel];
    bool silence = false;

    if (c->gate_timer != 0) {
        if (--c->gate_timer != 0) {
            pitch_tick(d, channel);
            return;
        }
        silence = c->ramp_by == 0;
    }
    if (!silence) {
        if ((uint8_t)(c->volume_base - fixed_whole(c->slide)) < fixed_whole(c->ramp)) {
            silence = true;
        } else {
            c->ramp = (uint16_t)(c->ramp + c->ramp_by);
            pitch_tick(d, channel);
            return;
        }
    }
    channel_silence(d, channel);
    pitch_tick(d, channel);
}

/*
 * @routine 004D:610 SoundStartNote
 * WHAT IT DOES: Starts a note from the command's three arguments: its length, its gate in sixteenths of the length, and
 * its volume, $10 up; its pitch; then its gate timer, at least a frame, or the whole length with no gate.
 */
void channel_start_note(Driver *d, unsigned channel, uint8_t note, uint8_t length, uint8_t gate, uint8_t volume)
{
    Channel *c = &d->ch[channel];

    c->last_length = length;
    c->gate = gate & 0x0F;
    c->volume_base = (uint8_t)((volume & 0x0F) + 0x10);
    note_pitch(d, channel, note);
    c->note_length = c->last_length;
    c->gate_timer = c->gate != 0 ? gate_frames(c->gate, c->note_length) : c->last_length;
}

/*
 * @routine 004E:2B0 SoundRest
 * WHAT IT DOES: A rest: the channel silenced for the length in the command's argument, with no gate and no volume.
 */
void channel_rest(Driver *d, unsigned channel, uint8_t length)
{
    Channel *c = &d->ch[channel];

    c->resting = true;
    channel_silence(d, channel);
    c->last_length = length;
    c->note_length = length;
    c->gate = 0;
    c->gate_timer = 0;
    c->volume_base = 0;
}

/*
 * @routine 004E:2CB SoundSetLength
 * WHAT IT DOES: Sets a note's length and its gate from the command's two arguments: the gate is that many sixteenths
 * of the length, at least one frame; a gate of 0 sounds the whole length.
 */
void channel_set_length(Channel *c, uint8_t length, uint8_t gate)
{
    c->last_length = length;
    c->note_length = length;
    c->gate = gate;
    c->gate_set = gate;
    c->gate_timer = gate != 0 ? gate_frames(gate, length) : length;
}

/*
 * @routine 004D:592 SoundChannelTick
 * @routine 004D:5F1 SoundLoadSequence
 * @routine 004D:5FC SoundSaveSequence
 * @routine 004D:607 SoundSequenceFromWord
 * WHAT IT DOES: A frame of one channel: its tempo is added to its phase, and a carry is a tick. Between ticks, a
 * playing note gets its volume and its pitch between ticks. On a tick, the note counts down, and at its end the
 * sequence is read on; the channel is switched off when its sequence ends. A rest only runs its tempo, slide and pan;
 * a note runs its gate, the tempo, the glide's lookahead, the slide, the pan and the volume, and counts the tremolo's
 * wait.
 */
void channel_tick(Driver *d, unsigned channel)
{
    Channel *c = &d->ch[channel];
    SongPos pos;
    unsigned phase = (unsigned)fixed_whole(c->tempo) + c->tempo_phase;

    if (phase < TEMPO_TICK) {                   /* between ticks */
        c->tempo_phase = (uint8_t)phase;
        if (c->resting)
            return;
        volume_tick(d, channel);
        pitch_tick_plain(d, channel);
        return;
    }
    c->tempo_phase = (uint8_t)(phase - TEMPO_TICK);
    pos = c->sequence;
    if (--c->note_length == 0) {
        if (sequence_read(d, channel, &pos)) {
            d->channels_on = (uint8_t)(d->channels_on & ~(1u << channel));
            return;
        }
    } else {
        if (c->resting) {
            tempo_slide_step(c);
            slide_on(&c->slide_step, &c->slide, c->slide_target);
            slide_on(&c->pan_step, &c->pan, c->pan_target);
            return;
        }
        gate_step(d, channel);
    }
    tempo_slide_step(c);
    glide_lookahead(d, channel, &pos);
    slide_on(&c->slide_step, &c->slide, c->slide_target);
    slide_on(&c->pan_step, &c->pan, c->pan_target);
    if (volume_tick(d, channel))
        c->tremolo_wait++;
}
