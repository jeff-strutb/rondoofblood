/*
 * gen_audio.c: the sound driver's tables and songs (src/data/audio_data.h), from the kernel's second block (the extraction reader
 * read/data/audio_tables.c). No stage context: the block is resident.
 *
 * The songs are the driver's sequences of commands, which the original read byte by byte from places in the block and moved
 * between by places its data held (a jump's or call's target, each channel's start in the music and effect lists). Here each
 * command the driver can reach is decoded once into a SongCommand, numbered from 1 in the order of its place, and every place is
 * replaced by a command's number: the command after it, a jump's or call's target, a list's start. Number 0 is the driver's
 * "none" (a return with nothing to return to, as the original's place 0 was) and stands where the original read the block's
 * zeros at place 0: a note 0 holding 0, whose next command is itself.
 *
 * What the driver reaches: from each music's six channel starts and each effect's channel starts, every command read on from
 * there (SoundReadCommand reads the next command after each), a jump's target in place of the next, and a call's target as well
 * as the next (the call returns to the next). A return ($FF) ends a read: what follows it is reached only if some other command
 * names it. Loop starts, repeat marks and repeat returns are always the command after one already reached.
 */
#include <stdlib.h>
#include <string.h>

#include "data/audio_tables.h"
#include "tablegen.h"

#define BLOCK_FIRST 0x8000u
#define BLOCK_END 0xE000u               /* 12 sectors from $8000 */
#define NOTES_END 0x60u
#define NOTE_REUSE_LENGTH 0x80u
#define COMMANDS_LONG_FIRST 0xE0u
#define COMMAND_JUMP 0xFDu
#define COMMAND_CALL 0xFEu
#define COMMAND_RETURN 0xFFu
#define ARGS_MOST 3u                    /* the most argument bytes a typed command takes */

#define MUSIC_FIRST 0x55u               /* audio/driver.c: the commands that start music, to MUSIC_LAST */
#define MUSIC_LAST 0x61u
#define MUSICS (MUSIC_LAST - MUSIC_FIRST + 1u)
#define MUSIC_CHANNELS 6u
#define EFFECTS MUSIC_FIRST             /* the commands below music start effects */
#define COMMAND_PAIRED 0x3Du            /* from here an effect plays on both effect channels: its list's first two places */
#define VOICE_FIRST 0x62u               /* audio/voice.c: a voice command less $62 indexes the first set, less $72 the second */
#define VOICE_SECOND_FIRST 0x72u
#define VOICE_COMMANDS_END 0xFCu        /* audio/driver.c: $FC up are the driver's own commands */
#define VOICES_FIRST_COUNT (VOICE_COMMANDS_END - VOICE_FIRST)
#define VOICES_SECOND_COUNT (VOICE_COMMANDS_END - VOICE_SECOND_FIRST)

/* the lengths src/data/audio_data.h gives its arrays: every index the driver can give (audio/channel.c, sequence.c) */
#define AUDIO_PERIODS 129u              /* the note 0 to 127, and note 128 that the step of note 127 reads */
#define AUDIO_MODULATION_WORDS 256u     /* a word at each whole step of the phase, 0 to 255 */
#define AUDIO_OFFSET_SCALES 64u
#define AUDIO_BALANCE_BYTES 32u         /* src/data/audio_data.h: two sets of 16 */
#define AUDIO_ATTACK_PRESETS 16u        /* 0x8D31 to 0x8D51, a pair each */
#define AUDIO_DECAY_RATES 10u           /* ten rates (ram.h:737) */
#define AUDIO_WAVES 90u                 /* $BD11 to $C850, 32 bytes each: the disc holds $FF after it to the end of the block ($DFFF) */
#define WAVE_NOISE 0xFFu                /* a channel's waveform $FF is noise: none is loaded (audio/channel.c) */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
    audio_tables_load();
}

/* ---- decoding ---- */

typedef struct Decoded {
    uint8_t op, length, read;           /* read: the argument bytes the command has (the first ARGS_MOST are in args) */
    uint8_t args[ARGS_MOST];
    uint16_t target;                    /* a jump's or call's place */
} Decoded;

static uint16_t number_of[0x10000];     /* a place's command number; 0 not reached */
static bool reached[0x10000];
static uint16_t places[0x10000];
static unsigned place_count;

/* The command at a place as SoundReadCommand reads it: its byte, then its arguments, the count taken down until it goes
   negative (so a count above $80 reads none); args holds the first three. */
static Decoded decode(uint16_t at)
{
    Decoded c = { 0 };
    unsigned count, read;

    if (at < BLOCK_FIRST || at >= BLOCK_END)
        tg_fail("a song reaches place %04X, outside the driver's block", at);
    c.op = song_byte(at);
    if ((c.op & 0x7Fu) < NOTES_END)
        count = c.op < NOTE_REUSE_LENGTH ? 1u : 0u;
    else if (c.op < COMMANDS_LONG_FIRST)
        count = 0;
    else
        count = sequence_argument_count(c.op - COMMANDS_LONG_FIRST);
    read = count <= 0x80u ? count : 0u;
    if ((unsigned)at + 1u + read > BLOCK_END)
        tg_fail("the song command at %04X runs past the block", at);
    for (unsigned i = 0; i < read && i < ARGS_MOST; i++)
        c.args[i] = song_byte((uint16_t)(at + 1u + i));
    c.read = (uint8_t)read;
    c.length = (uint8_t)(1u + read);
    if (c.op == COMMAND_JUMP || c.op == COMMAND_CALL) {
        if (read < 2u)                  /* its target would be arguments left from an earlier command */
            tg_fail("the jump or call at %04X reads %u argument bytes", at, read);
        c.target = (uint16_t)(c.args[0] | c.args[1] << 8);
    }
    return c;
}

static void reach(uint16_t from)
{
    static uint16_t work[0x10000];
    unsigned top = 0;

    if (reached[from])
        return;
    reached[from] = true;
    work[top++] = from;
    while (top) {
        uint16_t at = work[--top];
        Decoded c = decode(at);
        uint16_t next = (uint16_t)(at + c.length);
        uint16_t follow[2];
        unsigned n = 0;

        if (c.op == COMMAND_JUMP) {
            follow[n++] = c.target;
        } else if (c.op == COMMAND_CALL) {
            follow[n++] = c.target;
            follow[n++] = next;
        } else if (c.op != COMMAND_RETURN) {
            follow[n++] = next;
        }
        for (unsigned i = 0; i < n; i++)
            if (!reached[follow[i]]) {
                reached[follow[i]] = true;
                work[top++] = follow[i];
            }
    }
}

static uint16_t effect_place(unsigned command, unsigned channel)
{
    EffectEntry e = effect_entry(command);

    return song_word((SongPos)(e.list + 2u * channel));
}

static unsigned effect_channels(unsigned command)
{
    return command >= COMMAND_PAIRED ? 2u : 1u;
}

static void reach_all(void)
{
    memset(reached, 0, sizeof reached);
    memset(number_of, 0, sizeof number_of);
    place_count = 0;
    for (unsigned m = 0; m < MUSICS; m++)
        for (unsigned ch = 0; ch < MUSIC_CHANNELS; ch++)
            reach(music_sequence(m, ch));
    for (unsigned e = 0; e < EFFECTS; e++)
        for (unsigned ch = 0; ch < effect_channels(e); ch++)
            reach(effect_place(e, ch));
    for (unsigned at = 0; at < 0x10000u; at++)
        if (reached[at]) {
            places[place_count++] = (uint16_t)at;
            number_of[at] = (uint16_t)place_count;      /* numbers from 1 */
        }
    if (place_count >= 0xFFFFu)
        tg_fail("%u song commands do not fit a SongPos", place_count);
}

/* The number of a place a reached command names; 0 for the place after a command whose next is never read. */
static uint16_t number(uint16_t at)
{
    return number_of[at];
}

/* ---- the tables ---- */

static uint8_t offset_scale(unsigned i) { return vibrato_offset_scale(i); }
static uint8_t decay_rate(unsigned i) { return decay_rate_preset(i); }
/* The word at a step: the original's table read two bytes from the step, the steps a byte apart. */
static uint16_t modulation(unsigned i) { return (uint16_t)(modulation_byte(i) | modulation_byte(i + 1u) << 8); }
/* A balance by (second set) x 16 + pan, the pan a byte: the table read on past its two sets as the driver read it. */
static uint8_t balance(unsigned i) { return pan_balance(false, i); }

/* The domains of the three tables cut to their own entries (audio/sequence.c, channel.c), proved over every command the driver reaches:
   a pan (the $E3 argument 0 or 1 to 15; the $F8 slide's target, its second argument) names one of a set's 16 balances, so the
   second set's offset plus the pan lies in the 32; the $FA envelope's preset (its first argument, doubled to a byte offset and
   its next) names a pair of the 16, and its rate (the second argument, counted down by 10) has tens and units below 10, so the
   rate is below 100. */
static void check_domains(void)
{
    for (unsigned i = 0; i < place_count; i++) {
        Decoded c = decode(places[i]);

        if (c.op == 0xE3u && c.args[0] >= BALANCES_PER_SET)
            tg_fail("the pan at %04X is %u, past the balance set of %u", places[i], c.args[0], BALANCES_PER_SET);
        if (c.op == 0xF8u && c.args[1] >= BALANCES_PER_SET)
            tg_fail("the pan slide at %04X aims at %u, past the balance set of %u", places[i], c.args[1], BALANCES_PER_SET);
        if (c.op == 0xE2u && c.args[0] != WAVE_NOISE && c.args[0] >= AUDIO_WAVES)
            tg_fail("the waveform at %04X is %u, past the %u the disc holds", places[i], c.args[0], AUDIO_WAVES);
        if (c.op == 0xFAu && c.args[0] >= AUDIO_ATTACK_PRESETS)
            tg_fail("the envelope at %04X names attack preset %u of %u", places[i], c.args[0], AUDIO_ATTACK_PRESETS);
        if (c.op == 0xFAu && c.args[1] >= 10u * AUDIO_DECAY_RATES)
            tg_fail("the envelope at %04X has rate %u, its tens past the %u decay rates", places[i], c.args[1], AUDIO_DECAY_RATES);
    }
}

static void check_count(uint16_t at, const Decoded *c, unsigned want)
{
    if (c->read != want)
        tg_fail("the song command %02X at %04X has %u argument bytes, its routine reads %u", c->op, at, c->read, want);
}

/* The typed arguments of a command, printed as the member of SongArgs its op names. The count of bytes the command has must be the
   count its routine reads (sound_driver.c SoundCommand*): a command read with more or fewer would have the routine use bytes of an
   earlier command, so the generator stops. The commands that read none ($E6, $E8, $F4 to $F7, $FC, $FD to $FF) and the jump's and call's
   target bytes (in `target`) set no member. */
static void print_args(uint16_t at, const Decoded *c, bool note, bool reuse)
{
    const uint8_t *a = c->args;

    if (note) {
        unsigned want = reuse ? 0u : 1u;

        if (c->read != want)
            tg_fail("the note at %04X has %u argument bytes, its form takes %u", at, c->read, want);
        tg_print("{ .length = { %u } }", reuse ? 0u : a[0]);
        return;
    }
    if (c->op < COMMANDS_LONG_FIRST) {                  /* $60 to $7F set the gate and the volume of the notes after: no argument */
        check_count(at, c, 0u);
        tg_print("{ .length = { 0 } }");
        return;
    }
    switch (c->op) {
    case 0xE0u: check_count(at, c, 1u); tg_print("{ .length = { %u } }", a[0]); return;
    case 0xE1u: check_count(at, c, 2u); tg_print("{ .set_length = { %u, %u } }", a[0], a[1]); return;
    case 0xE2u: check_count(at, c, 1u); tg_print("{ .wave = { %u } }", a[0]); return;
    case 0xE3u: check_count(at, c, 1u); tg_print("{ .pan = { %u } }", a[0]); return;
    case 0xE4u: check_count(at, c, 3u); tg_print("{ .vibrato = { %u, %u, %u } }", a[0], a[1], a[2]); return;
    case 0xE5u: check_count(at, c, 3u); tg_print("{ .modulation = { %u, 0x%04X } }", a[0], (unsigned)(a[1] * 256u + a[2])); return;
    case 0xE7u:
    case 0xE9u: check_count(at, c, 3u); tg_print("{ .loop_end = { %u, %d, %d } }", a[0], (int)(int8_t)a[1], (int)(int8_t)a[2]); return;
    case 0xEAu: check_count(at, c, 1u); tg_print("{ .tempo = { %u } }", a[0]); return;
    case 0xEBu: check_count(at, c, 2u); tg_print("{ .tempo_slide = { %u, %u } }", a[0], a[1]); return;
    case 0xECu: check_count(at, c, 1u); tg_print("{ .transpose = { %d } }", (int)(int8_t)a[0]); return;
    case 0xEDu: check_count(at, c, 3u); tg_print("{ .tremolo = { %u, %u, %u } }", a[0], a[1], a[2]); return;
    case 0xEEu: check_count(at, c, 1u); tg_print("{ .volume = { %u } }", a[0]); return;
    case 0xEFu: check_count(at, c, 2u); tg_print("{ .volume_slide = { %u, %u } }", a[0], a[1]); return;
    case 0xF0u: check_count(at, c, 1u); tg_print("{ .glide_last = { %u } }", a[0]); return;
    case 0xF1u: check_count(at, c, 3u); tg_print("{ .glide_below = { %u, %u, %u } }", a[0], a[1], a[2]); return;
    case 0xF2u: check_count(at, c, 1u); tg_print("{ .fine_tune = { %d } }", (int)(int8_t)a[0]); return;
    case 0xF3u: check_count(at, c, 3u); tg_print("{ .glide_to = { %u, %u, %u } }", a[0], a[1], a[2]); return;
    case 0xF8u: check_count(at, c, 2u); tg_print("{ .pan_slide = { %u, %u } }", a[0], a[1]); return;
    case 0xF9u: check_count(at, c, 1u); tg_print("{ .vibrato_grow = { %u } }", a[0]); return;
    case 0xFAu: check_count(at, c, 3u); tg_print("{ .envelope = { %u, %u, %u } }", a[0], a[1], a[2]); return;
    case 0xFBu: check_count(at, c, 1u); tg_print("{ .ramp = { %u } }", a[0]); return;
    case 0xE6u: case 0xE8u: case 0xF4u: case 0xF5u: case 0xF6u: case 0xF7u: case 0xFCu: case 0xFFu:
        tg_print("{ .length = { 0 } }");              /* the routine reads no argument (the member is not used) */
        return;
    case COMMAND_JUMP:
    case COMMAND_CALL:
        if (c->read != 2u)
            tg_fail("the jump or call at %04X reads %u argument bytes", at, c->read);
        tg_print("{ .length = { 0 } }");              /* the two bytes are the target */
        return;
    default:
        tg_fail("the song command %02X at %04X has no typed arguments", c->op, at);
    }
}

static void emit(void)
{
    reach_all();
    check_domains();

    tg_print("static const SongCommand song_commands[] = {\n");
    tg_print("    { 0x00, false, { .length = { 0 } }, 0, 0 },\n");
    for (unsigned i = 0; i < place_count; i++) {
        uint16_t at = places[i];
        Decoded c = decode(at);
        uint16_t next = (c.op == COMMAND_RETURN || c.op == COMMAND_JUMP) ? 0u : number((uint16_t)(at + c.length));
        uint16_t target = (c.op == COMMAND_JUMP || c.op == COMMAND_CALL) ? number(c.target) : 0u;

        if (c.op != COMMAND_RETURN && c.op != COMMAND_JUMP && next == 0)
            tg_fail("the command after %04X was not reached", at);
        bool note = (c.op & 0x7Fu) < NOTES_END;
        bool reuse = note && c.op >= NOTE_REUSE_LENGTH;

        tg_print("    { 0x%02X, %s, ", note ? c.op & 0x7Fu : c.op, reuse ? "true" : "false");
        print_args(at, &c, note, reuse);
        tg_print(", %u, %u },\n", next, target);
    }
    tg_print("};\n\nconst AudioData audio_data = {\n");
    tg_print("    .song_commands = song_commands,\n    .song_command_count = %u,\n", place_count + 1u);

    /* the periods: a word a note (the original's table is a word for each note, the note doubled in the byte that indexes it), up to note 128 */
    tg_print("    .periods = {");
    for (unsigned n = 0; n < AUDIO_PERIODS; n++)
        tg_print("%s0x%04X,", n % 12 == 0 ? "\n        " : " ", (unsigned)(period_byte(2u * n) | period_byte(2u * n + 1u) << 8));
    tg_print("\n    },\n");
    tg_u16_array("modulation", AUDIO_MODULATION_WORDS, modulation);
    tg_u8_array("offset_scales", AUDIO_OFFSET_SCALES, offset_scale);
    tg_u8_array("balances", AUDIO_BALANCE_BYTES, balance);
    tg_print("    .attack_presets = {");
    for (unsigned p = 0; p < AUDIO_ATTACK_PRESETS; p++)
        tg_print("%s{ 0x%02X, 0x%02X },", p % 8 == 0 ? "\n        " : " ", attack_preset_byte(2u * p), attack_preset_byte(2u * p + 1u));
    tg_print("\n    },\n");
    tg_u8_array("decay_rates", AUDIO_DECAY_RATES, decay_rate);
    tg_print("    .waves = {");
    for (unsigned w = 0; w < AUDIO_WAVES; w++) {
        uint8_t steps[32];

        wave_steps((uint8_t)w, steps);
        tg_print("\n        {");
        for (unsigned s = 0; s < 32u; s++)
            tg_print(" %u,", steps[s]);
        tg_print(" },");
    }
    tg_print("\n    },\n    .effects = {");
    for (unsigned e = 0; e < EFFECTS; e++)
        tg_print("\n        { 0x%02X, %u, %u },", effect_entry(e).priority, number(effect_place(e, 0)),
                 effect_channels(e) == 2u ? number(effect_place(e, 1)) : 0u);
    tg_print("\n    },\n    .music = {");
    for (unsigned m = 0; m < MUSICS; m++) {
        tg_print("\n        {");
        for (unsigned ch = 0; ch < MUSIC_CHANNELS; ch++)
            tg_print(" %u,", number(music_sequence(m, ch)));
        tg_print(" },");
    }
    tg_print("\n    },\n    .voices_first = {");
    for (unsigned v = 0; v < VOICES_FIRST_COUNT; v++) {
        VoiceEntry e = voice_entry(false, v);

        tg_print("\n        { 0x%02X, 0x%04X, 0x%04X, 0x%02X },", e.priority, e.start, e.length, e.rate);
    }
    tg_print("\n    },\n    .voices_second = {");
    for (unsigned v = 0; v < VOICES_SECOND_COUNT; v++) {
        VoiceEntry e = voice_entry(true, v);

        tg_print("\n        { 0x%02X, 0x%04X, 0x%04X, 0x%02X },", e.priority, e.start, e.length, e.rate);
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_audio, "audio_data", "data/audio_data.h", load, emit, false);
