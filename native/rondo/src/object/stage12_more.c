/*
 * stage12_more.c: stage 12's kinds $23 (the arena's start), $25 (the thrower), $27 (the boss rush's sequencer), $34 (the platforms
 * that rise and carry the player) and $35 (the spinning shots). Written from the assembly
 * (asm/rondo/object: jump_tables_b.s, calls_b*.s, stage0c_objects_c.s).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage12_more_tables.h"
#include "math/math.h"
#include "object/contact.h"
#include "object/stage12_more.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/save.h"
#include "system/tile_script.h"

#define FREE_FIRST 0x30u                /* the free slots the kinds start things in: $30 to $3F */
#define FREE_END 0x40u
#define LEADER_SLOT 0x10u               /* the slot the rush starts each boss in */
#define KIND_THROWN_PIECE 0x9Eu

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- kind $23: the arena's start ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames to wait before it fires */
} Stage12Arena;
OBJECT_OWN_FITS(Stage12Arena);

#define ARENA_HOLD_FRAMES 3u            /* the player's pad is held three frames at a time, with nothing pressed */
#define ARENA_START_POSE 2
#define ARENA_SCREEN 3u                 /* the scroll's screen it waits for */
#define ARENA_SCROLL_LIMIT 0x0380u      /* the scroll's limit along X while it holds */
#define ARENA_THROW_STEP 9u             /* the animation step the thrown kind starts at */
#define ARENA_THROWN_SLOT 0x50u
#define ARENA_THROWN_KIND 0x25u
#define ARENA_FIRE_WAIT 0x40u
#define ARENA_SPAWN_SLOT 0x40u
#define ARENA_SPAWN_KIND 0x27u
#define ARENA_SPLASH_KIND 0x26u
#define ARENA_SCRIPT_SLOT 5u
#define ARENA_SCRIPT 0x86u
#define ARENA_SOUND 0x72u
#define ARENA_RISE_VY (-0x0080)

/*
 * @routine 12DB:13C WaitForScreen3_12DB
 * WHAT IT DOES: State 1. The player's pad is held (3 frames, nothing pressed) and his start pose is 2 while its list plays; on the
 * scroll's screen 3 its event is recorded, its animation starts over and it goes on a state.
 * WAITS: no.
 */
static void arena_wait(unsigned slot, Object *o)
{
    player_force_pad(ARENA_HOLD_FRAMES, 0);
    g.start_pose = ARENA_START_POSE;
    (void)object_play_list(slot, stage12_arena_hold_list());
    if (g.x_hi_screen[0] < ARENA_SCREEN)
        return;
    (void)record_object_event(slot);
    restart_animation(o);
    o->state++;
}

/*
 * @routine 12DB:16D HoldThenShoot12DB
 * WHAT IT DOES: State 2. The player's pad is held and his start pose is 2, and the scroll's limit is $0380 along X. Its list plays;
 * when the frame changes to step 9 it starts a kind $25 in slot $50 (cleared first) at its place; at the list's end its animation
 * starts over, its wait is $40 and it goes on a state.
 * WAITS: no.
 */
static void arena_shoot(unsigned slot, Object *o)
{
    Stage12Arena *a = OBJECT_OWN(Stage12Arena, o);
    FrameStep step;

    player_force_pad(ARENA_HOLD_FRAMES, 0);
    g.start_pose = ARENA_START_POSE;
    g.scroll_x_max = ARENA_SCROLL_LIMIT;
    step = object_play_list(slot, stage12_arena_shoot_list());
    if (step == FRAME_LIST_ENDED) {
        restart_animation(o);
        a->wait = ARENA_FIRE_WAIT;
        o->state++;
        return;
    }
    if (step != FRAME_CHANGED || o->anim_step != ARENA_THROW_STEP)
        return;
    object_clear(ARENA_THROWN_SLOT);
    object_start_at_place(ARENA_THROWN_KIND, slot, ARENA_THROWN_SLOT);
}

/*
 * @routine 12DB:297 SpawnOnOddFrames12DB
 * WHAT IT DOES: On every other frame (the wave counter's bit 0 clear) a kind $26 (the splash) in the first free slot from $30, at its
 * place.
 * WAITS: no.
 */
static void arena_splash(unsigned slot)
{
    int to;

    if ((g.wave_counter & 0x01u) != 0)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(ARENA_SPLASH_KIND, slot, (unsigned)to);
}

/*
 * @routine 12DB:25E CountThenFire12DB
 * WHAT IT DOES: State 3. Its list plays and a splash starts every other frame; its wait counts down, and at zero script $86 starts in
 * slot 5, a kind $27 starts in slot $40 (cleared first) at its place, sound $72 plays, it rises at $FF80 and goes on a state.
 * WAITS: no.
 */
static void arena_fire(unsigned slot, Object *o)
{
    Stage12Arena *a = OBJECT_OWN(Stage12Arena, o);

    (void)object_play_list(slot, stage12_arena_hold_list());
    arena_splash(slot);
    if (--a->wait != 0)
        return;
    script_slot_start(ARENA_SCRIPT_SLOT, 1, ARENA_SCRIPT);
    object_clear(ARENA_SPAWN_SLOT);
    object_start_at_place(ARENA_SPAWN_KIND, slot, ARENA_SPAWN_SLOT);
    sound_play(ARENA_SOUND);
    o->vy = ARENA_RISE_VY;
    o->state++;
}

/*
 * @routine 12DB:120 JumpByStateTable12DB120
 * @routine 12DB:2A8 MoveY12DB_2A8
 * WHAT IT DOES: Kind $23. State 0 loads its record ($40D2); 1 waits for the scroll's screen 3; 2 holds the player and shoots; 3
 * counts, splashing, and fires; 4 (12DB:2A8) moves along Y.
 * WAITS: no.
 */
void stage12_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: arena_wait(slot, o); break;
    case 2: arena_shoot(slot, o); break;
    case 3: arena_fire(slot, o); break;
    case 4: object_apply_velocity_y(slot); break;
    default: stage12_stop_unhandled("stage12_kind_23 (JumpByStateTable12DB120)", "state", o->state, 4);
    }
}

/* ---- kind $25: the thrower ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it circles by, opening to $8E */
    uint8_t wait;                       /* place 1 (work_e): frames to wait, and later the count its throws are taken from */
} Stage12Thrower;
OBJECT_OWN_FITS(Stage12Thrower);

#define THROWER_SCRIPT 0x8Au
#define THROWER_RISE_VY (-0x2000)         /* a step up of $20 whole pixels */
#define THROWER_FIRST_WAIT 0x20u
#define THROWER_SOUND 0x73u
#define THROWER_ANGLE_TOP 0x8Eu
#define THROWER_ANGLE_STEP 3u
#define THROWER_SPEED 0x0380u
#define THROWER_LEFT_EDGE 0x10u         /* it has left when its X is on the first screen and under this */
#define THROWER_SECOND_WAIT 0x80u
#define THROWER_Y 0x50u
#define THROWER_END_SCRIPT 7u
#define THROWN_COUNT_MASK 0x3Fu
#define THROWN_ENTRIES 8u
#define THROWN_SOUND 0x15u

/*
 * @routine 12DB:2C6 LoadRiseAndScript12DB
 * WHAT IT DOES: State 0. Its record, a step up of $20 whole pixels (the Y speed $E000 as 8.8, moved by), then no speed in either axis,
 * script $8A in slot 5 and a wait of $20.
 * WAITS: no.
 */
static void thrower_load(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->vy = THROWER_RISE_VY;
    object_apply_velocity_y(slot);
    o->vx = 0;
    o->vy = 0;
    script_slot_start(5, 1, THROWER_SCRIPT);
    OBJECT_OWN(Stage12Thrower, o)->wait = THROWER_FIRST_WAIT;
}

/*
 * @routine 12DB:2E6 CountThenSound73_12DB
 * WHAT IT DOES: State 1. Its wait counts down; at zero sound $73 and it goes on a state.
 * WAITS: no.
 */
static void thrower_count(Object *o)
{
    if (--OBJECT_OWN(Stage12Thrower, o)->wait != 0)
        return;
    sound_play(THROWER_SOUND);
    o->state++;
}

/*
 * @routine 12DB:2F4 SpiralDown12DB
 * WHAT IT DOES: State 2. Its angle opens by 3 a frame while under $8E; it flies at that angle at $0380 with its Y speed halved (the
 * sign kept). Once it is on the first screen under $10 along X its frame is 0, its Y is $50, its wait $80 and it goes on a state.
 * WAITS: no.
 */
static void thrower_spiral(unsigned slot, Object *o)
{
    Stage12Thrower *t = OBJECT_OWN(Stage12Thrower, o);

    if (t->angle < THROWER_ANGLE_TOP)
        t->angle = (uint8_t)(t->angle + THROWER_ANGLE_STEP);
    object_set_velocity_from_angle(o, t->angle, THROWER_SPEED);
    o->vy = (int16_t)(o->vy >> 1);
    object_apply_velocity(slot);
    if (object_px_x(o) >= THROWER_LEFT_EDGE)
        return;
    o->frame = 0;
    /* B: the original wrote the Y's low byte alone. The Y screen byte is the thrower's run-time one: its flight (sine table, angle opening
       $03 a frame to $8E) keeps Y on screen 0 for its first 198 frames and the stop comes sooner when the scroll is still, but how soon
       follows the player's X scroll, which the code does not bound; so the screen and the fraction are kept as the original kept them. */
    object_set_px_y_in_screen(o, THROWER_Y);
    t->wait = THROWER_SECOND_WAIT;
    o->state++;
}

/*
 * @routine 12DB:33C ThrowWhileCounting12DB
 * WHAT IT DOES: State 3. Its wait counts down; at zero tile script 7 is drawn and it goes. Otherwise, when the wait's low six bits
 * are the first of the table's eight counts they equal, a kind $9E in the first free slot from $30 at its place, sound $15, and that
 * piece's speeds' high bytes the table's pair for the count, moved by.
 * WAITS: no.
 */
static void thrower_throw(unsigned slot, Object *o)
{
    Stage12Thrower *t = OBJECT_OWN(Stage12Thrower, o);
    unsigned entry;
    int to;

    if (--t->wait == 0) {
        draw_tile_script(o, THROWER_END_SCRIPT, 0);
        object_clear(slot);
        return;
    }
    for (entry = 0; entry < THROWN_ENTRIES; entry++) {
        if ((t->wait & THROWN_COUNT_MASK) == stage12_toss_count(entry))
            break;
    }
    if (entry == THROWN_ENTRIES)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_THROWN_PIECE, slot, (unsigned)to);
    sound_play(THROWN_SOUND);
    g.objects[to].vx = stage12_toss_vx(entry);
    g.objects[to].vy = stage12_toss_vy(entry);
    object_apply_velocity((unsigned)to);
}

/*
 * @routine 12DB:2AC JumpByStateTable12DB2AC
 * WHAT IT DOES: Kind $25. State 0 loads and rises, 1 counts, 2 spirals in, 3 throws pieces.
 * WAITS: no.
 */
void stage12_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: thrower_load(slot, o); break;
    case 1: thrower_count(o); break;
    case 2: thrower_spiral(slot, o); break;
    case 3: thrower_throw(slot, o); break;
    default: stage12_stop_unhandled("stage12_kind_25 (JumpByStateTable12DB2AC)", "state", o->state, 3);
    }
}

/* ---- kind $27: the boss rush's sequencer ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d) */
} Stage12Rush;
OBJECT_OWN_FITS(Stage12Rush);

#define RUSH_FIRST_WAIT 0xA0u
#define RUSH_CUE_SOUND 0x47u
#define RUSH_CUE_SCRIPT 0x87u
#define RUSH_CUE_WAIT 0xB4u
#define RUSH_LAST_BOSS 4u               /* the number it starts the last boss at ($2092 is 4) */
#define RUSH_LAST_PAD_FRAMES 0x80u      /* the player is held with the pad $10 for the last boss */
#define RUSH_LAST_PAD 0x10u
#define RUSH_START_SOUND 0x74u
#define RUSH_START_SCRIPT 0x88u
#define RUSH_ARENA_SLOT 3u
#define RUSH_BOSS_SCRIPT_SLOT 8u
#define RUSH_BOSS_GAUGE 0x04u           /* g.stage_flags bit 2: the boss gauge runs */
#define RUSH_LAST_STATE 5u
#define RUSH_BOSS_GONE_WAIT 0x50u
#define RUSH_NEXT_SCRIPT 0x86u
#define RUSH_NEXT_CHANNEL 1u
#define RUSH_NEXT_LIST 0xA9u
#define RUSH_NEXT_WAIT 0x60u
#define RUSH_END_PAD_FRAMES 4u
#define RUSH_END_PAD 0x10u
#define RUSH_MODE_EVENT 0x01u           /* g.mode_events bit 0 */
#define RUSH_SCRIPT_KEPT 5u             /* the kind of script slot 3 while the end's script still runs */

/*
 * @routine 12DA:7B1 LoadClearFlagWait12DA
 * WHAT IT DOES: State 0. Its record, the boss number ($2092) 0 and a wait of $A0.
 * WAITS: no.
 */
static void rush_load(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    g.boss_beaten = 0;
    OBJECT_OWN(Stage12Rush, o)->wait = RUSH_FIRST_WAIT;
}

/*
 * @routine 12DA:7BC SoundScriptEvery180_12DA
 * WHAT IT DOES: State 1. Its wait counts down; at zero sound $47, script $87 in slot 5, a wait of $B4 and on a state.
 * WAITS: no.
 */
static void rush_cue(Object *o)
{
    Stage12Rush *r = OBJECT_OWN(Stage12Rush, o);

    if (--r->wait != 0)
        return;
    sound_play(RUSH_CUE_SOUND);
    script_slot_start(5, 1, RUSH_CUE_SCRIPT);
    r->wait = RUSH_CUE_WAIT;
    o->state++;
}

/*
 * @routine 12DA:7D8 StartSlot16KindByField92_12DA
 * WHAT IT DOES: State 2. With the boss number ($2092) 4 the player is held with the pad $10 for $80 frames. The wait counts down;
 * at zero the ADPCM the table gives for the boss number (plus the character; none for 0) is loaded, sound $74 plays, script $88
 * starts in slot 5, script 0 in slot 3 as the sole one, the boss's own script (if the table has one) in slot 8, the boss gauge
 * runs, slot $10 is cleared and the boss the table names starts there at its place; with the boss number 4 or more it goes to state
 * 5, else on a state.
 * WAITS: no.
 */
static void rush_start_boss(unsigned slot, Object *o)
{
    Stage12Rush *r = OBJECT_OWN(Stage12Rush, o);
    unsigned boss = g.boss_beaten;
    uint8_t adpcm;
    uint8_t script;

    if (boss == RUSH_LAST_BOSS)
        player_force_pad(RUSH_LAST_PAD_FRAMES, RUSH_LAST_PAD);
    if (--r->wait != 0)
        return;
    adpcm = stage12_rush_adpcm(boss);
    if (adpcm != 0)
        adpcm_load((uint8_t)(adpcm + g.character));
    sound_play(RUSH_START_SOUND);
    script_slot_start(5, 1, RUSH_START_SCRIPT);
    (void)script_slot_start_sole(RUSH_ARENA_SLOT, 0);
    script = stage12_rush_script(boss);
    if (script != 0)
        script_slot_start(RUSH_BOSS_SCRIPT_SLOT, 1, script);
    g.stage_flags |= RUSH_BOSS_GAUGE;
    object_clear(LEADER_SLOT);
    object_start_at_place(stage12_rush_kind(boss), slot, LEADER_SLOT);
    if (g.boss_beaten >= RUSH_LAST_BOSS)
        o->state = RUSH_LAST_STATE;
    else
        o->state++;
}

#define RUSH_MARK_BYTES 8u              /* the attribute buffer's bytes $2C to $33 */

/* The eight attribute bytes the rush marks are, all `value` (the terrain's rewriter of stage 12: object/terrain_grid.h). */
static void rush_marks(uint8_t value)
{
    uint8_t values[RUSH_MARK_BYTES];

    for (unsigned i = 0; i < RUSH_MARK_BYTES; i++)
        values[i] = value;
    terrain_rewrite(TERRAIN_REWRITE_STAGE12_RUSH, values, RUSH_MARK_BYTES);
}

/*
 * @routine 12DB:051 MarkSaveThenWaitSlot16_12DB
 * WHAT IT DOES: State 3. Bytes $2C to $33 of the save file are set to 1; once slot $10 holds no object its wait is $50, the boss
 * number counts on and it goes on a state.
 * WAITS: no.
 */
static void rush_mark(Object *o)
{
    rush_marks(1);                          /* the attribute buffer's bytes $2C to $33 */
    if (g.objects[LEADER_SLOT].kind != 0)
        return;
    OBJECT_OWN(Stage12Rush, o)->wait = RUSH_BOSS_GONE_WAIT;
    g.boss_beaten++;
    o->state++;
}

/*
 * @routine 12DB:06D CountScriptAndChannel12DB
 * WHAT IT DOES: State 4. Its wait counts down; at zero script $86 in slot 5, list $A9 as a kind 2 channel 1, a wait of $60 and back to
 * state 1.
 * WAITS: no.
 */
static void rush_next(Object *o)
{
    Stage12Rush *r = OBJECT_OWN(Stage12Rush, o);

    if (--r->wait != 0)
        return;
    script_slot_start(5, 1, RUSH_NEXT_SCRIPT);
    list_channel_start(RUSH_NEXT_CHANNEL, LIST_KIND_ONCE, RUSH_NEXT_LIST);
    r->wait = RUSH_NEXT_WAIT;
    o->state = 1;
}

/*
 * @routine 12DB:08D ClearUnlessScriptFive12DB
 * WHAT IT DOES: State 5. Once script slot 3 is not kind 5 the player is held with the pad $10 for 4 frames, the mode asks for its
 * event (g.mode_events bit 0) and it goes.
 * WAITS: no.
 */
static void rush_end(unsigned slot)
{
    if (g.script_slots[3].kind == RUSH_SCRIPT_KEPT)
        return;
    player_force_pad(RUSH_END_PAD_FRAMES, RUSH_END_PAD);
    g.mode_events |= RUSH_MODE_EVENT;
    object_clear(slot);
}

/*
 * @routine 12DA:793 JumpByStateTable12DA793
 * WHAT IT DOES: Kind $27. State 0 loads, 1 cues, 2 starts the next boss, 3 waits for it to go, 4 counts to the next cue, 5 ends.
 * WAITS: no.
 */
void stage12_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: rush_load(slot, o); break;
    case 1: rush_cue(o); break;
    case 2: rush_start_boss(slot, o); break;
    case 3: rush_mark(o); break;
    case 4: rush_next(o); break;
    case 5: rush_end(slot); break;
    default: stage12_stop_unhandled("stage12_kind_27 (JumpByStateTable12DA793)", "state", o->state, 5);
    }
}

/* ---- kind $34: a platform that rises and carries the player ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t mirrored;                   /* place 0 (work_d): 1 for the kind's mirrored places (its creator sets the facing here) */
    uint8_t wait;                       /* place 1 (work_e): frames to rise, then to wait */
    uint8_t carried;                    /* place 2 (work_f): frames left of the carry's pause after the player left it */
} Stage12Carrier;
OBJECT_OWN_FITS(Stage12Carrier);

#define CARRIER_WIDTH 0x17u
#define CARRIER_HEIGHT 0x24u
#define CARRIER_PUSH_RIDING 0x10u       /* g.player_push: carried by what he stands on */
#define CARRIER_PUSH_BARRED 0x20u
#define CARRIER_PAUSE 3u
#define CARRIER_WALL_HEIGHT 8u
#define CARRIER_WALL_REQUEST 0x02u
#define CARRIER_ARRIVED_STATE 3u
#define CARRIER_TOUCH_AFTER_WALL 2u
#define CARRIER_RISE_VY (-0x0400)
#define CARRIER_RISE_WAIT 0x24u
#define CARRIER_SOUND_AT 0x0Cu
#define CARRIER_SOUND 0x46u
#define CARRIER_STOP_WAIT 0x20u

/*
 * @routine 12DD:769 PlatformCarry12DD
 * WHAT IT DOES: A block of $17 by $24 against the player. Stood on, his push has bits $30 and takes its speed, its pause is 3 and
 * bytes $2C to $33 of the save file are cleared. Not stood on: while the pause runs it counts down; else, struck (a hit taken), his
 * push has bit $10 and takes its speed less his; and from state 3, against a wall (the probe's answer bit 1) its touch hit is 2.
 * WAITS: no.
 */
static void carrier_carry(unsigned slot, Object *o)
{
    Stage12Carrier *c = OBJECT_OWN(Stage12Carrier, o);

    if (object_contact_with_player(slot, CARRIER_WIDTH, CARRIER_HEIGHT)) {
        g.player_push |= CARRIER_PUSH_RIDING | CARRIER_PUSH_BARRED;
        g.push_x = o->vx;
        c->carried = CARRIER_PAUSE;
        rush_marks(0);                      /* the attribute buffer's bytes $2C to $33 are cleared while he stands on it */
        return;
    }
    if (c->carried != 0) {
        c->carried--;
        return;
    }
    if (o->hit_taken == 0)
        return;
    g.player_push |= CARRIER_PUSH_RIDING;
    g.push_x = (int16_t)(o->vx - g.objects[PLAYER_SLOT].vx);
    if (o->state < CARRIER_ARRIVED_STATE)
        return;
    if ((object_probe_terrain(CARRIER_WALL_REQUEST, slot, CARRIER_WALL_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_WALL) == 0)
        return;
    o->touch_hit = CARRIER_TOUCH_AFTER_WALL;
}

/*
 * @routine 12DD:7D6 LoadShotByArg12DD
 * WHAT IT DOES: State 0. Its record, its hit box on in the first hit list (bit 7), a rise of $FC00 for a wait of $24, and the place
 * its start argument names (X and Y, 16 bits each), the X's low byte negated when it is mirrored.
 * WAITS: no.
 */
static void carrier_load(unsigned slot, Object *o)
{
    Stage12Carrier *c = OBJECT_OWN(Stage12Carrier, o);

    (void)object_load_record(slot);
    o->hitbox_on |= 0x80u;
    o->vy = CARRIER_RISE_VY;
    c->wait = CARRIER_RISE_WAIT;
    {
        uint16_t x = stage12_carrier_x(o->start_arg);

        object_set_px_x(o, x);
        /* The original negates the X's low byte alone, the screen byte stays (calls_b21.c:788-790: x_lo = (x_lo ^ 0xFF) + 1). A byte
           negate of a table value has no whole-value form that holds for every table entry (a low byte 0 stays 0), so it is the named
           in-screen reader and setter. */
        if (c->mirrored != 0)
            object_set_px_x_in_screen(o, (uint8_t)(0u - object_px_x_in_screen(o)));
    }
    object_set_px_y(o, stage12_carrier_y(o->start_arg));
}

/*
 * @routine 12DE:029 MoveSoundThenWait12DE
 * WHAT IT DOES: State 1. It moves along Y while its wait counts down, sound $46 when the wait is $0C; at zero it is still, its wait is
 * $20 and it goes on a state.
 * WAITS: no.
 */
static void carrier_rise(unsigned slot, Object *o)
{
    Stage12Carrier *c = OBJECT_OWN(Stage12Carrier, o);

    object_apply_velocity_y(slot);
    if (c->wait == CARRIER_SOUND_AT)
        sound_play(CARRIER_SOUND);
    if (--c->wait != 0)
        return;
    o->vy = 0;
    c->wait = CARRIER_STOP_WAIT;
    o->state++;
}

/*
 * @routine 12DE:04C CountThenSpeed12DE
 * WHAT IT DOES: State 2. Its wait counts down; at zero it goes on a state with the X speed its start argument names, reversed when it
 * is mirrored.
 * WAITS: no.
 */
static void carrier_wait(unsigned slot, Object *o)
{
    Stage12Carrier *c = OBJECT_OWN(Stage12Carrier, o);

    if (--c->wait != 0)
        return;
    o->state++;
    o->vx = stage12_carrier_vx(o->start_arg);
    if (c->mirrored != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 12DD:74C CarryThenByState12DD
 * @routine 12DE:074 MoveX12DE_074
 * WHAT IT DOES: Kind $34. The carry, then the state's handler: 0 loads, 1 rises, 2 waits, 3 (12DE:074) moves along X.
 * WAITS: no.
 */
void stage12_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    carrier_carry(slot, o);
    switch (o->state) {
    case 0: carrier_load(slot, o); break;
    case 1: carrier_rise(slot, o); break;
    case 2: carrier_wait(slot, o); break;
    case 3: object_apply_velocity_x(slot); break;
    default: stage12_stop_unhandled("stage12_kind_34 (CarryThenByState12DD)", "state", o->state, 3);
    }
}

/* ---- kind $35: the spinning shot ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it flies at; its bits 4 to 6 pick its frame list */
    uint8_t wait;                       /* place 1 (work_e): frames it drifts across for */
    uint16_t speed;                     /* places 2 and 3 (work_f high, work_g low): its speed, 8.8 */
    uint8_t target;                     /* place 4 (work_h): the angle it turns toward */
    uint8_t turn;                       /* place 5 (work_i): 0 or 1, the half turn it turns by (its creator sets it) */
} Stage12Spinner;
OBJECT_OWN_FITS(Stage12Spinner);

#define SPINNER_LIST_MASK 0x70u
#define SPINNER_LIST_SHIFT 5u
#define SPINNER_LOAD_VY (-0x1000)         /* a step up of $10 whole pixels */
#define SPINNER_HALF_TURN 0x80u
#define SPINNER_FIRST_RATE 1u
#define SPINNER_HOME_RATE 2u

/*
 * @routine 12DE:0AD LoadByArg12DE
 * WHAT IT DOES: State 0. Its record, a step up of $F0 whole pixels, its wait by its start argument, its angle the start argument's
 * plus its turn's offset, and its speed by its start argument.
 * WAITS: no.
 */
static void spinner_load(unsigned slot, Object *o)
{
    Stage12Spinner *s = OBJECT_OWN(Stage12Spinner, o);
    unsigned arg;

    (void)object_load_record(slot);
    o->vy = SPINNER_LOAD_VY;
    object_apply_velocity_y(slot);
    arg = o->start_arg;
    s->wait = stage12_spinner_wait(arg);
    s->angle = (uint8_t)(stage12_spinner_angle(arg) + stage12_spinner_turn(s->turn));
    s->speed = stage12_spinner_speed(arg);
}

/*
 * @routine 12DE:122 TurnQuarterAlt12DE
 * WHAT IT DOES: State 1. It flies at its angle at its speed, and its angle turns one step a frame toward $80 (turn 0) or 0 (turn 1);
 * on reaching it, a state on.
 * WAITS: no.
 */
static void spinner_turn(unsigned slot, Object *o)
{
    Stage12Spinner *s = OBJECT_OWN(Stage12Spinner, o);
    uint8_t goal = (s->turn & 0x01u) == 0 ? SPINNER_HALF_TURN : 0;

    object_set_velocity_from_angle(o, s->angle, s->speed);
    object_apply_velocity(slot);
    s->angle = turn_angle_toward(s->angle, goal, SPINNER_FIRST_RATE);
    if (s->angle == goal)
        o->state++;
}

/*
 * @routine 12DE:15A DriftThenPickBySide12DE
 * WHAT IT DOES: State 2. It moves along X; when its wait has counted out, its target angle is the table's by whether the player is
 * above it (bit 1 of the side), and it goes on a state.
 * WAITS: no.
 */
static void spinner_drift(unsigned slot, Object *o)
{
    Stage12Spinner *s = OBJECT_OWN(Stage12Spinner, o);

    object_apply_velocity_x(slot);
    if (--s->wait != 0)
        return;
    s->target = stage12_spinner_turn(object_above_player(slot));
    o->state++;
}

/*
 * @routine 12DE:173 HomeOnAngle12DE
 * WHAT IT DOES: State 3. It flies at its angle at its speed, and its angle turns 2 a frame toward its target; on reaching it, a state
 * on.
 * WAITS: no.
 */
static void spinner_home(unsigned slot, Object *o)
{
    Stage12Spinner *s = OBJECT_OWN(Stage12Spinner, o);

    object_set_velocity_from_angle(o, s->angle, s->speed);
    object_apply_velocity(slot);
    s->angle = turn_angle_toward(s->angle, s->target, SPINNER_HOME_RATE);
    if (s->angle == s->target)
        o->state++;
}

/*
 * @routine 12DE:1A3 MoveYThenClearOffScreen12DE
 * WHAT IT DOES: State 4. It moves along Y; with its Y screen not 0 it goes when that is negative, or positive and its Y speed not
 * negative.
 * WAITS: no.
 */
static void spinner_leave(unsigned slot, Object *o)
{
    int16_t y;          /* the whole pixel Y, signed: the original's Y screen byte is its sign */

    object_apply_velocity_y(slot);
    y = object_px_y_signed(o);
    if (y >= 0 && y < 0x100)            /* Y screen 0: stays (calls_b4.c:139) */
        return;
    if (y >= 0x100 && o->vy < 0)        /* Y screen positive and the Y speed negative: stays (calls_b4.c:146) */
        return;
    object_clear(slot);
}

/*
 * @routine 12DE:078 AnimateByWorkDThenState12DE
 * @routine 12DE:127 TurnQuarter12DE
 * WHAT IT DOES: Kind $35. It steps the frame list its angle's bits 4 to 6 pick (one of four), then its state's handler: 0 loads,
 * 1 turns, 2 drifts, 3 homes, 4 leaves.
 * WAITS: no.
 */
void stage12_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Spinner *s = OBJECT_OWN(Stage12Spinner, o);

    (void)object_play_list(slot, stage12_spinner_list((s->angle & SPINNER_LIST_MASK) >> SPINNER_LIST_SHIFT));
    switch (o->state) {
    case 0: spinner_load(slot, o); break;
    case 1: spinner_turn(slot, o); break;
    case 2: spinner_drift(slot, o); break;
    case 3: spinner_home(slot, o); break;
    case 4: spinner_leave(slot, o); break;
    default: stage12_stop_unhandled("stage12_kind_35 (AnimateByWorkDThenState12DE)", "state", o->state, 4);
    }
}
