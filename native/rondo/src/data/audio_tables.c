/*
 * audio_tables.c: the sound driver's tables and songs, read from the kernel's second block (audio_tables.h).
 *
 * The block is what the original's boot read from sectors $4D to $58 to $8000 (docs/rondo/HANDBOOK.md, Code; assets.csv
 * boot_resident_b, packaged whole): 12 sectors, 24,576 bytes, the driver's code and its data. Every place below is the
 * one the original's code reads it at (config/rondo/symbols.csv, src/rondo/include/ram.h), counted from the block's
 * first byte. Nothing but this file knows them.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/audio_tables.h"
#include "data/data_internal.h"

#define BLOCK_FIRST 0x8000u             /* where the original mapped the block */
#define BLOCK_BYTES (12u * 2048u)

/* the tables' places, as the driver read them */
#define PERIODS 0x8F8Eu                 /* SoundPeriods: a word a note */
#define MODULATION 0x908Eu              /* SoundModulationTable */
#define OFFSET_SCALES 0x88BFu           /* SoundOffsetTable: 64 */
#define BALANCES 0x87ACu                /* SoundBalances: 16 each, two sets */
#define ATTACK_PRESETS 0x8D31u          /* SoundAttackPresets: a pair each */
#define RATE_PRESETS 0x8D51u            /* SoundRatePresets: ten */
#define COMMAND_LENGTHS 0xB7A2u         /* SoundCommandLengths: commands $E0 up */
#define EFFECTS 0xB7FBu                 /* SoundEffectTable: three bytes a command (priority, sequence) */
#define MUSIC_LISTS 0xB8FAu             /* SoundMusicTable: by music, the address of its six channels' sequences */
#define VOICES_FIRST 0xB914u            /* SoundVoicesFirst: six bytes each */
#define VOICES_SECOND 0xBC44u           /* SoundVoicesSecond */
#define WAVES 0xBD11u                   /* the waveforms, 32 bytes each (SoundWaveAddress) */

#define WAVE_STEPS 32
#define STEP_MASK 0x1F                  /* the PSG's wave steps are five bits */
#define VOICE_ENTRY_BYTES 6
#define EFFECT_ENTRY_BYTES 3

static uint8_t block[BLOCK_BYTES];

void audio_tables_load(void)
{
    uint32_t n = asset_load("data/boot_resident_b.bin", block, sizeof block);

    if (n != BLOCK_BYTES) {
        fprintf(stderr, "data/boot_resident_b.bin: %s: run tools/extract_assets.py on your disc and System Card again\n",
                n == UINT32_MAX ? "is not in the package" : "is the wrong size");
        exit(1);
    }
}

/* The byte at a place of the block; 0 outside it. */
static uint8_t at(uint32_t place)
{
    return place >= BLOCK_FIRST && place < BLOCK_FIRST + BLOCK_BYTES ? block[place - BLOCK_FIRST] : 0;
}

static uint16_t at16(uint32_t place)
{
    return (uint16_t)(at(place) | at(place + 1) << 8);
}

uint8_t song_byte(SongPos pos)
{
    return at(pos);
}

SongPos song_word(SongPos pos)
{
    return at16(pos);
}

uint8_t period_byte(unsigned index)
{
    return at(PERIODS + index);
}

uint8_t modulation_byte(unsigned index)
{
    return at(MODULATION + index);
}

uint8_t vibrato_offset_scale(unsigned entry)
{
    return at(OFFSET_SCALES + entry);
}

uint8_t pan_balance(bool second, unsigned pan)
{
    return at(BALANCES + (second ? BALANCES_PER_SET : 0u) + pan);
}

uint8_t attack_preset_byte(unsigned index)
{
    return at(ATTACK_PRESETS + index);
}

uint8_t decay_rate_preset(unsigned index)
{
    return at(RATE_PRESETS + index);
}

uint8_t sequence_argument_count(unsigned command_less_e0)
{
    return at(COMMAND_LENGTHS + command_less_e0);
}

void wave_steps(uint8_t wave, uint8_t steps[32])
{
    uint32_t from = WAVES + (uint32_t)wave * WAVE_STEPS;

    for (unsigned i = 0; i < WAVE_STEPS; i++)
        steps[i] = at(from + i) & STEP_MASK;
}

EffectEntry effect_entry(unsigned command)
{
    uint32_t entry = EFFECTS + (uint32_t)command * EFFECT_ENTRY_BYTES;
    EffectEntry e = { at(entry), at16(entry + 1) };

    return e;
}

SongPos music_sequence(unsigned music, unsigned channel)
{
    uint32_t list = at16(MUSIC_LISTS + (uint32_t)(music & 0x7F) * 2);

    return at16(list + (uint32_t)channel * 2);
}

VoiceEntry voice_entry(bool second, unsigned index)
{
    uint32_t entry = (second ? VOICES_SECOND : VOICES_FIRST) + (uint32_t)index * VOICE_ENTRY_BYTES;
    VoiceEntry v = { at(entry), at16(entry + 1), at16(entry + 3), at(entry + 5) };

    return v;
}
