/*
 * stage8s_boss.c: stage 8's secret route's boss, kind $23 in slot $10 (the record's CheckedJump0E0B040, sector 0E0B). It waits for the scroll's third screen, rises with its hitbox partner (kind $24 in slot
 * $11), roars and lands; then it walks to and from the player between attacks: a lunge, a leap, a throw of swingers (kind $27), a
 * summoning (kind $25 in slot $50) and a quake that rains stones (kind $28). Dead it calls a burster (kind $2A in slot $50), sends
 * fifteen shards (kind $2B in slots $20 to $2E), dissolves and becomes the stage's pickup (kind $21).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8s_tables.h"
#include "math/math.h"
#include "object/stage8s.h"
#include "system/channels.h"
#include "video/video.h"

#define PARTNER_SLOT 0x11u
#define KIND_PARTNER 0x24
#define SUMMON_SLOT 0x50u
#define KIND_SUMMONED 0x25
#define KIND_SWINGER 0x27
#define KIND_STONE 0x28
#define KIND_BURSTER 0x2A
#define KIND_SHARD 0x2B
#define KIND_PICKUP 0x21
#define THROW_FIRST_SLOT 0x30u          /* FindFreeSlotFrom30's range */
#define THROW_END_SLOT 0x40u
#define SHARD_FIRST_SLOT 0x20u
#define SHARD_END_SLOT 0x2Fu
#define RASTER_EFFECT 0x0B
#define RASTER_ARG 0xBF
#define LIST_CHANNEL 5
#define LIST_KIND LIST_KIND_ONCE
#define HIT_ON 2
#define DEAD_FLAG 0x80u                 /* hit_status bit 7 */
#define DAMAGING_HIT 5
#define LAND_HEIGHT 4

enum {
    STATE_START, STATE_WAIT, STATE_RISE, STATE_LAND, STATE_WALK_ON, STATE_WALK_BACK, STATE_ATTACK, STATE_DEAD,
};

/* The pickup it becomes reads its places 0 and 1 (count, direction) as it leaves them. */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* the wait or count of the step it is in */
    uint8_t direction;                  /* its walk's direction (0 right, 1 left) */
    uint8_t frames;                     /* counts every frame */
    uint8_t attacks;                    /* attacks picked: picks the next */
    uint8_t walks;                      /* walk steps before its next attack */
    uint8_t drops;                      /* stones dropped: picks the next's X */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage8sBoss;
OBJECT_OWN_FITS(Stage8sBoss);

static Stage8sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage8sBoss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step_list(unsigned slot, Stage8sList list)
{
    return object_play_list(slot, stage8s_list(list));
}

static void to_state(Object *o, uint8_t state)
{
    o->state = state;
    o->substate = 0;
}

static void raster_on(void)
{
    g.raster_effect = RASTER_EFFECT;
    g.raster_arg = RASTER_ARG;
}

static void raster_off(void)
{
    g.raster_arg = 0;
    g.raster_effect = 0;
}

static uint8_t side_facing(unsigned slot)
{
    return object_left_of_player(slot);
}

/* ---- every frame ---- */

/* @routine 0E0B:071: every 8 frames, in the states that turn (4 and 5), it faces the player. */
static void face_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((own(slot)->frames & 0x07u) != 0 || stage8s_boss_faces_in(o->state) == 0)
        return;
    o->facing_left = side_facing(slot);
}

/* @routine 0E0B:099: out of its attacks, a damaging hit halves its walk steps left. */
static void hurry_when_hit(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (o->state != STATE_ATTACK && o->hit_taken >= DAMAGING_HIT)
        own(slot)->walks >>= 1;
}

/* @routine 0E0B:0AB: dead, it goes to state 7 once. */
static void check_dead(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & DEAD_FLAG) != 0 && o->state < STATE_DEAD)
        to_state(o, STATE_DEAD);
}

/* @routine 0E0B:0C2: while hittable, its hitbox by its frame. */
static void hitbox(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sHitbox box;

    if (o->hitbox_on == 0)
        return;
    box = stage8s_boss_own_box((uint8_t)(o->frame - 1u));
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/* ---- states 0 to 3: it comes on ---- */

/* @routine 0E0B:10B: its record; $80 walk steps; its partner (kind $24) in slot $11 at its place. */
static void start(unsigned slot)
{
    (void)object_load_record(slot);
    own(slot)->walks = 0x80;
    object_clear(PARTNER_SLOT);
    object_start_at_place(KIND_PARTNER, slot, PARTNER_SLOT);
}

/* @routine 0E0B:11E: the raster band and the scroll's limit $0280; at the scroll's third screen $80 frames, then the music again
   and a slow rise.
   @routine 0E0B:120 OpenArena0E0B */
static void wait_for_screen(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sBoss *b = own(slot);

    raster_on();
    g.scroll_x_max = 0x0280;
    if (o->substate == 0) {
        if (g.x_hi_screen[0] == 2) {
            b->count = 0x80;
            o->substate++;
        }
        return;
    }
    if (--b->count != 0)
        return;
    g.stage_flags &= (uint8_t)~0x18u;
    music_track_again();
    b->count = 0x48;
    o->vy = (int16_t)0xFFC0;
    o->frame = 1;
    o->state++;
    o->substate = 0;
}

/* @routine 0E0B:16C JumpByPhaseTable0E0B16C: its three sub-steps, in order:
   @routine 0E0B:184 FallThenStopForRaster (substate 0): it rises $48 frames, then the raster effect off and its Y speed 0;
   @routine 0E0B:19A StepListB1BAThenSound (substate 1): its rise's list, then sound $46, sprite set 4 and frame 1;
   @routine 0E0B:237 StepListB25CThenStartList (substate 2): its roar's list, then the boss gauge (list $82 on channel 5), hittable. */
static void rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0:
        object_apply_velocity_y(slot);
        if (--own(slot)->count != 0)
            break;
        raster_off();
        o->vy = 0;
        o->substate++;
        break;
    case 1:
        if (step_list(slot, S8_LIST_BOSS_RISE) != FRAME_LIST_ENDED)
            break;
        sound_play(0x46);
        o->sprite_set = 4;
        o->frame = 1;
        o->substate++;
        break;
    case 2:
        if (step_list(slot, S8_LIST_BOSS_ROAR) != FRAME_LIST_ENDED)
            break;
        list_channel_start(LIST_CHANNEL, LIST_KIND, 0x82);
        g.stage_flags |= 0x04u;
        o->hitbox_on = HIT_ON;
        o->state++;
        break;
    default:                            /* the table JumpByPhaseTable0E0B16C (enemies_l6_tables.c:572) holds 3 words: $B17E to the routine at $B184 */
        stage8s_stop("kind $23 (JumpByPhaseTable0E0B16C)", "substate", o->substate, 3);
    }
}

/* @routine 0E0B:27B: it falls until it lands. */
static void land(unsigned slot)
{
    if (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR)
        g.objects[slot].state++;
}

/* ---- states 4 and 5: the walk ---- */

/* @routine 0E0B:302: a step along X; with no floor ahead it stops and falls (state 3): false; at a wall it turns back: true. */
static bool step_x(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned side;

    object_apply_velocity_x(slot);
    if ((object_probe_terrain(0x01, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR) == 0) {
        o->vx = 0;
        o->vy = 0;
        o->state = STATE_LAND;
        return false;
    }
    (void)object_probe_terrain(0x22, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN);
    side = o->vx < 0 ? 0u : 2u;
    if (((g.tile_hit[side] | g.tile_hit[side + 1u]) & PROBE_WALL) == 0)
        return false;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    return true;
}

/* @routine 0E0B:29F: its walk's list; each new frame a step at the speed of its direction; at a wall the other walk. */
static void walk(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned walk_n = (uint8_t)(o->state - STATE_WALK_ON);

    if (step_list(slot, walk_n == 0 ? S8_LIST_BOSS_WALK_ON : S8_LIST_BOSS_WALK_BACK) != FRAME_CHANGED)
        return;
    o->vx = stage8s_boss_walk_vx(own(slot)->direction);
    if (step_x(slot))
        o->state = stage8s_boss_walk_turn((uint8_t)(o->state - STATE_WALK_ON));
}

/* @routine 0E0B:34D: a walk step counted; at none left an attack, and the next attack's walk steps by its attacks made. */
static void count_to_attack(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sBoss *b = own(slot);

    if (b->walks != 0) {
        b->walks--;
        return;
    }
    to_state(o, STATE_ATTACK);
    b->walks = stage8s_boss_walk_wait(b->attacks & 0x03u);
}

/* @routine 0E0B:286: it walks the way it faces; $58 or more from the player it counts toward an attack, nearer it walks back. */
static void walk_on(unsigned slot)
{
    Object *o = &g.objects[slot];

    walk(slot);
    own(slot)->direction = o->facing_left;
    if (object_distance_x(slot).distance >= 0x58)
        count_to_attack(slot);
    else
        o->state = STATE_WALK_BACK;
}

/* @routine 0E0B:36F: it walks away from the way it faces; under $78 from the player it counts toward an attack, further it walks on. */
static void walk_back(unsigned slot)
{
    Object *o = &g.objects[slot];

    walk(slot);
    own(slot)->direction = o->facing_left ^ 1u;
    if (object_distance_x(slot).distance >= 0x78)
        o->state = STATE_WALK_ON;
    else
        count_to_attack(slot);
}

/* ---- state 6: the attacks ---- */

/* @routine 0E0B:3AF: $30 or more from the player in Y a leap or a throw at random; nearer the attack its health and attacks made
   pick (none: it walks on); it faces the player. */
static void pick_attack(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sBoss *b = own(slot);
    uint8_t pick;

    if (object_distance_y(slot).distance >= 0x30) {
        pick = (uint8_t)((next_random(&g.random) & 0x01u) + 4u);
    } else {
        unsigned index = (uint8_t)(((o->health >> 1) & 0xF0u) + (b->attacks & 0x0Fu));

        b->attacks++;
        pick = stage8s_boss_attack_pick(index);
        if (pick == 0) {
            to_state(o, STATE_WALK_ON);
            return;
        }
    }
    o->substate = stage8s_boss_attack_step(pick);
    o->facing_left = side_facing(slot);
    restart_list(o);
}

/* @routine 0E0B:42E: the lunge's list; at frame $17 sounds $CD and $1F and a step at the lunge's speed; at its end it walks back. */
static void lunge(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = step_list(slot, S8_LIST_BOSS_LUNGE);

    if (step == FRAME_LIST_ENDED) {
        to_state(o, STATE_WALK_BACK);
        return;
    }
    if (step == FRAME_HELD || o->frame != 0x17)
        return;
    sound_play(0xCD);
    sound_play(0x1F);
    /* vx here is 0 or the walk's whole +-$0500 (an attack begins after a walk step or a landing), so its fraction is 0. */
    o->vx = stage8s_boss_lunge_vx(o->facing_left);
    (void)step_x(slot);
}

/* @routine 0E0B:472: the crouch's list; at its end the raster band and a leap's speeds by the player's X distance (turned for facing
   left). */
static void crouch(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sSpeed leap;

    if (step_list(slot, S8_LIST_BOSS_CROUCH) != FRAME_LIST_ENDED)
        return;
    raster_on();
    leap = stage8s_boss_leap(object_distance_x(slot).distance >> 5);
    o->vx = leap.vx;
    o->vy = leap.vy;
    restart_list(o);
    o->substate++;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
}

/* @routine 0E0B:4E9: the air's list; landed, sounds $CE and $4A. */
static void airborne(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)step_list(slot, S8_LIST_BOSS_AIR);
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    sound_play(0xCE);
    sound_play(0x4A);
    restart_list(o);
    o->substate++;
}

/* @routine 0E0B:51C: the landing's list; at its end no raster band, and it walks back. */
static void landing(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step_list(slot, S8_LIST_BOSS_LAND) != FRAME_LIST_ENDED)
        return;
    raster_off();
    restart_list(o);
    to_state(o, STATE_WALK_BACK);
}

/* @routine 0E0B:579: on its list's seventh pair, at each of three hold counts, a swinger (kind $27, sound $48) with its facing in a free
   slot from $30. */
static void throw_swingers(unsigned slot)
{
    const Object *o = &g.objects[slot];
    int to;

    if (o->anim_step != 6)
        return;
    for (unsigned n = 0; n < 3; n++) {
        if (o->anim_timer != stage8s_boss_throw_count(n))
            continue;
        to = object_find_free(THROW_FIRST_SLOT, THROW_END_SLOT);
        if (to < 0)
            return;
        sound_play(0x48);
        object_start_at_place(KIND_SWINGER, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
        return;
    }
}

/* @routine 0E0B:543: the raster band; the throw's list, throwing; at its end no band, and it walks on. */
static void throw(unsigned slot)
{
    Object *o = &g.objects[slot];

    raster_on();
    throw_swingers(slot);
    if (step_list(slot, S8_LIST_BOSS_THROW) != FRAME_LIST_ENDED)
        return;
    raster_off();
    to_state(o, STATE_WALK_ON);
}

/* @routine 0E0B:5A8: the summoning's list; at frame $3B sound $CF and kind $25 in slot $50. */
static void summon(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = step_list(slot, S8_LIST_BOSS_SUMMON);

    if (step == FRAME_LIST_ENDED) {
        o->substate++;
        return;
    }
    if (step == FRAME_HELD || o->frame != 0x3B)
        return;
    sound_play(0xCF);
    object_clear(SUMMON_SLOT);
    object_start_at_place(KIND_SUMMONED, slot, SUMMON_SLOT);
}

/* @routine 0E0B:5DD: it waits while slot $50 holds the summoned kind. */
static void wait_summoned(unsigned slot)
{
    if (g.objects[SUMMON_SLOT].kind != KIND_SUMMONED)
        g.objects[slot].substate++;
}

/* @routine 0E0B:5E8: the summoning's end list, then it walks on. */
static void summon_end(unsigned slot)
{
    if (step_list(slot, S8_LIST_BOSS_SUMMON_END) == FRAME_LIST_ENDED)
        to_state(&g.objects[slot], STATE_WALK_ON);
}

/* @routine 0E0B:661: at frame $26, every fourth frame, a stone (kind $28) in a free slot from $30 at the X of its drops made. */
static void drop_stone(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage8sBoss *b = own(slot);
    int to;

    if (o->frame != 0x26 || (b->frames & 0x03u) != 0)
        return;
    to = object_find_free(THROW_FIRST_SLOT, THROW_END_SLOT);
    if (to < 0)
        return;
    object_start_at_place(KIND_STONE, slot, (unsigned)to);
    object_set_px_x_in_screen(&g.objects[to], stage8s_boss_drop_x(b->drops & 0x0Fu));
    b->drops++;
}

/* @routine 0E0B:69B: at frame $26 the level shakes by its frames; otherwise it is still. */
static void shake(unsigned slot)
{
    if (g.objects[slot].frame != 0x26) {
        g.level_y_word = 0;
        return;
    }
    g.level_y_word = stage8s_boss_quake_y(own(slot)->frames & 0x07u);
}

/* @routine 0E0B:605: the quake: stones and the shake; its list, at its fifth pair kind $25 in slot $50 (start argument 1); at its end
   the level still, and it walks back. */
static void quake(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step;

    drop_stone(slot);
    shake(slot);
    step = step_list(slot, S8_LIST_BOSS_QUAKE);
    if (step == FRAME_LIST_ENDED) {
        g.level_y_word = 0;
        to_state(o, STATE_WALK_BACK);
        return;
    }
    if (step == FRAME_HELD || o->anim_step != 4)
        return;
    object_clear(SUMMON_SLOT);
    object_start_at_place(KIND_SUMMONED, slot, SUMMON_SLOT);
    g.objects[SUMMON_SLOT].start_arg = 1;
}

/* @routine 0E0B:389 JumpByPhaseTable0E0B389: the attack's sub-step (jump_tables_b.c:280). */
static void attack(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: pick_attack(slot); break;
    case 1: lunge(slot); break;
    case 2: crouch(slot); break;
    case 3: airborne(slot); break;
    case 4: landing(slot); break;
    case 5: throw(slot); break;
    case 6: summon(slot); break;
    case 7: wait_summoned(slot); break;
    case 8: summon_end(slot); break;
    case 9: quake(slot); break;
    default:                            /* its table holds 10 words: $B39B to the routine at $B3AF */
        stage8s_stop("kind $23 (JumpByPhaseTable0E0B389)", "substate", g.objects[slot].substate, 10);
    }
}

/* ---- state 7: dead ---- */

/* @routine 0E0B:795: fifteen shards (kind $2B) in slots $20 to $2E with its facing, numbered 0 to 14 by start argument. */
static void send_shards(unsigned slot)
{
    uint8_t n = 0;

    for (unsigned to = SHARD_FIRST_SLOT; to < SHARD_END_SLOT; to++, n++) {
        object_clear(to);
        object_start_at_place(KIND_SHARD, slot, to);
        g.objects[to].facing_left = g.objects[slot].facing_left;
        g.objects[to].start_arg = n;
    }
}

/* @routine 0E0A:235 DissolveMask and 0E0A:260 DissolveWords0E0A260 (dissolve_b.c:102,140), as stage 2 secret's boss's: of each
   pattern's 64 words, every fourth from the row the step's high bits name loses the bit its low bits name. The patterns walked are
   g.dissolve_first up to g.dissolve_end. */
static void dissolve(uint8_t step)
{
    unsigned row = step >> 4;
    uint16_t mask = (uint16_t)~(1u << (step & 0x0Fu));
    uint8_t pattern = g.dissolve_first;

    do {
        for (unsigned n = 0; n < STAGE8S_BOSS_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage8s_boss_pattern_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
        pattern++;
    } while (pattern < g.dissolve_end);
}

/* @routine 0E0B:7ED: every other frame a dissolve step, then the step moves on $13 in 64. */
static void dissolve_step(unsigned slot)
{
    Stage8sBoss *b = own(slot);

    if ((b->frames & 0x01u) != 0)
        return;
    dissolve(b->dissolve);
    b->dissolve = (uint8_t)((b->dissolve + 0x13u) & 0x3Fu);
}

/* @routine 0E0B:6CD KeepLastPointLandSubstate0E0B: it keeps the player's last point and stands on the floor; then its death's sub-step (calls_b15.c:969). */
static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8sBoss *b = own(slot);
    FrameStep step;

    g.keeps_last_point = 1;
    (void)object_stop_on_landing(slot, LAND_HEIGHT, true, false);
    switch (o->substate) {
    case 0:                             /* @routine 0E0B:6F7: frame $44, the level still, no longer hittable; list $83 */
        o->frame = 0x44;
        g.level_y_word = 0;
        restart_list(o);
        o->hitbox_on = 0;
        list_channel_start(LIST_CHANNEL, LIST_KIND, 0x83);
        o->substate++;
        break;
    case 1:                             /* @routine 0E0B:718: list $84; while slot $50 is used it skips to the wait for it */
        list_channel_start(LIST_CHANNEL, LIST_KIND, 0x84);
        if (g.objects[SUMMON_SLOT].kind != 0) {
            o->substate = 3;
            break;
        }
        sound_play(0xCF);
        o->substate++;
        break;
    case 2:                             /* @routine 0E0B:735: its fall's list; at frame $40 a burster (kind $2A) in slot $50 */
        step = step_list(slot, S8_LIST_BOSS_FALL);
        if (step == FRAME_LIST_ENDED) {
            o->substate++;
            break;
        }
        if (step == FRAME_HELD || o->frame != 0x40)
            break;
        object_clear(SUMMON_SLOT);
        object_start_at_place(KIND_BURSTER, slot, SUMMON_SLOT);
        break;
    case 3:                             /* @routine 0E0B:769: frame $43 until slot $50 is empty; then its partner goes, a wait of $60 */
        o->frame = 0x43;
        if (g.objects[SUMMON_SLOT].kind != 0)
            break;
        object_clear(PARTNER_SLOT);
        b->count = 0x60;
        o->substate++;
        break;
    case 4:                             /* @routine 0E0B:781: then the shards, frame 0, a wait of $40 */
        if (--b->count != 0)
            break;
        send_shards(slot);
        o->frame = 0;
        b->count = 0x40;
        o->substate++;
        break;
    case 5:                             /* @routine 0E0B:7B4: then no raster band, a wait of $B0 */
        if (--b->count != 0)
            break;
        raster_off();
        b->count = 0xB0;
        o->substate++;
        break;
    case 6:                             /* @routine 0E0B:7C6: it dissolves patterns 0 to $11; at the wait's end, still, the pickup */
        g.dissolve_first = 0;
        g.dissolve_end = 18;
        dissolve_step(slot);
        if (--b->count != 0)
            break;
        o->vx = 0;
        o->vy = 0;
        o->kind = KIND_PICKUP;
        o->state = 0;
        break;
    default:                            /* its table holds 7 words: $B6E9 to the routine at $B6F7 */
        stage8s_stop("kind $23 (KeepLastPointLandSubstate0E0B)", "substate", o->substate, 7);
    }
}

/*
 * @routine 0E0B:040 CheckedJump0E0B040
 * WHAT IT DOES: Counts its frames, turns to the player in its walks, hurries when hit, goes to its death when dead, takes its hitbox by
 * its frame; then runs its state.
 * WAITS: no.
 */
void stage8s_kind_23(unsigned slot)
{
    own(slot)->frames++;
    face_player(slot);
    hurry_when_hit(slot);
    check_dead(slot);
    hitbox(slot);
    switch (g.objects[slot].state) {
    case STATE_START: start(slot); break;
    case STATE_WAIT: wait_for_screen(slot); break;
    case STATE_RISE: rise(slot); break;
    case STATE_LAND: land(slot); break;
    case STATE_WALK_ON: walk_on(slot); break;
    case STATE_WALK_BACK: walk_back(slot); break;
    case STATE_ATTACK: attack(slot); break;
    case STATE_DEAD: dead(slot); break;
    default:                            /* the table at $B061 holds 8 words, to the routine at $B071 (CheckedJump0E0B040: checked_jump_b.c:84) */
        stage8s_stop("kind $23 (CheckedJump0E0B040)", "state", g.objects[slot].state, 8);
    }
}
