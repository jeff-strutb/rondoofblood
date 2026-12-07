/*
 * stage8_bones.c: stage 8's bone pile (kind $3E; the record's stage08_more_c.c, stage08_calls_c.c and enemies_stage08_temp.c,
 * sector 0D5E): a pile of bones that, the player near, rises into a walker; it walks toward him and away; struck, it falls back to
 * bones, rises again, and walks on.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage8_tables.h"
#include "object/stage8.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t ticks;                      /* frames run, counted up */
    bool walk_left;                     /* the way it walks */
} Bones;
OBJECT_OWN_FITS(Bones);

static Bones *bones(Object *o) { return OBJECT_OWN(Bones, o); }

#define ARG_QUIET 0x10u                 /* a start argument with this bit rises with no sound, from the other frame and list */
#define LAND_HEIGHT 8
#define NEAR_X 0x60
#define NEAR_Y 0x20
#define SOUND_RISE 0x17
#define SOUND_STRUCK 0x16
#define HITS_THAT_COUNT 5
#define ATTACK_MARKS 0x03u              /* g.hit_attack_flags: the player's attacks that struck */
#define ATTACK_MAIN 0x01u
#define AWAKE_HITBOX 2
#define TURN_EVERY 0x3Fu                /* it looks at the player every $40 ticks */
#define CLOSE 0x08
#define AWAY 0x30
#define FALL_STEPS 0x0A                 /* struck while rising, it falls from the step as far from the end */
#define TALL_HALF_W 6
#define TALL_HALF_H 0x18

enum { BONES_START, BONES_WAIT, BONES_RISE, BONES_FORWARD, BONES_BACK, BONES_DOWN };

/* True when a player attack struck this frame or it has been hit hard. */
static bool struck(const Object *o)
{
    return (g.hit_attack_flags & ATTACK_MARKS) != 0 || o->hit_taken >= HITS_THAT_COUNT;
}

/*
 * @routine 0D5E:481 State5WhenStruck0D5E
 * WHAT IT DOES: Struck while standing, sounds if on the first screen, cannot be hit, and falls to bones (state 5), its animation
 * restarted.
 */
static void fall_when_struck(unsigned slot, Object *o)
{
    if (!struck(o) || o->state >= BONES_DOWN)
        return;
    object_sound_if_on_first_screen(SOUND_STRUCK, slot);
    o->hitbox_on = 0;
    o->touch_hit = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = BONES_DOWN;
    o->substate = 0;
}

/*
 * @routine 0D5E:560 WalkOnFloorOrFall0D5E
 * WHAT IT DOES: With floor under it, plays its walk and, as its frame changes, walks the way it chose at its start argument's speed,
 * turning round at walls; with none, stops along X and falls.
 */
static void walk(unsigned slot, Object *o)
{
    if ((object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR) == 0) {
        o->vx = 0;
        (void)object_stop_on_landing(slot, LAND_HEIGHT, true, false);
        return;
    }
    if (object_play_list(slot, stage8_bones_walk_list()) != FRAME_CHANGED)
        return;
    o->vx = stage8_bones_walk_speed(o->start_arg, bones(o)->walk_left);
    (void)object_bounce_at_walls(slot, LAND_HEIGHT);
}

/*
 * @routine 0D5E:6EE SetHitboxFromFrameRowsB
 * WHAT IT DOES: From frame $5A on, takes its frame's hit box.
 */
static void box_by_frame(Object *o)
{
    Stage8Box box;

    if (o->frame < STAGE8_BONES_BOX_FIRST_FRAME)
        return;
    box = stage8_bones_box(o->frame);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 0D5E:601 ListThenArm0D5E
 * @routine 0D5E:66A ReverseListWhenStruck0D5E
 * @routine 0D5E:6A6 EnterState3WithTallHitbox
 * WHAT IT DOES: Down: takes its frame's hit box. Falling to bones, plays its fall; at its end, unless the player's main attack
 * struck, sounds, can be hit and rises. Rising, plays its rise, at its end standing with a tall narrow hit box to walk toward the
 * player; struck while rising, sounds, falls again from the step as far from the end, and cannot be hit.
 */
static void down(unsigned slot, Object *o)
{
    box_by_frame(o);
    if (o->substate == 0) {
        if (object_play_list(slot, stage8_bones_fall_list(o->start_arg)) != FRAME_LIST_ENDED)
            return;
        if (g.hit_attack_flags & ATTACK_MAIN)
            return;
        object_sound_if_on_first_screen(SOUND_RISE, slot);
        o->hitbox_on = AWAKE_HITBOX;
        o->substate++;
        return;
    }
    if (object_play_list(slot, stage8_bones_rise_again_list(o->start_arg)) == FRAME_LIST_ENDED) {
        o->touch_hit = 2;
        o->hitbox_half_w = TALL_HALF_W;
        o->hitbox_half_h = TALL_HALF_H;
        o->hitbox_dx = 0;
        o->hitbox_dy = 0;
        o->state = BONES_FORWARD;
        o->substate = 0;
        return;
    }
    if (!struck(o))
        return;
    object_sound_if_on_first_screen(SOUND_STRUCK, slot);
    o->anim_step = (uint8_t)(FALL_STEPS - o->anim_step);
    o->anim_timer = 0;
    o->hitbox_on = 0;
    o->substate = 0;
}

/*
 * @routine 0D5E:45D ActByStateAfterStruckCheck0D5E
 * @routine 0D5E:4B0 StartWithFrameByNextKind
 * @routine 0D5E:4C9 WakeWhenPlayerNear0D5E
 * @routine 0D5E:4EC AnimateByKindThenNextState
 * @routine 0D5E:53B WalkForwardUntilClose0D5E
 * @routine 0D5E:5DA WalkBackUntilAway0D5E
 * WHAT IT DOES: Kind $3E. Ticks, and falls to bones when struck standing. By state: 0 loads its record with its first frame; 1 lies
 * and, the player within $60 across and $20 up or down, wakes (with a sound unless quiet); 2 rises, then can be hit; 3 walks toward
 * the player and 4 away, every $40 ticks facing him, turning back under 8 away and at $30; 5 is down.
 */
void stage8_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool quiet = (o->start_arg & ARG_QUIET) != 0;

    bones(o)->ticks++;
    fall_when_struck(slot, o);
    switch (o->state) {
    case BONES_START:
        (void)object_load_record(slot);
        bones(o)->walk_left = false;
        o->frame = stage8_bones_first_frame(quiet);
        break;
    case BONES_WAIT:
        (void)object_stop_on_landing(slot, LAND_HEIGHT, true, false);
        if (object_distance_x(slot).distance >= NEAR_X || object_distance_y(slot).distance >= NEAR_Y)
            break;
        o->state++;
        if (!quiet)
            object_sound_if_on_first_screen(SOUND_RISE, slot);
        break;
    case BONES_RISE:
        if (object_play_list(slot, stage8_bones_rise_list(quiet)) != FRAME_LIST_ENDED)
            break;
        o->hitbox_on = AWAKE_HITBOX;
        o->state++;
        break;
    case BONES_FORWARD:
    case BONES_BACK:
        walk(slot, o);
        bones(o)->walk_left = (o->state == BONES_FORWARD) == (o->facing_left != 0);
        if (bones(o)->ticks & TURN_EVERY)
            break;
        o->facing_left = object_left_of_player(slot);
        if (o->state == BONES_FORWARD) {
            if (object_distance_x(slot).distance < CLOSE)
                o->state = BONES_BACK;
        } else if (object_distance_x(slot).distance >= AWAY) {
            o->state = BONES_FORWARD;
        }
        break;
    case BONES_DOWN:
        down(slot, o);
        break;
    default:
        stage8_stop("kind $3E (ActByStateAfterStruckCheck0D5E)", "state", o->state, BONES_DOWN + 1u);
    }
}
