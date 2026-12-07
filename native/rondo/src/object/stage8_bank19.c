/*
 * stage8_bank19.c: stage 8's objects whose code lies in the stage's bank $19 (the record's sector 0D2D; the objects' overlay's stubs
 * at $AC35, $AC60 and $AC6C map it at $C000 and call in). Kinds $43 and $44 are a swinging chain: the head ($43) starts seven links
 * (kind $44, as $C4) in the seven slots below it, which drop into a line, then each follows the link below it at its angle while the
 * angle swings by a cosine. Kind $5F is a hidden item: the player standing still at it (or kneeling, by its record) long enough makes
 * it rise out of the ground and become an item.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/stage8.h"
#include "system/progress.h"

/* ---- kinds $43 and $44, the swinging chain ---- */

#define KIND_LINK 0xC4                  /* a link (kind $44) as the head starts it and the links look for it */
#define LINKS 7
#define HEAD_LINK 7                     /* the head's index; the bottom link's is 0 */
#define HEAD_HITBOX 0x82
#define FIRST_ANGLE 0x4000              /* $40 whole, as the angle starts and comes back to after each swing */
#define HEAD_SWING_SPEED 0x1000         /* 8.8 pixels a frame at which the head moves along its angle */
#define LINK_SWING_SPEED 0x0800
#define PHASE_STEP 2
#define LEAVE_RIGHT_LOW 0x60            /* the bottom link goes once past X $160, or below -$60 */
#define LEAVE_LEFT_LOW 0xA0

enum { CHAIN_START, CHAIN_FOLLOW, CHAIN_SWING };

/* A link's (and the head's) own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t angle;                     /* 8.8: the whole part is the angle it moves along */
    uint8_t phase;                      /* the swing's phase, whose cosine moves the angle */
    uint8_t link;                       /* 0 the bottom link to 7 the head */
    uint8_t wait;                       /* frames it follows before it swings */
} Stage8Chain;
OBJECT_OWN_FITS(Stage8Chain);

static Stage8Chain *chain(Object *o) { return OBJECT_OWN(Stage8Chain, o); }

/*
 * @routine 0D2D:448 FollowLinkAtAngle0D2D
 * WHAT IT DOES: Above the bottom link, at the place of the link below, moves along its angle at the speed its index gives; counts its
 * wait down and swings at 0.
 */
static void follow(unsigned slot, Object *o)
{
    Stage8Chain *c = chain(o);

    if (c->link != 0) {
        object_copy_place(slot - 1u, slot);
        object_set_velocity_from_angle(o, (uint8_t)(c->angle >> 8), stage8_chain_follow_speed(c->link));
        object_apply_velocity(slot);
    }
    if (--c->wait == 0)
        o->state++;
}

/*
 * @routine 0D2D:493 MoveAndSwingByCosine0D2D
 * WHAT IT DOES: Moves by its speed; its angle moves by the cosine of its phase times the swing its start argument gives, and its
 * phase steps by 2; when the phase comes round to 0 the angle is $40 again.
 */
static void move_and_swing(unsigned slot, Object *o)
{
    Stage8Chain *c = chain(o);

    object_apply_velocity(slot);
    c->angle = (uint16_t)(c->angle + scale_by_cosine(c->phase, stage8_chain_swing(o->start_arg)));
    c->phase = (uint8_t)(c->phase + PHASE_STEP);
    if (c->phase == 0)
        c->angle = FIRST_ANGLE;
}

/* At the place of the link below, moving along its angle at `speed`, and swinging; it goes when the slot below holds no link. */
static void swing_on_link_below(unsigned slot, Object *o, uint16_t speed)
{
    if (g.objects[slot - 1u].kind != KIND_LINK) {
        object_clear(slot);
        return;
    }
    object_copy_place(slot - 1u, slot);
    object_set_velocity_from_angle(o, (uint8_t)(chain(o)->angle >> 8), speed);
    move_and_swing(slot, o);
}

/*
 * @routine 0D2D:3CF ActByState0D2D_3CF
 * @routine 0D2D:3E7 StartSevenLinks0D2D
 * @routine 0D2D:477 SwingLinkByCosine0D2D
 * WHAT IT DOES: Kind $43, the chain's head. 0: loads its record, hit box $82, angle $40, index 7, and starts seven links (kind $C4)
 * at its place in the seven slots below it, numbered 0 to 6 with its start argument; its wait by its start argument. 1: follows.
 * 2: swings on the link below at $10 pixels a frame.
 */
void stage8_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Chain *c = chain(o);

    switch (o->state) {
    case CHAIN_START:
        (void)object_load_record(slot);
        o->hitbox_on = HEAD_HITBOX;
        c->angle = FIRST_ANGLE;         /* the slot started empty: the angle's fraction was 0 */
        c->link = HEAD_LINK;
        for (unsigned n = 0; n < LINKS; n++) {
            unsigned to = slot - LINKS + n;

            object_clear(to);
            object_start_at_place(KIND_LINK, slot, to);
            g.objects[to].start_arg = o->start_arg;
            chain(&g.objects[to])->link = (uint8_t)n;
        }
        c->wait = stage8_chain_wait(o->start_arg, c->link);
        break;
    case CHAIN_FOLLOW: follow(slot, o); break;
    case CHAIN_SWING: swing_on_link_below(slot, o, HEAD_SWING_SPEED); break;
    default: stage8_stop("kind $43 (ActByState0D2D_3CF)", "state", o->state, 3); break;
    }
}

/*
 * @routine 0D2D:4D6 ActByState0D2D_4D6
 * @routine 0D2D:4EE StartLinkByIndex0D2D
 * @routine 0D2D:51B FollowLinkOrLeaveScreen0D2D
 * WHAT IT DOES: Kind $44, a link. 0: loads its record, angle $40, drops once by the Y speed its index gives, its wait by its start
 * argument and index. 1: follows. 2: the bottom link stays, going once it is past X $160 or below -$60; the others swing on the link
 * below at 8 pixels a frame.
 */
void stage8_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Chain *c = chain(o);

    switch (o->state) {
    case CHAIN_START:
        (void)object_load_record(slot);
        c->angle = FIRST_ANGLE;         /* object_clear emptied the slot and the head wrote only the start argument: fraction 0 */
        o->vy = stage8_chain_drop(c->link);   /* vy was 0 */
        object_apply_velocity_y(slot);
        c->wait = stage8_chain_wait(o->start_arg, c->link);
        break;
    case CHAIN_FOLLOW: follow(slot, o); break;
    case CHAIN_SWING:
        if (c->link != 0) {
            swing_on_link_below(slot, o, LINK_SWING_SPEED);
            break;
        }
        if (object_x_screen(o) == 0)
            break;
        if (object_px_x_signed(o) >= 0) {
            if (object_px_x_in_screen(o) >= LEAVE_RIGHT_LOW)
                object_clear(slot);
        } else if (object_px_x_in_screen(o) < LEAVE_LEFT_LOW) {
            object_clear(slot);
        }
        break;
    default:
        stage8_stop("kind $44 (ActByState0D2D_4D6)", "state", o->state, 3);
    }
}

/* ---- kind $5F, the hidden item ---- */

#define HIDDEN_SPRITE_SET 3
#define HIDDEN_HEALTH 0x80
#define HIDDEN_OTHER_RECORD 5           /* the record five on: the item kept for a player who may not have the first */
#define RISE_SOUND 0x3A
#define PLAYER_STANDING 0
#define PLAYER_KNEELING 2
#define FIRST_DAMAGING_HIT 5

/* Its own state: the frames the player must stay, and the frames left (then of its rise). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t left;
} Stage8Hidden;
OBJECT_OWN_FITS(Stage8Hidden);

/*
 * @routine 0D2D:29C SetUpByStartArg0D2D
 * WHAT IT DOES: Sprite set 3, hit box on, health $80, and on. Its record is its start argument five on, unless the player is
 * Richter and the item in his hand has the key of the record's item; then its hit box and its wait by the record.
 */
static void set_up(Object *o)
{
    Stage8Hidden *h = OBJECT_OWN(Stage8Hidden, o);
    Stage8HiddenRecord r;
    bool other = true;

    o->sprite_set = HIDDEN_SPRITE_SET;
    o->hitbox_on = 1;
    o->health = HIDDEN_HEALTH;
    o->state++;
    if (g.character == 0)
        other = stage8_hidden_key_of_item(g.item_in_hand) == stage8_hidden_record(o->start_arg).kind;
    if (other)
        o->start_arg = (uint8_t)(o->start_arg + HIDDEN_OTHER_RECORD);
    r = stage8_hidden_record(o->start_arg);
    o->hitbox_half_w = r.half_w;
    o->hitbox_half_h = r.half_h;
    o->hitbox_dx = r.dx;
    o->hitbox_dy = r.dy;
    h->wait = r.wait;
    h->left = r.wait;
}

/*
 * @routine 0D2D:37D HitRoutineByArg0D2D
 * @routine 0D2D:3C0 CheckPlayerStillNoPad0D2D
 * @routine 0D2D:3BE ReturnCarryClear0D2D
 * (and the check at $C39D the record leaves out: its table sends records 10 to 19 there)
 * WHAT IT DOES: Its invulnerability cleared; true when it was touched this frame (a hit of 1 to 4) with the player as its record
 * wants him: standing (state 0) with nothing on the pad, or kneeling (state 2).
 */
static bool player_waits_at(Object *o)
{
    const Object *player = &g.objects[0];

    o->invuln_timer = 0;
    if (o->hit_taken == 0 || o->hit_taken >= FIRST_DAMAGING_HIT)
        return false;
    if (stage8_hidden_record(o->start_arg).kneel)
        return player->state == PLAYER_KNEELING;
    return player->state == PLAYER_STANDING && g.pad_held == 0;
}

/*
 * @routine 0D2D:284 ActByState0D2D_284
 * @routine 0D2D:2F4 CountDownOnHitResult0D2D
 * @routine 0D2D:30D ActByArg0D2D
 * @routine 0D2D:31F ActBySubstate0D2D
 * @routine 0D2D:335 FrameAndTimerByArgSound0D2D
 * @routine 0D2D:34D RiseThenBecomeKind0D2D
 * WHAT IT DOES: Kind $5F. 0: sets up. 1: while the player waits at it as its record wants, counts down; else starts the count again;
 * at the end goes on. 2: shows its frame and sounds $3A, then rises a pixel a frame for the frames its record gives, records its event
 * and becomes the item its record names (state 0, no hit box offsets, no Y speed).
 */
void stage8_kind_5f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Hidden *h = OBJECT_OWN(Stage8Hidden, o);
    Stage8HiddenRecord r;

    switch (o->state) {
    case 0:
        set_up(o);
        break;
    case 1:
        if (!player_waits_at(o)) {
            h->left = h->wait;
            break;
        }
        if (h->left != 0)
            h->left--;
        else
            o->state++;
        break;
    case 2:
        r = stage8_hidden_record(o->start_arg);
        if (o->substate == 0) {
            o->frame = r.frame;
            h->left = r.rise;
            sound_play(RISE_SOUND);
            o->substate++;
            break;
        }
        if (o->substate != 1)
            break;
        /* kind $DF is placed by stage 8's stream at Y $C8 (across $2C8 in mode-0 sections at camera Y $200: no Y scroll) and rises
           $12 pixels (every record its start arguments reach, 0 to $13, says $12): the pixel never wraps, so the low-byte step is the
           whole position one pixel up */
        o->y = (o->y - 0x100u) & OBJ_POS_MASK;
        if (--h->left != 0)
            break;
        (void)record_object_event(slot);
        o->kind = r.kind;
        o->state = 0;
        o->substate = 0;
        o->hitbox_dx = 0;
        o->hitbox_dy = 0;
        o->vy = 0;
        break;
    default:
        stage8_stop("kind $5F (ActByState0D2D_284)", "state", o->state, 3);
    }
}
