/*
 * Stage 02's objects, runs C82A-CF53.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage02_objects_d.h"
#include "stage02_objects_e.h"
#include "calls_b.h"

enum {
    LoadPieceBySlot051BFrames = 0xC85E,         /* frames by slot */
    LoadPieceBySlot051BXSpeeds = 0xC864,        /* X speed words by slot */
    LoadPieceBySlot051BYSpeeds = 0xC870,        /* Y speed words by slot */
    BubbleRiseAndSway051BRows = 0xC97C,         /* first row by start argument */
    BubbleRiseAndSway051BMotion = 0xCAE4,       /* VY word and drift word by row */
    BubbleRiseAndSway051BSwing = 0xCB04,        /* swing magnitude words by count */
    BubbleRiseAndSway051BList = 0xCAD9,
    BreakPieceByHits051BTaken = 0xB0DE,         /* whether a piece takes a hit type */
};

/* The bytes of a piece record (PieceRecords051A by OBJ_PIECE_PLACE). */
enum { PIECE_HITS = -1, PIECE_W = 0, PIECE_H = 1, PIECE_SCRIPT = 2, PIECE_ROW = 3, PIECE_KIND = 4, PIECE_SPEEDS = 5 };

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

static inline uint8_t piece_byte(int offset, uint8_t place)
{
    return rd8((uint16_t)(PieceRecords051A + offset + place));
}

/*
 * @routine 051E:02A LoadPieceBySlot051B
 * @run 71:C82A
 * WHAT IT DOES: State 0 loads the record as sprite set 6, with the frame and speeds the tables give for this slot (from $10);
 * later it falls ($C809).
 * HOW: Tables by slot less $10.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadPieceBySlot051B(uint8_t slot)
{
    uint8_t index, row;

    if (RD8(OBJ->state[slot]) != 0) {
        FallAndClearBelow051B(slot);
        return;
    }
    load_record(slot, 0xC832);
    WR8(OBJ->sprite_set[slot], 0x06);
    index = (uint8_t)(slot - 0x10);
    WR8(OBJ->frame[slot], rd8((uint16_t)(LoadPieceBySlot051BFrames + index)));
    row = (uint8_t)(index << 1);
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(LoadPieceBySlot051BXSpeeds + row)));
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LoadPieceBySlot051BXSpeeds + 1 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(LoadPieceBySlot051BYSpeeds + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(LoadPieceBySlot051BYSpeeds + 1 + row)));
}

void abi_LoadPieceBySlot051B(void)
{
    LoadPieceBySlot051B(cpu.x);
}

/*
 * @routine 051E:07C LoadPictureFrame0C_051B
 * @run 71:C87C
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $0C; later does nothing.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadPictureFrame0C_051B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xC884);
    WR8(OBJ->sprite_set[slot], 0x06);
    WR8(OBJ->frame[slot], 0x0C);
}

void abi_LoadPictureFrame0C_051B(void)
{
    LoadPictureFrame0C_051B(cpu.x);
}

/*
 * @routine 051E:101 EmitBubbles051B
 * @run 71:C901
 * WHAT IT DOES: State 0 loads the record and picks the first wait ($C909); later counts and emits ($C915).
 * HOW: A branch by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). In state 0 it runs on into
 * RandomTimer10.
 */
void EmitBubbles051B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        (void)SpawnPointFromTables(slot);
        return;
    }
    load_record(slot, 0xC909);
    (void)RandomTimer10(slot);
}

void abi_EmitBubbles051B(void)
{
    EmitBubbles051B(cpu.x);
}

/*
 * @routine 051E:17E BubbleRiseAndSway051B
 * @run 71:C97E
 * WHAT IT DOES: A bubble. State 0 loads it as sprite set 6 with a rise, drift and swing from tables and a life of $80-$FF. Then
 * steps its list, rises, drifts left by its drift word and swings on the cosine; on the life's end it flickers
 * (attribute bit 4) for $10 frames and goes. Off the first screen it goes; it also moves against the camera's
 * horizontal speed times 64.
 * HOW: Tables by start argument and count; two cosine speeds.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BubbleRiseAndSway051B(uint8_t slot)
{
    uint8_t arg, row, lo, hi, high;
    bool carry;
    uint8_t y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC986);
        WR8(OBJ->sprite_set[slot], 0x06);
        arg = RD8(OBJ->start_arg[slot]);
        row = (uint8_t)(RD8(OBJ->piece_place[slot]) << 2);
        row = (uint8_t)(row + rd8((uint16_t)(BubbleRiseAndSway051BRows + arg)));
        WR8(OBJ->vy_lo[slot], rd8((uint16_t)(BubbleRiseAndSway051BMotion + row)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(BubbleRiseAndSway051BMotion + 1 + row)));
        WR8(OBJ->swoop_speed_lo[slot], rd8((uint16_t)(BubbleRiseAndSway051BMotion + 2 + row)));
        WR8(OBJ->swoop_speed_hi[slot], rd8((uint16_t)(BubbleRiseAndSway051BMotion + 3 + row)));
        row = (uint8_t)(RD8(OBJ->piece_place[slot]) << 1);
        WR8(OBJ->work_j[slot], rd8((uint16_t)(BubbleRiseAndSway051BSwing + row)));
        WR8(OBJ->work_k[slot], rd8((uint16_t)(BubbleRiseAndSway051BSwing + 1 + row)));
        WR8(OBJ->piece_next[slot], (uint8_t)((random_byte(0xC9C4) & 0x7F) + 0x80));
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) == 0) {
        if ((RD8(OBJ->sprite_attr[slot]) & 0x10) != 0) {
            ClearObject(slot);
            return;
        }
        WR8(OBJ->piece_next[slot], 0x10);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(0x10 | RD8(OBJ->sprite_attr[slot])));
    }
    (void)step_list(slot, BubbleRiseAndSway051BList, &y, 0xC9F3);
    move_y(slot, 0xC9F6);
    lo = RD8(OBJ->x_frac[slot]);
    hi = RD8(OBJ->swoop_speed_lo[slot]);
    carry = lo + hi > 0xFF;
    WR8(OBJ->x_frac[slot], (uint8_t)(lo + hi));
    lo = RD8(OBJ->x_lo[slot]);
    hi = RD8(OBJ->swoop_speed_hi[slot]);
    WR8(OBJ->x_lo[slot], (uint8_t)(lo + hi + carry));
    carry = lo + hi + carry > 0xFF;
    WR8(OBJ->x_hi[slot], (uint8_t)(0xFF + RD8(OBJ->x_hi[slot]) + carry));
    move_x(slot, 0xCA14);
    WR8(ZP->temp00, RD8(OBJ->work_j[slot]));
    WR8(ZP->temp01, RD8(OBJ->work_k[slot]));
    scale_by(ScaleByCosine, RD8(OBJ->rain_count[slot]), 0xCA24);
    WR8(OBJ->vx_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vx_lo[slot], RD8(ZP->sprite_flip_mask));
    move_x(slot, 0xCA31);
    WR8(OBJ->fall_lo[slot], RD8(OBJ->fall_lo[slot]));                   /* + 0: the CLC leaves no carry */
    WR8(OBJ->rain_count[slot], (uint8_t)(RD8(OBJ->rain_count[slot]) + 2));
    if (RD8(OBJ->start_arg[slot]) == 0) {
        high = (uint8_t)(RD8(OBJ->y_hi[slot]) & 0x80);
        if (((high | RD8(OBJ->x_hi[slot])) & 0x80) != 0) {
            ClearObject(slot);
            return;
        }
    } else {
        high = (uint8_t)(RD8(OBJ->y_hi[slot]) & 0x01);
        if (((high | RD8(OBJ->x_hi[slot])) & 0x80) != 0) {
            ClearObject(slot);
            return;
        }
    }
    WR8(ZP->temp00, 0);
    WR8(ZP->temp02, 0);
    high = RD8(SCROLLE->speed_x[0]);
    WR8(ZP->temp01, high);
    if (high == 0) {
        return;
    }
    if (high & 0x80) {
        DEC8(ZP->temp02);
    }
    for (row = 0; row < 2; row++) {                        /* the scroll's speed, sign kept in zTemp02, over 4 */
        carry = (RD8(ZP->temp02) & 0x01) != 0;
        carry = ROR8(ZP->temp01, carry);
        (void)ROR8(ZP->temp00, carry);
    }
    lo = RD8(OBJ->x_frac[slot]);
    hi = RD8(ZP->temp00);
    carry = lo >= hi;
    WR8(OBJ->x_frac[slot], (uint8_t)(lo - hi));
    lo = RD8(OBJ->x_lo[slot]);
    hi = RD8(ZP->temp01);
    WR8(OBJ->x_lo[slot], (uint8_t)(lo - hi - !carry));
    carry = lo >= hi + !carry;
    lo = RD8(OBJ->x_hi[slot]);
    hi = RD8(ZP->temp02);
    WR8(OBJ->x_hi[slot], (uint8_t)(lo - hi - !carry));
}

void abi_BubbleRiseAndSway051B(void)
{
    BubbleRiseAndSway051B(cpu.x);
}

/*
 * @routine 051E:30C PieceObjectInit051B
 * @run 71:CB0C
 * WHAT IT DOES: State 0: unless zField8F has the bit OBJ_START_ARG picks (then the object is cleared), loads the record and draws
 * the tile script its 16-byte piece record names, with the record's hit box. Later: breaks by hits ($CB4F).
 * HOW: As the stage's other piece objects.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PieceObjectInit051B(uint8_t slot)
{
    uint8_t arg, place, script;

    if (RD8(OBJ->state[slot]) != 0) {
        BreakPieceByHits051B(slot);
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    jsr_push(0xCB17);
    arg = BitOfY051B(arg);
    jsr_pop();
    if ((arg & RD8(ZP->field8f)) != 0) {
        ClearObject(slot);
        return;
    }
    load_record(slot, 0xCB21);
    place = (uint8_t)(RD8(OBJ->start_arg[slot]) << 4);
    WR8(OBJ->piece_place[slot], place);
    WR8(OBJ->hitbox_half_w[slot], piece_byte(PIECE_W, place));
    WR8(OBJ->hitbox_half_h[slot], piece_byte(PIECE_H, place));
    script = (uint8_t)(piece_byte(PIECE_SCRIPT, place) + RD8(OBJ->piece_next[slot]));
    jsr_push(0xCB43);
    (void)DrawTileScript(script, 0);
    jsr_pop();
}

void abi_PieceObjectInit051B(void)
{
    PieceObjectInit051B(cpu.x);
}

/*
 * @routine 051E:344 BitOfY051B
 * @run 71:CB44
 * WHAT IT DOES: A with bit Y set.
 * HOW: A shift loop.
 * WAITS: no.
 * Entry: Y the bit number. Exit: A the mask (1 shifted left Y times); Y 0; Z and C set, N clear (the last CPY #0).
 */
uint8_t BitOfY051B(uint8_t count)
{
    uint8_t mask = 0x01;

    for (; count != 0; count--) {
        mask = (uint8_t)(mask << 1);
    }
    return mask;
}

void abi_BitOfY051B(void)
{
    cpu.a = BitOfY051B(cpu.y);
    cpu.y = 0;
    abi_nz(0);
    abi_flag(P_C, true);
}

/*
 * @routine 051E:34F BreakPieceByHits051B
 * @run 71:CB4F
 * WHAT IT DOES: Redraws the piece's current tile script; a hit that the piece's table takes draws the next one, with sound $7F
 * and debris, and moves by the piece's speeds. After the record's number of hits it sets its zField8F bit and becomes
 * the record's kind, at rest.
 * HOW: Piece records of 16 bytes by OBJ_PIECE_PLACE, a hit-type table at $B0DE.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BreakPieceByHits051B(uint8_t slot)
{
    uint8_t place, script, row, y, hits, speeds, bit, high;
    TileRun run;

    high = RD8(OBJ->x_hi[slot]);
    if ((high | RD8(OBJ->y_hi[slot])) != 0) {
        place = RD8(OBJ->piece_place[slot]);
        script = (uint8_t)(piece_byte(PIECE_SCRIPT, place) + RD8(OBJ->piece_next[slot]));
        CALL(0xCB65, (void)DrawTileScript(script, 0));
    }
    WR8(ZP->temp00, RD8(OBJ->hit_taken[slot]));
    place = RD8(OBJ->piece_place[slot]);
    row = (uint8_t)(piece_byte(PIECE_ROW, place) << 4);
    row = (uint8_t)(row + RD8(ZP->temp00));
    if (rd8((uint16_t)(BreakPieceByHits051BTaken + row)) == 0) {
        return;
    }
    WR8(OBJ->invuln_timer[slot], 0x18);
    place = RD8(OBJ->piece_place[slot]);
    script = (uint8_t)(piece_byte(PIECE_SCRIPT, place) + RD8(OBJ->piece_next[slot]) + 1);
    CALL(0xCB91, run = DrawTileScript(script, 0));
    y = tile_run_y_shim(run, 0);
    sound(0x7F, slot, y, 0xCB96);
    CALL(0xCB9B, (void)StartDebrisBurst(slot, 0x01, y));
    place = RD8(OBJ->piece_place[slot]);
    INC8(OBJ->piece_next[slot]);
    hits = RD8(OBJ->piece_next[slot]);
    if (hits < piece_byte(PIECE_HITS, place)) {
        hits = RD8(OBJ->piece_next[slot]);
        speeds = (uint8_t)((hits - 1) << 1);
        speeds = (uint8_t)(speeds + RD8(OBJ->piece_place[slot]));
        WR8(OBJ->vx_hi[slot], piece_byte(PIECE_SPEEDS, speeds));
        WR8(OBJ->vy_hi[slot], piece_byte(PIECE_SPEEDS + 1, speeds));
        move(slot, 0xCBC2);
        return;
    }
    bit = RD8(OBJ->start_arg[slot]);
    CALL(0xCBC9, bit = BitOfY051B(bit));
    WR8(ZP->field8f, (uint8_t)(bit | RD8(ZP->field8f)));
    place = RD8(OBJ->piece_place[slot]);
    WR8(OBJ->kind[slot], piece_byte(PIECE_KIND, place));
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_BreakPieceByHits051B(void)
{
    BreakPieceByHits051B(cpu.x);
}

/*
 * @routine 051E:6C1 NegateSpeedIfFacingLeft051B
 * @run 71:CEC1
 * WHAT IT DOES: Facing left, negates the X speed.
 * HOW: A 16-bit negation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers set A and the flags again before reading them.
 */
void NegateSpeedIfFacingLeft051B(uint8_t slot)
{
    uint8_t lo;

    if (RD8(OBJ->facing_left[slot]) == 0) {
        return;
    }
    WR8(ZP->temp00, (uint8_t)~RD8(OBJ->vx_hi[slot]));
    lo = (uint8_t)~RD8(OBJ->vx_lo[slot]);
    WR8(OBJ->vx_lo[slot], (uint8_t)(lo + 1));
    WR8(OBJ->vx_hi[slot], (uint8_t)(RD8(ZP->temp00) + (lo == 0xFF)));
}

void abi_NegateSpeedIfFacingLeft051B(void)
{
    NegateSpeedIfFacingLeft051B(cpu.x);
}

/*
 * @routine 051E:6DF CopyFacingToY051B
 * @run 71:CEDF
 * WHAT IT DOES: Gives slot Y this object's facing.
 * HOW: One byte.
 * WAITS: no.
 * Entry: X the object, Y the other. Exit: X and Y kept; its callers load A again.
 */
void CopyFacingToY051B(uint8_t slot, uint8_t to)
{
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
}

void abi_CopyFacingToY051B(void)
{
    CopyFacingToY051B(cpu.x, cpu.y);
}

/*
 * @routine 051E:6E6 PlaceAheadInY051B
 * @run 71:CEE6
 * WHAT IT DOES: Gives slot Y this object's X plus zTemp00-01, taken the other way when facing left.
 * HOW: The offset negated in place by facing.
 * WAITS: no.
 * Entry: X the object, Y the other, zTemp00-01 the distance ahead. Exit: the other's new X high byte (A; N and Z from
 * it, which its callers test); X and Y kept.
 */
uint8_t PlaceAheadInY051B(uint8_t slot, uint8_t to)
{
    uint8_t lo, hi, sum;
    bool carry;

    if (RD8(OBJ->facing_left[slot]) != 0) {
        WR8(ZP->temp04, (uint8_t)~RD8(ZP->temp01));
        lo = (uint8_t)~RD8(ZP->temp00);
        WR8(ZP->temp00, (uint8_t)(lo + 1));
        WR8(ZP->temp01, (uint8_t)(RD8(ZP->temp04) + (lo == 0xFF)));
    }
    lo = RD8(OBJ->x_lo[slot]);
    hi = RD8(ZP->temp00);
    carry = lo + hi > 0xFF;
    WR8(OBJ->x_lo[to], (uint8_t)(lo + hi));
    lo = RD8(OBJ->x_hi[slot]);
    hi = RD8(ZP->temp01);
    sum = (uint8_t)(lo + hi + carry);
    WR8(OBJ->x_hi[to], sum);
    return sum;
}

void abi_PlaceAheadInY051B(void)
{
    uint8_t sum = PlaceAheadInY051B(cpu.x, cpu.y);

    cpu.a = sum;
    abi_nz(sum);
}

/*
 * @routine 051E:711 StartEightState2WhenHit051B
 * @run 71:CF11
 * WHAT IT DOES: Under state 2, a hit records the event of slot $10, puts slots $10-$17 in state 2 and lets the camera scroll to
 * screen 3.
 * HOW: A loop over the eight.
 * WAITS: no.
 * Entry: X the object. Exit: X kept (pushed and pulled); SetUpSegmentChain051B loads A again.
 */
void StartEightState2WhenHit051B(uint8_t slot)
{
    uint8_t other;

    if (RD8(OBJ->state[slot]) >= 0x02) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    push8(slot);
    record_event(0x10, 0xCF25);
    for (other = 0x10; other != 0x18; other++) {
        WR8(OBJ->state[other], 0x02);
        WR8(OBJ->substate[other], 0);
    }
    slot = pull8();
    (void)slot;
    WR8(SCROLLLIM->x_max.hi, 0x03);
}

void abi_StartEightState2WhenHit051B(void)
{
    StartEightState2WhenHit051B(cpu.x);
}

/*
 * @routine 051E:739 FacePlayerByPlace051B
 * @run 71:CF39
 * WHAT IT DOES: Faces left when the object is right of the player: off the first screen to the right, or on it at the player's X
 * low or more.
 * HOW: X high, then X low against the player's.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; SetUpSegmentChain051B loads A again.
 */
void FacePlayerByPlace051B(uint8_t slot)
{
    uint8_t high;

    high = RD8(OBJ->x_hi[slot]);
    if (high == 0) {
        uint8_t low = RD8(OBJ->x_lo[slot]);

        if (low < RD8(OBJ->x_lo[0])) {
            WR8(OBJ->facing_left[slot], 0);
            return;
        }
    } else if (high & 0x80) {
        WR8(OBJ->facing_left[slot], 0);
        return;
    }
    WR8(OBJ->facing_left[slot], 0x01);
}

void abi_FacePlayerByPlace051B(void)
{
    FacePlayerByPlace051B(cpu.x);
}
