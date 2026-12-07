/*
 * secret_pickup.c: the secret routes' pickup (secret_pickup.h), written from stage 2's secret overlay's copy (the record's
 * pickup_b.c, sector 05C9) and checked against the other ten overlays' code, which differs only by the numbers in
 * data/secret_pickup_tables.c.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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
#define LIST_KIND LIST_KIND_ONCE
#define SCRIPT_KIND 1
#define FIRST_ROUND 6                   /* scripts in the first round */
#define SECOND_ROUND 8
#define PIECES 8u
#define PIECE_FIRST_SLOT 0x20u
#define PIECE_END_SLOT 0x40u
#define FADE_SENDS_SOUND 0x08u          /* stage_flags bit 3 */
#define SUB_STEP_DONE 6

typedef OBJECT_OWN_VIEW {
    uint8_t timer;                      /* frames of its wait, or of its erosion */
    uint8_t count;                      /* scripts started in a round */
} SecretPickupOwn;
OBJECT_OWN_FITS(SecretPickupOwn);

/*
 * @routine 05CA:6B3 SubStepPickupHitCheck05CA6B3
 * @routine 072A:6E7 SubStepPickupHitCheck072A6E7
 * @routine 088C:7EE SubStepPickupHitCheck088C7EE
 * @routine 09EC:534 SubStepPickupHitCheck09EC534
 * @routine 0B4B:13E SubStepPickupHitCheck0B4B13E
 * @routine 0CAA:6FF SubStepPickupHitCheck0CAA6FF
 * @routine 0E0A:4C3 SubStepPickupHitCheck0E0A4C3
 * @routine 0F6A:5EF SubStepPickupHitCheck0F6A5EF
 * @routine 10CA:746 SubStepPickupHitCheck10CA746
 * @routine 13FA:709 SubStepPickupHitCheck13FA709
 * @routine 16CA:71F SubStepPickupHitCheck16CA71F
 * @routine 18DA:727 SubStepPickupHitCheck18DA727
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
 * @routine 072A:707 SubStepPickupStart072A707
 * @routine 088D:00E SubStepPickupStart088D00E
 * @routine 09EC:554 SubStepPickupStart09EC554
 * @routine 0B4B:15E SubStepPickupStart0B4B15E
 * @routine 0CAA:71F SubStepPickupStart0CAA71F
 * @routine 0E0A:4E3 SubStepPickupStart0E0A4E3
 * @routine 0F6A:60F SubStepPickupStart0F6A60F
 * @routine 10CA:766 SubStepPickupStart10CA766
 * @routine 13FA:729 SubStepPickupStart13FA729
 * @routine 16CA:73F SubStepPickupStart16CA73F
 * @routine 18DA:747 SubStepPickupStart18DA747
 * WHAT IT DOES: Its record, its wait of $C0 frames, its place, list channel 5's list and its script; the CD fades, the fade's end
 * sends sound $5C, and unless time slows the sound stops and $5C plays.
 */
static void start(unsigned slot, const SecretPickup *p)
{
    Object *o = &g.objects[slot];
    uint8_t scroll = scroll_px_in_screen(g.scroll_x[0]);

    (void)object_load_record(slot);
    if (p->sprite_set != 0)
        o->sprite_set = p->sprite_set;
    OBJECT_OWN(SecretPickupOwn, o)->timer = PICKUP_FIRST_TIMER;
    switch (p->place) {
    case PICKUP_PLACE_FIXED:
        /* the whole pixel (screen 0); the fraction stays the boss's (the slot's place comes from the boss: live) */
        object_set_px_x(o, (uint8_t)p->x);
        break;
    case PICKUP_PLACE_LESS_SCROLL:
        object_set_px_x(o, (uint8_t)(p->x - scroll));   /* screen 0, the boss's fraction kept */
        break;
    case PICKUP_PLACE_LEVEL: {
        /* the level position less the scroll's level position (16 bits: the reference subtracts the low bytes, then the high bytes
           with the borrow), the boss's fraction kept */
        object_set_px_x(o, (uint16_t)(p->x - scroll_level_x(0)));
        break;
    }
    }
    object_set_px_y(o, p->y_in_screen);
    list_channel_start(LIST_CHANNEL, LIST_KIND, p->list);
    script_slot_start(p->start_slot, SCRIPT_KIND, p->start_script);
    music_fade(MUSIC_FADE_CD_SHORT);
    g.stage_flags |= FADE_SENDS_SOUND;
    g.fade_sound = START_SOUND;
    if (g.time_slow_mode == 0) {
        sound_command_stop();
        sound_play(START_SOUND);
    }
}

/* @routine 05CA:718 SubStepPickupWait05CA718: its frames play while its wait counts down.
   @routine 072A:748 SubStepPickupWait072A748
   @routine 088D:054 SubStepPickupWait088D054
   @routine 09EC:599 SubStepPickupWait09EC599
   @routine 0B4B:1A3 SubStepPickupWait0B4B1A3
   @routine 0CAA:764 SubStepPickupWait0CAA764
   @routine 0E0A:528 SubStepPickupWait0E0A528
   @routine 0F6A:654 SubStepPickupWait0F6A654
   @routine 10CA:7B0 SubStepPickupWait10CA7B0
   @routine 13FA:76E SubStepPickupWait13FA76E
   @routine 16CA:780 SubStepPickupWait16CA780
   @routine 18DA:788 SubStepPickupWait18DA788 */
static void pickup_wait(unsigned slot, ObjectTablesStage stage)
{
    Object *o = &g.objects[slot];
    SecretPickupOwn *own = OBJECT_OWN(SecretPickupOwn, o);

    (void)object_play_list(slot, secret_pickup_wait_list(stage));
    if (--own->timer == 0)
        o->state++;
}

/* @routine 05CA:735 SubStepPickupFirstScripts05CA735: each end of its frame list starts the round's next script; after six, its
   frame is set and the round ends.
   @routine 072A:765 SubStepPickupFirstScripts072A765
   @routine 088D:071 SubStepPickupFirstScripts088D071
   @routine 09EC:5B6 SubStepPickupFirstScripts09EC5B6
   @routine 0B4B:1C0 SubStepPickupFirstScripts0B4B1C0
   @routine 0CAA:781 SubStepPickupFirstScripts0CAA781
   @routine 0E0A:545 SubStepPickupFirstScripts0E0A545
   @routine 0F6A:671 SubStepPickupFirstScripts0F6A671
   @routine 10CA:7CD SubStepPickupFirstScripts10CA7CD
   @routine 13FA:78B SubStepPickupFirstScripts13FA78B
   @routine 16CA:79D SubStepPickupFirstScripts16CA79D
   @routine 18DA:7A5 SubStepPickupFirstScripts18DA7A5 */
static void first_round(unsigned slot, ObjectTablesStage stage, const SecretPickup *p)
{
    Object *o = &g.objects[slot];
    SecretPickupOwn *own = OBJECT_OWN(SecretPickupOwn, o);

    if (object_play_list(slot, secret_pickup_wait_list(stage)) != FRAME_LIST_ENDED)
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
 * @routine 072A:7BE SubStepPickupSpawn072A7BE
 * @routine 088D:0CA SubStepPickupSpawn088D0CA
 * @routine 09EC:613 SubStepPickupSpawn09EC613
 * @routine 0B4B:219 SubStepPickupSpawn0B4B219
 * @routine 0CAA:7DA SubStepPickupSpawn0CAA7DA
 * @routine 0E0A:59E SubStepPickupSpawn0E0A59E
 * @routine 0F6A:6CA SubStepPickupSpawn0F6A6CA
 * @routine 10CB:026 SubStepPickupSpawn10CB026
 * @routine 13FA:7E8 SubStepPickupSpawn13FA7E8
 * @routine 16CA:7F6 SubStepPickupSpawn16CA7F6
 * @routine 18DA:7FE SubStepPickupSpawn18DA7FE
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
   overlays) the raster effect cleared, it becomes hittable and the round ends.
   @routine 072A:795 SubStepPickupSecondScripts072A795
   @routine 088D:0A1 SubStepPickupSecondScripts088D0A1
   @routine 09EC:5E6 SubStepPickupSecondScripts09EC5E6
   @routine 0B4B:1F0 SubStepPickupSecondScripts0B4B1F0
   @routine 0CAA:7B1 SubStepPickupSecondScripts0CAA7B1
   @routine 0E0A:575 SubStepPickupSecondScripts0E0A575
   @routine 0F6A:6A1 SubStepPickupSecondScripts0F6A6A1
   @routine 10CA:7FD SubStepPickupSecondScripts10CA7FD
   @routine 13FA:7BB SubStepPickupSecondScripts13FA7BB
   @routine 16CA:7CD SubStepPickupSecondScripts16CA7CD
   @routine 18DA:7D5 SubStepPickupSecondScripts18DA7D5 */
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

/* @routine 05CA:7A8 SubStepPickupFall05CA7A8: its frames play and it falls; landed, sound $2C and the next state.
   @routine 072A:7D8 SubStepPickupFall072A7D8
   @routine 088D:0E4 SubStepPickupFall088D0E4
   @routine 09EC:62D SubStepPickupFall09EC62D
   @routine 0B4B:233 SubStepPickupFall0B4B233
   @routine 0CAA:7F4 SubStepPickupFall0CAA7F4
   @routine 0E0A:5B8 SubStepPickupFall0E0A5B8
   @routine 0F6A:6E4 SubStepPickupFall0F6A6E4
   @routine 10CB:040 SubStepPickupFall10CB040
   @routine 13FB:002 SubStepPickupFall13FB002
   @routine 16CB:010 SubStepPickupFall16CB010
   @routine 18DB:018 SubStepPickupFall18DB018 */
static void fall(unsigned slot, ObjectTablesStage stage)
{
    (void)object_play_list(slot, secret_pickup_fall_list(stage));
    if ((object_stop_on_landing(slot, 0, true, false) & PROBE_FLOOR) == 0)
        return;
    sound_play(LAND_SOUND);
    g.objects[slot].state++;
}

/* @routine 05CA:7C3 SubStepPickupRest05CA7C3: its frames play; on the overlay's frame, sound $51.
   @routine 072A:7F3 SubStepPickupRest072A7F3
   @routine 088D:0FF SubStepPickupRest088D0FF
   @routine 09EC:648 SubStepPickupRest09EC648
   @routine 0B4B:24E SubStepPickupRest0B4B24E
   @routine 0CAB:00F SubStepPickupRest0CAB00F
   @routine 0E0A:5D3 SubStepPickupRest0E0A5D3
   @routine 0F6A:6FF SubStepPickupRest0F6A6FF
   @routine 10CB:05B SubStepPickupRest10CB05B
   @routine 13FB:01D SubStepPickupRest13FB01D
   @routine 16CB:02B SubStepPickupRest16CB02B
   @routine 18DB:033 SubStepPickupRest18DB033 */
static void rest(unsigned slot, ObjectTablesStage stage, const SecretPickup *p)
{
    (void)object_play_list(slot, secret_pickup_fall_list(stage));
    if (g.objects[slot].frame == p->sound_frame)
        sound_play(REST_SOUND);
}

/* @routine 05CA:40F ErodePatterns05CA40F, 05CA:41B ErodePattern05CA41B, 05CA:43C ErodeVramWords05CA43C: each of the eight
   patterns' 64 words has its low byte shifted left and its high byte right.
   @routine 072A:417 ErodePatterns072A417
   @routine 088C:52F ErodePatterns088C52F
   @routine 09ED:123 ErodePatterns09ED123
   @routine 0B4A:328 ErodePatterns0B4A328
   @routine 0CAA:33A ErodePatterns0CAA33A
   @routine 0E0A:371 ErodePatterns0E0A371
   @routine 0F6D:66D ErodePatterns0F6D66D
   @routine 10CA:2E7 ErodePatterns10CA2E7
   @routine 13FD:5E8 ErodePatterns13FD5E8
   @routine 16CA:2AA ErodePatterns16CA2AA
   @routine 18DA:272 ErodePatterns18DA272 */
static void erode(ObjectTablesStage stage)
{
    for (unsigned pattern = 0; pattern < SECRET_PICKUP_PATTERNS; pattern++) {
        for (unsigned n = 0; n < SECRET_PICKUP_PATTERN_WORDS; n++) {
            TileWord at = secret_pickup_pattern_word(stage, pattern, n);
            uint16_t word = tile_word(at.tile, at.word);

            word = (uint16_t)((uint8_t)((word >> 8) >> 1) << 8 | (uint8_t)(word << 1));
            tile_words_put(at.tile, at.word, &word, 1);
        }
    }
}

/* @routine 05CB:01A SubStepPickupErase05CB01A: it erodes while its count runs; then the sub-mode's step becomes 6 and it is cleared.
   @routine 072B:04A SubStepPickupErase072B04A
   @routine 088D:156 SubStepPickupErase088D156
   @routine 09EC:69F SubStepPickupErase09EC69F
   @routine 0B4B:2A5 SubStepPickupErase0B4B2A5
   @routine 0CAB:066 SubStepPickupErase0CAB066
   @routine 0E0A:62A SubStepPickupErase0E0A62A
   @routine 0F6A:756 SubStepPickupErase0F6A756
   @routine 10CB:0B2 SubStepPickupErase10CB0B2
   @routine 13FB:074 SubStepPickupErase13FB074
   @routine 16CB:082 SubStepPickupErase16CB082
   @routine 18DB:08A SubStepPickupErase18DB08A */
static void erase(unsigned slot, ObjectTablesStage stage)
{
    erode(stage);
    if (--OBJECT_OWN(SecretPickupOwn, &g.objects[slot])->timer != 0)
        return;
    g.sub_step = SUB_STEP_DONE;
    object_clear(slot);
}

/*
 * @routine 05CA:690 SubStepPickup05CA690
 * @routine 072A:6C4 SubStepPickup072A6C4
 * @routine 088C:7CB SubStepPickup088C7CB
 * @routine 09EC:511 SubStepPickup09EC511
 * @routine 0B4B:11B SubStepPickup0B4B11B
 * @routine 0CAA:6DC SubStepPickup0CAA6DC
 * @routine 0E0A:4A0 SubStepPickup0E0A4A0
 * @routine 0F6A:5CC SubStepPickup0F6A5CC
 * @routine 10CA:723 SubStepPickup10CA723
 * @routine 13FA:6E6 SubStepPickup13FA6E6
 * @routine 16CA:6FC SubStepPickup16CA6FC
 * @routine 18DA:704 SubStepPickup18DA704
 * WHAT IT DOES: The hit check, then its state: start, wait, the two rounds of scripts, the fall, the rest, the erosion.
 */
void secret_pickup(unsigned slot, ObjectTablesStage stage)
{
    const SecretPickup *p = secret_pickup_of(stage);

    if (p == NULL) {
        fprintf(stderr, "rondo: secret_pickup: %s has no pickup numbers\n", object_tables_stage_name(stage));
        exit(1);
    }
    hit_check(slot);
    switch (g.objects[slot].state) {
    case 0: start(slot, p); break;
    case 1: pickup_wait(slot, stage); break;
    case 2: first_round(slot, stage, p); break;
    case 3: second_round(slot, p); break;
    case 4: fall(slot, stage); break;
    case 5: rest(slot, stage, p); break;
    case STATE_ERODING: erase(slot, stage); break;
    default:
        fprintf(stderr, "rondo: secret_pickup: state %u is past the last the state table has (%u)\n", (unsigned)g.objects[slot].state,
                STATE_ERODING);
        exit(1);
    }
}

/* ---- the pieces it sends ---- */

#define PIECE_JUMP_X_LESS 0x10          /* the launch's first step: a random X speed's high byte of 0 to $1F less this */
#define PIECE_JUMP_Y_LESS 0x18
#define PIECE_HELD_FAR 0x02u            /* loop_flags bit 1: not cleared far off screen */

/*
 * @routine 05CB:051 FlungObjectLaunch05CB
 * @routine 072B:05A FlungObject072B
 * @routine 072B:0FA FlungObjectFly072B
 * @routine 088D:166 FlungObject088D
 * @routine 088D:200 FlungObjectFly088D
 * @routine 09EC:6AF FlungObject09EC
 * @routine 09EC:6D6 FlungObjectLaunch09EC
 * @routine 09EC:747 FlungObjectFly09EC
 * @routine 0B4B:2B5 FlungObject0B4B
 * @routine 0B4B:2DC FlungObjectLaunch0B4B
 * @routine 0B4B:34D FlungObjectFly0B4B
 * @routine 0CAB:076 FlungObject0CAB
 * @routine 0CAB:09D FlungObjectLaunch0CAB
 * @routine 0CAB:10E FlungObjectFly0CAB
 * @routine 0E0A:63A FlungObject0E0A
 * @routine 0E0A:661 FlungObjectLaunch0E0A
 * @routine 0E0A:6D2 FlungObjectFly0E0A
 * @routine 0F6A:766 FlungObject0F6A
 * @routine 0F6A:78D FlungObjectLaunch0F6A
 * @routine 0F6A:7FE FlungObjectFly0F6A
 * @routine 10CB:0C2 FlungObject10CB
 * @routine 10CB:0E9 FlungObjectLaunch10CB
 * @routine 10CB:15A FlungObjectFly10CB
 * @routine 13FB:084 FlungObject13FB
 * @routine 13FB:0AB FlungObjectLaunch13FB
 * @routine 13FB:11C FlungObjectFly13FB
 * @routine 16CB:092 FlungObject16CB
 * @routine 16CB:0B9 FlungObjectLaunch16CB
 * @routine 16CB:12A FlungObjectFly16CB
 * @routine 18DB:09A FlungObject18DB
 * @routine 18DB:0C1 FlungObjectLaunch18DB
 * @routine 18DB:132 FlungObjectFly18DB
 * @routine 088D:18D ScatterFromWork088D
 * @routine 072B:081 ThrownPiece072B
 * WHAT IT DOES: Put on its pickup and moved a random step from it, given a wait of 1 to 4 frames and one of four speeds on each
 * axis at random, its frame list restarted, and on to its wait. (Stage 3's secret copy also keeps it from being cleared far off.)
 */
static void piece_launch(unsigned slot, const SecretPickup *p, ObjectTablesStage stage)
{
    Object *o = &g.objects[slot];
    SecretPickupPiece *piece = OBJECT_OWN(SecretPickupPiece, o);

    object_copy_place(piece->pickup, slot);
    object_set_vx_whole(o, (uint8_t)((next_random(&g.random) & 0x1Fu) - PIECE_JUMP_X_LESS));
    object_set_vy_whole(o, (uint8_t)((next_random(&g.random) & 0x1Fu) - PIECE_JUMP_Y_LESS));
    object_apply_velocity(slot);
    piece->wait = (uint8_t)((next_random(&g.random) & 0x03u) + 1u);
    o->vx = secret_piece_vx(stage, next_random(&g.random) & 0x03u);
    o->vy = secret_piece_vy(stage, next_random(&g.random) & 0x03u);
    o->anim_step = 0;
    o->anim_timer = 0;
    if (p->piece_held_far)
        o->loop_flags |= PIECE_HELD_FAR;
    o->state++;
}

/*
 * @routine 05CB:02A FlungObject05CB, @routine 05CB:0B9 FlungObjectWait, @routine 05CB:0C2 FlungObjectFly05CB
 * @routine 18DB:129 FlungObjectWait18DB
 * WHAT IT DOES: Cleared once the slot that sent it no longer holds the pickup. Else by its state: its record, the launch, the wait,
 * the flight (it moves and plays its list; at the list's end it is launched again).
 */
void secret_piece(unsigned slot, ObjectTablesStage stage)
{
    const SecretPickup *p = secret_pickup_of(stage);
    Object *o = &g.objects[slot];
    SecretPickupPiece *piece = OBJECT_OWN(SecretPickupPiece, o);

    if (p == NULL) {
        fprintf(stderr, "rondo: secret_piece: %s has no pickup numbers\n", object_tables_stage_name(stage));
        exit(1);
    }
    if (g.objects[piece->pickup].kind != p->kind) {
        object_clear(slot);
        return;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        piece_launch(slot, p, stage);
        break;
    case 2:
        if (--piece->wait == 0)
            o->state++;
        break;
    case 3:
        object_apply_velocity(slot);
        if (object_play_list(slot, secret_piece_fly_list(stage)) == FRAME_LIST_ENDED)
            o->state = 1;
        break;
    default:
        fprintf(stderr, "rondo: secret_piece: state %u is past the last the state table has (3)\n", (unsigned)o->state);
        exit(1);
    }
}
