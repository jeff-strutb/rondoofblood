/*
 * Stage 02's objects, runs CF54-D442: the segmented creature and its shots.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage02_objects_e.h"
#include "stage02_objects_f.h"
#include "calls_b.h"

enum {
    SetUpSegmentChain051BPieces = 0xCE67,       /* piece number by segment */
    SetUpSegmentChain051BFrames = 0xCE6F,       /* frame by segment */
    StepHeadList051BLists = 0xCEBB,             /* list addresses */
    SegmentDies051BWaits = 0xD2A6,              /* wait by segment */
    SegmentDies051BKinds = 0xD2AE,              /* debris kind by segment */
    SegmentDies051BSounds = 0xD2D6,             /* sound by segment */
    ThrowRemains051BPlaces = 0xD2B6,            /* X word, Y word by piece */
    WobblingShot051BList = 0xCE9F,              /* a frame list */
    WobblingShot051BDrift = 0xD386,             /* Y drift words by slot */
    CHAIN_HEAD = 0x10, CHAIN_TAIL = 0x17,       /* the chain's first and last segments' slots */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* The object's place into zTemp00-03 and JSR TerrainTileRead: the terrain bits (A AND 3) there. */
static uint8_t terrain_bits(uint8_t slot, uint16_t ret)
{
    TileRead read;

    WR8(ZP->temp00, RD8(OBJ->x_lo[slot]));
    WR8(ZP->temp01, RD8(OBJ->x_hi[slot]));
    WR8(ZP->temp02, RD8(OBJ->y_lo[slot]));
    WR8(ZP->temp03, RD8(OBJ->y_hi[slot]));
    CALL(ret, read = TerrainTileRead());
    return (uint8_t)(tile_answer(read) & 0x03);
}

/* A speed word plus a byte added: the low byte with CLC, the high byte with its carry. */
static void add_to_speed(uint16_t lo_column, uint16_t hi_column, uint8_t slot, uint8_t add)
{
    uint8_t lo = RD8_IDX(lo_column, slot);
    bool carry = lo + add > 0xFF;

    WR8_IDX(lo_column, slot, (uint8_t)(lo + add));
    WR8_IDX(hi_column, slot, (uint8_t)(RD8_IDX(hi_column, slot) + carry));
}

/*
 * @routine 051E:754 SetUpSegmentChain051B
 * @run 71:CF54
 * WHAT IT DOES: The eight segments in slots $10-$17. First checks for the hit that starts them ($CF11); in state 0, slot $10
 * copies itself as kind $35 into slots $11-$17, each loads its record, takes its hit box (slot $10), flip, facing,
 * piece number and frame; slot $17 gets $10 health. Later states run $CFE6.
 * HOW: ClearObject and a copy of the place per slot.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetUpSegmentChain051B(uint8_t slot)
{
    uint8_t state, other, index, nz;
    bool carry;

    CALL(0xCF56, StartEightState2WhenHit051B(slot));
    state = RD8(OBJ->state[slot]);
    if (state != 0) {
        SegmentChainFollow051B(slot, state);
        return;
    }
    if (slot == CHAIN_HEAD) {
        WR8(ZP->raster_stage, 0x03);
        push8(slot);
        WR8(ZP->temp00, RD8(OBJ->x_lo[slot]));
        WR8(ZP->temp01, RD8(OBJ->x_hi[slot]));
        WR8(ZP->temp02, RD8(OBJ->y_lo[slot]));
        WR8(ZP->temp03, RD8(OBJ->y_hi[slot]));
        other = slot;
        do {
            other++;
            clear_object(other, 0xCF7F);
            WR8(OBJ->kind[other], 0x35);
            WR8(OBJ->x_lo[other], RD8(ZP->temp00));
            WR8(OBJ->x_hi[other], RD8(ZP->temp01));
            WR8(OBJ->y_lo[other], RD8(ZP->temp02));
            WR8(OBJ->y_hi[other], RD8(ZP->temp03));
        } while (other != CHAIN_TAIL);
        slot = pull8();
    }
    jsr_push(0xCFA0);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
    if (slot == CHAIN_HEAD) {
        WR8(OBJ->hitbox_half_w[slot], 0x10);
        WR8(OBJ->hitbox_half_h[slot], 0x16);
        WR8(OBJ->hitbox_dy[slot], 0xEC);
        WR8(OBJ->hitbox_dy[slot], 0x10);
    }
    WR8(OBJ->sprite_flip[slot], 0x80);
    CALL(0xCFC0, FacePlayerByPlace051B(slot));
    index = (uint8_t)(slot - CHAIN_HEAD);
    WR8(OBJ->piece_place[slot], rd8((uint16_t)(SetUpSegmentChain051BPieces + index)));
    WR8(OBJ->swoop_speed_hi[slot], 0x00);
    WR8(OBJ->swoop_speed_lo[slot], 0x01);
    WR8(OBJ->frame[slot], rd8((uint16_t)(SetUpSegmentChain051BFrames + index)));
    if (slot == CHAIN_TAIL) {
        WR8(OBJ->health[slot], 0x10);
    }
}

void abi_SetUpSegmentChain051B(void)
{
    SetUpSegmentChain051B(cpu.x);
}

/*
 * @routine 051E:7E6 SegmentChainFollow051B
 * @run 71:CFE6
 * WHAT IT DOES: State 1: the last segment runs the head's moves ($D0A8). Every segment moves, then places the next segment
 * at the cosine and sine of its angle from it, less the camera's movement, and swings its angle between $A0 and $F0
 * either way. Later states go to $D1BF.
 * HOW: SetVelocityFromAngle into the next slot, a 16-bit swing.
 * WAITS: no.
 * Entry: X the object, A its state (SetUpSegmentChain051B's load of it). Exit: X kept; no caller reads more (it ends
 * an object's handler).
 */
void SegmentChainFollow051B(uint8_t slot, uint8_t state)
{
    unsigned next = slot + 1u;                            /* the segment after it: the ,X+1 columns */
    uint8_t angle, lo, hi, place;
    bool carry, falling;

    if ((uint8_t)(state - 1) != 0) {
        SegmentDies051B(slot);
        return;
    }
    if (slot == CHAIN_TAIL) {
        CALL(0xCFF3, HeadAttacks051B(slot));
    }
    CALL(0xCFF6, NegateSpeedIfFacingLeft051B(slot));
    move_x(slot, 0xCFF9);
    move_y(slot, 0xCFFC);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x08);
    angle = RD8(OBJ->piece_place[slot]);
    velocity_from_angle(angle, (uint8_t)next, 0xD00B);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0);
    if (RD8(SCROLLE->speed_x[0]) & 0x80) {
        DEC8(ZP->temp00);
    }
    if (RD8(SCROLLE->speed_y[0]) & 0x80) {
        DEC8(ZP->temp01);
    }
    WR8(OBJ->x_frac[next], RD8(OBJ->x_frac[slot]));
    lo = RD8(OBJ->x_lo[slot]);
    hi = RD8(SCROLLE->speed_x[0]);
    carry = lo + hi > 0xFF;
    WR8(OBJ->x_lo[next], (uint8_t)(lo + hi));
    lo = RD8(OBJ->x_hi[slot]);
    WR8(OBJ->x_hi[next], (uint8_t)(lo + RD8(ZP->temp00) + carry));
    WR8(OBJ->y_frac[next], RD8(OBJ->y_frac[slot]));
    lo = RD8(OBJ->y_lo[slot]);
    hi = RD8(SCROLLE->speed_y[0]);
    carry = lo + hi > 0xFF;
    WR8(OBJ->y_lo[next], (uint8_t)(lo + hi));
    lo = RD8(OBJ->y_hi[slot]);
    WR8(OBJ->y_hi[next], (uint8_t)(lo + RD8(ZP->temp01) + carry));
    falling = (RD8(OBJ->swoop_speed_lo[slot]) & 0x80) != 0;
    hi = RD8(OBJ->swoop_speed_hi[slot]);
    WR8(OBJ->piece_next[slot], (uint8_t)(hi + RD8(OBJ->piece_next[slot])));
    lo = RD8(OBJ->swoop_speed_lo[slot]);
    place = (uint8_t)(lo + RD8(OBJ->piece_place[slot]));
    WR8(OBJ->piece_place[slot], place);
    if (!falling) {
        if (place < 0xF0) {
            return;
        }
        place = 0xF0;
    } else {
        if (place >= 0xA0) {
            return;
        }
        place = 0xA0;
    }
    WR8(OBJ->piece_place[slot], place);
    WR8(OBJ->piece_next[slot], 0);
    WR8(OBJ->swoop_speed_lo[slot], (uint8_t)~RD8(OBJ->swoop_speed_lo[slot]));
    hi = (uint8_t)(~RD8(OBJ->swoop_speed_hi[slot]) + 1);
    WR8(OBJ->swoop_speed_hi[slot], hi);
    if (hi == 0) {
        INC8(OBJ->swoop_speed_lo[slot]);
    }
}

void abi_SegmentChainFollow051B(void)
{
    SegmentChainFollow051B(cpu.x, cpu.a);
}

/*
 * @routine 051F:0A8 HeadAttacks051B
 * @run 71:D0A8
 * WHAT IT DOES: The head. Substate 0: its box ($D195) and list; when the list ends throws ($D12A); under 8 health moves on with
 * list OBJ_FALL_LO 1. Substate 1: steps that list and turns the swings about ($D105). Substate 2: its wider box
 * ($D1AA) and list, throwing again ($D158) when the animation timer is 7.
 * HOW: Branches by substate.
 * WAITS: no.
 * Entry: X the object (the chain's last segment). Exit: X kept; SegmentChainFollow051B reads no register after it.
 */
void HeadAttacks051B(uint8_t slot)
{
    FrameStep step;
    uint8_t substate, y;

    substate = RD8(OBJ->substate[slot]);
    if (substate == 0) {
        CALL(0xD0C3, SetHeadHitBox051B(slot));
        CALL(0xD0C5, step = StepHeadList051B(slot, &y));
        if (step == FRAME_LIST_ENDED) {
            CALL(0xD0CA, ThrowFromMouth051B(slot));
        }
        if (RD8(OBJ->health[slot]) >= 0x08) {
            return;
        }
        INC8(OBJ->fall_lo[slot]);
        restart_animation(slot);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (substate == 1) {
        CALL(0xD0E1, step = StepHeadList051B(slot, &y));
        if (step != FRAME_LIST_ENDED) {
            return;
        }
        INC8(OBJ->fall_lo[slot]);
        restart_animation(slot);
        CALL(0xD0EE, SpeedSwings051B(slot));
        INC8(OBJ->substate[slot]);
        return;
    }
    CALL(0xD0B3, SetHeadHitBoxOpen051B(slot));
    CALL(0xD0B5, (void)StepHeadList051B(slot, &y));
    if (RD8(OBJ->anim_timer[slot]) == 0x07) {
        CALL(0xD0BF, ThrowFromSlotPool051B(slot));
    }
}

void abi_HeadAttacks051B(void)
{
    HeadAttacks051B(cpu.x);
}

/*
 * @routine 051F:0F2 StepHeadList051B
 * @run 71:D0F2
 * WHAT IT DOES: Steps the list OBJ_FALL_LO picks from the table at $CEBB.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: the step (Z the list ended, C the frame changed); HeadAttacks051B tests only those.
 */
FrameStep StepHeadList051B(uint8_t slot, uint8_t *exit_y)
{
    uint8_t row;
    FrameStep step;

    row = (uint8_t)(RD8(OBJ->fall_lo[slot]) << 1);
    WR8(ZP->temp10, rd8((uint16_t)(StepHeadList051BLists + row)));
    WR8(ZP->temp11, rd8((uint16_t)(StepHeadList051BLists + 1 + row)));
    *exit_y = row;
    CALL(0xD104, step = StepObjectFrames(slot, exit_y));
    return step;
}

void abi_StepHeadList051B(void)
{
    uint8_t y;
    FrameStep step = StepHeadList051B(cpu.x, &y);

    step_frames_exit_shim(step, y);
}

/*
 * @routine 051F:105 SpeedSwings051B
 * @run 71:D105
 * WHAT IT DOES: Gives slots $10-$17 a new swing speed: $01C0 for those swinging forward, $FE40 for those swinging back.
 * HOW: A loop over the eight.
 * WAITS: no.
 * Entry: X the object. Exit: X kept (pushed and pulled); HeadAttacks051B reads no register after it.
 */
void SpeedSwings051B(uint8_t slot)
{
    uint8_t segment;

    push8(slot);
    for (segment = CHAIN_HEAD; segment != 0x18; segment++) {
        if ((RD8(OBJ->swoop_speed_lo[segment]) & 0x80) == 0) {
            WR8(OBJ->swoop_speed_hi[segment], 0xC0);
            WR8(OBJ->swoop_speed_lo[segment], 0x01);
        } else {
            WR8(OBJ->swoop_speed_hi[segment], 0x40);
            WR8(OBJ->swoop_speed_lo[segment], 0xFE);
        }
    }
    slot = pull8();
    (void)slot;
}

void abi_SpeedSwings051B(void)
{
    SpeedSwings051B(cpu.x);
}

/*
 * @routine 051F:12A ThrowFromMouth051B
 * @run 71:D12A
 * WHAT IT DOES: Starts a kind $3A object $28 ahead and 6 above, in a free slot from $30 on screen.
 * HOW: FindFreeSlotFrom30, CopyFacingToY051B, PlaceAheadInY051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
 */
void ThrowFromMouth051B(uint8_t slot)
{
    uint8_t to, lo, high;
    bool carry;

    if (!find_slot(FindFreeSlotFrom30, &to, 0xD12D)) {
        return;
    }
    CALL(0xD132, CopyFacingToY051B(slot, to));
    WR8(ZP->temp00, 0x28);
    WR8(ZP->temp01, 0x00);
    CALL(0xD13D, high = PlaceAheadInY051B(slot, to));
    if (high != 0) {
        return;
    }
    lo = RD8(OBJ->y_lo[slot]);
    carry = lo + 0xFAu > 0xFF;
    WR8(OBJ->y_lo[to], (uint8_t)(lo + 0xFA));
    lo = (uint8_t)(RD8(OBJ->y_hi[slot]) + 0xFF + carry);
    WR8(OBJ->y_hi[to], lo);
    if (lo != 0) {
        return;
    }
    WR8(OBJ->kind[to], 0x3A);
}

void abi_ThrowFromMouth051B(void)
{
    ThrowFromMouth051B(cpu.x);
}

/*
 * @routine 051F:158 ThrowFromSlotPool051B
 * @run 71:D158
 * WHAT IT DOES: Takes the first empty slot of $19-$28, clears it and starts a kind $3B object $0C ahead, on screen.
 * HOW: As ThrowFromMouth051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
 */
void ThrowFromSlotPool051B(uint8_t slot)
{
    uint8_t to, high;

    for (to = 0x19; to != 0x29; to++) {
        if (RD8(OBJ->kind[to]) == 0) {
            break;
        }
    }
    if (to == 0x29) {
        return;
    }
    push8(slot);
    clear_object(to, 0xD16A);
    slot = pull8();
    CALL(0xD16F, CopyFacingToY051B(slot, to));
    WR8(ZP->temp00, 0x0C);
    WR8(ZP->temp01, 0x00);
    CALL(0xD17A, high = PlaceAheadInY051B(slot, to));
    if (high != 0) {
        return;
    }
    WR8(OBJ->y_lo[to], RD8(OBJ->y_lo[slot]));            /* + 0 with C clear */
    high = RD8(OBJ->y_hi[slot]);
    WR8(OBJ->y_hi[to], high);
    if (high != 0) {
        return;
    }
    WR8(OBJ->kind[to], 0x3B);
}

void abi_ThrowFromSlotPool051B(void)
{
    ThrowFromSlotPool051B(cpu.x);
}

/*
 * @routine 051F:195 SetHeadHitBox051B
 * @run 71:D195
 * WHAT IT DOES: The head's hit box: half size $14 by $0C, offset $14, 0.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
 */
void SetHeadHitBox051B(uint8_t slot)
{
    WR8(OBJ->hitbox_half_w[slot], 0x14);
    WR8(OBJ->hitbox_half_h[slot], 0x0C);
    WR8(OBJ->hitbox_dx[slot], 0x14);
    WR8(OBJ->hitbox_dy[slot], 0x00);
}

void abi_SetHeadHitBox051B(void)
{
    SetHeadHitBox051B(cpu.x);
}

/*
 * @routine 051F:1AA SetHeadHitBoxOpen051B
 * @run 71:D1AA
 * WHAT IT DOES: The head's open-mouth hit box: half size $14 by $14, offset $14, 0.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
 */
void SetHeadHitBoxOpen051B(uint8_t slot)
{
    WR8(OBJ->hitbox_half_w[slot], 0x14);
    WR8(OBJ->hitbox_half_h[slot], 0x14);
    WR8(OBJ->hitbox_dx[slot], 0x14);
    WR8(OBJ->hitbox_dy[slot], 0x00);
}

void abi_SetHeadHitBoxOpen051B(void)
{
    SetHeadHitBoxOpen051B(cpu.x);
}

/*
 * @routine 051F:1BF SegmentDies051B
 * @run 71:D1BF
 * WHAT IT DOES: Substate 0: no hit box or loop flag bit 0, a wait by segment, attribute bit 4. Then, the wait over, slot $10
 * throws the pieces ($D239); another (on screen with its sound) is cleared but for its place and becomes the
 * segment's debris kind.
 * HOW: Tables by segment; the place kept on the stack across ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SegmentDies051B(uint8_t slot)
{
    uint8_t index, x_lo, x_hi, y_lo, y_hi;

    index = (uint8_t)(slot - CHAIN_HEAD);
    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFE));
        WR8(OBJ->anim_timer[slot], rd8((uint16_t)(SegmentDies051BWaits + index)));
        WR8(OBJ->sprite_attr[slot], (uint8_t)(0x10 | RD8(OBJ->sprite_attr[slot])));
        INC8(OBJ->substate[slot]);
        return;
    }
    if (RD8(OBJ->anim_timer[slot]) != 0 && DEC8(OBJ->anim_timer[slot]) != 0) {
        return;
    }
    if (slot == CHAIN_HEAD) {
        ThrowRemains051B(slot);
        return;
    }
    if (RD8(OBJ->x_hi[slot]) == 0) {
        sound(rd8((uint16_t)(SegmentDies051BSounds + index)), slot, index, 0xD205);
    }
    x_lo = RD8(OBJ->x_lo[slot]);
    push8(x_lo);
    x_hi = RD8(OBJ->x_hi[slot]);
    push8(x_hi);
    y_lo = RD8(OBJ->y_lo[slot]);
    push8(y_lo);
    y_hi = RD8(OBJ->y_hi[slot]);
    push8(y_hi);
    clear_object(slot, 0xD218);
    WR8(OBJ->y_hi[slot], pull8());
    WR8(OBJ->y_lo[slot], pull8());
    WR8(OBJ->x_hi[slot], pull8());
    WR8(OBJ->x_lo[slot], pull8());
    WR8(OBJ->kind[slot], rd8((uint16_t)(SegmentDies051BKinds + index)));
    WR8(OBJ->sprite_flip[slot], 0x80);
}

void abi_SegmentDies051B(void)
{
    SegmentDies051B(cpu.x);
}

/*
 * @routine 051F:239 ThrowRemains051B
 * @run 71:D239
 * WHAT IT DOES: Every fourth frame starts a kind $9E piece at one of eight places around it, sound $15; after eight, clears itself.
 * HOW: A table of offset words indexed by OBJ_WORK_K.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrowRemains051B(uint8_t slot)
{
    uint8_t to, row, lo, hi;
    bool carry;

    if (RD8(OBJ->rain_count[slot]) == 0x08) {
        ClearObject(slot);
        return;
    }
    if ((RD8(ZP->wave_counter) & 0x03) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xD24B)) {
        return;
    }
    push8(slot);
    WR8(OBJ->kind[to], 0x9E);
    WR8(OBJ->sprite_flip[to], 0x80);
    row = (uint8_t)(RD8(OBJ->rain_count[slot]) << 2);
    WR8(OBJ->x_lo[to], rd8((uint16_t)(ThrowRemains051BPlaces + row)));
    WR8(OBJ->x_hi[to], rd8((uint16_t)(ThrowRemains051BPlaces + 1 + row)));
    WR8(OBJ->y_lo[to], rd8((uint16_t)(ThrowRemains051BPlaces + 2 + row)));
    WR8(OBJ->y_hi[to], rd8((uint16_t)(ThrowRemains051BPlaces + 3 + row)));
    slot = pull8();
    lo = RD8(OBJ->x_lo[slot]);
    hi = RD8(OBJ->x_lo[to]);
    carry = lo + hi > 0xFF;
    WR8(OBJ->x_lo[to], (uint8_t)(lo + hi));
    lo = RD8(OBJ->x_hi[slot]);
    hi = RD8(OBJ->x_hi[to]);
    WR8(OBJ->x_hi[to], (uint8_t)(lo + hi + carry));
    lo = RD8(OBJ->y_lo[slot]);
    hi = RD8(OBJ->y_lo[to]);
    carry = lo + hi > 0xFF;
    WR8(OBJ->y_lo[to], (uint8_t)(lo + hi));
    lo = RD8(OBJ->y_hi[slot]);
    hi = RD8(OBJ->y_hi[to]);
    WR8(OBJ->y_hi[to], (uint8_t)(lo + hi + carry));
    sound(0x15, slot, to, 0xD2A2);
    INC8(OBJ->rain_count[slot]);
}

void abi_ThrowRemains051B(void)
{
    ThrowRemains051B(cpu.x);
}

/*
 * @routine 051F:2DE BouncingShot051B
 * @run 71:D2DE
 * WHAT IT DOES: State 0 loads it flying at 4 the facing way. State 1, at terrain ($D367), turns it to rise away slowly; else it
 * flies falling by 9 and is cleared off the first screen. Later it falls by $18 ($D34E).
 * HOW: Branches by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BouncingShot051B(uint8_t slot)
{
    uint8_t state;
    bool hit;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD2E6);
        WR8(OBJ->sprite_flip[slot], 0x80);
        WR8(OBJ->frame[slot], 0x19);
        WR8(OBJ->vx_lo[slot], 0x00);
        WR8(OBJ->vx_hi[slot], 0x04);
        CALL(0xD2FD, NegateSpeedIfFacingLeft051B(slot));
        WR8(OBJ->vy_lo[slot], 0x00);
        WR8(OBJ->vy_hi[slot], 0x00);
        return;
    }
    if (state != 1) {
        FallingShot051B(slot);
        return;
    }
    CALL(0xD30E, hit = TerrainAtPlace051B(slot));
    if (hit) {
        WR8(OBJ->vx_lo[slot], 0x00);
        WR8(OBJ->vx_hi[slot], 0xFF);
        CALL(0xD31D, NegateSpeedIfFacingLeft051B(slot));
        WR8(OBJ->vy_lo[slot], 0x00);
        WR8(OBJ->vy_hi[slot], 0xFF);
        INC8(OBJ->state[slot]);
        return;
    }
    move_x(slot, 0xD32E);
    move_y(slot, 0xD331);
    add_to_speed(COL(OBJ->vy_lo), COL(OBJ->vy_hi), slot, 0x09);
    ClearOffFirstScreen051B(slot);
}

void abi_BouncingShot051B(void)
{
    BouncingShot051B(cpu.x);
}

/*
 * @routine 051F:342 ClearOffFirstScreen051B
 * @run 71:D342
 * WHAT IT DOES: Clears the object once X or Y is off the first screen.
 * HOW: The high bytes together.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ClearOffFirstScreen051B(uint8_t slot)
{
    uint8_t high;

    high = RD8(OBJ->y_hi[slot]);
    if ((high | RD8(OBJ->x_hi[slot])) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ClearOffFirstScreen051B(void)
{
    ClearOffFirstScreen051B(cpu.x);
}

/*
 * @routine 051F:34E FallingShot051B
 * @run 71:D34E
 * WHAT IT DOES: Moves, falls by $18 and is cleared off the first screen.
 * HOW: Into ClearOffFirstScreen051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallingShot051B(uint8_t slot)
{
    move_x(slot, 0xD351);
    move_y(slot, 0xD354);
    add_to_speed(COL(OBJ->vy_lo), COL(OBJ->vy_hi), slot, 0x18);
    ClearOffFirstScreen051B(slot);
}

void abi_FallingShot051B(void)
{
    FallingShot051B(cpu.x);
}

/*
 * @routine 051F:367 TerrainAtPlace051B
 * @run 71:D367
 * WHAT IT DOES: Carry set when the terrain at the object's place has bit 0 or 1.
 * HOW: TerrainTileRead at X zTemp00-01, Y zTemp02-03.
 * WAITS: no.
 * Entry: X the object. Exit: true (C set) when the terrain at its place has bit 0 or 1; BouncingShot051B tests only C.
 */
bool TerrainAtPlace051B(uint8_t slot)
{
    return terrain_bits(slot, 0xD37E) != 0;
}

void abi_TerrainAtPlace051B(void)
{
    abi_flag(P_C, TerrainAtPlace051B(cpu.x));
}

/*
 * @routine 051F:38E WobblingShot051B
 * @run 71:D38E
 * WHAT IT DOES: A shot at 1 the facing way, drifting up or down by slot and wobbling on a sine; cleared at terrain or off screen.
 * HOW: Tables by slot's low bits; ScaleBySine of a stepping angle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WobblingShot051B(uint8_t slot)
{
    uint8_t row, lo, hi, sign, y = 0;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD396);
        WR8(OBJ->sprite_flip[slot], 0x80);
        WR8(OBJ->vx_lo[slot], 0x00);
        WR8(OBJ->vx_hi[slot], 0x01);
        CALL(0xD3A8, NegateSpeedIfFacingLeft051B(slot));
        row = (uint8_t)((slot & 0x03) << 1);
        WR8(OBJ->piece_next[slot], rd8((uint16_t)(WobblingShot051BDrift + row)));
        WR8(OBJ->piece_place[slot], rd8((uint16_t)(WobblingShot051BDrift + 1 + row)));
        WR8(OBJ->swoop_speed_hi[slot], random_byte(0xD3BC));
        return;
    }
    (void)step_list(slot, WobblingShot051BList, &y, 0xD3CB);
    move_x(slot, 0xD3CE);
    WR8(ZP->temp00, 0);
    if (RD8(OBJ->piece_place[slot]) & 0x80) {
        DEC8(ZP->temp00);
    }
    lo = RD8(OBJ->y_frac[slot]);
    hi = RD8(OBJ->piece_next[slot]);
    carry = lo + hi > 0xFF;
    WR8(OBJ->y_frac[slot], (uint8_t)(lo + hi));
    lo = RD8(OBJ->y_lo[slot]);
    hi = RD8(OBJ->piece_place[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(lo + hi + carry));
    carry = lo + hi + carry > 0xFF;
    sign = RD8(ZP->temp00);
    WR8(OBJ->y_hi[slot], (uint8_t)(sign + RD8(OBJ->y_hi[slot]) + carry));
    move_y(slot, 0xD3F5);
    WR8(ZP->temp00, 0x30);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleBySine, RD8(OBJ->swoop_speed_hi[slot]), 0xD403);
    WR8(OBJ->vy_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vy_lo[slot], RD8(ZP->sprite_flip_mask));
    move_y(slot, 0xD410);
    WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(RD8(OBJ->swoop_speed_lo[slot]) + 0x80));
    WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(RD8(OBJ->swoop_speed_hi[slot]) + 0x02));
    if (terrain_bits(slot, 0xD439) == 0) {
        ClearOffFirstScreen051B(slot);
        return;
    }
    ClearObject(slot);
}

void abi_WobblingShot051B(void)
{
    WobblingShot051B(cpu.x);
}
