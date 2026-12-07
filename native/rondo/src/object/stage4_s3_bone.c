/*
 * stage4_s3_bone.c: stage 4's bat (kind $2E, its first and last states; the middle two are slice 4's) and the bone the ghoul throws
 * (kind $2F); the record's src/rondo/object/stage04_objects_g.c, 07DE:758 to 07DE:7E2.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4_s3_tables.h"
#include "math/math.h"
#include "object/stage4_s3.h"

#define SOUND_BONE 0x25u
#define BONE_RISE 0xF500u               /* the bone starts a step up: a Y speed of -$0B00 for one move */
#define BAT_STATE_ENTER 0u
#define BAT_STATE_SWOOP 1u
#define BAT_STATE_FALL 2u
#define BAT_STATE_SINK 3u
#define BAT_HIT_STATES 3u               /* a killing hit counts under this state */
#define SPRITE_SET_DYING 3u

/*
 * @routine 07DE:758 DroppedBoneRise07DE
 * WHAT IT DOES: State 0: sound $25, loads the record, rises one step and takes the X speed by facing. Later steps the list at $CF91
 * and moves sideways.
 * WAITS: no.
 */
void stage4_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    if (o->state != 0) {
        (void)object_play_list(slot, stage4_s3_list(S4S3_LIST_BONE));
        object_apply_velocity_x(slot);
        return;
    }
    object_sound_if_on_first_screen(SOUND_BONE, slot);
    (void)object_load_record(slot);
    o->vy = (int16_t)BONE_RISE;         /* whole: started in a slot object_find_free emptied, the fraction is 0 */
    object_apply_velocity_y(slot);
    speed = stage4_s3_bone_speed(o->facing_left);
    o->vx = (int16_t)speed;
}

/*
 * @routine 07DE:7B3 DieWhenHit07DECFB3
 * WHAT IT DOES: A hit under state 3 turns it into sprite set 3 rising slowly, without a hit box, in state 3.
 * WAITS: no.
 */
static void die_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & 0x80u) == 0)
        return;
    if (o->state >= BAT_HIT_STATES)
        return;
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->sprite_set = SPRITE_SET_DYING;
    o->frame = 0;
    o->vy = (int16_t)0xFEFE;
    o->state = BAT_STATE_SINK;
}

/*
 * @routine 07DE:7E2 EnterAtRandomEdge07DE
 * WHAT IT DOES: Loads the record; a random speed and X from one of two sides, a random Y, facing the player.
 * WAITS: no.
 */
static void enter_at_random_edge(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t pick;
    unsigned side;
    Stage4S3Edge edge;
    uint16_t speed, place;

    (void)object_load_record(slot);
    pick = next_random(&g.random);
    BAT_PHASE(o) = pick;
    side = pick & 0x01u;
    edge = stage4_s3_edge_side(side);
    speed = edge.speed;
    place = edge.place;
    o->vx = (int16_t)speed;
    /* a bat is started only by the emitter (kind $37: emptied slot, the emitter's place copied). The emitter is placed by the stream at
       across $1E4 or $2E4 in stage 4's mode-0 sections whose camera Y is screen 1 or 2 with pixel 0 (it never moves in mode 0), and its
       record's loop flags keep it put: its place is Y $00E4 and both fractions 0. So the bat's Y screen and fractions are 0 here. */
    o->x = (uint32_t)place << 8;
    o->y = (uint32_t)stage4_s3_edge_row(next_random(&g.random) & 0x03u) << 8;
    o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 07DE:796 DieCheckThenByState07DE
 * WHAT IT DOES: Takes a killing hit and goes to the state's handler (the table at $CFAB): enter at a random edge, the bat's swoop and
 * its fall (slice 4's), sink pale and clear.
 * WAITS: no.
 */
void stage4_kind_2e(unsigned slot)
{
    die_when_hit(slot);
    switch (g.objects[slot].state) {
    case BAT_STATE_ENTER: enter_at_random_edge(slot); break;
    case BAT_STATE_SWOOP: stage4_bat_swoop(slot); break;
    case BAT_STATE_FALL: stage4_fall_burst_at_line(slot); break;
    case BAT_STATE_SINK: stage4_sink_pale_and_clear(slot); break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_2e: state %u is past its table of 4 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}
