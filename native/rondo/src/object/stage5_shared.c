/*
 * stage5_shared.c: the routines zStage 5's objects share, converted from the record's src/rondo/object/enemies_stage05_temp.c: the
 * ones of sectors 093C and 093D that piece B's kinds ($26, $28, $2A, $2B, $2C) call (declared in stage5_b1.h and stage5_b2.h under
 * "wanted"). Kind $26 is the object with a mark that leads a group, $28 and $29 its follow-ups, $2A the counting walker, $2C the
 * walker that slashes and hops.
 *
 * The kinds' own bytes are named in stage5_views.h (kinds $26, $28, $29, $2A, $2C, $34 and $35); start_arg is the number the
 * group's first object counts and each follower carries.
 */
#include "audio/audio.h"
#include "data/stage5_shared_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage5_shared.h"
#include "object/stage5_views.h"

/* The kinds these routines start or become, the sounds they play, the states they enter, the slot ranges they search. */
enum {
    KIND_MARKED_FOLLOWER = 0x26,        /* the group's followers (and the first object itself) */
    KIND_SIDEWAYS_SHOT = 0x29,
    KIND_NEIGHBOUR = 0x2D,
    KIND_PIECE = 0x34,                  /* what the walker bursts into */
    KIND_SLASH_SHOT = 0x35,
    KIND_BURST_OVER = 0x9C
};
enum {
    SOUND_SET_UP = 0x93,
    SOUND_STEP = 0x22,
    SOUND_COUNTDOWN_ENDS = 0x26
};
enum {
    SLOT_FIRST_FREE = 0x30,             /* the free slots the pieces and shots start in: $30 to $3F */
    SLOT_END_FREE = 0x40,
    SLOT_FIRST_SHOT = 0x50,             /* the sideways shot's free slots: $50 to $53 */
    SLOT_END_SHOT = 0x54
};
enum {
    STATE_FIRST = 1,                    /* kind $26's state after a list ends or a move is chosen */
    STATE_GROUP_LEAVES = 4,             /* a kind $26 in this state or later is not numbered; a parent in it ends its followers */
    STATE_CHARGING = 4,                 /* kind $2A's charge */
    STATE_CHOOSE = 2,                   /* kind $2A's pick of a walk */
    STATE_AFTER_STOP = 3,               /* the walker's state when its wait ends */
    STATE_WALKER_BURSTS = 7             /* kind $2C's burst */
};
enum {
    FRAME_WALKER_HOP = 0x36,            /* the frame of the walker's hop */
    FRAME_FIRST_SHOT = 0x2B,            /* from this frame of its slash the walker throws its shot */
    FRAME_FIRST_INDIRECT_BOX = 0x27,    /* the first frame the walker's hit box table names */
    FRAME_FIRST_EXPIRE_BOX = 0x13,      /* the first frame the shot's hit box table names */
    FRAME_GROUP_PIECE_ALT = 4,          /* kind $26's frame when its side pick is set */
    FRAME_GROUP_PIECE = 1
};
enum {
    LIST_FACING_FIRST = 0,              /* StepFramesFacingPlayerC's lists by entry: the charge's */
    LIST_FACING_WAIT = 1,               /* the wait's and the walk's */
    LIST_FACING_SET_UP = 2              /* the set-up's */
};

#define NEGATIVE_BYTE 0x80u               /* a byte with bit 7 set is negative: $80 and over */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The player's side, bit 0: 1 when the object is on his left. */
static unsigned player_side(unsigned slot)
{
    return object_left_of_player(slot);
}

/* ---- kind $26 and its group ---- */

/*
 * @routine 093C:10A SetHitboxDxFromFrame
 * WHAT IT DOES: Gives the object a hit box (kind 2) and its X offset from a table by its frame, for frames 1 to 6; any other
 * frame (frame 0 included) takes the hit box away and clears the offset. Frame 0 shows only on the object's first run, before its
 * record is loaded, which gives the box back and clears the offset itself: the original read a byte before the table there.
 * WAITS: no.
 */
void stage5_set_hitbox_dx_from_frame(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->frame >= 1u && o->frame <= STAGE5_MARK_FRAMES) {
        o->hitbox_on = 2;
        o->hitbox_dx = stage5_shared_mark_dx((unsigned)o->frame - 1u);
        return;
    }
    o->hitbox_on = 0;
    o->hitbox_dx = 0;
}

/*
 * @routine 093C:374 PhaseTimerToState1
 * WHAT IT DOES: Counts the phase wait down. While it runs, holds the animation at its start and returns to substate 1; at zero enters
 * state 1 with frame 1, or frame 4 when the side pick is not 0.
 * WAITS: no.
 */
void stage5_phase_timer_to_state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--GROUP_PHASE_WAIT(o) != 0) {
        restart_animation(o);
        o->substate = 1;
        return;
    }
    o->state = STATE_FIRST;
    o->frame = GROUP_SIDE(o) != 0 ? FRAME_GROUP_PIECE_ALT : FRAME_GROUP_PIECE;
}

/*
 * @routine 093C:180 ThrowByNextKind
 * WHAT IT DOES: Moves the object one step along a velocity built from start_arg (bit 0 picks the X speed from a table, the low
 * nibble times 16, negated, is the Y speed), then clears both speeds' whole parts again.
 * WAITS: no.
 */
static void throw_by_next_kind(unsigned slot)
{
    Object *o = &g.objects[slot];

    uint8_t rise = (uint8_t)(o->start_arg << 4);        /* the low nibble times 16 in a byte: the Y speed's whole part is its negative */

    /* the slot was emptied when it was started (the stream or object_clear) and these are its first speed writes: the fractions are 0 */
    o->vx = stage5_shared_throw_speed(o->start_arg & 0x01u);
    o->vy = (int16_t)(uint16_t)(0u - rise * 0x100u);        /* -rise in 8.8; the whole part wraps in a byte, as the original's */
    object_apply_velocity(slot);
    o->vx = 0;
    o->vy = 0;
}

/*
 * @routine 093C:1A5 PickTimersAtRandom
 * WHAT IT DOES: Gives the object its timer pair from a table of four pairs, the pair picked by two random bits.
 * WAITS: no.
 */
void stage5_pick_timers_at_random(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pair = next_random(&g.random) & 0x03u;

    object_set_group_timer(o, stage5_shared_timer(pair));
}

/*
 * @routine 093C:1C1 PickAngleAtRandom
 * WHAT IT DOES: Gives the object its angle pair from a table of four pairs, the pair picked by two random bits.
 * WAITS: no.
 */
void stage5_pick_angle_at_random(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pair = next_random(&g.random) & 0x03u;

    object_set_group_angle_wait(o, stage5_shared_angle(pair));
}

/*
 * @routine 093C:12E StartGroupThenThrow
 * WHAT IT DOES: Loads the record. When bit 7 of start_arg is clear it is the number of followers: starts that many kind $26 objects
 * in the slots after its own, numbered from $81 in start_arg, each given the leader's slot (the group's first) and the group's last
 * slot (the leader's slot plus the count; the leader keeps its own slot as the first). Then clears bit 7 of start_arg, faces opposite
 * to its bit 0, moves one throw step and picks its waits and its angle at random.
 * The original started a group of zero followers as 256 objects past the slots (its count wrapped); here no follower is started.
 * WAITS: no.
 */
void stage5_start_group_then_throw(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    if ((o->start_arg & 0x80u) == 0) {
        unsigned followers = o->start_arg;
        unsigned mark = 0x81u;

        GROUP_FIRST(o) = (uint8_t)slot;
        GROUP_LAST(o) = (uint8_t)(slot + followers);
        for (unsigned follower = slot + 1u; follower <= slot + followers && follower < OBJECT_END; follower++) {
            Object *f = &g.objects[follower];

            object_clear(follower);
            object_start_at_place(KIND_MARKED_FOLLOWER, slot, follower);
            f->start_arg = (uint8_t)mark++;
            GROUP_FIRST(f) = (uint8_t)slot;
            GROUP_LAST(f) = GROUP_LAST(o);
        }
        o->start_arg = 0;
    }
    o->start_arg &= 0x7Fu;
    o->facing_left = (uint8_t)((o->start_arg & 0x01u) ^ 0x01u);
    throw_by_next_kind(slot);
    stage5_pick_timers_at_random(slot);
    stage5_pick_angle_at_random(slot);
}

/*
 * @routine 093C:23E AnimateThenState1
 * WHAT IT DOES: Steps the animation along one of two lists picked by bit 0 of the lists count; when the list has ended, counts it on and
 * enters state 1.
 * WAITS: no.
 */
void stage5_animate_then_state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_shared_group_list(GROUP_LISTS(o) & 0x01u)) != FRAME_LIST_ENDED)
        return;
    GROUP_LISTS(o)++;
    o->state = STATE_FIRST;
}

/*
 * @routine 093C:28D ChooseNextMoveWhenFacingAway
 * WHAT IT DOES: When the player's side matches the object's facing (compared with bit 0 of the lists count) picks a phase, a wait
 * and a side pick at random from the tables and goes to the next substate; otherwise enters state 1.
 * WAITS: no.
 */
void stage5_choose_next_move_when_facing_away(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned phase;

    if (player_side(slot) != (unsigned)((o->facing_left ^ GROUP_LISTS(o)) & 0x01u)) {
        o->state = STATE_FIRST;
        return;
    }
    phase = stage5_shared_phase(next_random(&g.random) & 0x0Fu);
    GROUP_PHASE(o) = (uint8_t)phase;
    GROUP_PHASE_WAIT(o) = stage5_shared_phase_wait((phase << 2) + (next_random(&g.random) & 0x03u));
    GROUP_SIDE(o) = stage5_shared_piece_pick(GROUP_LISTS(o) & 0x01u);
    o->substate++;
}

/*
 * @routine 093C:338 AnimateThenNextStep
 * WHAT IT DOES: Steps the animation along the list that the phase and the side pick pick (a table of word pointers, indexed by twice
 * the phase plus the side as a byte offset); when the list has ended goes to the next substate.
 * WAITS: no.
 */
void stage5_animate_then_next_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned entry = (unsigned)GROUP_PHASE(o) + GROUP_SIDE(o);   /* the original's offset is twice the phase plus the side's 0 or 6: the side is held as 0 or 3 */

    if (object_play_list(slot, stage5_shared_step_list(entry)) == FRAME_LIST_ENDED)
        o->substate++;
}

/*
 * @routine 093C:39A AnimateThenNumberGroupAndLeave
 * WHAT IT DOES: Steps the list that bit 0 of the lists count picks. When it has ended, numbers the group: from the group's first slot to its
 * last, each kind $26 object below state 4 gets its place in the group (from 0) in start_arg and the group's first such slot as
 * its first. Then the object removes itself.
 * WAITS: no.
 */
void stage5_animate_then_number_group_and_leave(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned number = 0;
    unsigned first = 0;

    if (object_play_list(slot, stage5_shared_number_list(GROUP_LISTS(o) & 0x01u)) != FRAME_LIST_ENDED)
        return;
    for (unsigned member = GROUP_FIRST(o); member <= GROUP_LAST(o) && member < OBJECT_END; member++) {
        Object *m = &g.objects[member];

        if (m->kind != KIND_MARKED_FOLLOWER || m->state >= STATE_GROUP_LEAVES)
            continue;
        if (number == 0)
            first = member;
        m->start_arg = (uint8_t)number++;
        GROUP_FIRST(m) = (uint8_t)first;
    }
    object_clear(slot);
}

/* ---- kind $28 and the shot it spawns ---- */

/*
 * @routine 093C:4FD StartSidewaysAndSpawn29B
 * WHAT IT DOES: Loads the record, sets its wait to $40, reverses its X speed when it faces left and moves along X; starts a kind $29
 * object at its place in a free slot from $50 (when there is one) with its pick 1 and this object's parent slot; then takes the X speed
 * (whole part) the table gives by its facing and moves along X again.
 * WAITS: no.
 */
void stage5_start_sideways_and_spawn_shot(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    (void)object_load_record(slot);
    SIDEWAYS_WAIT(o) = 0x40;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    found = object_find_free(SLOT_FIRST_SHOT, SLOT_END_SHOT);
    if (found >= 0) {
        object_start_at_place(KIND_SIDEWAYS_SHOT, slot, (unsigned)found);
        EXPIRE_PICK(&g.objects[found]) = 1;
        PARENT_SLOT(&g.objects[found]) = PARENT_SLOT(o);
    }
    o->vx = stage5_shared_sideways_speed(o->facing_left);      /* its X speed was 0 (a started slot, negated and moved above) or a toss's whole part: the fraction is 0 */
    object_apply_velocity_x(slot);
}

/*
 * @routine 093C:534 CountdownSoundThenNextState
 * WHAT IT DOES: Counts its wait down; at zero plays sound $26, sets the wait to $40 and the hit box to kind 2, and goes to the next state.
 * WAITS: no.
 */
void stage5_countdown_sound_then_next_state(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--SIDEWAYS_WAIT(o) != 0)
        return;
    sound_play(SOUND_COUNTDOWN_ENDS);
    SIDEWAYS_WAIT(o) = 0x40;
    o->hitbox_on = 2;
    o->state++;
}

/*
 * @routine 093C:586 SetHitboxFromFrameRows
 * WHAT IT DOES: Sets the whole hit box (X offset, Y offset, half width, half height) from a four byte row of a table, the row by the
 * frame less the first of the shot's frames. A frame outside the table's rows leaves the box as it is (the original read past the
 * table; the shot's list shows only frames inside it).
 * WAITS: no.
 */
static void set_hitbox_from_frame_rows(Object *o)
{
    unsigned row = (uint8_t)(o->frame - FRAME_FIRST_EXPIRE_BOX);
    Stage5Box box;

    if (row >= STAGE5_EXPIRE_BOX_FRAMES)
        return;
    box = stage5_shared_expire_box(row);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 093C:54C AnimateHitboxThenExpire
 * WHAT IT DOES: Animates along its list, sets its hit box from the frame, and counts its wait down; at zero the object removes itself.
 * WAITS: no.
 */
void stage5_animate_hitbox_then_expire(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_shared_expire_list());
    set_hitbox_from_frame_rows(o);
    if (--SIDEWAYS_WAIT(o) == 0)
        object_clear(slot);
}

/*
 * @routine 093C:48F FollowParentYAndLeave
 * WHAT IT DOES: Copies the Y low byte of the parent object (its parent slot) into this object's, and removes this object when the
 * parent is in state 4.
 * WAITS: no.
 */
void stage5_follow_parent_y_and_leave(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *parent = &g.objects[PARENT_SLOT(o)];

    object_set_px_y_in_screen(o, object_px_y_in_screen(parent));       /* the low byte alone: the screen it lies on stays its own (live) */
    if (parent->state == STATE_GROUP_LEAVES)
        object_clear(slot);
}

/* ---- kind $2A, the counting walker ---- */

/*
 * @routine 093C:6E9 StepFramesFacingPlayerC
 * WHAT IT DOES: Turns the object to face the player (facing_left is the player's side) and steps its animation along the list of the
 * word table the entry names.
 * WAITS: no.
 */
FrameStep stage5_step_frames_facing_player(unsigned slot, unsigned entry)
{
    g.objects[slot].facing_left = (uint8_t)player_side(slot);
    return object_play_list(slot, stage5_shared_facing_list(entry));
}

/*
 * @routine 093C:6AB StartChargeWhenPlayerNear
 * WHAT IT DOES: Animates the object facing the player (list 0). While it is on the first screen and under $78 pixels from the player
 * along X, stops its animation, keeps only bit 7 of its scroll byte, gives it a Y speed of 3, picks the height its chase rises to ($44 plus seven random
 * bits) and enters state 4, substate 2.
 * WAITS: no.
 */
void stage5_start_charge_when_player_near(unsigned slot)
{
    enum { PAGE = 0x100, NEAR = 0x78, SPEED_Y = 3, WAIT_BASE = 0x44, WAIT_MASK = 0x7F, SUBSTATE_CHARGE = 2 };
    Object *o = &g.objects[slot];

    (void)stage5_step_frames_facing_player(slot, LIST_FACING_FIRST);
    if ((object_px_x(o) | object_px_y(o)) >= PAGE || object_distance_x(slot).distance >= NEAR)
        return;
    restart_animation(o);
    o->scroll_band &= 0x80u;
    /* LIVE: the fraction is what the chase (an earlier cycle: its pull of $10, a halving) left in this walker's Y speed */
    object_set_vy_whole(o, (int8_t)SPEED_Y);      /* the whole part only: the fraction is the chase's pull and halving's (live) */
    COUNTER_RISE_HEIGHT(o) = (uint8_t)((next_random(&g.random) & WAIT_MASK) + WAIT_BASE);
    o->state = STATE_CHARGING;
    o->substate = SUBSTATE_CHARGE;
}

/*
 * @routine 093C:731 PickStateByPlayerDistanceB
 * WHAT IT DOES: Clears the substate, then: an object off the first screen across goes to state 3; one off it down goes to state 4;
 * one on it takes a state from a table by the low nibble of the player's distance sum.
 * WAITS: no.
 */
void stage5_pick_state_by_player_distance_b(unsigned slot)
{
    enum { PAGE = 0x100, STATE_FAR_ACROSS = 3, STATE_FAR_DOWN = 4 };
    Object *o = &g.objects[slot];

    o->substate = 0;
    if (object_px_x(o) >= PAGE) {
        o->state = STATE_FAR_ACROSS;
        return;
    }
    if (object_px_y(o) >= PAGE) {
        o->state = STATE_FAR_DOWN;
        return;
    }
    o->state = stage5_shared_distance_state(object_player_distance_sum(slot) & (STAGE5_DISTANCE_STATES - 1u));
}

/*
 * @routine 093C:7AA PickSpeedAndTurnFromTableC
 * WHAT IT DOES: Sets the X and Y speeds from a four byte row of a table (the row picks it), counts a walk, and reverses the X
 * speed when the player is on its left.
 * WAITS: no.
 */
void stage5_pick_speed_and_turn_c(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row = COUNTER_ROW(o) & (STAGE5_DISTANCE_STATES - 1u);

    o->vx = stage5_shared_speed_x(row);
    o->vy = stage5_shared_speed_y(row);
    if (player_side(slot) != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 093D:13E TurnOnRandomBeatWalkB
 * @routine 093D:17B TurnOnRandomBeatWalkFollowB
 * WHAT IT DOES: A walk that turns on a random beat. At substate 0 it takes the X speed the table gives by the player's side (toward
 * him), picks its wait at random from eight waits, stops the animation, counts a walk and goes on. After that it animates facing
 * the player (list 1), counts the wait down and moves along X; at zero it enters state 5, substate 0.
 * WAITS: no.
 */
void stage5_turn_on_random_beat_walk_b(unsigned slot)
{
    enum { STATE_AFTER_WALK = 5 };
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        unsigned side = player_side(slot);

        o->vx = stage5_shared_beat_speed(side);
        COUNTER_WAIT(o) = stage5_shared_beat_wait(next_random(&g.random) & 0x07u);
        restart_animation(o);
        o->substate++;
        return;
    }
    (void)stage5_step_frames_facing_player(slot, LIST_FACING_WAIT);
    if (--COUNTER_WAIT(o) != 0) {
        object_apply_velocity_x(slot);
        return;
    }
    o->state = STATE_AFTER_WALK;
    o->substate = 0;
}

/*
 * @routine 093D:191 WaitThenState2B
 * WHAT IT DOES: A two step wait: the first pass sets the wait to $1C and goes to the next substate; later passes animate facing the
 * player (list 1) and count the wait down; at zero the object enters state 2.
 * WAITS: no.
 */
void stage5_wait_then_state_2b(unsigned slot)
{
    enum { WAIT = 0x1C };
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        COUNTER_WAIT(o) = WAIT;
        o->substate++;
        return;
    }
    (void)stage5_step_frames_facing_player(slot, LIST_FACING_WAIT);
    if (--COUNTER_WAIT(o) == 0)
        o->state = STATE_CHOOSE;
}

/*
 * @routine 093D:02B AnimateMoveThenSetUpAtRandom
 * WHAT IT DOES: Animates facing the player (list 2), moves, and counts its wait down; at zero plays sound $93, picks a speed and turn
 * (PickSpeedAndTurnFromTableC), sets the height its chase rises to $18 plus seven random bits, stops the animation and goes to the next substate.
 * WAITS: no.
 */
void stage5_animate_move_then_set_up_at_random(unsigned slot)
{
    enum { WAIT_BASE = 0x18, WAIT_MASK = 0x7F };
    Object *o = &g.objects[slot];

    (void)stage5_step_frames_facing_player(slot, LIST_FACING_SET_UP);
    object_apply_velocity(slot);
    if (--COUNTER_WAIT(o) != 0)
        return;
    sound_play(SOUND_SET_UP);
    stage5_pick_speed_and_turn_c(slot);
    COUNTER_RISE_HEIGHT(o) = (uint8_t)((next_random(&g.random) & WAIT_MASK) + WAIT_BASE);
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 093D:0F5 SoundEveryFourthFrame
 * WHAT IT DOES: Plays sound $22 on the frames when the low two bits of the frame count are zero.
 * WAITS: no.
 */
void stage5_sound_every_fourth_frame(unsigned slot)
{
    if ((FRAME_COUNT(&g.objects[slot]) & 0x03u) == 0)
        sound_play(SOUND_STEP);
}

/* ---- kind $2C, the walker that slashes and hops ---- */

/*
 * @routine 093D:282 FaceThePlayerInSomeStates
 * WHAT IT DOES: Turns the object to face the player when a table says its state is one that does (states 0 to 7).
 * WAITS: no.
 */
void stage5_face_the_player_in_some_states(unsigned slot)
{
    enum { STATES = 8 };
    Object *o = &g.objects[slot];

    if (o->state < STATES && stage5_shared_faces_player(o->state) != 0)
        o->facing_left = (uint8_t)player_side(slot);
}

/*
 * @routine 093D:2B7 EnterState7OnFlagOrYSignChange
 * WHAT IT DOES: Sends the object to state 7 when bit 7 of its hit status is set, or when its Y pixel is $100 or more and the sign of
 * the pixel's low byte is the opposite of its high byte's.
 * WAITS: no.
 */
void stage5_enter_state7_on_flag_or_y_sign_change(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool flagged = (o->hit_status & 0x80u) != 0;
    uint8_t screen = object_y_screen(o);
    uint8_t in_screen = object_px_y_in_screen(o);
    /* EnterState7OnFlagOrYSignChange (enemies_stage05_temp.c:230-244): the Y screen byte is not 0 and its sign (bit 7) differs from the sign of the pixel byte */
    bool sign_changed = screen != 0 && (screen >= NEGATIVE_BYTE) != (in_screen >= NEGATIVE_BYTE);

    if (flagged || sign_changed)
        o->state = STATE_WALKER_BURSTS;
}

/*
 * @routine 093D:2D7 SetHitboxFromFrameRowsIndirect
 * WHAT IT DOES: Sets the whole hit box (X offset, Y offset, half width, half height) from a four byte row of a table, the row named by
 * a second table of 25 entries indexed by the frame less $27 (the walker's frames $27 to $3F). A frame outside those 25 leaves the box
 * as it is: the original read a byte past the second table (the first frame the object runs, before its record is loaded, is such a
 * frame, and the record load then overwrites the box).
 * WAITS: no.
 */
void stage5_set_hitbox_from_frame_rows_indirect(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index = (uint8_t)(o->frame - FRAME_FIRST_INDIRECT_BOX);
    unsigned row;
    Stage5Box box;

    if (index >= STAGE5_INDIRECT_BOX_FRAMES)
        return;
    row = stage5_shared_box_row(index);
    box = stage5_shared_box(row);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 093D:2FD StartAndMakeNeighbour
 * WHAT IT DOES: Loads the record, empties the slot after its own and starts a kind $2D object there at its place, and sets its slash-ended
 * flag to 1 and its wait to $50.
 * WAITS: no.
 */
void stage5_start_and_make_neighbour(unsigned slot)
{
    enum { WAIT = 0x50 };
    Object *o = &g.objects[slot];
    unsigned neighbour = slot + 1u;

    (void)object_load_record(slot);
    object_clear(neighbour);
    object_start_at_place(KIND_NEIGHBOUR, slot, neighbour);
    WALKER_SLASH_ENDED(o) = 1;
    WALKER_WAIT(o) = WAIT;
}

/*
 * @routine 093D:33A WalkWhileFrameChangesB
 * WHAT IT DOES: Animates along the list the entry names and, on the frames where the picture changed, gives the object the X speed
 * (whole part) the table gives by its side and moves it along X.
 * WAITS: no.
 */
void stage5_walk_while_frame_changes(unsigned slot, unsigned entry)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_shared_walk_list(entry)) != FRAME_CHANGED)
        return;
    /* LIVE: the fraction is the last leap's or hop's X speed's (the shared leap table has fractions) */
    object_set_vx_whole(o, stage5_shared_walk_speed(WALKER_SIDE(o) & 0x01u));      /* the whole part only: the fraction is the last leap's or hop's (live) */
    object_apply_velocity_x(slot);
}

/*
 * @routine 093D:51F SpawnShotFromFrame
 * WHAT IT DOES: From frame $2B on, starts a kind $35 object at its place in a free slot from $30 (when there is one), facing as this
 * one does, with this frame as the shot's frame.
 * WAITS: no.
 */
void stage5_spawn_shot_from_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->frame < FRAME_FIRST_SHOT)
        return;
    found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (found < 0)
        return;
    object_start_at_place(KIND_SLASH_SHOT, slot, (unsigned)found);
    g.objects[found].facing_left = o->facing_left;
    SLASH_SHOT_FRAME(&g.objects[found]) = o->frame;
}

/*
 * @routine 093D:43A LaunchHopByF3510
 * WHAT IT DOES: Launches the object in a hop: X speed (whole pixels) from a table by its side, Y speed -3, frame $36, hop wait 8, and the next
 * substate.
 * WAITS: no.
 */
void stage5_launch_hop_by_side(unsigned slot)
{
    enum { SPEED_UP = -3 * 0x100, WAIT = 8 };
    Object *o = &g.objects[slot];

    o->vx = stage5_shared_hop_speed(WALKER_SIDE(o) & 0x01u);
    o->vy = SPEED_UP;
    o->frame = FRAME_WALKER_HOP;
    WALKER_HOP_WAIT(o) = WAIT;
    o->substate++;
}

/*
 * @routine 093D:4AB NextPhaseAtRandom
 * WHAT IT DOES: Steps to the next phase: counts the phases up, sets the wait from a table of four by it, sets the side to the player's side,
 * and picks the substate, 1 or 2, at random.
 * WAITS: no.
 */
void stage5_next_phase_at_random(unsigned slot)
{
    Object *o = &g.objects[slot];

    WALKER_PHASES(o)++;
    WALKER_WAIT(o) = stage5_shared_phase_timer(WALKER_PHASES(o) & 0x03u);
    WALKER_SIDE(o) = (uint8_t)player_side(slot);
    o->substate = (uint8_t)((next_random(&g.random) & 0x01u) + 1u);
}

/*
 * @routine 093D:53D LeapAwayFromPlayerTable
 * WHAT IT DOES: Goes to the next substate and launches the object: its X speed from a table by the player's distance in 32 pixel
 * steps (a far-away player counts as the last step), Y speed -4.5; when its side is not zero the X speed is then reversed.
 * WAITS: no.
 */
void stage5_leap_away_from_player_table(unsigned slot)
{
    enum { SPEED_UP = -0x480, STEP_SHIFT = 5 };
    Object *o = &g.objects[slot];
    uint16_t speed = stage5_shared_leap_speed(object_distance_x(slot).distance >> STEP_SHIFT);

    o->substate++;
    o->vx = (int16_t)speed;
    o->vy = SPEED_UP;
    if (WALKER_SIDE(o) != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 093D:579 AnimateThenNextStepB
 * WHAT IT DOES: Steps the animation along its list; when the list has ended, restarts it and goes to the next substate.
 * WAITS: no.
 */
void stage5_animate_then_next_step_b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_shared_next_step_list_b()) != FRAME_LIST_ENDED)
        return;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 093D:5C3 CountdownStopThenState3
 * WHAT IT DOES: Counts the hop wait down; at zero stops the animation and enters state 3.
 * WAITS: no.
 */
void stage5_countdown_stop_then_state3(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--WALKER_HOP_WAIT(o) != 0)
        return;
    restart_animation(o);
    o->state = STATE_AFTER_STOP;
}

/*
 * @routine 093D:619 BurstIntoEightPieces
 * WHAT IT DOES: Empties the slot after its own, then starts up to eight kind $34 objects at its place, each in a free slot from $30,
 * facing as this one, with its frame pick, life, X speed and Y speed from a table of six byte rows by the piece's number; stops at the
 * first piece that finds no slot. Then it becomes kind $9C in state 0.
 * WAITS: no.
 */
void stage5_burst_into_eight_pieces(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_clear(slot + 1u);
    for (unsigned piece = 0; piece < STAGE5_BURST_PIECES; piece++) {
        int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        Object *p;

        if (found < 0)
            break;
        p = &g.objects[found];
        object_start_at_place(KIND_PIECE, slot, (unsigned)found);
        p->facing_left = o->facing_left;
        BURST_PIECE_FACE(p) = stage5_shared_burst_piece(piece).face;
        BURST_PIECE_LIFE(p) = stage5_shared_burst_piece(piece).life;
        p->vx = stage5_shared_burst_vx(piece);
        p->vy = stage5_shared_burst_vy(piece);
    }
    o->kind = KIND_BURST_OVER;
    o->state = 0;
}
