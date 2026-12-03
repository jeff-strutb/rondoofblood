/*
 * secret_pickup.c: the secret routes' pickup (secret_pickup.h), written from stage 2's secret overlay's copy (the record's
 * pickup_b.c, sector 05C9) and checked against the other ten overlays' code, which differs only by the numbers in
 * data/secret_pickup_tables.c.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/secret_pickup_tables.h"
#include "math/math.h"
#include "object/secret_pickup.h"
#include "system/channels.h"
#include "video/video.h"

#define PICKUP_FIRST_TIMER 0xC0         /* the frames it waits after its start */
#define PICKUP_ERODE_FRAMES 0x10        /* the frames its erosion lasts once struck */
#define STATE_ERODING 6
#define HIT_SOUND 0x0B
#define LAND_SOUND 0x2C
#define REST_SOUND 0x51
#define START_SOUND 0x5C                /* played at the start, and kept as the fade's sound */
#define LIST_CHANNEL 5
#define LIST_KIND 2
#define SCRIPT_KIND 1
#define FIRST_ROUND 6                   /* scripts in the first round */
#define SECOND_ROUND 8
#define PIECES 8u
#define PIECE_FIRST_SLOT 0x20u
#define PIECE_END_SLOT 0x40u
#define FADE_KIND 0x0C
#define FADE_SENDS_SOUND 0x08u          /* stage_flags bit 3 */
#define SUB_STEP_DONE 6

typedef OBJECT_OWN_VIEW {
    uint8_t timer;                      /* frames of its wait, or of its erosion */
    uint8_t count;                      /* scripts started in a round */
} SecretPickupOwn;
OBJECT_OWN_FITS(SecretPickupOwn);

/*
 * @routine 05CA:6B3 SubStepPickupHitCheck05CA6B3
 * WHAT IT DOES: Before it is eroding, a hit of 1 to 4 plays sound $0B and starts its erosion for 16 frames.
 */
static void hit_check(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= STATE_ERODING || o->hit_taken == 0 || o->hit_taken >= 5)
        return;
    sound_play(HIT_SOUND);
    OBJECT_OWN(SecretPickupOwn, o)->timer = PICKUP_ERODE_FRAMES;
    o->state = STATE_ERODING;
}

/*
 * @routine 05CA:6D3 SubStepPickupStart05CA6D3
 * WHAT IT DOES: Its record, its wait of $C0 frames, its place, list channel 5's list and its script; the CD fades, the fade's end
 * sends sound $5C, and unless time slows the sound stops and $5C plays.
 */
static void start(unsigned slot, const SecretPickup *p)
{
    Object *o = &g.objects[slot];
    uint8_t scroll = scroll_low(g.scroll_x[0]);

    (void)object_load_record(slot);
    if (p->sprite_set != 0)
        o->sprite_set = p->sprite_set;
    OBJECT_OWN(SecretPickupOwn, o)->timer = PICKUP_FIRST_TIMER;
    switch (p->place) {
    case PICKUP_PLACE_FIXED:
        object_set_x_screen(o, 0);
        object_set_x_low(o, (uint8_t)p->x);
        break;
    case PICKUP_PLACE_LESS_SCROLL:
        object_set_x_screen(o, 0);
        object_set_x_low(o, (uint8_t)(p->x - scroll));
        break;
    case PICKUP_PLACE_LEVEL: {
        /* the low byte less the scroll's low byte, the high byte less the scroll's level screen and the borrow */
        unsigned borrow = (uint8_t)p->x < scroll ? 1u : 0u;

        object_set_x_low(o, (uint8_t)((uint8_t)p->x - scroll));
        object_set_x_screen(o, (uint8_t)((p->x >> 8) - g.x_hi_screen[0] - borrow));
        break;
    }
    }
    object_set_px_y(o, p->y_low);
    list_channel_start(LIST_CHANNEL, LIST_KIND, p->list);
    script_slot_start(p->start_slot, SCRIPT_KIND, p->start_script);
    music_fade(FADE_KIND);
    g.stage_flags |= FADE_SENDS_SOUND;
    g.fade_sound = START_SOUND;
    if (g.time_slow_mode == 0) {
        sound_command_stop();
        sound_play(START_SOUND);
    }
}

/* @routine 05CA:718 SubStepPickupWait05CA718: its frames play while its wait counts down. */
static void wait(unsigned slot, ObjectOverlay overlay)
{
    Object *o = &g.objects[slot];
    SecretPickupOwn *own = OBJECT_OWN(SecretPickupOwn, o);

    (void)object_step_frames(slot, secret_pickup_wait_list(overlay));
    if (--own->timer == 0)
        o->state++;
}

/* @routine 05CA:735 SubStepPickupFirstScripts05CA735: each end of its frame list starts the round's next script; after six, its
   frame is set and the round ends. */
static void first_round(unsigned slot, ObjectOverlay overlay, const SecretPickup *p)
{
    Object *o = &g.objects[slot];
    SecretPickupOwn *own = OBJECT_OWN(SecretPickupOwn, o);

    if (object_step_frames(slot, secret_pickup_wait_list(overlay)) != FRAME_LIST_ENDED)
        return;
    script_slot_start(p->first_slot, SCRIPT_KIND, (uint8_t)(p->first_scripts + own->count));
    if (++own->count < FIRST_ROUND)
        return;
    own->count = 0;
    o->frame = p->frame_after_first;
    o->state++;
}

/*
 * @routine 05CA:78E SubStepPickupSpawn05CA78E
 * WHAT IT DOES: Up to eight pieces in free slots from $20, each holding the pickup's slot. The original counted the pieces in X,
 * which the start at a place reads as the slot to copy the place of: piece n starts where slot n (the player, then his own
 * objects) is.
 */
static void send_pieces(unsigned slot, const SecretPickup *p)
{
    for (unsigned n = 0; n < PIECES; n++) {
        int to = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);

        if (to < 0)
            return;
        object_start_at_place(p->piece_kind, n, (unsigned)to);
        OBJECT_OWN(SecretPickupPiece, &g.objects[to])->pickup = (uint8_t)slot;
    }
}

/* @routine 05CA:765 SubStepPickupSecondScripts05CA765: every fourth frame the round's next script; after eight, the pieces, (in some
   overlays) the raster effect cleared, it becomes hittable and the round ends. */
static void second_round(unsigned slot, const SecretPickup *p)
{
    Object *o = &g.objects[slot];
    SecretPickupOwn *own = OBJECT_OWN(SecretPickupOwn, o);

    if ((g.wave_counter & 0x03u) != 0)
        return;
    script_slot_start(p->second_slot, SCRIPT_KIND, (uint8_t)(p->second_scripts + own->count));
    if (++own->count < SECOND_ROUND)
        return;
    send_pieces(slot, p);
    if (p->clears_raster) {
        g.raster_effect = 0;
        g.raster_arg = 0;
    }
    o->hitbox_on = 1;
    o->state++;
}

/* @routine 05CA:7A8 SubStepPickupFall05CA7A8: its frames play and it falls; landed, sound $2C and the next state. */
static void fall(unsigned slot, ObjectOverlay overlay)
{
    (void)object_step_frames(slot, secret_pickup_fall_list(overlay));
    if ((object_stop_on_landing(slot, 0, true, false) & PROBE_FLOOR) == 0)
        return;
    sound_play(LAND_SOUND);
    g.objects[slot].state++;
}

/* @routine 05CA:7C3 SubStepPickupRest05CA7C3: its frames play; on the overlay's frame, sound $51. */
static void rest(unsigned slot, ObjectOverlay overlay, const SecretPickup *p)
{
    (void)object_step_frames(slot, secret_pickup_fall_list(overlay));
    if (g.objects[slot].frame == p->sound_frame)
        sound_play(REST_SOUND);
}

/* @routine 05CA:40F ErodePatterns05CA40F, 05CA:41B ErodePattern05CA41B, 05CA:43C ErodeVramWords05CA43C: each of the eight
   patterns' 64 words has its low byte shifted left and its high byte right. */
static void erode(ObjectOverlay overlay)
{
    for (unsigned pattern = 0; pattern < SECRET_PICKUP_PATTERNS; pattern++) {
        for (unsigned n = 0; n < SECRET_PICKUP_PATTERN_WORDS; n++) {
            TileWord at = secret_pickup_pattern_word(overlay, pattern, n);
            uint16_t word = tile_word(at.tile, at.word);

            word = (uint16_t)((uint8_t)((word >> 8) >> 1) << 8 | (uint8_t)(word << 1));
            tile_words_put(at.tile, at.word, &word, 1);
        }
    }
}

/* @routine 05CB:01A SubStepPickupErase05CB01A: it erodes while its count runs; then the sub-mode's step becomes 6 and it is cleared. */
static void erase(unsigned slot, ObjectOverlay overlay)
{
    erode(overlay);
    if (--OBJECT_OWN(SecretPickupOwn, &g.objects[slot])->timer != 0)
        return;
    g.sub_step = SUB_STEP_DONE;
    object_clear(slot);
}

/*
 * @routine 05CA:690 SubStepPickup05CA690
 * WHAT IT DOES: The hit check, then its state: start, wait, the two rounds of scripts, the fall, the rest, the erosion.
 */
void secret_pickup(unsigned slot, ObjectOverlay overlay)
{
    const SecretPickup *p = secret_pickup_of(overlay);

    if (p == NULL)
        return;
    hit_check(slot);
    switch (g.objects[slot].state) {
    case 0: start(slot, p); break;
    case 1: wait(slot, overlay); break;
    case 2: first_round(slot, overlay, p); break;
    case 3: second_round(slot, p); break;
    case 4: fall(slot, overlay); break;
    case 5: rest(slot, overlay, p); break;
    case STATE_ERODING: erase(slot, overlay); break;
    default: break;
    }
}

/* ---- the pieces it sends ---- */

#define PIECE_JUMP_X_LESS 0x10          /* the launch's first step: a random X speed's high byte of 0 to $1F less this */
#define PIECE_JUMP_Y_LESS 0x18
#define PIECE_HELD_FAR 0x02u            /* loop_flags bit 1: not cleared far off screen */

/*
 * @routine 05CB:051 FlungObjectLaunch05CB
 * WHAT IT DOES: Put on its pickup and moved a random step from it, given a wait of 1 to 4 frames and one of four speeds on each
 * axis at random, its frame list restarted, and on to its wait. (Stage 3's secret copy also keeps it from being cleared far off.)
 */
static void piece_launch(unsigned slot, const SecretPickup *p, ObjectOverlay overlay)
{
    Object *o = &g.objects[slot];
    SecretPickupPiece *piece = OBJECT_OWN(SecretPickupPiece, o);

    object_copy_place(piece->pickup, slot);
    object_set_vx_high(o, (uint8_t)((next_random(g.random) & 0x1Fu) - PIECE_JUMP_X_LESS));
    object_set_vy_high(o, (uint8_t)((next_random(g.random) & 0x1Fu) - PIECE_JUMP_Y_LESS));
    object_apply_velocity(slot);
    piece->wait = (uint8_t)((next_random(g.random) & 0x03u) + 1u);
    o->vx = secret_piece_vx(overlay, next_random(g.random) & 0x03u);
    o->vy = secret_piece_vy(overlay, next_random(g.random) & 0x03u);
    o->anim_step = 0;
    o->anim_timer = 0;
    if (p->piece_held_far)
        o->loop_flags |= PIECE_HELD_FAR;
    o->state++;
}

/*
 * @routine 05CB:02A FlungObject05CB, @routine 05CB:0B9 FlungObjectWait, @routine 05CB:0C2 FlungObjectFly05CB
 * WHAT IT DOES: Cleared once the slot that sent it no longer holds the pickup. Else by its state: its record, the launch, the wait,
 * the flight (it moves and plays its list; at the list's end it is launched again).
 */
void secret_piece(unsigned slot, ObjectOverlay overlay)
{
    const SecretPickup *p = secret_pickup_of(overlay);
    Object *o = &g.objects[slot];
    SecretPickupPiece *piece = OBJECT_OWN(SecretPickupPiece, o);

    if (p == NULL)
        return;
    if (g.objects[piece->pickup].kind != p->kind) {
        object_clear(slot);
        return;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        piece_launch(slot, p, overlay);
        break;
    case 2:
        if (--piece->wait == 0)
            o->state++;
        break;
    case 3:
        object_apply_velocity(slot);
        if (object_step_frames(slot, secret_piece_fly_list(overlay)) == FRAME_LIST_ENDED)
            o->state = 1;
        break;
    default:
        break;
    }
}
