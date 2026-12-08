/*
 * voice.c: the driver's ADPCM voices, what a voice command asks for (both threads).
 *
 * A command from $62 up is a voice: speech or a cry of a character, a few hundred bytes to a few thousand of the sound
 * the stage's ADPCM holds. The driver chooses by priority whether to play it, and where in ADPCM memory it lies. The
 * audio thread plays what this says (driver.c); the game thread asks the same of its own copy of the unit and counts
 * the play's length in updates, which is what a wait on the unit's end becomes (audio.c; conversion guide, section 6).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/driver.h"

#define VOICE_SECOND_FIRST 0x72         /* the second set's first command */
#define VOICE_SECOND_LEVEL 6            /* the second set is for levels from this one up (the original: stage numbers $0C up) */
#define VOICE_BACK 0x3FF6u              /* the second character's voices start this far on in a 16-bit address (ten back) */
#define VOICE_MOVED_ABOVE 0x0E          /* of the first set, the voices above this one are the second character's too */
#define CODES_PER_BYTE 2

/* The rate code the unit takes is four bits (0 to 15). The voice tables' real entries hold 0 to 14 (the first set's 136 and the
   second set's 34 in gen/audio_data.c); a code past 15 is an entry read from the bytes past the second set's 34, and stops
   the run with a message. */
uint8_t adpcm_rate_code(uint8_t rate)
{
    if (rate > ADPCM_RATE_CODE_MAX) {
        fprintf(stderr, "rondo: adpcm_rate_code: rate code %u is over the unit's limit %u\n", (unsigned)rate,
                (unsigned)ADPCM_RATE_CODE_MAX);
        exit(1);
    }
    return rate;
}

uint32_t adpcm_rate_mhz(uint8_t rate)
{
    return NPCE_ADPCM_BASE_MHZ / (16u - adpcm_rate_code(rate));
}

/* The original's frame: its master clock (236,250,000 / 11 Hz) over the 358,995 clocks of a frame (59.826 Hz). */
#define FRAME_HZ_NUM 236250000ull
#define FRAME_HZ_DEN (11ull * 358995ull)

/*
 * How many of the original's frames a voice holds the unit for: the whole frames it plays through, counted at the
 * original's frame rate. The frame it ends in is free (a voice is over in the frame where it ends), whatever point in
 * that frame the game asks for the next one at.
 */
uint32_t voice_frames(uint32_t codes, uint32_t rate_mhz)
{
    return (uint32_t)((uint64_t)codes * 1000u * FRAME_HZ_NUM / ((uint64_t)rate_mhz * FRAME_HZ_DEN));
}

uint32_t play_updates(uint32_t codes, uint32_t rate_mhz, uint32_t update_hz)
{
    return (uint32_t)(((uint64_t)codes * 1000u * update_hz + rate_mhz - 1) / rate_mhz);
}

static VoicePlay voice_play_of(const VoiceUnit *unit)
{
    bool second = unit->second_set;
    VoiceEntry e = voice_entry(second, unit->index);
    uint16_t start = e.start;
    VoicePlay play;

    if ((unit->character & 1) && (second || unit->index > VOICE_MOVED_ABOVE))
        start = (uint16_t)(start + VOICE_BACK);
    play.start = (uint32_t)start * CODES_PER_BYTE;
    play.length = (uint32_t)e.length * CODES_PER_BYTE;
    play.rate = e.rate;
    return play;
}

/*
 * @routine 0053:3F0 SoundStartVoice
 * @routine 0053:4B5 SoundVoiceAddressBack
 * WHAT IT DOES: Starts an ADPCM voice, commands $62 up: the second set from $72 on stages $0C up, else the first. One
 * of lower priority than the voice playing is dropped unless one is waiting or it is of the second set; otherwise the
 * playing voice is stopped and this one played. The second character's voices start ten bytes back.
 * HOW: The unit's state: its priority, whether it is of the second set, whether one waits to play, and the voice's
 * index; the table's entry six bytes a voice. The caller stops the unit and plays what comes back.
 */
VoiceVerdict voice_request(VoiceUnit *unit, bool playing, uint8_t command, StageId stage, uint8_t character,
                           VoicePlay *play)
{
    /* the original tests (zStage AND $7F) - $0C (sound_driver.c:3762): the restart bit (bit 6) is in the byte, so a stage with it set is 0x40 or more and counts as $0C up */
    bool second = command >= VOICE_SECOND_FIRST && (stage.restart || stage.level >= VOICE_SECOND_LEVEL);
    uint8_t priority;

    if (!playing && !unit->waiting)
        unit->priority = 0;
    if (second) {
        unit->second_set = true;
        unit->index = (uint8_t)(command - VOICE_SECOND_FIRST);
    } else {
        unit->second_set = false;
        unit->index = (uint8_t)(command - VOICE_COMMANDS_FIRST);
    }
    unit->character = character;
    priority = voice_entry(second, unit->index).priority;
    if (priority < unit->priority) {
        if (!unit->second_set && !unit->waiting)        /* neither flag of the original's byte set: the byte was 0 */
            return VOICE_DROPPED;
        priority = unit->priority;
    }
    unit->priority = priority;
    *play = voice_play_of(unit);
    return VOICE_PLAY;
}

/*
 * @routine 0053:521 SoundDriverTick
 * WHAT IT DOES: The voice waiting to play (one the unit was still busy for), asked again once the unit is free.
 */
VoicePlay voice_retry(const VoiceUnit *unit)
{
    return voice_play_of(unit);
}
