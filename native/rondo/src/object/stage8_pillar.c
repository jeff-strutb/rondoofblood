/*
 * stage8_pillar.c: stage 8's bone pillar (kind $52, the record's stage08_calls_c.c and stage08_more_c.c, sector 0D5F): a stack of
 * heads, the first of which starts the rest above it. Each head is a block the player stands on or is barred by; it falls to the
 * floor with the stack, turns now and then, and breathes fire at the player when he is on the side it faces (kinds $53 and $54,
 * stage8_burners.c). When a head dies the heads still standing are numbered again from 0.
 */
#include <stdint.h>

#include "data/object_tables.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/stage8.h"

#define KIND_PILLAR 0x52
#define FOLLOWER_ARGS 0x81u             /* the heads above the first are numbered from here; bit 7: not a first head */
#define FIRST_HEAD 0x80u
#define BLOCK_WIDTH 0x14
#define BLOCK_HEIGHT 0x20
#define FALL_HEIGHT 0x0C
#define PROBE_GROUND 0x09u
#define HEAD_HEIGHT 16                  /* each head stands this many pixels above the one below */
#define DEAD 0x80u                      /* hit status bit 7 */
#define SLOW_SKIP_ROW 0x18u             /* the time-slowing pattern's row for these heads */
#define STRIKING 2                      /* hit box on */
#define FREE_FIRST_SLOT 0x30u
#define FREE_END_SLOT 0x40u
#define BREATH_SPEED_FORWARD ((int16_t)0xF800)   /* the breath's X speed; the other way: */
#define BREATH_SPEED_BACK ((int16_t)0xEE00)
#define STAND_FRAME 0x8A
#define STAND_FRAME_TURNED 0x8D

enum { STATE_START, STATE_WAIT, STATE_TURN, STATE_BREATHE, STATE_DYING };

/* A head's own state. The first head's slot and the last head's slot are at the places the original kept them, the last at the
   hit tests' place for the kind of hit an attacker gives, which a head never uses as one. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* frames to its next turn */
    uint16_t breath_wait;               /* frames to its next breath, counted while it is on the first screen */
    uint8_t turns;                      /* its turns counted: bit 0 picks its turning list, its dying list and its breath's variant */
    uint8_t breath;                     /* the breath it chose: 0 to 2 */
    uint8_t variant;                    /* the breath's variant: 0, or 3 (the entries the turned lists are on) turned the other way */
    uint8_t repeats;                    /* the breaths it has left this time */
    uint8_t unused;
    uint8_t first;                      /* the first head's slot */
    uint8_t last;                       /* the last head's slot */
} Stage8Pillar;
OBJECT_OWN_FITS(Stage8Pillar);

static Stage8Pillar *pillar(Object *o) { return OBJECT_OWN(Stage8Pillar, o); }

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* @routine 0D5F:2F0 RandomWaitDE0D5F: its wait, one of four at random. */
static void pick_wait(Object *o) { pillar(o)->wait = stage8_pillar_wait(next_random(&g.random) & 3u); }
/* @routine 0D5F:30C RandomWordFG0D5F: its second wait, one of four at random. */
static void pick_breath_wait(Object *o) { pillar(o)->breath_wait = stage8_pillar_turn_wait(next_random(&g.random) & 3u); }

/*
 * @routine 0D5F:2CB ShiftOnceByArg0D5F
 * WHAT IT DOES: Moves once by the X step its number's bit 0 gives and up 16 pixels for each number, then its whole-pixel speeds 0.
 */
static void shift_once(unsigned slot, Object *o)
{
    /* The slot started empty and its speeds are both 0 here (vy is first written with 0 at its state 1): whole speeds. The heads are
       numbered 0 to 5 (the stream's kind $52 records start with 1, 5 and 1 heads above the first, and the first head counts the
       number down to 0 as it starts them), so the whole pixels up are HEAD_HEIGHT for each number, well inside a signed byte. */
    o->vx = stage8_pillar_shift(o->start_arg);
    o->vy = (int16_t)(-(int)o->start_arg * HEAD_HEIGHT * 256);
    object_apply_velocity(slot);
    o->vx = 0;
    o->vy = 0;
}

/*
 * @routine 0D5F:279 StartWithKind52Followers0D5F
 * WHAT IT DOES: Loads its record. A first head (start argument bit 7 clear) starts as many heads as its start argument above it in
 * the slots after it (numbered from $81), each knowing the first and the last slot. Then its number's bit 7 is dropped; it faces by
 * its number's bit 0; it moves to its place in the stack and takes its two waits.
 */
static void start(unsigned slot, Object *o)
{
    Stage8Pillar *p = pillar(o);

    (void)object_load_record(slot);
    if ((o->start_arg & FIRST_HEAD) == 0) {
        uint8_t number = FOLLOWER_ARGS;
        unsigned head = slot + 1u;

        p->first = (uint8_t)slot;
        p->last = (uint8_t)(slot + o->start_arg);
        do {
            object_clear(head);
            object_start_at_place(KIND_PILLAR, slot, head);
            g.objects[head].start_arg = number++;
            pillar(&g.objects[head])->first = (uint8_t)slot;
            pillar(&g.objects[head])->last = p->last;
            head++;
        } while (--o->start_arg != 0);
    }
    o->start_arg &= (uint8_t)~FIRST_HEAD;
    o->facing_left = (uint8_t)((o->start_arg & 1u) ^ 1u);
    shift_once(slot, o);
    pick_wait(o);
    pick_breath_wait(o);
}

/*
 * @routine 0D5F:1FD FallWithLowerProbe0D5F
 * WHAT IT DOES: Out of state 0, on the first screen down, falls under gravity and stops on the floor (height $0C), its Y lowered by
 * 16 pixels for each number for the probe and raised back.
 */
static void fall(unsigned slot, Object *o)
{
    uint16_t lower = (uint16_t)(uint8_t)(o->start_arg << 4);

    if (o->state == STATE_START || object_y_screen(o) != 0)
        return;
    object_set_px_y(o, (uint16_t)(object_px_y(o) + lower));
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if (object_probe_terrain(PROBE_GROUND, slot, FALL_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR)
        o->vy = 0;
    object_set_px_y(o, (uint16_t)(object_px_y(o) - lower));
}

/*
 * @routine 0D5F:255 HitBoxXByFrame0D5F
 * WHAT IT DOES: Its hit box on, its X offset by its frame, for frames before $90; from $90 off.
 */
static void hit_box_by_frame(Object *o)
{
    o->hitbox_on = STRIKING;
    if (o->frame < STAGE8_PILLAR_END_BOX_FRAME) {
        o->hitbox_dx = stage8_pillar_hit_dx(o->frame);
        return;
    }
    o->hitbox_on = 0;
    o->hitbox_dx = 0;
}

/*
 * @routine 0D5F:32F CountWaitThenState2_0D5F
 * @routine 0D5F:358 CountWaitThenState3_0D5F
 * @routine 0D5F:328 CountBothWaits0D5F
 * WHAT IT DOES: Counts its wait down: at 0 a new one and it turns (state 2). Then, on the first screen across, counts its breath's
 * wait down: at 0 a new one and it breathes (state 3, substate 0); its animation from the start each time.
 */
static void count_waits(Object *o)
{
    Stage8Pillar *p = pillar(o);

    if (p->wait == 0) {
        pick_wait(o);
        restart_animation(o);
        o->state = STATE_TURN;
    } else {
        p->wait--;
    }
    if (object_x_screen(o) != 0)
        return;
    if (p->breath_wait == 0) {
        pick_breath_wait(o);
        restart_animation(o);
        o->substate = 0;
        o->state = STATE_BREATHE;
        return;
    }
    p->breath_wait--;
}

/*
 * @routine 0D5F:389 AlternateListThenState1_0D5F
 * WHAT IT DOES: Plays the turning list its turns' bit 0 picks; at its end its turns are counted and it waits again (state 1).
 */
static void turn(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage8_pillar_turn_list(pillar(o)->turns)) != FRAME_LIST_ENDED)
        return;
    pillar(o)->turns++;
    o->state = STATE_WAIT;
}

/* @routine 0D5F:4D0 BackToState1Frame0D5F: it waits again (state 1) with frame $8A, or $8D in its turned variant. */
static void back_to_wait(Object *o)
{
    o->state = STATE_WAIT;
    o->frame = pillar(o)->variant != 0 ? STAND_FRAME_TURNED : STAND_FRAME;
}

/*
 * @routine 0D5F:3D8 PickMoveWhenFacing0D5F
 * WHAT IT DOES: When the player is not on the side it faces (its facing turned by its turns' bit 0), it waits again (state 1).
 * Otherwise picks its breath from 16 at random, its repeats from the four for that breath at random and its variant by its turns'
 * bit 0, and goes on.
 */
static void pick_breath(unsigned slot, Object *o)
{
    Stage8Pillar *p = pillar(o);
    uint8_t faced = (uint8_t)((o->facing_left ^ p->turns) & 1u);

    if (object_left_of_player(slot) != faced) {
        o->state = STATE_WAIT;
        return;
    }
    p->breath = stage8_pillar_breath(next_random(&g.random));
    p->repeats = stage8_pillar_repeats((uint8_t)((next_random(&g.random) & 3u) + (uint8_t)(p->breath << 2)));
    p->variant = stage8_pillar_variant(p->turns);
    o->substate++;
}

/*
 * @routine 0D5F:43E StartChildByWorkI0D5F
 * WHAT IT DOES: Starts the kind its breath names at its place in a free slot from $30, with the breath as the new one's pick, its
 * facing and its own slot as the owner, and X speed $F8, or $EE facing the other way in the turned variant; goes on. With no free
 * slot it waits again (frame $8A or $8D).
 */
static void breathe(unsigned slot, Object *o)
{
    Stage8Pillar *p = pillar(o);
    Object *fire;
    int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);

    if (to < 0) {
        back_to_wait(o);
        return;
    }
    object_start_at_place(stage8_pillar_breath_kind(p->breath), slot, (unsigned)to);
    fire = &g.objects[to];
    OBJECT_OWN(Stage8Follower, fire)->pick = p->breath;
    fire->facing_left = o->facing_left;
    OBJECT_OWN(Stage8Follower, fire)->owner = (uint8_t)slot;
    if (p->variant == 0) {
        fire->vx = BREATH_SPEED_FORWARD;   /* the slot was emptied by object_find_free: vx 0 before */
    } else {
        fire->vx = BREATH_SPEED_BACK;
        fire->facing_left ^= 1u;
    }
    o->substate++;
}

/*
 * @routine 0D5F:3BE ActBySubstate0D5F
 * @routine 0D5F:483 PlayChosenList0D5F
 * @routine 0D5F:4BF RepeatOrStand0D5F
 * WHAT IT DOES: Breathing: picks its breath, breathes, plays the breath's list, and repeats (its animation from the start, substate
 * 1) while its repeats last; then waits again.
 */
static void breathing(unsigned slot, Object *o)
{
    Stage8Pillar *p = pillar(o);

    switch (o->substate) {
    case 0: pick_breath(slot, o); break;
    case 1: breathe(slot, o); break;
    case 2:
        if (object_play_list(slot, stage8_pillar_breath_list((unsigned)p->breath + p->variant)) == FRAME_LIST_ENDED)
            o->substate++;
        break;
    case 3:
        if (--p->repeats != 0) {
            restart_animation(o);
            o->substate = 1;
            break;
        }
        back_to_wait(o);
        break;
    default:
        stage8_stop("kind $52 (ActBySubstate0D5F)", "substate", o->substate, 4);
    }
}

/*
 * @routine 0D5F:4E5 RenumberKind52ThenClear0D5F
 * WHAT IT DOES: Dying: plays the dying list its turns' bit 0 picks; at its end the heads of its stack still standing (kind $52, out
 * of state 4), from the first slot to the last, are numbered again from 0, the first of them their new first head; then it goes.
 */
static void dying(unsigned slot, Object *o)
{
    Stage8Pillar *p = pillar(o);
    uint8_t number = 0, leader = 0;
    unsigned head = p->first;

    if (object_play_list(slot, stage8_pillar_dying_list(p->turns)) != FRAME_LIST_ENDED)
        return;
    do {
        Object *h = &g.objects[head];

        if (h->kind == KIND_PILLAR && h->state < STATE_DYING) {
            if (number == 0)
                leader = (uint8_t)head;
            h->start_arg = number++;
            pillar(h)->first = leader;
        }
        head = (uint8_t)(head + 1u);
    } while (head < (unsigned)(uint8_t)(p->last + 1u));
    object_clear(slot);
}

/*
 * @routine 0D5F:17A BlockActUnlessSlowed0D5F
 * @routine 0D5F:1A8 BlockContact14By20_0D5F
 * @routine 0D5F:1B3 State4WhenDead0D5F
 * @routine 0D5F:1CD SkipFrameWhenSlowed0D5F
 * WHAT IT DOES: Kind $52. A block $14 wide and $20 high to the player; once dead (out of state 4) it dies (state 4, its animation
 * from the start). With the time slowed, out of states 0 and 4, it skips the frames the slowing's pattern skips. Otherwise it
 * falls, takes its frame's hit box and runs its state: 0 starts, 1 waits, 2 turns, 3 breathes, 4 dies.
 */
void stage8_kind_52(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_contact_with_player(slot, BLOCK_WIDTH, BLOCK_HEIGHT);
    if (o->state != STATE_DYING && (o->hit_status & DEAD)) {
        restart_animation(o);
        o->state = STATE_DYING;
    }
    if (o->state != STATE_START && o->state != STATE_DYING && g.time_slow_mode != 0 &&
        loop_slow_skip(OBJECT_TABLES_STAGE8, g.time_slow_mode, (uint8_t)((g.wave_counter & 0x07u) + SLOW_SKIP_ROW)) != 0)
        return;
    fall(slot, o);
    hit_box_by_frame(o);
    switch (o->state) {
    case STATE_START: start(slot, o); break;
    case STATE_WAIT: count_waits(o); break;
    case STATE_TURN: turn(slot, o); break;
    case STATE_BREATHE: breathing(slot, o); break;
    case STATE_DYING: dying(slot, o); break;
    default: stage8_stop("kind $52 (ActByState)", "state", o->state, STATE_DYING + 1u); break;
    }
}
