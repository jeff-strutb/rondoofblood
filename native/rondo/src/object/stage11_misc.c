/*
 * stage11_misc.c: stage 11's smaller own kinds (the objects' overlay at sector 1179): the picture ($20), the pieces that follow the
 * object before them ($2C), the falling pieces ($2D, $2E), the spinning shot and its limb ($36, $37), the stage lists' copy ($39), the
 * list channel by the scroll ($3B), the flagged door ($3F) and the raster effect by the level's X ($40). Written from the reference C
 * (src/rondo/object: stage0b_objects_c.c, enemies_stage0b_temp.c, calls_b29.c, calls_b38.c, calls_b37.c, calls_b18.c, calls_b7.c,
 * include/enemy_objects.h).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage11_tables.h"
#include "data/system_tables.h"
#include "object/stage11.h"
#include "system/channels.h"

#define PICTURE_SPRITES 0x06

/*
 * @routine 1180:18E FrameByStartArg1180
 * WHAT IT DOES: Kind $20. In state 0 its record, its start argument as its frame, sprite set 6.
 * WAITS: no.
 */
void stage11_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = PICTURE_SPRITES;
}

#define FOLLOW_BASE_FRAME 0x29
#define FOLLOW_LAST_ROW 0x13u

/*
 * @routine 117D:277 FollowPreviousPiece
 * WHAT IT DOES: Kind $2C. In state 0 its record. After that it takes the place, the hit-tested flag and the facing of the object one
 * slot before it, and a hitbox from the table at $C2EE (four bytes a row) by that object's frame less $29 (a row beyond $13 is the
 * $13th).
 * WAITS: no.
 */
void stage11_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[slot - 1u];
    const uint8_t *box;
    uint8_t row;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(slot - 1u, slot);
    o->hitbox_on = lead->hitbox_on;
    row = (uint8_t)(lead->frame - FOLLOW_BASE_FRAME);
    if (row > FOLLOW_LAST_ROW)
        row = FOLLOW_LAST_ROW;
    box = stage11_bytes(S11_FOLLOW_BOXES) + (uint8_t)(row << 2);
    o->hitbox_dx = box[0];
    o->hitbox_dy = box[1];
    o->hitbox_half_w = box[2];
    o->hitbox_half_h = box[3];
    o->facing_left = lead->facing_left;
}

/* Kind $2D's own state: the picture it shows, then the frames it falls for. */
typedef OBJECT_OWN_VIEW {
    uint8_t picture;                    /* place 0 (work_d): its frame's entry (0 to 4) */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
} Stage11Faller;
OBJECT_OWN_FITS(Stage11Faller);

#define FALLER_DEBRIS_KIND 0x9B
#define FALLER_LAND_ROW 0xD0u
#define FALLER_LAND_SOUND 0x23

/*
 * @routine 117C:3D8 LandOnRowThenDebris117C
 * WHAT IT DOES: On every frame its Y's low byte lies in the row $D0 to $DF: sound $23 and a debris burst (timer 0) at its place.
 * WAITS: no.
 */
static void land_on_row_then_debris(unsigned slot)
{
    if ((object_y_low(&g.objects[slot]) & 0xF0u) != FALLER_LAND_ROW)
        return;
    sound_play(FALLER_LAND_SOUND);
    start_debris_burst(slot, 0);
}

/*
 * @routine 117D:33E FrameByWorkDThenFall117D
 * @routine 117D:35F FallThenBecomeKind9B117D
 * WHAT IT DOES: Kind $2D. State 0: its record, the frame the table at $C35A gives by work_d, its X speed turned round when the player
 * is to its left. After that: counts work_e down and at zero becomes kind $9B (state 0); else the landing row's sound and debris, a
 * fall under gravity and its move.
 * WAITS: no.
 */
void stage11_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage11Faller *f = OBJECT_OWN(Stage11Faller, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = stage11_bytes(S11_FALL_FRAMES)[f->picture];
        if ((object_side_of_player(slot) & 0x01u) != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (--f->life == 0) {
        o->kind = FALLER_DEBRIS_KIND;
        o->state = 0;
        return;
    }
    land_on_row_then_debris(slot);
    object_apply_gravity(slot);
    object_apply_velocity(slot);
}

#define BLINK_FRAMES 0x10

/*
 * @routine 117D:376 BlinkWorkDFrameThenClear117D
 * WHAT IT DOES: Kind $2E. State 0: its record and work_e $10. After that counts work_e down and goes at zero; otherwise shows frame 0,
 * or frame work_d on every fourth count.
 * WAITS: no.
 */
void stage11_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage11Faller *f = OBJECT_OWN(Stage11Faller, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        f->life = BLINK_FRAMES;
        return;
    }
    if (--f->life == 0) {
        object_clear(slot);
        return;
    }
    o->frame = 0;
    if ((f->life & 0x03u) == 0)
        o->frame = f->picture;
}

#define SPIN_VY_HIGH 0x1B
#define SPIN_FIRST_FRAME 0x2C

/*
 * @routine 117F:764 StartOffsetByFacing117F
 * @routine 117F:780 PlayD7B2HitBoxByFrame117F
 * WHAT IT DOES: Kind $36. State 0: its record, its X speed's high byte by its facing from the table at $D77E, its Y speed's high byte
 * $1B, and one move. After that it plays the frame list at $D7B2, going when it ends; otherwise it takes the hitbox of the row its
 * frame less $2C picks from the table at $D966 (X offset, Y offset, half width, half height).
 * WAITS: no.
 */
void stage11_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];
    const uint8_t *box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_vx_high(o, stage11_bytes(S11_SPIN_SPEEDS)[o->facing_left]);
        object_set_vy_high(o, SPIN_VY_HIGH);
        object_apply_velocity(slot);
        return;
    }
    if (object_step_frames(slot, stage11_bytes(S11_SPIN_LIST)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    box = stage11_bytes(S11_SPIN_BOXES) + (uint8_t)((uint8_t)(o->frame - SPIN_FIRST_FRAME) << 2);
    o->hitbox_dx = box[0];
    o->hitbox_dy = box[1];
    o->hitbox_half_w = box[2];
    o->hitbox_half_h = box[3];
}

#define ARM_LEADER_KIND 0x34
#define ARM_LAST_ROW 0x22u
#define ARM_FIRST_FRAME 0x02

/*
 * @routine 1180:05A ArmByLeader1180
 * WHAT IT DOES: Kind $37, a limb of the kind $34 object before it. State 0: its record. After that, with no kind $34 before it, it goes;
 * else it takes that object's place, the hitbox of the row its frame less 2 picks from the table at $D8DA (past $22 the last row),
 * its facing and its hit-tested flag.
 * WAITS: no.
 */
void stage11_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[slot - 1u];
    const uint8_t *box;
    uint8_t row;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (lead->kind != ARM_LEADER_KIND) {
        object_clear(slot);
        return;
    }
    object_copy_place(slot - 1u, slot);
    row = (uint8_t)(lead->frame - ARM_FIRST_FRAME);
    if (row >= ARM_LAST_ROW)
        row = ARM_LAST_ROW;
    box = stage11_bytes(S11_ARM_BOXES) + (uint8_t)(row << 2);
    o->hitbox_dx = box[0];
    o->hitbox_dy = box[1];
    o->hitbox_half_w = box[2];
    o->hitbox_half_h = box[3];
    o->facing_left = lead->facing_left;
    o->hitbox_on = lead->hitbox_on;
}

#define COPY_AT 0x10u                   /* the stage lists' buffer's byte (the original's $7D10) */
#define COPY_BYTES 0xF0u

/*
 * @routine 117B:3C0 CopyRowsThenClear117B
 * WHAT IT DOES: Kind $39. Copies $F0 bytes of the table at $B3EC into the stage lists' buffer from its byte $10 (the original's $7D10)
 * and goes.
 * WAITS: no.
 */
void stage11_kind_39(unsigned slot)
{
    const uint8_t *rows = stage11_bytes(S11_COPY_ROWS);

    for (unsigned i = 0; i < COPY_BYTES; i++)
        stage_lists_fill(COPY_AT + i, 1, rows[i]);
    object_clear(slot);
}

#define SCRIPT_CHANNEL 4u
#define SCRIPT_CHANNEL_KIND 3

/*
 * @routine 117B:3AA ScriptByScroll117B
 * WHAT IT DOES: Kind $3B. State 0: its record. After that, every frame, list channel 4 starts as kind 3 playing the list the scroll's
 * X low byte picks (bits 1 to 3).
 * WAITS: no.
 */
void stage11_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    list_channel_start(SCRIPT_CHANNEL, SCRIPT_CHANNEL_KIND, (uint8_t)(((uint8_t)(g.scroll_x[0] >> 8) >> 1) & 0x07u));
}

#define DOOR_HALF_W 0x0C
#define DOOR_ROUTE 0x80
#define DOOR_SUB_STEP 0x03
#define DOOR_SECTION 0x03

/*
 * @routine 117B:4DC DoorByHit117B
 * WHAT IT DOES: Kind $3F. State 0: its record, its hitbox $0C half wide. After that, with the door ready and not held, a hit count of
 * 1 or 2 sends the player through: a start argument other than 0 and 2 sets the stage's section to 3, the way out is $80 and the
 * sub step 3.
 * WAITS: no.
 */
void stage11_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_half_w = DOOR_HALF_W;
        return;
    }
    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= 0x03u)
        return;
    if (o->start_arg != 0 && o->start_arg != 0x02)
        g.section_index = DOOR_SECTION;
    g.exit_route = DOOR_ROUTE;
    g.sub_step = DOOR_SUB_STEP;
}

#define RASTER_BELOW 0x1D
#define RASTER_SCREEN_FROM 0x03u
#define RASTER_SCREEN_END 0x04u
#define RASTER_LOW_END 0xA0u

/*
 * @routine 117A:6FC RasterByLevelX117A
 * WHAT IT DOES: Kind $40. State 0: its record. After that raster effect $1D while the level's X is under screen 3 and $A0 (the scroll's
 * screen and X low byte); none from there on.
 * WAITS: no.
 */
void stage11_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t screen;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    screen = g.x_hi_screen[0];
    if (screen >= RASTER_SCREEN_FROM) {
        if (screen >= RASTER_SCREEN_END || (uint8_t)(g.scroll_x[0] >> 8) >= RASTER_LOW_END) {
            g.raster_effect = 0;
            return;
        }
    }
    g.raster_effect = RASTER_BELOW;
}
