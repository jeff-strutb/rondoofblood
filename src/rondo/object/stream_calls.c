/*
 * The code a stage's object stream calls: handler 6 of a stream record (StreamCallOverlay, through JumpThroughRecord)
 * jumps to the address in the record's two argument bytes. The code lies in the stream's banks, mapped from $A000
 * while the stream is walked. Each routine here is the only code such a record names in its stage (read from every
 * stage's stream sections, every record to its end mark); the other three such targets are SelectRasterStage1,
 * PlaySound58A and PlaySound58B.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "stream_calls.h"

/*
 * @routine 07D8:58B StreamSetField92
 * @run 6F:BD8B
 * WHAT IT DOES: Stage 4's stream call: sets zField92 to 1 (the flag the shards and the boss test).
 * HOW: One store.
 * WAITS: no.
 * Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
 */
void StreamSetField92(void)
{
    WR8(ZP->field92, 1);
}

void abi_StreamSetField92(void)
{
    StreamSetField92();
    abi_ended(ended_load(1));
}

/*
 * @routine 0AAC:7F8 StreamSelectRasterStage1
 * @run 74:DFF8
 * WHAT IT DOES: Stage 6's stream call: sets the stage value the raster effect tests (zRasterStage) to 1, as stage 5's
 * SelectRasterStage1 does.
 * HOW: One store.
 * WAITS: no.
 * Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
 */
void StreamSelectRasterStage1(void)
{
    WR8(ZP->raster_stage, 1);
}

void abi_StreamSelectRasterStage1(void)
{
    StreamSelectRasterStage1();
    abi_ended(ended_load(1));
}

/*
 * @routine 0BF8:29F StreamPlayerHitTestOn
 * @run 6F:BA9F
 * WHAT IT DOES: Stage 7's stream call: turns the player's hit test on (OBJ_HITBOX_ON of slot 0 to 1).
 * HOW: One store.
 * WAITS: no.
 * Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
 */
void StreamPlayerHitTestOn(void)
{
    WR8(OBJ->hitbox_on[0], 1);
}

void abi_StreamPlayerHitTestOn(void)
{
    StreamPlayerHitTestOn();
    abi_ended(ended_load(1));
}

/*
 * @routine 1018:4DC StreamFadeMusic
 * @run 6F:BCDC
 * WHAT IT DOES: Stage 10's stream call: fades the music (sound command $FE).
 * HOW: A load and a tail jump into SoundCommand.
 * WAITS: no.
 * Entry: X and Y kept for the sound. Exit: as SoundCommand, after A $FE.
 */
CommandCall StreamFadeMusic(uint8_t slot, uint8_t y_entry)
{
    return SoundCommand(0xFE, slot, y_entry);
}

void abi_StreamFadeMusic(void)
{
    SoundEnd r = l8_sound_none(ended_kept());

    r.sounded = true;
    r.command = 0xFE;
    r.before = ended_load(0xFE);
    r.call = StreamFadeMusic(cpu.x, cpu.y);
    abi_sound_end(r);
}

/*
 * @routine 1618:438 StreamNudgeSlot41
 * @run 6F:BC38
 * WHAT IT DOES: Stage $0E's stream call: when Maria plays (zCharacter not 0), moves slot $41 eight pixels right
 * (its X low byte only).
 * HOW: A test of zCharacter, an add of 8 to OBJ_X_LO of slot $41.
 * WAITS: no.
 * Entry: nothing. Exit: Richter, A 0, Z set, N clear; Maria, A the new byte, N, Z, C and V from the add. X, Y kept.
 */
Ended StreamNudgeSlot41(void)
{
    uint8_t character = RD8(ZP->character);
    Sum sum;

    if (character == 0) {
        return ended_load(0);
    }
    sum = add_bytes(RD8(OBJ->x_lo[0x41]), 0x08, false);
    WR8(OBJ->x_lo[0x41], sum.value);
    return ended_of_sum(sum);
}

void abi_StreamNudgeSlot41(void)
{
    abi_ended(StreamNudgeSlot41());
}
