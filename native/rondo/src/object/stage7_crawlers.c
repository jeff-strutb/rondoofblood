/*
 * stage7_crawlers.c: zStage 7's fliers and crawlers (the record's enemies_stage07_temp.c and stage07_calls_c.c, sector 0BFC): the
 * flier that crosses from a screen edge swinging up and down (kind $34), the thrower of crawlers (kind $35), the crawler that
 * lunges, rises, walks to a wall and sinks (kind $36) and the pieces it breaks into (kind $37).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage7_tables.h"
#include "math/math.h"
#include "object/stage7.h"
#include "player/player.h"

/* ---- kind $34: the flier from a screen edge ---- */

/* The flier's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t swing;                      /* the angle of its swing, 2 a frame */
} Flier;
OBJECT_OWN_FITS(Flier);

static Flier *flier(Object *o) { return OBJECT_OWN(Flier, o); }
#define EDGE_LEFT_X 0xFFE0u             /* the place just off the left edge it starts at, and the one off the right */
#define EDGE_RIGHT_X 0x0120u
#define EDGE_SPEED 0x0140
#define FLIER_THROWN_UP ((int16_t)0xF000) /* its Y speed when it starts: thrown up */
#define FLIER_LOWEST_START 0x30         /* it starts no higher on the screen than this */
#define PLAYER_LEFT_THIRD 0x40          /* the player's X low byte below which it comes from the right */
#define PLAYER_RIGHT_QUARTER 0xC0       /* and from which it comes from the left */
#define SWING_STEP 2
#define SCROLL_NEAR_END_LOW 0xE0

/*
 * @routine 0BFC:141 ScrollNotAtRightEnd
 * WHAT IT DOES: Whether the scroll has not come to the right end of the level: true while the stage's sections still run on, or
 * two or more screens remain, or one remains and the scroll's low byte is below $E0.
 */
static bool scroll_not_at_right_end(void)
{
    uint8_t left;

    if (g.section_index != 0)
        return true;
    left = (uint8_t)(scroll_limit_screen(g.scroll_x_max) - g.x_hi_screen[0]);
    if (left >= 2)
        return true;
    if (left == 0)
        return false;
    return scroll_px_in_screen(g.scroll_x[0]) < SCROLL_NEAR_END_LOW;
}

/*
 * @routine 0BFC:15F StartFromScreenEdgeByScroll
 * WHAT IT DOES: Loads the record and puts the flier at an edge of the screen heading across: at the left edge, facing left, when
 * the player is on the right quarter of his screen, or between when the scroll has come to its end or he faces left; else at the
 * right edge. Its Y is the player's, thrown up and moved once, and it starts no higher than $30 on the screen.
 */
static void start_from_screen_edge(unsigned slot, Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t player_x = object_px_x_in_screen(player);
    bool left = false;

    (void)object_load_record(slot);
    if (player_x >= PLAYER_LEFT_THIRD)
        left = player_x >= PLAYER_RIGHT_QUARTER || !scroll_not_at_right_end() || player->facing_left != 0;
    if (left) {
        o->facing_left = 1;
        object_set_px_x(o, EDGE_LEFT_X);
        o->vx = EDGE_SPEED;
    } else {
        object_set_px_x(o, EDGE_RIGHT_X);
        o->vx = -EDGE_SPEED;
    }
    object_set_px_y(o, object_px_y(player));
    o->vy = FLIER_THROWN_UP;            /* the slot started empty: vy 0 before this */
    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(player) < FLIER_LOWEST_START)
        object_set_px_y_in_screen(o, FLIER_LOWEST_START);
}

/*
 * @routine 0BFC:1C6 SwingOnCosine
 * WHAT IT DOES: Plays its list, takes the cosine of its swing as its Y speed (at most a pixel a frame), moves, and turns its swing
 * on by 2.
 */
static void swing_on_cosine(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage7_list(STAGE7_LIST_SWING));
    o->vy = scale_by_cosine(flier(o)->swing, 0x0100);
    object_apply_velocity(slot);
    flier(o)->swing = (uint8_t)(flier(o)->swing + SWING_STEP);
}

/*
 * @routine 0BFC:12B JumpByStateTable0BFC12B
 * WHAT IT DOES: Kind $34. State 0 starts it at a screen edge; 1 swings across.
 */
void stage7_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: start_from_screen_edge(slot, o); break;
    case 1: swing_on_cosine(slot, o); break;
    default: stage7_past_the_table("stage7_kind_34", o->state, 2); break;   /* the table at $B93D has 2 entries */
    }
}

/* ---- kind $35: the thrower of crawlers ---- */

#define KIND_CRAWLER 0x36
#define CRAWLER_FIRST_SLOT 0x1C
#define CRAWLER_END_SLOT 0x20

/* The crawler spawner's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* its frames to the next crawler */
} CrawlerSpawner;
OBJECT_OWN_FITS(CrawlerSpawner);

/*
 * @routine 0BFC:1FF CountTimerPairDownThenSpawn36
 * @routine 0BFC:247 RemoveFirstFreeSlotFrom1C
 * WHAT IT DOES: Kind $35. In state 0 loads its record; then counts its wait down, and at 0 starts a crawler (kind $36) in the
 * first free slot from $1C to $1F and takes a wait picked by the player's distance sum.
 */
void stage7_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];
    CrawlerSpawner *s = OBJECT_OWN(CrawlerSpawner, o);
    int crawler;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    crawler = object_find_free(CRAWLER_FIRST_SLOT, CRAWLER_END_SLOT);
    if (crawler < 0)
        return;
    object_start_at_place(KIND_CRAWLER, slot, (unsigned)crawler);
    s->wait = stage7_thrower_wait(object_player_distance_sum_far_from(slot, OBJECT_FAR_AWAY_CARRIED));
}

/* ---- kind $36: the crawler, and kind $37: its pieces ---- */

/* A crawler piece's own state, which the crawler sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* 0 to 7: its row of starts */
} CrawlerPiece;
OBJECT_OWN_FITS(CrawlerPiece);
#define KIND_CRAWLER_PIECE 0x37
#define CRAWLER_PIECES 8
#define PIECE_FIRST_SLOT 0x30
#define PIECE_END_SLOT 0x40
#define STATE_BROKEN 4
#define CRAWLER_TOO_NEAR 0x18           /* a crawler this near the player along X goes at once */
#define CRAWLER_RISEN_DAMAGE 2          /* its record bytes once it has risen */
#define CRAWLER_RISEN_POINTS 0x0E
#define PROBE_WALLS 0x22u               /* the request: walls, pushed out of them */
#define PROBE_HEIGHT_CRAWLER 4
#define KIND_FADED 0x9C

/*
 * @routine 0BFC:291 SpawnEightPiecesType37
 * @routine 0BFC:27C SpawnPiecesWhenFlaggedHit
 * WHAT IT DOES: Once it has started and is beaten (hit status bit 7), breaks into eight pieces (kind $37) in free slots from $30,
 * each with its number, and goes to state 4.
 */
static void break_when_beaten(unsigned slot, Object *o)
{
    if (o->state == 0 || (o->hit_status & 0x80u) == 0)
        return;
    for (unsigned piece = 0; piece < CRAWLER_PIECES; piece++) {
        int to;

        to = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);
        if (to < 0)
            break;
        object_start_at_place(KIND_CRAWLER_PIECE, slot, (unsigned)to);
        OBJECT_OWN(CrawlerPiece, &g.objects[to])->number = (uint8_t)piece;
    }
    o->state = STATE_BROKEN;
}

/*
 * @routine 0BFC:2AB SetHitboxSizeFromFrame
 * WHAT IT DOES: Its hit box's half sizes from a table by its frame; frame 0 has none.
 */
static void hitbox_size_from_frame(Object *o)
{
    if (o->frame == 0) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    o->hitbox_half_w = stage7_crawler_half_width(o->frame);
    o->hitbox_half_h = stage7_crawler_half_height(o->frame);
}

/*
 * @routine 0BFC:2E3 StartAtRandomSpeedTowardPlayer
 * WHAT IT DOES: Loads the record and lunges along X at a speed picked by the player's distance sum; too near the player it goes;
 * otherwise it takes a walking speed picked by the sum and faces the player's side, its speed turned to match.
 */
static void start_toward_player(unsigned slot, Object *o)
{
    bool flag = object_load_record(slot);

    o->vx = stage7_crawler_lunge(object_player_distance_sum_far_from(slot, flag ? OBJECT_FAR_AWAY_CARRIED : OBJECT_FAR_AWAY));   /* an empty slot: vx 0 before this */
    object_apply_velocity_x(slot);
    if (object_distance_x(slot).distance < CRAWLER_TOO_NEAR) {
        object_clear(slot);
        return;
    }
    o->vx = stage7_crawler_walk_speed(object_player_distance_sum_far_from(slot, OBJECT_FAR_AWAY_CARRIED));
    o->facing_left = object_left_of_player(slot);
    if (o->facing_left)
        object_negate_velocity_x(slot);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0BFC:25A PiecesBoxThenByState0BFC
 * @routine 0BFC:330 AnimateThenFrameRecord
 * @routine 0BFC:358 WalkUntilProbeBit1_0BFC
 * @routine 0BFC:395 AnimateThenRemove
 * @routine 0BFC:3B3 ChangeToType9C
 * WHAT IT DOES: Kind $36. Breaks into pieces when beaten and sizes its hit box by frame; then by state: 0 lunges toward the player,
 * 1 rises (then its record bytes are 2 and $0E), 2 walks until a wall (then state 3 afresh), 3 sinks and goes, 4 becomes kind
 * $9C, 5 nothing.
 */
void stage7_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];

    break_when_beaten(slot, o);
    hitbox_size_from_frame(o);
    switch (o->state) {
    case 0:
        start_toward_player(slot, o);
        break;
    case 1:
        if (object_play_list(slot, stage7_list(STAGE7_LIST_CRAWLER_RISE)) == FRAME_LIST_ENDED) {
            o->touch_hit = CRAWLER_RISEN_DAMAGE;
            o->touch_value = CRAWLER_RISEN_POINTS;
            o->state++;
        }
        break;
    case 2:
        (void)object_play_list(slot, stage7_list(STAGE7_LIST_CRAWLER_WALK));
        object_apply_velocity_x(slot);
        if (object_probe_terrain(PROBE_WALLS, slot, PROBE_HEIGHT_CRAWLER, PROBE_LOOK_PLAIN) & PROBE_WALL) {
            o->touch_hit = 0;
            o->touch_value = 0;
            restart_animation(o);
            o->substate = 0;
            o->state = 3;
        }
        break;
    case 3:
        if (object_play_list(slot, stage7_list(STAGE7_LIST_CRAWLER_SINK)) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    case STATE_BROKEN:
        o->kind = KIND_FADED;
        o->state = 0;
        break;
    default:
        stage7_past_the_table("stage7_kind_36", o->state, 5);   /* the table at $BA72 has 5 entries (states 0 to 4) */
        break;
    }
}

/*
 * @routine 0BFC:3BC StartWithRecordTableRow
 * @routine 0BFC:435 FallAndLeaveWhenLow
 * WHAT IT DOES: Kind $37. In state 0 loads the record and takes its piece's row: a first rise, moved once, its frame and its X and
 * Y speeds; later it falls and goes once it is off its first screen down.
 */
void stage7_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7PieceStart start;

    if (o->state != 0) {
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        if (object_y_screen(o) != 0)
            object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    start = stage7_crawler_piece(OBJECT_OWN(CrawlerPiece, o)->number);
    o->vy = start.rise;                 /* state 0 of an empty slot: vy 0 before this */
    object_apply_velocity_y(slot);
    o->frame = start.frame;
    o->vx = start.vx;
    o->vy = start.vy;
}
