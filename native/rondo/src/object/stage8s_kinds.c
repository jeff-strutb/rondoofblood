/*
 * stage8s_kinds.c: stage 8's secret route's smaller kinds (the record's sectors 0E0B and 0E0C), written from the overlay's bytes on
 * the disc. Slot $10 holds the boss (kind $23).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8s_tables.h"
#include "math/math.h"
#include "object/stage8s.h"

#define BOSS 0x10u
#define KIND_BOSS 0x23

typedef OBJECT_OWN_VIEW {
    uint8_t a;                          /* its angle, or its frame count */
    uint8_t count;
    uint8_t turn_wait;
} Stage8sFlyer;
OBJECT_OWN_FITS(Stage8sFlyer);

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step_list(unsigned slot, Stage8sList list)
{
    return object_play_list(slot, stage8s_list(list));
}

static uint8_t angle_to_player(unsigned slot)
{
    const Object *o = &g.objects[slot], *player = &g.objects[0];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
}

/* @routine 0E0C:347 FallShedding0E0C (0E0B:B47 is the same address): dying, it falls every fourth frame for its count's frames, a kind $9C rising from it every
   eighth; then it goes. */
static void dying(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sFlyer *f = OBJECT_OWN(Stage8sFlyer, o);
    int to;

    if (--f->count == 0) {
        object_clear(slot);
        return;
    }
    if ((g.wave_counter & 0x03u) != 0)
        return;
    (void)step_list(slot, S8_LIST_FLY);
    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
    if ((g.wave_counter & 0x07u) != 0)
        return;
    to = object_find_free(0x30u, 0x40u);
    if (to < 0)
        return;
    object_start_at_place(0x9C, slot, (unsigned)to);
    g.objects[to].vy = (int16_t)0xF000;   /* object_find_free emptied the slot: vy 0 before */
    object_apply_velocity_y((unsigned)to);
}

/* Dying set up: no longer hit-tested, its list restarted, behind (attribute bit 4), its count. */
static void start_dying(Object *o, uint8_t count)
{
    o->hitbox_on = 0;
    restart_list(o);
    o->sprite_attr |= 0x10u;
    OBJECT_OWN(Stage8sFlyer, o)->count = count;
}

/* ---- kind $25: the flyer ---- */

/* @routine 0E0C:201: it turns to face the player (frame $2C, a wait of 5 before it turns) or plays its swoop list. */
static void face_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sFlyer *f = OBJECT_OWN(Stage8sFlyer, o);

    if (f->turn_wait != 0) {
        if (--f->turn_wait == 0)
            o->facing_left ^= 1u;
        return;
    }
    if (object_left_of_player(slot) == o->facing_left) {
        (void)step_list(slot, S8_LIST_SWOOP);
        return;
    }
    f->turn_wait = 5;
    o->frame = 0x2C;
}

/* @routine 0E0C:294: within its box about the boss's place (24 up). */
static bool near_boss(const Object *o)
{
    const Object *boss = &g.objects[BOSS];
    uint16_t dx = (uint16_t)(object_px_x(o) - object_px_x(boss) + 4u);
    uint16_t dy = (uint16_t)(object_px_y(o) - object_px_y(boss) + 0x1Cu);

    return dx < 8u && dy < 8u;
}

/*
 * @routine 0E0C:0CC CheckThenJump0E0C0CC
 * @routine 0E0C:128 LoadThenRiseFast
 * @routine 0E0C:187 StepListB9B7ThenAimAtPlayer
 * @routine 0E0C:1C2 TurnTowardPlayerAndMove
 * @routine 0E0C:32D ListMoveCount0E0C_32D
 * @routine 0E0C:2E0 ListThenHover0E0C
 * @routine 0E0C:143 ListFallCountThen0E0C
 * @routine 0E0C:235 HomeAboveSlot16_0E0C
 * WHAT IT DOES: Kind $25. Once the boss is dead (and it is in states 1 to 6) it starts dying. Its record and a rise; it falls back
 * through its list; then (with a start argument, sound $CF and a spin) it aims, flies at the player turning towards him, then back to
 * the boss, where it goes.
 */
void stage8s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sFlyer *f = OBJECT_OWN(Stage8sFlyer, o);
    const Object *boss = &g.objects[BOSS];

    if (o->state != 0 && o->state < 7 && (boss->hit_status & 0x80u)) {      /* @routine 0E0C:0F1 */
        o->vy = 0;
        start_dying(o, 0x60);
        o->frame = 0x1E;
        o->state = 7;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vy = (int16_t)0xD800;        /* state 0 of an emptied slot: vy 0 before */
        object_apply_velocity_y(slot);
        f->count = 0x30;
        o->vy = (int16_t)0xFA00;
        break;
    case 1:
        (void)step_list(slot, S8_LIST_FLY);
        object_apply_velocity_y(slot);
        object_apply_gravity(slot);
        if (--f->count != 0)
            break;
        restart_list(o);
        o->state++;
        if (o->start_arg != 0) {
            sound_play(0xCF);
            o->state = 5;
        }
        break;
    case 2:
        if (step_list(slot, S8_LIST_AIM) != FRAME_LIST_ENDED)
            break;
        f->a = angle_to_player(slot);
        object_set_velocity_from_angle(o, f->a, 0x0180);
        restart_list(o);
        f->count = 0xC0;
        o->state++;
        break;
    case 3:
        face_player(slot);
        object_set_velocity_from_angle(o, f->a, 0x01C0);
        object_apply_velocity(slot);
        f->a = (uint8_t)(turn_angle_toward(f->a, angle_to_player(slot), 2) & 0xFEu);
        if (--f->count != 0)
            break;
        f->count = 0xF0;
        o->state++;
        break;
    case 4: {
        uint8_t target;

        (void)step_list(slot, S8_LIST_SWOOP);
        o->facing_left = o->vx < 0 ? 0u : 1u;
        object_set_velocity_from_angle(o, f->a, 0x01C0);
        object_apply_velocity(slot);
        target = angle_between(object_px_x(o), object_px_y(o), object_px_x(boss), (uint16_t)(object_px_y(boss) - 0x18u));
        f->a = (uint8_t)(turn_angle_toward(f->a, target, 4) & 0xFCu);
        if (--f->count == 0 || near_boss(o))
            object_clear(slot);
        break;
    }
    case 5:
        if (step_list(slot, S8_LIST_SPIN) != FRAME_LIST_ENDED)
            break;
        f->count = 0x17;
        o->vy = 0;
        o->state++;
        break;
    case 6:
        (void)step_list(slot, S8_LIST_FLY);
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        if (--f->count == 0)
            object_clear(slot);
        break;
    case 7:
        dying(slot);
        break;
    default:                            /* the table at $B8E1 holds 8 words, to the check at $B8F1 (CheckThenJump0E0C0CC: check_jump_b.c:305) */
        stage8s_stop("kind $25 (CheckThenJump0E0C0CC)", "state", o->state, 8);
    }
}

/* @routine 0E0C:412 CopyPlaceAndHitBoxOfSlot10: kind $24. Its record; then at the boss's place with its facing and, while the boss is
   hittable, a hitbox by the boss's frame (8 wider); else none. */
void stage8s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *boss = &g.objects[BOSS];
    Stage8sHitbox box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(BOSS, slot);
    o->facing_left = boss->facing_left;
    if (boss->hitbox_on == 0) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    box = stage8s_boss_box((uint8_t)(boss->frame - 1u));
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = (uint8_t)(box.half_w + 8u);
    o->hitbox_half_h = box.half_h;
}

/* @routine 0E0C:5C0 JumpByStateTable0E0C5C0: kind $2B. Its record behind, its frame and first step by its start argument (turned for
   facing left), then its speeds; it falls every other frame, bouncing three times at Y $B9, throwing sparks (kind $9B, sound $13) at
   random; then it waits for the boss to go.
   @routine 0E0C:6D8 SpawnThenClearUnless23_0E0C
   @routine 0E0C:5D8 LoadShardByArg0E0C
   @routine 0E0C:689 BounceOnFloor0E0C */
void stage8s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sFlyer *f = OBJECT_OWN(Stage8sFlyer, o);
    int to;

    if (o->state >= 3)                  /* the table at $BDD2 holds 3 words, to the routine at $BDD8 (JumpByStateTable0E0C5C0: jump_tables_b.c:302) */
        stage8s_stop("kind $2B (JumpByStateTable0E0C5C0)", "state", o->state, 3);
    if (o->state == 0) {
        Stage8sSpeed s;

        (void)object_load_record(slot);
        o->sprite_attr |= 0x10u;
        o->frame = (uint8_t)(o->start_arg + 0x4Eu);
        o->vx = stage8s_shard_step_x(o->start_arg);     /* state 0 of an emptied slot: both speeds 0 before */
        o->vy = stage8s_shard_step_y(o->start_arg);
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        object_apply_velocity(slot);
        s = stage8s_shard_speed(o->start_arg);
        o->vx = s.vx;
        o->vy = s.vy;
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if ((next_random(&g.random) & 0x0Fu) == 0 && (to = object_find_free(0x30u, 0x40u)) >= 0) {   /* @routine 0E0C:6C1 */
        sound_play(0x13);
        object_start_at_place(0x9B, slot, (unsigned)to);
    }
    if (o->state == 1) {
        if ((g.wave_counter & 0x01u) != 0)
            return;
        object_apply_gravity(slot);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) < 0xB9)
            return;
        object_set_px_y_in_screen(o, 0xB9);
        if (f->a >= 3) {
            o->state++;
            return;
        }
        o->vy = stage8s_shard_bounce(f->a);
        f->a++;
        return;
    }
    if (g.objects[BOSS].kind != KIND_BOSS)
        object_clear(slot);
}

/* @routine 0E0C:045 LoadThenSwingAndDrop: kind $27. Its record at Y $F0 with a step of its facing and a swing's X speed; it swings by
   the cosine of its angle ($0C), and each turn starts again at Y $F0 moved along; after five it goes.
   @routine 0E0C:0BC StoreYHigh0E0C */
void stage8s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sFlyer *f = OBJECT_OWN(Stage8sFlyer, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_px_y_in_screen(o, 0xF0);
        o->vx = stage8s_swing_step(o->facing_left);     /* state 0 of an emptied slot: vx 0 before, and 0 again after this write's whole speed */
        object_apply_velocity_x(slot);
        o->vx = stage8s_swing_vx(o->facing_left);
        f->a = 0x80;
        return;
    }
    o->vy = scale_by_cosine(f->a, 0x0C00);
    object_apply_velocity_y(slot);
    if ((unsigned)f->a + 8u <= 0xFFu) {
        f->a = (uint8_t)(f->a + 8u);
        return;
    }
    f->a = 0x80;
    object_set_px_y_in_screen(o, 0xF0);
    object_apply_velocity_x(slot);
    if (++f->count >= 5) {
        object_clear(slot);
        return;
    }
    object_set_px_y(o, stage8s_swing_y(f->count));
}

/* @routine 0E0C:381 LoadRandomFall0E0C: kind $28. Its record above the screen with a random X speed, frame and size; it falls ($20 a
   frame) to a floor, where it becomes kind $9B.
   @routine 0E0C:3E8 FallUntilFloor0E0C */
void stage8s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        unsigned pick;

        (void)object_load_record(slot);
        object_set_x_screen(o, 0);
        object_set_px_y(o, 0xFFF0);
        o->vx = stage8s_rain_vx(next_random(&g.random) & 0x0Fu);
        pick = next_random(&g.random) & 0x03u;
        o->frame = stage8s_rain_frame(pick);
        o->hitbox_half_w = stage8s_rain_size(pick);
        o->hitbox_half_h = stage8s_rain_size(pick);
        return;
    }
    o->vy = (int16_t)(o->vy + 0x0020);
    object_apply_velocity(slot);
    if ((object_probe_terrain(0x09, slot, 6, PROBE_LOOK_PLAIN) & 0x01u) == 0)
        return;
    o->kind = 0x9B;
    o->state = 0;
}

/* @routine 0E0C:478 LoadOrListThenClear0E0C: kind $29. Its record; its list, cleared at its end. */
void stage8s_kind_29(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (step_list(slot, S8_LIST_FADE) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/* @routine 0E0C:4A8 CheckedJump0E0C4A8: kind $2A. Counts its frames; its record and a rise; it falls back; it bursts (sound $25) into
   seven bats (kind $26 in slots $18 to $1E, numbered by start argument) and dies.
   @routine 0E0C:4E0 ListMoveCount0E0C_4E0
   @routine 0E0C:4C5 LoadAndPop0E0C
   @routine 0E0C:4FA ListThenScatter0E0C */
void stage8s_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sFlyer *f = OBJECT_OWN(Stage8sFlyer, o);

    f->a++;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vy = (int16_t)0xD800;        /* state 0 of an emptied slot: vy 0 before */
        object_apply_velocity_y(slot);
        f->count = 0x28;
        o->vy = (int16_t)0xFA00;
        break;
    case 1:
        (void)step_list(slot, S8_LIST_FLY);
        object_apply_velocity_y(slot);
        object_apply_gravity(slot);
        if (--f->count == 0)
            o->state++;
        break;
    case 2:
        if (step_list(slot, S8_LIST_BURST) != FRAME_LIST_ENDED)
            break;
        for (unsigned t = 0x18u, n = 0; t < 0x1Fu; t++, n++) {             /* @routine 0E0C:56E */
            object_clear(t);
            object_start_at_place(0x26, slot, t);
            g.objects[t].start_arg = (uint8_t)n;
        }
        sound_play(0x25);
        start_dying(o, 0x60);
        o->vy = 0;
        o->state++;
        break;
    case 3:
        dying(slot);
        break;
    default:                            /* the table at $BCBD holds 4 words, to the routine at $BCC5 (CheckedJump0E0C4A8: checked_jump_b.c:105) */
        stage8s_stop("kind $2A (CheckedJump0E0C4A8)", "state", o->state, 4);
    }
}

/* @routine 0E0C:587 LoadHeadingByArg0E0C: kind $26. Its record and a speed of 3.5 along the angle its start argument names; then its
   list and it moves.
   @routine 0E0C:5A8 ListAndMove0E0C_5A8 */
void stage8s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_velocity_from_angle(o, stage8s_bat_angle(o->start_arg), 0x0380);
        return;
    }
    (void)step_list(slot, S8_LIST_BAT);
    object_apply_velocity(slot);
}
