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
#define ARGS_KEPT 3u                    /* the driver's argument bytes (Driver.args) */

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
#define AUDIO_BALANCE_BYTES 272u        /* the second set's 16 plus a pan byte */
#define AUDIO_ATTACK_PRESETS 128u       /* the preset doubled in a byte */
#define AUDIO_DECAY_RATES 26u           /* the tens of a byte's rate, 0 to 25, and its units */
#define AUDIO_WAVES 256u

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
    audio_tables_load();
}

/* ---- decoding ---- */

typedef struct Decoded {
    uint8_t op, kept, length;
    uint8_t args[ARGS_KEPT];
    uint16_t target;                    /* a jump's or call's place */
} Decoded;

static uint16_t number_of[0x10000];     /* a place's command number; 0 not reached */
static bool reached[0x10000];
static uint16_t places[0x10000];
static unsigned place_count;

/* The command at a place as SoundReadCommand reads it: its byte, then its arguments, the count taken down until it goes
   negative (so a count above $80 reads none); the driver keeps the first three. */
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
    for (unsigned i = 0; i < read && i < ARGS_KEPT; i++)
        c.args[i] = song_byte((uint16_t)(at + 1u + i));
    c.kept = (uint8_t)(read < ARGS_KEPT ? read : ARGS_KEPT);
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

static void emit(void)
{
    reach_all();

    tg_print("static const SongCommand song_commands[] = {\n");
    tg_print("    { 0x00, 1, { 0x00, 0x00, 0x00 }, 0, 0 },\n");
    for (unsigned i = 0; i < place_count; i++) {
        uint16_t at = places[i];
        Decoded c = decode(at);
        uint16_t next = (c.op == COMMAND_RETURN || c.op == COMMAND_JUMP) ? 0u : number((uint16_t)(at + c.length));
        uint16_t target = (c.op == COMMAND_JUMP || c.op == COMMAND_CALL) ? number(c.target) : 0u;

        if (c.op != COMMAND_RETURN && c.op != COMMAND_JUMP && next == 0)
            tg_fail("the command after %04X was not reached", at);
        tg_print("    { 0x%02X, %u, { 0x%02X, 0x%02X, 0x%02X }, %u, %u },\n", c.op, c.kept, c.args[0], c.args[1], c.args[2],
                 next, target);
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
