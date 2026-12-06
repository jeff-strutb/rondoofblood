/*
 * stage8s_tables.c: the tables of stage 8's secret route's objects' overlay (stage8s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage8s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S8_LISTS] = {
    [S8_LIST_FLY] = 0xB972u, [S8_LIST_AIM] = 0xB9B7u, [S8_LIST_SWOOP] = 0xB9FAu, [S8_LIST_SPIN] = 0xBAFCu,
    [S8_LIST_FADE] = 0xBC91u, [S8_LIST_BURST] = 0xBD2Fu, [S8_LIST_BAT] = 0xBDB7u,
    [S8_LIST_BOSS_RISE] = 0xB1BAu, [S8_LIST_BOSS_ROAR] = 0xB25Cu, [S8_LIST_BOSS_WALK_ON] = 0xB2DEu,
    [S8_LIST_BOSS_WALK_BACK] = 0xB2EDu, [S8_LIST_BOSS_LUNGE] = 0xB463u, [S8_LIST_BOSS_CROUCH] = 0xB4BCu,
    [S8_LIST_BOSS_AIR] = 0xB50Fu, [S8_LIST_BOSS_LAND] = 0xB53Cu, [S8_LIST_BOSS_THROW] = 0xB568u,
    [S8_LIST_BOSS_SUMMON] = 0xB5D2u, [S8_LIST_BOSS_SUMMON_END] = 0xB5FEu, [S8_LIST_BOSS_QUAKE] = 0xB640u,
    [S8_LIST_BOSS_FALL] = 0xB75Au,
};

const uint8_t *stage8s_list(Stage8sList list)
{
    return overlay_bytes(lists[list]);
}

#define SWING_STEPS 0xB86Du
#define SWING_VX_HIGH 0xB86Fu
#define SWING_YS 0xB8C0u                /* a word by the swings: pixel, then screen */
#define RAIN_LOOKS 0xBBC0u              /* frame, then size, a pair a pick */
#define RAIN_VX 0xBBC8u                 /* sixteen words */
#define BOSS_BOXES 0xC024u              /* four bytes by the frame less 1 */
#define BAT_ANGLES 0xBDA1u
#define SHARD_STEPS 0xBE2Fu             /* X then Y speed's high byte, a pair by the start argument */
#define SHARD_SPEEDS 0xBE4Du            /* four bytes by the start argument */
#define SHARD_BOUNCES 0xBEE6u           /* three words */

uint8_t stage8s_swing_step(unsigned facing_left) { return overlay_bytes(SWING_STEPS)[facing_left & 0xFFu]; }
uint8_t stage8s_swing_vx_high(unsigned facing_left) { return overlay_bytes(SWING_VX_HIGH)[facing_left & 0xFFu]; }
uint16_t stage8s_swing_y(unsigned swings) { return word_of(overlay_bytes(SWING_YS) + (uint8_t)(swings << 1)); }
uint8_t stage8s_rain_frame(unsigned pick) { return overlay_bytes(RAIN_LOOKS)[(pick & 3u) << 1]; }
uint8_t stage8s_rain_size(unsigned pick) { return overlay_bytes(RAIN_LOOKS)[((pick & 3u) << 1) + 1u]; }
int16_t stage8s_rain_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(RAIN_VX) + ((pick & 0x0Fu) << 1)); }

Stage8sHitbox stage8s_boss_box(uint8_t frame_less_one)
{
    const uint8_t *r = overlay_bytes((uint16_t)(BOSS_BOXES + 4u * frame_less_one));
    Stage8sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage8s_bat_angle(unsigned arg) { return overlay_bytes(BAT_ANGLES)[arg & 0xFFu]; }
uint8_t stage8s_shard_step_x(unsigned arg) { return overlay_bytes(SHARD_STEPS)[(uint8_t)(arg << 1)]; }
uint8_t stage8s_shard_step_y(unsigned arg) { return overlay_bytes(SHARD_STEPS)[(uint8_t)((arg << 1) + 1u)]; }

Stage8sSpeed stage8s_shard_speed(unsigned arg)
{
    const uint8_t *r = overlay_bytes(SHARD_SPEEDS) + (uint8_t)(arg << 2);
    Stage8sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

int16_t stage8s_shard_bounce(unsigned bounces) { return (int16_t)word_of(overlay_bytes(SHARD_BOUNCES) + (uint8_t)(bounces << 1)); }

#define BOSS_FACES 0xB089u              /* a byte by the state */
#define BOSS_OWN_BOXES 0xBEECu          /* four bytes by the frame less 1 */
#define BOSS_WALK_TURNS 0xB2FCu         /* a byte by the state less 4 */
#define BOSS_WALK_VX 0xB2FEu            /* a word by the direction */
#define BOSS_WALK_WAITS 0xB36Bu
#define BOSS_ATTACK_PICKS 0xB3F8u
#define BOSS_ATTACK_STEPS 0xB428u
#define BOSS_LUNGE_VX_HIGH 0xB470u
#define BOSS_LEAPS 0xB4C9u              /* X then Y speed, words, by the distance's eighth */
#define BOSS_THROW_COUNTS 0xB5A5u
#define BOSS_DROP_XS 0xB68Bu
#define BOSS_QUAKE_YS 0xB6BDu           /* words */
#define BOSS_PATTERNS 0xB821u           /* the pattern store's word address of each pattern */

uint8_t stage8s_boss_faces_in(unsigned state) { return overlay_bytes(BOSS_FACES)[state & 0xFFu]; }

Stage8sHitbox stage8s_boss_own_box(uint8_t frame_less_one)
{
    uint8_t doubled = (uint8_t)(frame_less_one << 1);
    const uint8_t *r = overlay_bytes((uint16_t)(BOSS_OWN_BOXES + doubled + doubled));
    Stage8sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

int16_t stage8s_boss_walk_vx(unsigned direction) { return (int16_t)word_of(overlay_bytes(BOSS_WALK_VX) + (uint8_t)(direction << 1)); }
uint8_t stage8s_boss_walk_turn(unsigned state_less_4) { return overlay_bytes(BOSS_WALK_TURNS)[state_less_4 & 0xFFu]; }
uint8_t stage8s_boss_walk_wait(unsigned attacks) { return overlay_bytes(BOSS_WALK_WAITS)[attacks & 3u]; }
uint8_t stage8s_boss_attack_pick(unsigned index) { return overlay_bytes(BOSS_ATTACK_PICKS)[index & 0xFFu]; }
uint8_t stage8s_boss_attack_step(unsigned pick) { return overlay_bytes(BOSS_ATTACK_STEPS)[pick & 0xFFu]; }
uint8_t stage8s_boss_lunge_vx_high(unsigned facing_left) { return overlay_bytes(BOSS_LUNGE_VX_HIGH)[facing_left & 0xFFu]; }

Stage8sSpeed stage8s_boss_leap(unsigned distance_eighth)
{
    const uint8_t *r = overlay_bytes(BOSS_LEAPS) + (uint8_t)(distance_eighth << 2);
    Stage8sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

uint8_t stage8s_boss_throw_count(unsigned n) { return overlay_bytes(BOSS_THROW_COUNTS)[n]; }
uint8_t stage8s_boss_drop_x(unsigned drops) { return overlay_bytes(BOSS_DROP_XS)[drops & 0x0Fu]; }
uint16_t stage8s_boss_quake_y(unsigned frames) { return word_of(overlay_bytes(BOSS_QUAKE_YS) + ((frames & 7u) << 1)); }

TileWord stage8s_boss_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes((uint16_t)(BOSS_PATTERNS + (uint8_t)(pattern << 1)))) + word);

    return tile_word_of(address);
}
