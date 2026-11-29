/*
 * Stage 02's objects, runs C302-C829.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage02_objects_d.h"
#include "calls_b.h"

enum {
    FallingRubble051BLists = 0xC38C,            /* list addresses by start argument */
    RisingPuff051BList = 0xC3F4,
    StepListByStartArg051BLists = 0xC4A1,       /* list addresses */
    FlickerColoursThenDrawWater051BScripts = 0xC4B6,   /* sixteen script numbers */
    StartScriptWhenOtherAdvances051BScripts = 0x9C1A,  /* a script per stage part and character */
    RaftOnWater051BList = 0xC64B,
    SinkAndThrowOnTouch051BBob = 0xC7E6,        /* Y by bob step */
    WATER_BANK = 0x14,                          /* the water's tiles, from zRamBaseBank, in MPR4 */
    DOOR_FADE = 0x0C,
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 051D:302 FallingRubble051B
 * @run 71:C302
 * WHAT IT DOES: State 0 loads the record and turns the speed by the player's side. State 1 waits out its count (then becomes kind
 * $9B), steps its list on odd counts, falls and lands (state on, attribute $10, Y down by it) or rises away at frame
 * $62 up. Later states count out, starting a kind $50 object every eighth count.
 * HOW: Branches by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallingRubble051B(uint8_t slot)
{
    uint8_t state, row, y, to;
    FrameStep step;
    GravityResult g;
    bool carry;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xC30A);
        if ((side_of_player(slot, 0xC30D) & 0x01) != 0) {
            negate_x(slot, 0xC314);
        }
        return;
    }
    if (state == 1) {
        if (DEC8(OBJ->piece_next[slot]) == 0) {
            WR8(OBJ->kind[slot], 0x9B);
            WR8(OBJ->state[slot], 0);
            return;
        }
        if ((RD8(OBJ->piece_next[slot]) & 0x01) == 0) {
            return;
        }
        row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
        WR8(ZP->temp10, rd8((uint16_t)(FallingRubble051BLists + row)));
        WR8(ZP->temp11, rd8((uint16_t)(FallingRubble051BLists + 1 + row)));
        y = row;
        jsr_push(0xC349);
        step = StepObjectFrames(slot, &y);
        jsr_pop();
        if (step == FRAME_LIST_ENDED) {
            ClearObject(slot);
            return;
        }
        if (RD8(OBJ->frame[slot]) >= 0x62) {
            WR8(OBJ->vy_hi[slot], 0xFF);
            WR8(OBJ->vy_lo[slot], 0);
            (void)ApplyVelocityY(slot);
            return;
        }
        g = gravity_unlimited(slot, 0xC355);
        carry = gravity_carry(g);
        if (!stop_on_landing(slot, y, carry, 0xC35A)) {
            return;
        }
        INC8(OBJ->state[slot]);
        WR8(OBJ->sprite_attr[slot], 0x10);
        WR8(OBJ->y_lo[slot], (uint8_t)(0x10 + RD8(OBJ->y_lo[slot])));
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    if ((RD8(OBJ->piece_next[slot]) & 0x07) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC37E)) {
        return;
    }
    start_at_place(0x50, slot, to, 0xC385);
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
}

void abi_FallingRubble051B(void)
{
    FallingRubble051B(cpu.x);
}

/*
 * @routine 051D:3C2 RisingPuff051B
 * @run 71:C3C2
 * WHAT IT DOES: State 0 loads the record with sound $13 and a rise of -3; after that moves up and steps the list at $C3F4,
 * clearing the object at its end.
 * HOW: Branches by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RisingPuff051B(uint8_t slot)
{
    uint8_t y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC3CA);
        sound(0x13, slot, RECORD_EXIT_Y, 0xC3CF);
        restart_animation(slot);
        WR8(OBJ->vy_hi[slot], 0xFD);
        WR8(OBJ->vy_lo[slot], 0x00);
        return;
    }
    move_y(slot, 0xC3E3);
    if (step_list(slot, RisingPuff051BList, &y, 0xC3EE) == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_RisingPuff051B(void)
{
    RisingPuff051B(cpu.x);
}

/*
 * @routine 051D:40D LoadPictureByStartArg051B
 * @run 71:C40D
 * WHAT IT DOES: State 0 loads the record, takes the frame from OBJ_START_ARG and sprite set 6.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadPictureByStartArg051B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xC415);
    WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_LoadPictureByStartArg051B(void)
{
    LoadPictureByStartArg051B(cpu.x);
}

/*
 * @routine 051D:421 FadeOutWhenDoorHit051B
 * @run 71:C421
 * WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit count of 1 or 2 sets zField8C to $80 plus
 * OBJ_START_ARG and sub-step 3, and fades the CD out.
 * HOW: cd_fade $0C by a tail jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FadeOutWhenDoorHit051B(uint8_t slot)
{
    uint8_t open, hit, nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    open = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    if ((open & RD8(PVARS->door_ready)) == 0) {
        return;
    }
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= 0x03) {
        return;
    }
    WR8(ZP->field8c, (uint8_t)(0x80 | RD8(OBJ->start_arg[slot])));
    WR8(ZP->sub_step, 0x03);
    (void)vec_cd_fade(DOOR_FADE);
}

void abi_FadeOutWhenDoorHit051B(void)
{
    FadeOutWhenDoorHit051B(cpu.x);
}

/*
 * @routine 051D:44D EndAfterScripts051B
 * @run 71:C44D
 * WHAT IT DOES: State 0 loads the record. State 1 waits for script slot 5's script to be $80, then starts the fade. From then on
 * keeps the wave counter at 0 and the player's piece count 4, pose 2 and swoop count 0, and once script slot 5 is
 * empty sets zField8C $80 and sub-step 3.
 * HOW: Branches by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EndAfterScripts051B(uint8_t slot)
{
    uint8_t state;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xC455);
        return;
    }
    if (state == 1) {
        if (RD8(SLOTS->script[5]) != 0x80) {
            return;
        }
        WR8(ZP->fade_active, 0x01);
        INC8(OBJ->state[slot]);
    }
    WR8(ZP->wave_counter, 0);
    WR8(OBJ->piece_place[0], 0x04);
    WR8(PVARS2->start_pose, 0x02);
    WR8(OBJ->swoop_speed_lo[0], 0);
    if (RD8(SLOTS->script[5]) != 0) {
        return;
    }
    WR8(ZP->field8c, 0x80);
    WR8(ZP->sub_step, 0x03);
}

void abi_EndAfterScripts051B(void)
{
    EndAfterScripts051B(cpu.x);
}

/*
 * @routine 051D:484 StepListByStartArg051B
 * @run 71:C484
 * WHAT IT DOES: State 0 loads the record with sprite set 6; then steps the list the table at $C4A1 names for OBJ_START_ARG.
 * HOW: A tail jump to StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepListByStartArg051B(uint8_t slot)
{
    uint8_t arg, y;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC48C);
        WR8(OBJ->sprite_set[slot], 0x06);
    }
    arg = RD8(OBJ->start_arg[slot]);
    WR8(ZP->temp10, rd8((uint16_t)(StepListByStartArg051BLists + arg)));
    WR8(ZP->temp11, rd8((uint16_t)(StepListByStartArg051BLists + 1 + arg)));
    y = arg;
    (void)StepObjectFrames(slot, &y);
}

void abi_StepListByStartArg051B(void)
{
    StepListByStartArg051B(cpu.x);
}

/*
 * @routine 051D:4C6 FlickerColoursThenDrawWater051B
 * @run 71:C4C6
 * WHAT IT DOES: Starts two scripts in slots 8 and 9 by the wave counter, then in state 0 loads the record and keeps the camera's
 * place ($C4E8), else draws the water ($C4F5).
 * HOW: StartScriptSlotKind4 twice with a number from the table at $C4B6.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). In state 0 it runs on into
 * CopyScrollToTimer.
 */
void FlickerColoursThenDrawWater051B(uint8_t slot)
{
    uint8_t row, script;

    push8(slot);
    row = (uint8_t)((RD8(ZP->wave_counter) >> 1) & 0x0F);
    script = (uint8_t)(rd8((uint16_t)(FlickerColoursThenDrawWater051BScripts + row)) | 0x80);
    push8(script);
    CALL(0xC4D8, (void)StartScriptSlotKind4(script, 0x08));
    script = (uint8_t)(pull8() + 1);
    CALL(0xC4DF, (void)StartScriptSlotKind4(script, 0x09));
    slot = pull8();
    if (RD8(OBJ->state[slot]) != 0) {
        DrawWaterTiles051B(slot);
        return;
    }
    load_record(slot, 0xC4E8);
    (void)CopyScrollToTimer(slot);
}

void abi_FlickerColoursThenDrawWater051B(void)
{
    FlickerColoursThenDrawWater051B(cpu.x);
}

/*
 * @routine 051D:4F5 DrawWaterTiles051B
 * @run 71:C4F5
 * WHAT IT DOES: Picks a wave place from the camera's movement and draws the water's tiles into VRAM from the bank $14 above the
 * RAM base: eight and two of the moving rows ($C56B), then five merged rows ($C58F).
 * HOW: MPR4 changed around the three loops; zTemp08-09 the source.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DrawWaterTiles051B(uint8_t slot)
{
    uint8_t lo, level, row, bank;

    lo = RD8(SCROLLE->step_x_lo[6]);
    if ((lo ^ RD8(SCROLLE->step_x_hi[6])) != 0) {
        level = (uint8_t)(random_byte(0xC500) & 0x03);
        level = (uint8_t)(level + RD8(OBJ->piece_next[slot]));
    } else {
        level = RD8(OBJ->piece_next[slot]);
    }
    WR8(ZP->temp00, (uint8_t)(((level >> 1) & 0x0F) ^ 0x0F));
    CALL(0xC515, (void)CopyScrollToTimer(slot));
    bank = tma(0x10);
    push8(bank);
    tam(0x10, (uint8_t)(WATER_BANK + RD8(ZP->ram_base_bank)));
    for (row = 0; row < 0x08; row++) {                    /* each ASL leaves C 0: the ADC adds nothing more */
        WR8(ZP->temp08, (uint8_t)(row << 5));
        WR8(ZP->temp09, (uint8_t)(RD8(ZP->temp00) + 0x80));
        CALL(0xC531, CopyEightWordsToVram051B(row));
    }
    for (; row < 0x0A; row++) {
        WR8(ZP->temp08, (uint8_t)((row & 0x07) << 5));
        WR8(ZP->temp09, (uint8_t)(RD8(ZP->temp00) + 0x80));
        CALL(0xC549, CopyEightWordsToVram051B(row));
    }
    for (row = 0; row < 0x05; row++) {
        WR8(ZP->temp08, (uint8_t)((RD8(ZP->temp00) & 0x03) << 5));
        WR8(ZP->temp09, 0x90);
        CALL(0xC562, MergeEightWordsToVram051B(row));
    }
    tam(0x10, pull8());
}

void abi_DrawWaterTiles051B(void)
{
    DrawWaterTiles051B(cpu.x);
}

/*
 * @routine 051D:56B CopyEightWordsToVram051B
 * @run 71:C56B
 * WHAT IT DOES: Copies the eight words at (zTemp08) to VRAM $1800 plus 16 times Y.
 * HOW: Through the VDC data ports.
 * WAITS: no.
 * Entry: Y the row: eight words of zTemp08's tiles to VRAM row Y of the water. Exit: Y kept (pushed and pulled);
 * DrawWaterTiles051B reads no other register.
 */
void CopyEightWordsToVram051B(uint8_t row)
{
    uint8_t i;

    CALL(0xC56E, SelectVramWriteAddress());
    WR8(VDC->data_lo, (uint8_t)(row << 4));
    st2(0x18);
    CALL(0xC57B, SelectVramData());
    push8(row);
    for (i = 0; i < 0x10; i += 2) {
        WR8(VDC->data_lo, RD8_PTR_Y(ZP->temp08, i));
        WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp08, (uint8_t)(i + 1)));
    }
    row = pull8();
    (void)row;
}

void abi_CopyEightWordsToVram051B(void)
{
    CopyEightWordsToVram051B(cpu.y);
}

/*
 * @routine 051D:58F MergeEightWordsToVram051B
 * @run 71:C58F
 * WHAT IT DOES: Writes the eight words at (zTemp08) to VRAM $18A0 plus 16 times Y, reading the VRAM word first each time.
 * HOW: The read address set as the write address.
 * WAITS: no.
 * Entry: Y the row. Exit: Y kept (pushed and pulled); DrawWaterTiles051B reads no other register.
 */
void MergeEightWordsToVram051B(uint8_t row)
{
    uint8_t i, address, high;

    address = (uint8_t)((uint8_t)(row << 4) + 0xA0 + ((row >> 4) & 0x01));   /* C from the fourth ASL */
    CALL(0xC592, SelectVramWriteAddress());
    WR8(VDC->data_lo, address);
    st2(0x18);
    CALL(0xC5A1, SelectVramReadAddress());
    WR8(VDC->data_lo, address);
    st2(0x18);
    CALL(0xC5B0, SelectVramData());
    push8(row);
    for (i = 0; i < 0x10; i += 2) {
        (void)RD8(VDC->data_lo);
        WR8(VDC->data_lo, RD8_PTR_Y(ZP->temp08, i));
        high = RD8(VDC->data_hi);
        WR8(VDC->data_hi, high);
    }
    row = pull8();
    (void)row;
}

void abi_MergeEightWordsToVram051B(void)
{
    MergeEightWordsToVram051B(cpu.y);
}

/*
 * @routine 051D:5C8 LoadAndRecordFlipped051B
 * @run 71:C5C8
 * WHAT IT DOES: Loads the record, sets the player's sprite flip byte to $C0 and records the event.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadAndRecordFlipped051B(uint8_t slot)
{
    uint8_t stored, event, byte;

    load_record(slot, 0xC5CB);
    WR8(OBJ->sprite_flip[0], 0xC0);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
}

void abi_LoadAndRecordFlipped051B(void)
{
    LoadAndRecordFlipped051B(cpu.x);
}

/*
 * @routine 051D:5D3 CloseScrollOnce051B
 * @run 71:C5D3
 * WHAT IT DOES: Once zField8F has a bit of OBJ_START_ARG: limits the camera (X minimum 1 for bit 3, else maximum 3), sets
 * zField8E bit 7 and records the event.
 * HOW: Done once, kept in OBJ_PIECE_NEXT.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CloseScrollOnce051B(uint8_t slot)
{
    uint8_t flags;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC5DB);
    }
    if (RD8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    flags = RD8(ZP->field8f);
    flags = (uint8_t)(flags & RD8(OBJ->start_arg[slot]));
    if (flags == 0) {
        return;
    }
    if (flags == 0x08) {
        WR8(SCROLLLIM->x_min_hi, 0x01);
    } else {
        WR8(SCROLLLIM->x_max.hi, 0x03);
    }
    INC8(OBJ->piece_next[slot]);
    RMW8(ZP->field8e, was, (uint8_t)(was | 0x80));
    record_event(slot, 0xC5FF);
}

void abi_CloseScrollOnce051B(void)
{
    CloseScrollOnce051B(cpu.x);
}

/*
 * @routine 051D:600 MarkOtherWhenFlag051B
 * @run 71:C600
 * WHAT IT DOES: Once zField8F bit 3 is set, puts 8 into the low digit of the OBJ_START_ARG of the object OBJ_START_ARG names.
 * HOW: Done once, kept in OBJ_PIECE_NEXT.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void MarkOtherWhenFlag051B(uint8_t slot)
{
    uint8_t other, arg;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC608);
    }
    if (RD8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    if ((RD8(ZP->field8f) & 0x08) == 0) {
        return;
    }
    other = RD8(OBJ->start_arg[slot]);
    arg = RD8(OBJ->start_arg[other]);
    WR8(OBJ->start_arg[other], (uint8_t)((arg & 0xF0) | 0x08));
    INC8(OBJ->piece_next[slot]);
}

void abi_MarkOtherWhenFlag051B(void)
{
    MarkOtherWhenFlag051B(cpu.x);
}

/*
 * @routine 051D:624 StartScriptWhenOtherAdvances051B
 * @run 71:C624
 * WHAT IT DOES: Once the object OBJ_START_ARG names is past state 1: starts in slot 8 the script the table at $9C1A holds for
 * twice zField82 + 1 plus the character, and records the event.
 * HOW: StartScriptSlotKind1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartScriptWhenOtherAdvances051B(uint8_t slot)
{
    uint8_t other, part, row, stored, event, byte, nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    other = RD8(OBJ->start_arg[slot]);
    if (RD8(OBJ->state[other]) < 0x02) {
        return;
    }
    push8(slot);
    part = (uint8_t)(RD8(ZP->field82) + 1);
    row = (uint8_t)((uint8_t)(part << 1) + (part >> 7));                       /* ASL, then ADC with its carry */
    row = (uint8_t)(row + RD8(ZP->character));
    row = rd8((uint16_t)(StartScriptWhenOtherAdvances051BScripts + row));
    CALL(0xC646, (void)StartScriptSlotKind1(row, 0x08));
    slot = pull8();
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
}

void abi_StartScriptWhenOtherAdvances051B(void)
{
    StartScriptWhenOtherAdvances051B(cpu.x);
}

/*
 * @routine 051D:66E RaftOnWater051B
 * @run 71:C66E
 * WHAT IT DOES: A floating platform. State 0 loads the record as sprite set 6 frame 1 and keeps its map X. After: steps the list
 * once started; at four in OBJ_KNOCK_FORWARD breaks up ($C7CF); else swings ($C6DE), moves sideways unless holding
 * the player while the screen scrolls, checks for the player ($C736) and sinks on a new touch ($C781).
 * HOW: The calls in turn; OBJ_WORK_K marks a touch that began this frame.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RaftOnWater051B(uint8_t slot)
{
    uint8_t lo, hi, y = 0;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC676);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x01);
        lo = RD8(SCROLL->x_lo[0]);
        hi = RD8(OBJ->x_lo[slot]);
        carry = lo + hi > 0xFF;
        WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(lo + hi));
        lo = RD8(SCROLLE->x_hi_screen[0]);
        hi = RD8(OBJ->x_hi[slot]);
        WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(lo + hi + carry));
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0) {
        (void)step_list_high_first(slot, RaftOnWater051BList, &y, 0xC6A4);
    }
    if (RD8(OBJ->knock_forward[slot]) >= 0x04) {
        BreakRaftIntoSix051B(slot);
        return;
    }
    CALL(0xC6B0, SwingAndDrift051B(slot));
    if ((RD8(OBJ->loop_flags[slot]) & 0x01) == 0) {
        move_x(slot, 0xC6C2);
    } else {
        lo = RD8(SCROLLE->step_x_lo[0]);
        if ((lo | RD8(SCROLLE->step_x_hi[0])) == 0) {
            move_x(slot, 0xC6C2);
        }
    }
    WR8(OBJ->work_k[slot], 0);
    WR8(OBJ->work_l[slot], RD8(OBJ->rain_count[slot]));
    CALL(0xC6CE, CarryTouchingPlayer051B(slot));
    lo = RD8(OBJ->work_l[slot]);
    lo = (uint8_t)(lo ^ RD8(OBJ->rain_count[slot]));
    lo = (uint8_t)(lo & RD8(OBJ->rain_count[slot]));
    WR8(OBJ->work_k[slot], lo);
    CALL(0xC6DD, SinkAndThrowOnTouch051B(slot));
}

void abi_RaftOnWater051B(void)
{
    RaftOnWater051B(cpu.x);
}

/*
 * @routine 051D:6DE SwingAndDrift051B
 * @run 71:C6DE
 * WHAT IT DOES: X speed from the cosine of a 16-bit angle (OBJ_PIECE_PLACE:PIECE_NEXT) times $B0; every full turn corrects X by
 * how far it has drifted from the kept map X.
 * HOW: ScaleByCosine; the angle steps by $0180.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RaftOnWater051B reads no register after it.
 */
void SwingAndDrift051B(uint8_t slot)
{
    uint8_t next, place, lo, sum, high, back;
    bool carry;

    WR8(ZP->temp00, 0xB0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->piece_place[slot]), 0xC6EC);
    WR8(OBJ->vx_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vx_lo[slot], RD8(ZP->sprite_flip_mask));
    next = RD8(OBJ->piece_next[slot]);
    carry = next + 0x80u > 0xFF;
    WR8(OBJ->piece_next[slot], (uint8_t)(next + 0x80));
    place = RD8(OBJ->piece_place[slot]);
    WR8(OBJ->piece_place[slot], (uint8_t)(place + 1 + carry));
    if (place + 1u + carry <= 0xFF) {
        return;
    }
    WR8(OBJ->piece_next[slot], 0);
    WR8(OBJ->piece_place[slot], 0);
    WR8(OBJ->x_frac[slot], 0);
    lo = RD8(SCROLL->x_lo[0]);
    sum = (uint8_t)(lo + RD8(OBJ->x_lo[slot]));          /* the add's carry is replaced by SEC */
    back = RD8(OBJ->swoop_speed_hi[slot]);
    carry = sum >= back;
    WR8(ZP->temp00, (uint8_t)(sum - back));
    high = RD8(SCROLLE->x_hi_screen[0]);
    lo = RD8(OBJ->x_hi[slot]);
    sum = (uint8_t)(high + lo + carry);
    carry = high + lo + carry > 0xFF;
    back = RD8(OBJ->swoop_speed_lo[slot]);
    WR8(ZP->temp01, (uint8_t)(sum - back - !carry));
    WR8(OBJ->vx_hi[slot], (uint8_t)(-RD8(ZP->temp00)));
    WR8(OBJ->vx_lo[slot], 0);
}

void abi_SwingAndDrift051B(void)
{
    SwingAndDrift051B(cpu.x);
}

/*
 * @routine 051D:736 CarryTouchingPlayer051B
 * @run 71:C736
 * WHAT IT DOES: With the player touching (box $20 by $10): marks it in OBJ_RAIN_COUNT (and OBJ_WORK_L on a column hit) and, the
 * player standing still, pushes them by the object's X speed (zPlayerPush bit 4) and sets loop flag bit 0; else
 * clears that bit.
 * HOW: ContactWithPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RaftOnWater051B reads no register after it.
 */
void CarryTouchingPlayer051B(uint8_t slot)
{
    uint8_t hit;

    WR8(OBJ->rain_count[slot], 0);
    WR8(ZP->temp08, 0x20);
    WR8(ZP->temp09, 0x10);
    jsr_push(0xC744);
    if (!ContactWithPlayer(slot).contact) {
        jsr_pop();
        WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFE));
        return;
    }
    jsr_pop();
    hit = RD8(PVARS->column_hit[0]);
    hit = (uint8_t)(hit | RD8(PVARS->column_hit[1]));
    hit = (uint8_t)(hit | RD8(PVARS->column_hit[2]));
    if (hit != 0) {
        WR8(OBJ->work_l[slot], 0x01);
    }
    WR8(OBJ->rain_count[slot], 0x01);
    hit = RD8(OBJ->vx_lo[0]);
    if ((hit | RD8(OBJ->vx_hi[0])) != 0) {
        WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFE));
        return;
    }
    RMW8(ZP->player_push, was, (uint8_t)(was | 0x10));
    WR8(ZP->push_x.lo, RD8(OBJ->vx_lo[slot]));
    WR8(ZP->push_x.hi, RD8(OBJ->vx_hi[slot]));
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) | 0x01));
}

void abi_CarryTouchingPlayer051B(void)
{
    CarryTouchingPlayer051B(cpu.x);
}

/*
 * @routine 051D:781 SinkAndThrowOnTouch051B
 * @run 71:C781
 * WHAT IT DOES: On a new touch, starts a bob (OBJ_WORK_J) and, a free slot found, starts a piece ($C7B7), counting up to four in
 * OBJ_KNOCK_FORWARD; while bobbing, takes Y from the table at $C7E6.
 * HOW: A 15-frame bob.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RaftOnWater051B reads no register after it.
 */
void SinkAndThrowOnTouch051B(uint8_t slot)
{
    uint8_t step, to;

    if (RD8(OBJ->work_j[slot]) != 0) {
        step = RD8(OBJ->work_j[slot]);
        if (step == 0x10) {
            WR8(OBJ->work_j[slot], 0);
            return;
        }
        WR8(OBJ->y_lo[slot], rd8((uint16_t)(SinkAndThrowOnTouch051BBob + step)));
        INC8(OBJ->work_j[slot]);
        return;
    }
    if (RD8(OBJ->work_k[slot]) == 0) {
        return;
    }
    INC8(OBJ->work_j[slot]);
    WR8(OBJ->anim_step[slot], 0x01);
    INC8(OBJ->knock_forward[slot]);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC799)) {
        DEC8(OBJ->knock_forward[slot]);
        return;
    }
    StartPiece4CBeside051B(slot, to);
}

void abi_SinkAndThrowOnTouch051B(void)
{
    SinkAndThrowOnTouch051B(cpu.x);
}

/*
 * @routine 051D:7B7 StartPiece4CBeside051B
 * @run 71:C7B7
 * WHAT IT DOES: Kind $4C into $C7B9.
 * HOW: One load, then on.
 * WAITS: no.
 * Entry: X the object, Y the free slot. Exit: as SetKindAndPlaceOfY051B, which it runs on into with A $4C.
 */
void StartPiece4CBeside051B(uint8_t slot, uint8_t to)
{
    SetKindAndPlaceOfY051B(slot, to, 0x4C);
}

void abi_StartPiece4CBeside051B(void)
{
    StartPiece4CBeside051B(cpu.x, cpu.y);
}

/*
 * @routine 051D:7B9 SetKindAndPlaceOfY051B
 * @run 71:C7B9
 * WHAT IT DOES: Gives slot Y the kind in A and this object's Y low and X.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: A the kind, X the object, Y the other slot. Exit: X and Y kept; its callers read no other register.
 */
void SetKindAndPlaceOfY051B(uint8_t slot, uint8_t to, uint8_t kind)
{
    WR8(OBJ->kind[to], kind);
    WR8(OBJ->y_lo[to], RD8(OBJ->y_lo[slot]));
    WR8(OBJ->x_lo[to], RD8(OBJ->x_lo[slot]));
    WR8(OBJ->x_hi[to], RD8(OBJ->x_hi[slot]));
}

void abi_SetKindAndPlaceOfY051B(void)
{
    SetKindAndPlaceOfY051B(cpu.x, cpu.y, cpu.a);
}

/*
 * @routine 051D:7CF BreakRaftIntoSix051B
 * @run 71:C7CF
 * WHAT IT DOES: Clears slots $10-$15 and starts a kind $4D piece in each at this place, sound $19, and clears this object.
 * HOW: ClearObjectInY and SetKindAndPlaceOfY051B per slot.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BreakRaftIntoSix051B(uint8_t slot)
{
    uint8_t piece;

    for (piece = 0x10; piece != 0x16; piece++) {
        clear_slot(piece, 0xC7D4);
        CALL(0xC7D8, SetKindAndPlaceOfY051B(slot, piece, 0x4D));
    }
    sound(0x19, slot, piece, 0xC7E2);
    clear_object(slot, 0xC7E5);
}

void abi_BreakRaftIntoSix051B(void)
{
    BreakRaftIntoSix051B(cpu.x);
}

/*
 * @routine 051D:7F6 DebrisFall051B
 * @run 71:C7F6
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $37; else falls ($C809).
 * HOW: A branch by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DebrisFall051B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        FallAndClearBelow051B(slot);
        return;
    }
    load_record(slot, 0xC7FE);
    WR8(OBJ->sprite_set[slot], 0x06);
    WR8(OBJ->frame[slot], 0x37);
}

void abi_DebrisFall051B(void)
{
    DebrisFall051B(cpu.x);
}

/*
 * @routine 051E:009 FallAndClearBelow051B
 * @run 71:C809
 * WHAT IT DOES: Falls by $28 a frame and clears the object on Y screen 1.
 * HOW: A 16-bit add to the Y speed, then ApplyVelocityY and ApplyVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallAndClearBelow051B(uint8_t slot)
{
    uint8_t lo;
    bool carry;

    lo = RD8(OBJ->vy_lo[slot]);
    carry = lo + 0x28u > 0xFF;
    WR8(OBJ->vy_lo[slot], (uint8_t)(lo + 0x28));
    WR8(OBJ->vy_hi[slot], (uint8_t)(RD8(OBJ->vy_hi[slot]) + carry));
    move_y(slot, 0xC81C);
    move_x(slot, 0xC81F);
    if (RD8(OBJ->y_hi[slot]) == 0x01) {
        ClearObject(slot);
    }
}

void abi_FallAndClearBelow051B(void)
{
    FallAndClearBelow051B(cpu.x);
}
