/*
 * stage6_b_platform.c: the kinds of stage 6's overlay that lie in sector 0A9C (the record's stage06_more_c.c, 0A9C:118 to 0A9C:55B, and
 * enemies_common_temp.c's 0A9C:7FE): the picture that shows a frame ($22), the pair of platforms that sink under the player and rise
 * ($3F), the block that shakes and drops on a pair ($43), and the one that falls when the slot before it is gone ($44).
 *
 * The kinds' own bytes are named below. A platform is two slots: the object and the one after it.
 */
#include "audio/audio.h"
#include "data/stage6_b_tables.h"
#include "object/contact.h"
#include "object/object.h"
#include "object/stage6.h"
#include "object/stage6_b.h"

/* Kind $3F, the platforms (and their partner pair, whose slot a pair keeps in its start argument), and the rise that sounds with
   them: their own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t freed;                      /* set once the pair may sink (the first pair's at its start; the other's by kind $43) */
    uint8_t dipped;                     /* 1 once it has dipped under the player's landing */
    uint8_t sound_on;                   /* 1 while the platform's sound plays (kinds $3F and the rise) */
} Platform;
OBJECT_OWN_FITS(Platform);
#define PLATFORM_FREED(o) (OBJECT_OWN(Platform, o)->freed)
#define PLATFORM_DIPPED(o) (OBJECT_OWN(Platform, o)->dipped)
#define SOUND_ON(o) (OBJECT_OWN(Platform, o)->sound_on)
/* Kind $43, the block: */
typedef OBJECT_OWN_VIEW {
    uint8_t shake;                      /* frames it shakes before it drops */
    uint8_t dropping;                   /* 1 once it falls */
} DroppingBlock;
OBJECT_OWN_FITS(DroppingBlock);
#define BLOCK_SHAKE(o) (OBJECT_OWN(DroppingBlock, o)->shake)
#define BLOCK_DROPPING(o) (OBJECT_OWN(DroppingBlock, o)->dropping)
/* Kind $44: */
typedef OBJECT_OWN_VIEW { uint8_t voice_stopped; /* 1 once the voice has been stopped */ } FallVoice;
OBJECT_OWN_FITS(FallVoice);
#define FALL_ADPCM_STOPPED(o) (OBJECT_OWN(FallVoice, o)->voice_stopped)
/* A kind $C9 search, and the waiting slot's count (WaitForSlotThenFind): place 12 of its one caller's state, the steering kind's
   (stage6_a2.c). */
#define FIND_WAIT(o) (OBJECT_OWN(Stage6Steerer, o)->find_wait)

#define PICTURE_SPRITE_SET 6u
#define PICTURE_FRAME_44 0x11u
#define SOUND_PLATFORM 0xABu
#define BOX_WIDTH 0x1Au                 /* the contact box of a platform */
#define BOX_HEIGHT 6u
#define SINK_LIMIT 0xA9u                /* it sinks to this Y low byte */
#define RISE_Y 0x90u                    /* and the pair rises to this */
#define SECOND_SLOT_Y_ABOVE 0xA0u       /* the pair's second slot lies this far above the first */
#define SECOND_SLOT_Y_AT_RISE 0xF0u
#define RISE_SPEED_STEP 0x0040          /* the rise's pull: its Y speed grows by this (8.8) each frame it is below its Y */
#define SINK_SPEED_HIGH 0x03u           /* the pair's Y speed high byte while one sinks and the other rises */
#define RISE_SPEED_HIGH ((uint8_t)-3)
#define DIP_SPEED 0x01C0                /* the dip when the player lands on a risen pair */
#define DIP_FROM_X 0x48u                /* the player's X low byte it takes the dip from */
#define PLAYER_CARRIED_Y 0x10u          /* the player above this Y low byte is carried up: the next step of the stage */
#define NEXT_ENTRY 5u
#define NEXT_SUB_STEP 2u
#define SLOT_SHAKER 0x2Eu               /* the slot that shakes about the next one while a pair sinks */
#define SLOT_SHAKEN 0x2Fu
#define STATE_SINK 1u
#define STATE_RISE 2u
#define DAMAGING_HIT 5u
#define SHAKE_FRAMES 0x18u
#define DROP_PULL 0x28                  /* a falling block's Y speed gains this each frame (8.8) */
#define DROP_SPEED_HIGH 3u
#define DROP_NEAR 8u                    /* it counts as having dropped on the pair within this many pixels above it */
#define SLOT_FIRST_ENEMY 0x10u
#define SLOT_END_SEARCH 0x50u
#define KIND_WAITED_FOR 0xC9u

/*
 * @routine 0A9C:1AA ShowFrameByArg0A9C
 * WHAT IT DOES: Kind $22. In state 0 loads the record and shows the frame its start argument names with sprite set 6.
 * WAITS: no.
 */
void stage6_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = PICTURE_SPRITE_SET;
}

/*
 * @routine 0A9C:46C MarkAndSoundAB0A9C
 * WHAT IT DOES: Marks the platform's sound as playing and plays sound $AB.
 * WAITS: no.
 */
void stage6_mark_and_sound_ab(unsigned slot)
{
    SOUND_ON(&g.objects[slot])++;
    sound_play(SOUND_PLATFORM);
}

/* The pair's second slot, 16-bit pixel Y moved by `delta`. */
static void move_second_y(unsigned slot, int delta)
{
    Object *second = &g.objects[slot + 1];

    object_set_px_y(second, (uint16_t)(object_px_y(second) + delta));
}

/* The platform sinking under the player: this pair a pixel down, the partner pair a pixel up, and slot $2E shaking about slot $2F's place. */
static void sink_pair(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned partner = o->start_arg;

    stage6_sound_once(slot);
    /* the pixels' low bytes alone move (no carry or borrow into the screens): the screens are the stage's places (live) */
    object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | (uint8_t)(object_px_y_in_screen(o) + 1)));
    move_second_y(slot, 1);
    object_set_px_y(&g.objects[partner], (uint16_t)((object_px_y(&g.objects[partner]) & 0xFF00u) | (uint8_t)(object_px_y_in_screen(&g.objects[partner]) - 1)));
    move_second_y(partner, -1);
    object_set_px_x(&g.objects[SLOT_SHAKER], (uint16_t)((object_px_x(&g.objects[SLOT_SHAKER]) & 0xFF00u)
                    | (uint8_t)(stage6_random_minus_one_to_one() + object_px_x_in_screen(&g.objects[SLOT_SHAKEN]))));
    object_set_px_y(&g.objects[SLOT_SHAKER], (uint16_t)((object_px_y(&g.objects[SLOT_SHAKER]) & 0xFF00u)
                    | (uint8_t)(stage6_random_minus_one_to_one() + object_px_y_in_screen(&g.objects[SLOT_SHAKEN]))));
}

/* The pair set moving at one speed's whole part, both slots. LIVE: the fraction is the pair's last Y speed's (the rise's pull and the dip
   leave fractions; nothing zeroes them before this). */
static void move_pair(unsigned first, uint8_t speed_high)
{
    for (unsigned slot = first; slot < first + 2u; slot++) {
        g.objects[slot].vy = (int16_t)((g.objects[slot].vy & 0x00FF) | (uint16_t)speed_high << 8);
        object_apply_velocity(slot);
    }
}

/* State 2, the carrying up: the first pair rises to its Y; the other, once freed, sinks while its partner rises. */
static void rise_pair(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned rising = slot;

    (void)object_contact_with_player(slot, BOX_WIDTH, BOX_HEIGHT);
    if (o->start_arg == 0) {
        if (object_px_y_in_screen(o) < RISE_Y) {
            object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | RISE_Y));       /* the low byte alone: the screen is the stage's (live) */
            object_set_px_y(&g.objects[slot + 1], (uint16_t)((object_px_y(&g.objects[slot + 1]) & 0xFF00u) | SECOND_SLOT_Y_AT_RISE));
            o->state++;
            return;
        }
    } else {
        if (PLATFORM_FREED(o) == 0)
            return;
        stage6_sound_once(slot);
        move_pair(slot, SINK_SPEED_HIGH);
        rising = o->start_arg;
    }
    move_pair(rising, RISE_SPEED_HIGH);
    if (object_px_y_in_screen(&g.objects[0]) >= PLAYER_CARRIED_Y)
        return;
    g.section_entry = NEXT_ENTRY;               /* the player is carried to the top: the next step of the stage */
    g.entrance_kind = 0;
    g.sub_step = NEXT_SUB_STEP;
}

/* State 3 on, the pair at its top: held at Y $90, its second slot $A0 above, dipping once when the player lands on it. */
static void rest_pair(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_rise_to_y_in_a(slot, RISE_Y);
    object_set_px_y(&g.objects[slot + 1], (uint16_t)(object_px_y(o) - SECOND_SLOT_Y_ABOVE));
    if (!object_contact_with_player(slot, BOX_WIDTH, BOX_HEIGHT)) {
        PLATFORM_DIPPED(o) = 0;
        return;
    }
    if (PLATFORM_DIPPED(o) != 0 || object_px_x_in_screen(&g.objects[0]) < DIP_FROM_X)
        return;
    stage6_sound_once(slot);
    o->vy = DIP_SPEED;
    PLATFORM_DIPPED(o)++;
}

/*
 * @routine 0A9C:32B SinkPairWhileStoodOn0A9C
 * WHAT IT DOES: Kind $3F: a pair of slots (the object and the one after it) that the player stands on. State 0 loads the record; the
 * first pair (start argument 0) records the events of both slots, is freed and plays its sound. In state 1, with the player standing on it and
 * not rising, the pair sinks a pixel a frame down to Y $A9 while the pair its start argument names rises a pixel and slot $2E shakes about
 * slot $2F's place, with sound $AB once (stopped when he steps off). In state 2 the first pair rises at speed 3 to Y $90; the other, once
 * freed, sinks while its partner rises, and with the player above Y $10 the stage goes on to its next step. From state 3 the pair springs back to
 * Y $90 with its second slot $A0 above, and dips once at Y speed $1C0 when the player lands on it at X $48 or more.
 * WAITS: no.
 */
void stage6_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        if (o->start_arg != 0)
            return;
        (void)record_object_event(slot);
        (void)record_object_event(slot + 1);
        PLATFORM_FREED(o)++;
        o->state++;
        stage6_mark_and_sound_ab(slot);
        break;
    case STATE_SINK:
        if (object_contact_with_player(slot, BOX_WIDTH, BOX_HEIGHT) && g.objects[0].vy >= 0 &&
            object_px_y_in_screen(o) < SINK_LIMIT) {
            sink_pair(slot);
            return;
        }
        if (SOUND_ON(o) != 0) {
            adpcm_stop();
            SOUND_ON(o) = 0;
        }
        break;
    case STATE_RISE:
        rise_pair(slot);
        break;
    default:
        rest_pair(slot);
        break;
    }
}

/*
 * @routine 0A9C:475 ShakeThenDropOnPair0A9C
 * WHAT IT DOES: Kind $43. State 0 loads the record. State 1 waits for a damaging hit, then shakes about the next slot's place for $18 frames;
 * after that it sits on it and falls (Y speed gains $28 a frame); coming within 8 pixels above the slot its start argument names it records
 * its event, steps that pair's state and byte D on, and the state of the pair that one names (recording the events of both pairs), then falls on
 * at Y speed 3 until it is below the screen (Y high byte set and Y low byte $80 or more) and is removed.
 * WAITS: no.
 */
void stage6_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *next = &g.objects[slot + 1];
    unsigned partner, after;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        if (o->hit_taken < DAMAGING_HIT)
            return;
        BLOCK_SHAKE(o) = SHAKE_FRAMES;
        o->state++;
        return;
    }
    if (o->state == 2) {                        /* shakes about the next slot's place, then sits on it */
        if (--BLOCK_SHAKE(o) != 0) {
            /* the low bytes alone (live screens) */
            object_set_px_x(o, (uint16_t)((object_px_x(o) & 0xFF00u) | (uint8_t)(stage6_random_minus_two_to_two() + object_px_x_in_screen(next))));
            object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | (uint8_t)(stage6_random_minus_two_to_two() + object_px_y_in_screen(next))));
            return;
        }
        o->state++;
        object_set_px_x(o, (uint16_t)((object_px_x(o) & 0xFF00u) | object_px_x_in_screen(next)));
        object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | object_px_y_in_screen(next)));
        return;
    }
    if (BLOCK_DROPPING(o) != 0) {               /* dropped: falls until it is off the bottom */
        object_apply_velocity(slot);
        if (object_y_screen(o) == 0 || (object_px_y_in_screen(o) & 0x80u) == 0)
            return;
        object_clear(slot);
        return;
    }
    o->vy = (int16_t)(o->vy + DROP_PULL);       /* falls with gravity until within 8 pixels of the pair */
    object_apply_velocity(slot);
    partner = o->start_arg;
    if (object_px_y_in_screen(&g.objects[partner]) >= object_px_y_in_screen(o) &&
        (uint8_t)(object_px_y_in_screen(&g.objects[partner]) - object_px_y_in_screen(o)) >= DROP_NEAR)
        return;
    BLOCK_DROPPING(o)++;
    (void)record_object_event(slot);
    g.objects[partner].state++;                 /* the pair it dropped on, and the pair that one names, step on */
    PLATFORM_FREED(&g.objects[partner])++;
    (void)record_object_event(partner);
    (void)record_object_event(partner + 1);
    after = g.objects[partner].start_arg;
    g.objects[after].state++;
    (void)record_object_event(after);
    (void)record_object_event(after + 1);
    o->vy = (int16_t)((o->vy & 0x00FF) | DROP_SPEED_HIGH << 8);       /* LIVE: the fraction is what the fall's gravity (DROP_PULL) added */
}

/*
 * @routine 0A9C:52F FallWhenSlotBeforeGone0A9C
 * WHAT IT DOES: Kind $44. State 0 loads the record with frame $11 and sprite set 6; later, with a Y speed (its high byte not zero) and the
 * slot before it empty, it stops the ADPCM voice the first time and moves by its speeds.
 * WAITS: no.
 */
void stage6_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = PICTURE_FRAME_44;
        o->sprite_set = PICTURE_SPRITE_SET;
        return;
    }
    if (step_whole(o->vy) == 0)
        return;
    if (g.objects[slot - 1].kind != 0)          /* the slot before is still there */
        return;
    if (FALL_ADPCM_STOPPED(o) == 0) {
        FALL_ADPCM_STOPPED(o)++;
        adpcm_stop();
    }
    object_apply_velocity(slot);
}

/*
 * @routine 0A9C:55B RiseToYInA0A9C
 * WHAT IT DOES: Moves the object by its Y speed, speeding it up by $40 a frame while it is below `target`; at or above that Y puts it there
 * and stops it, stopping the ADPCM voice if its sound mark is set.
 * WAITS: no.
 */
void stage6_rise_to_y_in_a(unsigned slot, uint8_t target)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) > target) {             /* still below: rise faster */
        o->vy = (int16_t)(o->vy - RISE_SPEED_STEP);
        return;
    }
    object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | target));       /* the low byte alone: the screen is the stage's (live) */
    o->vy = 0;
    if (SOUND_ON(o) != 0) {
        adpcm_stop();
        SOUND_ON(o) = 0;
    }
}

/*
 * @routine 0A9C:118 WaitForSlotThenFind0A9C
 * WHAT IT DOES: In substate 0 waits for the slot its start argument names to be empty, then counts its wait down from 0; when the count
 * runs out looks in slots $10 to $4F for a kind $C9 and keeps its slot as its start argument.
 * WAITS: no.
 */
void stage6_wait_for_slot_then_find(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        if (g.objects[o->start_arg].kind == 0) {
            o->start_arg = 0;
            FIND_WAIT(o) = 0;
            o->substate++;
        }
        return;
    }
    if (--FIND_WAIT(o) != 0)
        return;
    for (unsigned other = SLOT_FIRST_ENEMY; other < SLOT_END_SEARCH; other++) {
        if (g.objects[other].kind == KIND_WAITED_FOR) {
            o->start_arg = (uint8_t)other;
            o->substate = 0;
            return;
        }
    }
}

/*
 * @routine 0A9C:7FE FaceThePlayerInSomeStatesD
 * WHAT IT DOES: Turns the object to face the player in the states the table marks.
 * WAITS: no.
 */
void stage6_face_the_player_in_some_states(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage6_faces_player(o->state) == 0)
        return;
    o->facing_left = object_side_of_player(slot) & 0x01u;
}
