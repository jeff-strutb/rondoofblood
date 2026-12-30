/*
 * world.c: the joined map's rooms run, crossed and drawn (world.h).
 */
#include <stdlib.h>
#include <string.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/terrain_grid.h"
#include "audio/audio.h"
#include "data/system_lists_tables.h"
#include "data/system_tables.h"
#include "data/tally_tables.h"
#include "system/dev_start.h"
#include "system/dev_trace.h"
#include "system/fault.h"
#include "system/exit_route.h"
#include "system/layers.h"
#include "system/mode.h"
#include "system/overlay.h"
#include "system/pad.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/object_sprites.h"
#include "video/video.h"
#include "video/view.h"
#include "world/place.h"
#include "world/rooms.h"
#include "world/world.h"
#include "world/world_music.h"

#define PLACE_SETTLED (PLACE_COUNT - 1) /* the player's first room with its start's fade done: what the next room's art follows */
#define PLACE_BEFORE (PLACE_COUNT - 2)  /* the place that keeps the art as it was before the stage's scenes were loaded */
#define PLACE_SCENES (PLACE_BEFORE - MAP_STAGES)     /* the first of the places that keep the map's stages as their scenes load them */
#define ROOM_ROWS 224                   /* the lines of the picture that are a room's */
#define OBJECT_REACH 64                 /* how far outside the picture a room comes alive: the widest of its objects is not seen to appear */
#define JOIN_REACH (OBJECT_REACH + 128) /* and how far outside its art is already in motion: the widest join between two rooms more */
#define LEVEL_DOTS 0x1000
#define READY_FRAMES 90                 /* the frames a room's lists run before it is seen: its tiles and colours are all in by then */
#define DRAWING_DOTS (128 * 224)        /* the largest drawing */
#define TRAVEL_FRAMES 400               /* more than the longest room takes */
#define CAMERA_STRIDE 8                 /* the most a room's camera is taken along in one step */
#define EDGE_LEFT 0x11                  /* the player on the screen at a closed end: the original's own limit is $10 */
#define OPEN_END 0x4000                 /* a camera's limit where there is none */
#define EDGE_STANDS 16                  /* so near its edge the original lets him come */
#define DOT 256                         /* places and speeds along the world are in 256ths of a dot, as the original's are */
#define CATCH_UP_MOST (3 * DOT)         /* the most a camera that is behind him gains on him in a frame, and never more than he moves */
#define VIEW_EASE 8                     /* the picture's height goes an eighth of what is left in a frame, */
#define VIEW_FASTEST 8                  /* and no more than so many dots */
#define VIEW_OVER_HIM 40                /* he jumps no nearer to the picture's top than this where the map goes on over it: the picture goes with him */
#define CLIMBED_OUT 6                   /* he is over the top of the lower room at this height on its screen */
#define FALLEN_OUT (ROOM_ROWS + 8)      /* and out of the upper one's bottom at this */
#define KIND_NUMBER 0x7F                /* an object's kind without its mark */
#define CLIMB_FIRST 5                   /* his states on a stair, and hers (player/player_internal.h, maria_internal.h) */
#define CLIMB_LAST 8
#define STANDS_BELOW 3                  /* below this he stands, walks or crouches */
#define JUMPS 3
#define FALLS 4
#define IS_HURT 9
#define LANDS 10
#define JUMPS_B 11
#define JUMPS_C 12
#define SLIDES_IN_AIR 14                /* hers alone */
#define SUB_STEP_LEAVE 3
#define GATE_OPEN_STEP 2                /* g.exit_step: the room's gate may open (object/gate.c) */
#define BARS_FALL 6                     /* its bars come down so many dots a frame, faster as they go */
#define BARS_SOUND 0x71u                /* and stand with the sound of the original's gates */
#define FLASH_SLOT 3                    /* the script slot of the flash of his item crash (system/stage_effects.c) */
#define KIND_FLASH 5
#define CHANNEL_DOOR 6                  /* the list channel a door starts the next room's art on: the next room has its own here */

static const RoomMap *map;              /* NULL: the stage is not joined */
static unsigned here;                   /* the player's room */
static bool had_frame[PLACE_COUNT];     /* the room has had this frame already, as his */
static bool awake[PLACE_COUNT];         /* the room is alive: its objects are in it */
static bool ready[PLACE_COUNT];
static int shown_x[PLACE_COUNT], shown_y[PLACE_COUNT];     /* each room's camera in the world, as the picture shows it */
static int stands_y[PLACE_COUNT];       /* the height in the world each room's camera was kept at */
static int stands_min[PLACE_COUNT], stands_max[PLACE_COUNT];    /* and the limits it was kept with along its level */
static uint8_t stands_before[PLACE_COUNT];      /* whether he is shown before the room's background or behind it, as behind the lower hall's railing */
static int view_y;                      /* how far below the camera of the player's room the picture stands: along the world the two are one */
static int view_shown_y;
static int view_rest;                   /* where it stands by itself, without his jumps */
static int stood_high = VIEW_OVER_HIM;  /* how far under the picture's top he last stood */

/* What the original keeps for a stage as long as it is played: each of the map's stages has its own. */
static struct {
    uint8_t pieces_broken, extra_life_taken, boss_beaten, flags;
} stage_kept[MAP_STAGES];
#define EVENT_GROUPS 4
static uint8_t event_flags[MAP_STAGES][EVENT_GROUPS][sizeof g.event_flags];

static bool open_now[MAP_PASSAGES];     /* the way is open: free ground always, a gate from when it has opened */
static unsigned turn;                   /* the room whose turn it is */
static bool settling;                   /* the camera is not where he would have it since its limits changed */
static bool open_were[2];               /* on which sides the map had opened them: where the original moves its own, its own camera follows */
static bool on_stair, on_stair_were;    /* a stair holds it, and did a frame ago */
static bool past_edge;                  /* he has gone on through ground the original's view stops before */
static bool bars_fell[MAP_PORTCULLISES];        /* he is through the map's own gate: it is shut */
static uint8_t bars_down[MAP_PORTCULLISES];     /* and its bars have come so far down */
static int was_x, was_y;                /* his place in the world as the last frame left it, in 256ths of a dot */

bool world_joined(void)
{
    return map != NULL;
}

/* ---- the rooms' turns ---- */

static const Room *room(unsigned number)
{
    return &map->rooms[number];
}

static StageId stage_of(unsigned number)
{
    return map->stages[room(number)->stage];
}

/* The marks of the stage and the section the room is of. */
static void bring_marks(unsigned number)
{
    unsigned stage = room(number)->stage;

    memcpy(g.event_flags, event_flags[stage][room(number)->events % EVENT_GROUPS], sizeof g.event_flags);
    g.pieces_broken = stage_kept[stage].pieces_broken;
    g.extra_life_taken = stage_kept[stage].extra_life_taken;
    g.boss_beaten = stage_kept[stage].boss_beaten;
    g.stage_flags = stage_kept[stage].flags;
}

static void bring(unsigned number)
{
    place_bring(number);
    bring_marks(number);
    the_player()->sprite_flip = stands_before[number];
    turn = number;
}

/* A place in the original's level, which is 16 screens long and goes round: a camera or a man left of its start stands before it. */
int world_level_x(int place)
{
    int first = map ? room(turn)->level_x + room(turn)->width / 2 - LEVEL_DOTS / 2 : -LEVEL_DOTS / 2;

    return first + ((place - first) & (LEVEL_DOTS - 1));
}

#define EDGE_OBJECTS 64                 /* the original brings in what stands so far outside its screen */

bool world_room_has(int x)
{
    return !map || (x >= room(turn)->level_x - EDGE_OBJECTS && x < room(turn)->level_x + room(turn)->width + EDGE_OBJECTS);
}

/* The camera of the room whose turn it is, in the world. */
static int camera_level_x(void)
{
    return world_level_x(scroll_level_x(0));
}

static int camera_x(unsigned number)
{
    return room(number)->world_x + camera_level_x() - room(number)->level_x;
}

static int camera_x_exact(unsigned number)
{
    return camera_x(number) * DOT + (int)scroll_fraction(g.scroll_x[0]);
}

/* A level that goes along has a height too: a blow of the golem's puts the picture a few dots down, and there it stays, as in the original. */
static int camera_y(unsigned number)
{
    return room(number)->world_y + (int)(g.y_hi_screen[0] * 256u) - room(number)->level_y + (int)scroll_px_in_screen(g.scroll_y[0]);
}

static void keep(unsigned number)
{
    unsigned stage = room(number)->stage;

    place_keep(number);
    stands_y[number] = camera_y(number);
    stands_min[number] = (int)g.scroll_x_min_screen * 256;
    stands_max[number] = g.scroll_x_max;
    stands_before[number] = the_player()->sprite_flip;
    memcpy(event_flags[stage][room(number)->events % EVENT_GROUPS], g.event_flags, sizeof g.event_flags);
    stage_kept[stage].pieces_broken = g.pieces_broken;
    stage_kept[stage].extra_life_taken = g.extra_life_taken;
    stage_kept[stage].boss_beaten = g.boss_beaten;
    stage_kept[stage].flags = g.stage_flags;
}

/* The player's own part of the state, which another room's turn must not change: all but what goes on by itself whoever's turn it is. */
static State before;
static uint32_t others_random = 1;      /* the other rooms draw their own: what they do changes nothing in the player's */

static void turn_begins(void)
{
    before = g;
    g.random = others_random;
    for (unsigned i = 0; i < SCRIPT_SLOTS; i++)
        if (place_script_of_player(i))
            memset(&g.script_slots[i], 0, sizeof g.script_slots[i]);
    for (unsigned i = 0; i < LIST_CHANNELS; i++)
        if (place_channel_of_player(i))
            memset(&g.list_channels[i], 0, sizeof g.list_channels[i]);
}

static void turn_ends(void)
{
    SoundState sound = g.sound;
    static SoundChannel channels[SOUND_CHANNELS];

    memcpy(channels, g.sound_channels, sizeof channels);
    others_random = g.random;
    g = before;
    g.sound = sound;
    turn = here;
    memcpy(g.sound_channels, channels, sizeof channels);
}

/* The player and what travels with him moved on the screen by the difference of two cameras. */
static void player_shift(int dx, int dy)
{
    for (unsigned slot = 0; slot < OBJECT_FIRST_ENEMY; slot++) {
        Object *o = &g.objects[slot];

        if (slot != PLAYER_SLOT && o->kind == 0 && o->frame == 0)
            continue;
        o->x = (o->x + (uint32_t)(dx * 256)) & OBJ_POS_MASK;
        o->y = (o->y + (uint32_t)(dy * 256)) & OBJ_POS_MASK;
    }
}

/* The scripts and lists that are running, a frame. */
static void lists_frame(void)
{
    (void)overlay_per_frame(0);
    (void)overlay_per_frame(1);
}

/* A room's own art and colours moving: its scripts and lists, a frame. The player's and the status bar's, which run in his own room, are
   put by. */
static void art_frame(void)
{
    static ScriptSlot scripts[SCRIPT_SLOTS];
    static ListChannel lists[LIST_CHANNELS];

    memcpy(scripts, g.script_slots, sizeof scripts);
    memcpy(lists, g.list_channels, sizeof lists);
    for (unsigned i = 0; i < SCRIPT_SLOTS; i++)
        if (place_script_of_player(i))
            memset(&g.script_slots[i], 0, sizeof g.script_slots[i]);
    for (unsigned i = 0; i < LIST_CHANNELS; i++)
        if (place_channel_of_player(i))
            memset(&g.list_channels[i], 0, sizeof g.list_channels[i]);
    lists_frame();
    for (unsigned i = 0; i < SCRIPT_SLOTS; i++)
        if (place_script_of_player(i))
            g.script_slots[i] = scripts[i];
    for (unsigned i = 0; i < LIST_CHANNELS; i++)
        if (place_channel_of_player(i))
            g.list_channels[i] = lists[i];
}

/* The room's sprites for the next picture: the player and the status bar are drawn with his own room. */
static void room_sprites(void)
{
    uint8_t frames[OBJECT_SLOTS];

    for (unsigned slot = 0; slot < OBJECT_SLOTS; slot++) {
        frames[slot] = g.objects[slot].frame;
        if (slot < OBJECT_FIRST_ENEMY || slot >= OBJECT_END_ENEMY)
            g.objects[slot].frame = 0;
    }
    object_sprites_write();
    for (unsigned slot = 0; slot < OBJECT_SLOTS; slot++)
        if (slot < OBJECT_FIRST_ENEMY || slot >= OBJECT_END_ENEMY)
            g.objects[slot].frame = frames[slot];
}

/* The room whose turn it is, a frame without the player's own: its camera goes on by `step`, or down by `step_down`, in 256ths of a dot, and
   then what the original does in a frame of play, in its order: the camera, the stream at the edge the camera goes towards, the objects. */
static void room_camera_frame(int step, int step_down)
{
    video_frame_start();
    shown_x[turn] = camera_x(turn);
    shown_y[turn] = camera_y(turn);
    art_frame();
    scroll_speeds_clear();
    g.step_x[0] = (int16_t)step;
    g.step_y[0] = (int16_t)step_down;
    (void)stage_camera_step();
    if (step != 0 || step_down != 0)
        scroll_speeds_from_bands();
    (void)stage_scroll_step();
}

static int camera_step_to(int far, int most)
{
    return far > most ? most : far < -most ? -most : far;
}

/* The room's camera's height in its level: a room that is not high has only the one. */
static int camera_level_y(void)
{
    return (int)(g.y_hi_screen[0] * 256u) + (int)scroll_px_in_screen(g.scroll_y[0]);
}

static bool travelling;

bool world_travels(void)
{
    return travelling;
}

/* The room's camera taken along to level place `x`, `y`, frame by frame and unheard, as if the player had walked it there: what belongs to a
   room begins at its start or on the way (its scenery's keepers, its lists, its enemies), and is there or gone by the original's rules. */
static void travel(int x, int y)
{
    int far, far_y;

    sound_hold(true);
    travelling = true;
    (void)objects_run();                /* what has only been placed begins, and goes with the level from here on */
    for (int frames = 0; frames < TRAVEL_FRAMES; frames++) {
        far = camera_step_to(x - camera_level_x(), CAMERA_STRIDE);
        far_y = g.level_axis == 1 ? camera_step_to(y - camera_level_y(), CAMERA_STRIDE) : 0;
        if (far == 0 && far_y == 0)
            break;
        g.wave_counter++;
        player_shift(-far, -far_y);
        room_camera_frame(far * DOT, far_y * DOT);
        (void)objects_run();
        room_sprites();
    }
    travelling = false;
    sound_hold(false);
    scroll_speeds_clear();
    g.step_x[0] = 0;
    g.step_y[0] = 0;
    video_bands_follow();
}

/* The room's gate, if it has one that has been set up. */
static Object *gate_of_room(void)
{
    for (unsigned slot = OBJECT_FIRST_ENEMY; slot < OBJECT_END_ENEMY; slot++)
        if ((g.objects[slot].kind & KIND_NUMBER) == KIND_GATE && g.objects[slot].state != 0)
            return &g.objects[slot];
    return NULL;
}

/* ---- the ways between the rooms ---- */

static int player_x(void)                /* his place in the world, in his room's turn, in 256ths of a dot */
{
    const Object *o = the_player();

    return camera_x_exact(here) + (int)(int16_t)object_px_x(o) * DOT + (int)(uint8_t)o->x;
}

static int player_y(void)               /* and in dots */
{
    return camera_y(here) + (int)(int16_t)object_px_y(the_player());
}

/* The way out of the room on its right, if it has a gate there; NULL. */
static const Passage *gated_from(unsigned number)
{
    for (unsigned i = 0; i < map->passage_count; i++)
        if (map->passages[i].left == number && map->passages[i].gated)
            return &map->passages[i];
    return NULL;
}

/* The gate of the room whose turn it is was touched: it may open, and the room goes on, its camera and its effect too, which the original
   stops there. */
static void gate_may_open(void)
{
    const StageEntryRecord *p = system_entry_record(g.stage, room(turn)->entry);

    g.sub_step = 0;
    g.list_channels[CHANNEL_DOOR] = (ListChannel){ 0 };
    g.camera_mode = p->camera_mode;
    g.raster_effect = p->raster_effect;
    g.exit_step = GATE_OPEN_STEP;
}

/* The gate of the room whose turn it is, a frame: when it is all open the way is, and it stays so. */
static void gate_tended(void)
{
    const Passage *way = gated_from(turn);
    Object *gate = way ? gate_of_room() : NULL;

    if (!gate)
        return;
    if (gate_is_open(gate)) {
        open_now[way - map->passages] = true;
        gate_stays_open(gate);
        g.exit_route = EXIT_ROUTE_NONE;
        g.exit_step = 0;
    } else if (open_now[way - map->passages]) {
        gate_stays_open(gate);          /* it was let go out of sight and is there again */
    }
}

static int camera_y_of(unsigned number)  /* the height of a room's camera, whoever's turn it is */
{
    return number == turn ? camera_y(number) : stands_y[number];
}

/* Whether the way is open to him where he is. */
static bool way_open(const Passage *p, int y)
{
    return open_now[p - map->passages] && y >= p->y0 && y < p->y1;
}

/* On a stair down from the street the view would follow him the way the stair goes and then come back, for the room below may hold its own
   camera: it goes no further there than it is already, or than the room below will have it. */
static bool stair_holds(int at, int *min, int *max)
{
    int x = player_x() / DOT, y = player_y();

    for (unsigned i = 0; i < map->drop_count; i++) {
        const Drop *d = &map->drops[i];
        const Room *lower = room(d->lower);
        const StageEntryRecord *own;
        int below_min, below_max, apart;

        if (!d->stair || d->upper != here || x < d->x0 || x >= d->x1 || y <= d->top)
            continue;
        own = system_entry_record(stage_of(d->lower), lower->entry);
        below_min = ready[d->lower] ? stands_min[d->lower] : own->x_min_screen * 256;
        below_max = ready[d->lower] ? stands_max[d->lower] : own->x_max_screen * 256;
        apart = lower->world_x - lower->level_x - (room(here)->world_x - room(here)->level_x);
        below_min = below_min + apart < at ? below_min + apart : at;
        below_max = below_max + apart > at ? below_max + apart : at;
        *min = below_min > *min ? below_min : *min;
        *max = below_max < *max ? below_max : *max;
        return true;
    }
    return false;
}

/* The camera's limits in the player's room, in its level: the original's own, but none on a side where the way is open, where
   they were at the room's end from the start or have been let out to it (the lower hall's, by its broken wall). A fight that has shut the
   camera in keeps it. */
static void limits_now(int *min, int *max)
{
    int end = room(here)->level_x + room(here)->width - VIEW_SCREEN_WIDTH, at = camera_x_exact(here) / DOT + room(here)->level_x - room(here)->world_x;
    const StageEntryRecord *own = system_entry_record(g.stage, room(here)->entry);
    int y = player_y();

    *min = (int)g.scroll_x_min_screen * 256;
    *max = g.scroll_x_max;
    for (unsigned i = 0; i < map->passage_count; i++) {
        const Passage *p = &map->passages[i];

        if (!way_open(p, y))
            continue;
        if (p->right == here && (g.scroll_x_min_screen == own->x_min_screen || g.scroll_x_min_screen * 256 <= room(here)->level_x))
            *min = -OPEN_END;
        if (p->left == here && (scroll_limit_screen(g.scroll_x_max) == own->x_max_screen || g.scroll_x_max >= end))
            *max = OPEN_END;
    }
    /* The original stops its view at a screen's end until a wall is broken away whole, and him at its edge even if he stands in the hole. */
    if (*max >= end)
        past_edge = false;
    else if (at + (int)(int16_t)object_px_x(the_player()) - *max >= VIEW_SCREEN_WIDTH - EDGE_STANDS)
        past_edge = true;
    else if (at <= *max)
        past_edge = false;
    if (past_edge)
        *max = end;
    on_stair = stair_holds(at, min, max);
}

/* Whether the map has opened the camera's limits on a side, for world_camera_settles. */
static void open_sides(int min, int max, bool open[2])
{
    open[0] = min == -OPEN_END;
    open[1] = max == OPEN_END || past_edge;
}

bool world_camera_limits(int *min, int *max)
{
    if (!map)
        return false;
    limits_now(min, max);
    return true;
}

/* His camera is where the original would have it wherever its limits are the original's and have not just changed. When they change with him
   off its middle (a gate has opened before him) it has to come after him: as he moves, by no more than he does, never by itself,
   and never the other way from the one he goes. */
void world_camera_settles(void)
{
    Object *o = the_player();
    int min, max, at, want, across, moved, extra;
    bool open[2];

    if (!map)
        return;
    limits_now(&min, &max);
    open_sides(min, max, open);
    if (open[0] != open_were[0] || open[1] != open_were[1] || on_stair != on_stair_were)
        settling = true;
    on_stair_were = on_stair;
    memcpy(open_were, open, sizeof open_were);
    at = camera_x_exact(here) + g.step_x[0];
    across = at + (int)(int16_t)object_px_x(o) * DOT + (int)(uint8_t)o->x - was_x;
    moved = abs(across) + abs(player_y() * DOT - was_y);
    if (!settling)
        return;
    at += (room(here)->level_x - room(here)->world_x) * DOT;
    want = at + (int)(int16_t)object_px_x(o) * DOT + (int)(uint8_t)o->x - VIEW_SCREEN_WIDTH / 2 * DOT;
    want = want < min * DOT ? min * DOT : want > max * DOT ? max * DOT : want;
    if ((want > at && across < 0) || (want < at && across > 0))
        return;
    extra = camera_step_to(want - at, moved < CATCH_UP_MOST ? moved : CATCH_UP_MOST);
    g.step_x[0] = (int16_t)(g.step_x[0] + extra);
    o->x = (o->x - (uint32_t)extra) & OBJ_POS_MASK;
    if (extra == want - at)
        settling = false;
}

/* ---- the ground, from room to room ---- */

static bool in_box(const WorldBox *box, int x, int y)
{
    return x >= box->x0 && x < box->x1 && y >= box->y0 && y < box->y1;
}

static bool beside(unsigned a, unsigned b)      /* whether the two are of one part of the map */
{
    return (room(a)->parts & room(b)->parts) != 0;
}

static bool is_through(const Portcullis *p)
{
    return beside(p->room, here) && player_x() / DOT >= p->through_x;
}

/* Whether the ground past the room's top, or past its bottom, at `x` is another room's: only where a way leads up or down there. */
static bool drop_at(unsigned number, int x, bool below)
{
    for (unsigned i = 0; i < map->drop_count; i++) {
        const Drop *d = &map->drops[i];

        if ((below ? d->upper : d->lower) == number && x >= d->x0 && x < d->x1)
            return true;
    }
    return false;
}

bool world_way_down(void)
{
    return map && drop_at(here, player_x() / DOT, true);
}

bool world_way_up(void)
{
    return map && drop_at(here, player_x() / DOT, false);
}

bool world_goes_on_above(void)
{
    int x;

    if (!map || g.game_mode != MODE_STAGE)
        return false;
    x = player_x() / DOT;
    for (unsigned i = 0; i < map->count; i++) {
        const Room *r = room(i);

        if (i != here && ready[i] && beside(i, here) && r->world_y + r->height == room(here)->world_y && x >= r->world_x && x < r->world_x + r->width)
            return true;
    }
    return false;
}

void world_player_moves_y(Object *o, int dy)
{
    if (world_goes_on_above())
        object_set_px_y(o, (uint16_t)(object_px_y(o) + dy));
    else
        object_add_px_y_in_screen(o, dy);
}

uint8_t world_ground(int x, int y)
{
    const Room *r;
    int level_x = world_level_x(x), wx, wy;

    if (!map || g.game_mode != MODE_STAGE)
        return terrain_value_at(x, y);
    r = room(turn);
    wx = r->world_x + level_x - r->level_x;
    wy = r->world_y + y - r->level_y;
    for (unsigned i = 0; i < map->passage_count; i++)
        if (map->passages[i].gated && open_now[i] && in_box(&map->passages[i].opening, wx, wy))
            return 0;
    for (unsigned i = 0; i < map->portcullis_count; i++)
        if (in_box(&map->portcullises[i].wall, wx, wy) || (bars_fell[i] && in_box(&map->portcullises[i].opening, wx, wy)))
            return GROUND_SOLID;
    if (y >= r->level_y + r->height && !drop_at(turn, wx, true))        /* the original's next floor lies hidden there: nothing stands on it */
        return 0;
    if (level_x >= r->level_x && level_x < r->level_x + r->width
        && ((y >= r->level_y && y < r->level_y + r->height) || !drop_at(turn, wx, y >= r->level_y)))
        return terrain_value_at(level_x, y);
    for (unsigned i = 0; i < map->count; i++) {
        const Room *other = room(i);

        if (i != turn && ready[i] && beside(i, turn) && wx >= other->world_x && wx < other->world_x + other->width
            && wy >= other->world_y && wy < other->world_y + other->height)
            return terrain_value_in_place(i, wx - other->world_x + other->level_x, wy - other->world_y + other->level_y);
    }
    for (unsigned i = 0; i < map->ground_count; i++)
        if (in_box(&map->grounds[i].box, wx, wy))
            return map->grounds[i].value;
    return 0;
}

/* ---- the map made ready ---- */

/* The lists the stage's start begins besides the section's own (channel 0): the player's art and the status bar's, for every room. */
static ListChannel start_channels[sizeof g.list_channels / sizeof g.list_channels[0]];

static bool same_stage(unsigned a, unsigned b)
{
    return room(a)->stage == room(b)->stage;
}

static bool same_section(unsigned a, unsigned b)
{
    return same_stage(a, b) && room(a)->section == room(b)->section;
}

/* The map's stages as their scenes load them: the one being played as it stands; the first over what was there before, and the others over
   the first, in the order the original comes to them. */
static void scenes_keep(void)
{
    unsigned played = room(here)->stage;

    place_keep(PLACE_SCENES + played);
    memcpy(start_channels, g.list_channels, sizeof start_channels);
    for (unsigned i = 0; i < map->stage_count; i++) {
        if (i == played)
            continue;
        turn_begins();
        place_bring(i == 0 ? PLACE_BEFORE : PLACE_SCENES);
        stage_art_load(map->stages[i]);
        place_keep(PLACE_SCENES + i);
        turn_ends();
    }
}

/* The frames in which the lists and scripts that a room has just started bring in all its tiles and colours, unheard. */
static void art_settles(void)
{
    sound_hold(true);
    for (int i = 0; i < READY_FRAMES; i++) {
        video_frame_start();
        lists_frame();
    }
    sound_hold(false);
}

/* The place whose art the room `number` is made over: the room before it, as play would leave it, or its stage's scenes. */
static unsigned place_before(unsigned number)
{
    if (number == 0 || !same_stage(number - 1, number))
        return PLACE_SCENES + room(number)->stage;
    return number - 1 == here ? PLACE_SETTLED : number - 1;
}

#define FIRST_DWELLER (OBJECT_FIRST_ENEMY + 1u)    /* the slots they have: no record of their rooms has these */

/* The enemies the map itself has in the room whose turn it is, each at its place. */
static void dwellers_stand(void)
{
    unsigned slot = FIRST_DWELLER;

    for (unsigned i = 0; i < map->dweller_count; i++) {
        const Dweller *d = &map->dwellers[i];
        Object *o = &g.objects[slot];

        if (d->room != turn)
            continue;
        object_clear(slot++);
        o->kind = d->kind;
        object_set_px_x(o, (uint16_t)(d->level_x - camera_level_x()));
        object_set_px_y(o, (uint16_t)(d->level_y - camera_level_y()));
    }
}

/* The stage's room `number` made from nothing, over the art of the room before it as play would leave it. */
static void make_ready(unsigned number)
{
    const Room *r = room(number);
    bool goes_on = number > 0 && same_section(number - 1, number);

    turn = number;
    bring_marks(number);
    g.section_index = r->section;
    g.section_entry = r->entry;
    if (!goes_on) {                     /* a section of its own: its lists; else the original changes the room and what runs goes on */
        memset(g.script_slots, 0, sizeof g.script_slots);
        stage_lists_start();
        stage_vram_runs_expand();
    }
    for (unsigned i = 0; i < LIST_CHANNELS; i++)
        if (place_channel_of_player(i))
            g.list_channels[i] = start_channels[i];
    stage_room_scroll_set_up();
    object_clear_enemies();
    object_stream_section(g.section_entry);
    sound_hold(true);
    object_stream_full_walk();
    sound_hold(false);
    dwellers_stand();
    art_settles();                      /* its art comes in; its objects wait till it is seen */
    keep(number);
    ready[number] = true;
    awake[number] = false;
}

void world_leave(void)
{
    map = NULL;
    view_margin_set(0);
}

/* The map the stage about to start is played in; NULL: the original's own rooms. */
static const RoomMap *map_of_stage(void)
{
    if (dev_trace_enabled() || dev_original_rooms())            /* a recorded run of the original's: its rooms are the original's */
        return NULL;
    return room_map_of(g.stage);
}

void world_stage_starting(void)
{
    world_leave();
    if (map_of_stage())
        view_margin_set(VIEW_MARGIN_MAX);                       /* its first columns are drawn far out already */
}

static bool scenes_fresh;               /* the stage's scenes were loaded, and no list has drawn over them yet */

void world_scenes_loading(void)
{
    place_keep(PLACE_BEFORE);
}

void world_scenes_loaded(void)
{
    scenes_fresh = true;
}

void world_stage_started(void)
{
    int start, min, max;

    map = map_of_stage();
    if (!map)
        return;
    start = room_of_entry(map, g.stage, g.section_entry);
    if (start < 0) {
        world_leave();
        return;
    }
    here = (unsigned)start;
    memset(awake, 0, sizeof awake);
    memset(ready, 0, sizeof ready);
    memset(event_flags, 0, sizeof event_flags);
    memset(stage_kept, 0, sizeof stage_kept);
    for (unsigned i = 0; i < map->stage_count; i++)
        stage_kept[i].flags = stage_start_flags(map->stages[i]);
    view_y = view_shown_y = view_rest = 0;
    stood_high = VIEW_OVER_HIM;
    turn = here;
    settling = false;
    for (unsigned slot = OBJECT_FIRST_ENEMY; slot < OBJECT_END_ENEMY; slot++)   /* placed before the map was: another room's go */
        if (g.objects[slot].kind != 0 && !world_room_has(object_px_x_signed(&g.objects[slot]) + camera_level_x()))
            object_clear(slot);
    dwellers_stand();
    for (unsigned i = 0; i < map->passage_count; i++)
        open_now[i] = !map->passages[i].gated;
    for (unsigned i = 0; i < map->portcullis_count; i++) {      /* one he starts past, as after a death, is shut */
        bars_fell[i] = is_through(&map->portcullises[i]);
        bars_down[i] = bars_fell[i] ? BARS_HEIGHT : 0;
    }
    keep(here);
    awake[here] = true;
    ready[here] = true;
    if (scenes_fresh) {                 /* else he starts again, and they are kept from the first time */
        scenes_fresh = false;
        scenes_keep();
    }
    turn_begins();
    place_bring(here);
    art_settles();
    place_keep(PLACE_SETTLED);
    turn_ends();
    for (unsigned i = 0; i < map->count; i++) {
        if (i == here)
            continue;
        turn_begins();
        place_bring(place_before(i));
        make_ready(i);
        turn_ends();
    }
    bring(here);
    past_edge = false;
    limits_now(&min, &max);
    open_sides(min, max, open_were);
    was_x = player_x();
    was_y = player_y() * DOT;
    world_music_starts(g.stage);
    world_picture_starts();
}

/* ---- the other rooms in sight ---- */

/* Whether any of the room, whose camera is not asked, stands within `more` dots of the picture. */
static bool in_sight(unsigned number, int picture_x, int picture_y, int more)
{
    const Room *r = room(number);
    int margin = view_shown() + more;

    if ((r->parts & room(here)->parts) == 0)
        return false;
    return r->world_x < picture_x + VIEW_SCREEN_WIDTH + margin && r->world_x + r->width > picture_x - margin
        && r->world_y < picture_y + ROOM_ROWS && r->world_y + r->height > picture_y;
}

/* The height of a high room's camera, in its level, that the original would have for the player where he is in the world. */
static int camera_for_him(unsigned number, int y)
{
    const Room *r = room(number);
    int at = y - r->world_y + r->level_y - VIEW_SCREEN_WIDTH / 2, last = r->level_y + r->height - ROOM_ROWS;

    return at < r->level_y ? r->level_y : at > last ? last : at;
}

/* What a room's turn leaves as it was: all that is not the room's own, the player's or the run's. */
static struct {
    uint32_t random;
    uint16_t colours[sizeof g.saved_colours / sizeof g.saved_colours[0]];
    uint8_t marks[sizeof g.raster_marks];
    bool marked[RASTER_MARKS];
} his;

/* A frame of another room beside the player's. It is played as his own is, with him in it where he stands in the world: what it does to him,
   and he to it, is done. `x` is the camera's place in the world, `y` his own height in it. */
static void visit(unsigned number, int x, int y)
{
    int down = camera_y(here), step, step_down = 0;

    ScriptSlot flash = g.script_slots[FLASH_SLOT];

    his.random = g.random;
    memcpy(his.colours, g.saved_colours, sizeof his.colours);
    memcpy(his.marks, g.raster_marks, sizeof his.marks);
    memcpy(his.marked, g.raster_marked, sizeof his.marked);
    g.random = others_random;
    bring(number);
    if (flash.kind == KIND_FLASH && flash.rounds == 1) {        /* the flash of his item crash has just begun: it is over all that is seen */
        flash.rounds = 0;
        g.script_slots[FLASH_SLOT] = flash;
    }
    sound_hold(!same_stage(number, here));              /* the voices in memory are his stage's */
    step = camera_step_to(x - camera_x_exact(number), CAMERA_STRIDE * 2 * DOT);
    if (g.level_axis == 1)
        step_down = camera_step_to(camera_for_him(number, y) - camera_level_y(), CAMERA_STRIDE) * DOT;
    room_camera_frame(step, step_down);
    down -= camera_y(number);
    player_shift(0, down);
    hits_elsewhere(true);
    (void)objects_run();
    (void)objects_hit_tests();
    hits_elsewhere(false);
    player_shift(0, -down);
    if (g.sub_step == SUB_STEP_LEAVE && gated_from(number))
        gate_may_open();
    gate_tended();
    sound_hold(false);
    room_sprites();
    keep(number);
    others_random = g.random;
    g.random = his.random;
    memcpy(g.saved_colours, his.colours, sizeof his.colours);
    memcpy(g.raster_marks, his.marks, sizeof his.marks);
    memcpy(g.raster_marked, his.marked, sizeof his.marked);
}

/* A room that was out of sight comes alive: its camera goes to where the picture is from where it was when it was last seen. */
static void wakes(unsigned number, int x, int y)
{
    turn_begins();
    bring(number);
    travel(x / DOT - room(number)->world_x + room(number)->level_x, camera_for_him(number, y));
    keep(number);
    turn_ends();
    awake[number] = true;
}

void world_rooms_frame(void)
{
    int x, y;

    if (!map || g.game_mode != MODE_STAGE)
        return;
    x = camera_x_exact(here);
    y = player_y();
    keep(here);
    for (unsigned i = 0; i < map->count; i++) {
        if (i == here || !ready[i])
            continue;
        if (!in_sight(i, x / DOT, camera_y_of(here) + view_y, JOIN_REACH)) {
            awake[i] = false;
            continue;
        }
        if (!awake[i])
            wakes(i, x, y);
        if (had_frame[i]) {             /* as his, before he went over into the next: the picture has it without him now */
            bring(i);
            room_sprites();
            keep(i);
        } else if ((g.paused & 1) == 0) {
            visit(i, x, y);
        }
        had_frame[i] = false;
        turn = here;
        bring(here);
    }
}

void world_picture_starts(void)
{
    if (g.game_mode != MODE_STAGE_LOAD && g.game_mode != MODE_STAGE && g.game_mode != MODE_STAGE_CLEARED && g.game_mode != MODE_DEAD)
        world_leave();                  /* another screen: the title, the story, the menus */
    if (!map)
        return;
    shown_x[here] = camera_x(here);
    shown_y[here] = camera_y(here);
    view_shown_y = view_y;
}

/* Where the room stands in the picture, whose first dot is at `left`, `top` of the world. */
static PictureBox box_of(unsigned number, int left, int top)
{
    const Room *r = room(number);

    return (PictureBox){ r->world_x - left, r->world_y - top, r->world_x + r->width - left, r->world_y + r->height - top };
}

/* And where the sprites of its far scenery are seen: they are one picture with the background, which goes on behind the gate it ends at. */
static PictureBox far_box_of(unsigned number, int left, int top)
{
    PictureBox box = box_of(number, left, top);

    box.x0 -= room(number)->far_before;
    return box;
}

/* ---- the scenery past the rooms' edges ---- */

static const Piece *piece_at(const Fill *fill, int column, int row)
{
    for (unsigned i = 0; i < fill->count; i++) {
        const Piece *p = &fill->pieces[i];

        if (column >= p->column && column < p->column + p->columns && row >= p->row && row < p->row + p->rows)
            return p;
    }
    return NULL;
}

static bool scenery_piece(const void *fill, int column, int row)
{
    return piece_at(fill, column, row) != NULL;
}

static npce_map_entry scenery_tile(const void *fill, int column, int row)
{
    const Piece *p = piece_at(fill, column, row);

    return level_entry(p->from_column + (column - p->column) % p->from_columns, p->from_row + (row - p->row) % p->from_rows);
}

/* The dots of a drawing as it stands now, as entries of its room's palette. */
static const uint16_t *drawing_dots(const Drawing *d)
{
    static uint16_t dots[DRAWING_DOTS];
    unsigned frame = d->frames > 1 ? g.wave_counter / d->hold % d->frames : 0;

    if (d->made)
        return d->made();
    for (int i = 0; i < d->width * d->height && i < DRAWING_DOTS; i++) {
        if (d->sprite_dots) {
            uint8_t dot = d->sprite_dots()[i];

            dots[i] = dot != 0 ? (uint16_t)SPRITE_COLOUR(d->sprite_palette, dot) : 0;
        } else {
            char letter = d->rows[(int)frame * d->height + i / d->width][i % d->width];

            dots[i] = letter == '.' ? 0 : d->sprite_palette ? (uint16_t)SPRITE_COLOUR(d->sprite_palette, d->colours[letter - 'a']) : d->colours[letter - 'a'];
        }
    }
    return dots;
}

static void draw_drawings(int left, int top, DrawingLaid laid)
{
    for (unsigned i = 0; i < map->drawing_count; i++) {
        const Drawing *d = &map->drawings[i];
        const Room *r = room(d->room);
        int x = r->world_x + d->level_x - r->level_x - left, y = r->world_y + d->level_y - r->level_y - top;
        PictureBox box = { x, y, x + d->width, y + d->height };

        if (d->laid != laid || (d->parts & room(here)->parts) == 0 || !ready[d->room] || box.x1 <= 0 || box.x0 >= VIEW_SCREEN_WIDTH + 2 * view_shown()
            || box.y1 <= 0 || box.y0 >= ROOM_ROWS)
            continue;
        turn_begins();
        bring(d->room);
        video_room_dots(box, drawing_dots(d));
        keep(d->room);
        turn_ends();
    }
}

typedef enum Laid {
    LAID_UNDER,                         /* under the rooms: none of it is seen where a room is */
    LAID_OVER,                          /* over the rooms the view only passes */
    LAID_IN_FRONT                       /* over all that is in them */
} Laid;

static void draw_fills(int left, int top, Laid laid)
{
    for (unsigned i = 0; i < map->fill_count; i++) {
        const Fill *f = &map->fills[i];
        const Room *r = room(f->room);
        int x = r->world_x + f->level_x - r->level_x - left, y = r->world_y + f->level_y - r->level_y - top;
        PictureBox box = { x, y, x + f->width, y + f->height };

        if (laid != (f->in_front ? LAID_IN_FRONT : f->over != ROOM_NONE ? LAID_OVER : LAID_UNDER))
            continue;
        if (laid == LAID_OVER && (view_shown_y == 0 || f->over == here))
            continue;
        if ((f->parts & room(here)->parts) == 0 || !ready[f->room] || (!f->still && f->room != here && !awake[f->room]))
            continue;
        if (box.x1 <= 0 || box.x0 >= VIEW_SCREEN_WIDTH + 2 * view_shown() || box.y1 <= 0 || box.y0 >= ROOM_ROWS)
            continue;
        turn_begins();
        bring(f->room);
        video_room_scenery(box, left - shown_x[f->room], top - shown_y[f->room], left - r->world_x + r->level_x,
                           top - r->world_y + r->level_y, f->still, scenery_tile, scenery_piece, f, f->blend);
        keep(f->room);
        turn_ends();
    }
}

static void draw_scenery(int left, int top)
{
    draw_fills(left, top, LAID_UNDER);
    draw_drawings(left, top, DRAWN_UNDER);
}

/* Whether scenery draws the whole room, its own background with it. */
static bool in_scenery(unsigned number)
{
    const Room *r = room(number);

    for (unsigned i = 0; i < map->fill_count; i++) {
        const Fill *f = &map->fills[i];

        if (f->room == number && f->level_x <= r->level_x && f->level_x + f->width >= r->level_x + r->width && f->level_y <= r->level_y
            && f->level_y + f->height >= r->level_y + r->height)
            return true;
    }
    return false;
}

/* The other rooms in sight, their backgrounds or their sprites. */
static void draw_others(int left, int top, bool sprites)
{
    for (unsigned i = 0; i < map->count; i++) {
        if (i == here || !awake[i])
            continue;
        turn_begins();
        bring(i);
        if (sprites)
            video_room_sprites(left - shown_x[i], top - shown_y[i], far_box_of(i, left, top));
        else if (!in_scenery(i))
            video_room_background(box_of(i, left, top), left - shown_x[i], top - shown_y[i]);
        keep(i);
        turn_ends();
    }
}

void world_draw(int height)
{
    int margin = view_shown();
    int dx = -margin, dy = view_shown_y;          /* the picture's first dot on the screen of the player's room */
    int left = shown_x[here] + dx, top = shown_y[here] + dy;
    PictureBox but = { 0, 0, 0, 0 };    /* the original's screen, where the view is at its camera: it is this room's */

    if (view_shown_y == 0)
        but = (PictureBox){ margin, 0, margin + VIEW_SCREEN_WIDTH, height };
    if (but.x0 < box_of(here, left, top).x0)    /* the view is half in the next room: that part of it is where the two are joined */
        but.x0 = box_of(here, left, top).x0;
    if (but.x1 > box_of(here, left, top).x1)
        but.x1 = box_of(here, left, top).x1;
    keep(here);
    draw_scenery(left, top);
    draw_others(left, top, false);
    draw_fills(left, top, LAID_OVER);
    bring(here);
    if (!in_scenery(here))
        video_room_background(box_of(here, left, top), dx, dy);
    if (but.x1 != 0)
        video_room_background(but, dx, dy);
    keep(here);
    draw_drawings(left, top, DRAWN_ON);
    bring(here);
    video_room_sprites(dx, dy, far_box_of(here, left, top));
    keep(here);
    draw_others(left, top, true);
    draw_fills(left, top, LAID_IN_FRONT);
    draw_drawings(left, top, DRAWN_IN_FRONT);
    bring(here);
    video_screen_sprites();
}

/* ---- the player from room to room ---- */

/* The room `to` is the player's from here on. It is alive already, its camera at the same place of the world as the one he leaves, and he
   goes on as he was: only his height on the screen is told from another room's top. */
static void hand_over(unsigned to)
{
    bool section_changes = !same_section(here, to), stage_changes = !same_stage(here, to);
    unsigned from = here;
    int x = camera_x_exact(here), y = player_y(), down = camera_y(here), shown = shown_y[here];

    keep(here);
    video_shared_tiles_keep();
    video_screen_sprites_keep();
    if (!awake[to])
        wakes(to, x, y);
    visit(to, x, y);                    /* its frame, which his own room has had */
    bring(to);
    video_shared_tiles_bring();
    video_screen_sprites_bring();
    had_frame[from] = true;
    here = to;
    down -= camera_y(to);
    player_shift(0, down);
    view_y += down;
    view_rest += down;
    view_shown_y += shown - shown_y[to];
    if (section_changes)
        g.restart_entry = stage_section_order(g.stage, g.section_index);
    if (stage_changes)
        stage_entered_on_foot(stage_of(from));
    past_edge = false;
    settling = true;
}

static bool climbing(void)
{
    uint8_t state = the_player()->state;

    return state >= CLIMB_FIRST && state <= CLIMB_LAST;
}

/* Whether the ground holds him. */
static bool stands(void)
{
    uint8_t state = the_player()->state;

    return state < STANDS_BELOW || state == LANDS;
}

static bool in_the_air(void)
{
    uint8_t state = the_player()->state;

    return state == JUMPS || state == FALLS || state == IS_HURT || state == JUMPS_B || state == JUMPS_C || state == SLIDES_IN_AIR;
}

/* The room he has come into, by the ways that lead out of the one he is in. */
static int room_come_into(void)
{
    int x = player_x() / DOT, y = player_y(), on_screen = (int16_t)object_px_y(the_player());

    for (unsigned i = 0; i < map->passage_count; i++) {
        const Passage *p = &map->passages[i];

        if (p->left == here && x >= p->x && way_open(p, y))
            return p->right;
        if (p->right == here && x < p->x && way_open(p, y))
            return p->left;
    }
    for (unsigned i = 0; i < map->drop_count; i++) {
        const Drop *d = &map->drops[i];

        if (x < d->x0 || x >= d->x1)
            continue;
        if (d->upper == here && on_screen >= FALLEN_OUT)
            return d->lower;
        if (d->lower == here && d->stair && on_screen < CLIMBED_OUT && (climbing() || stands()))
            return d->upper;
    }
    return -1;
}

/* A gate that lets nobody back shuts when he is well past it. */
static void gates_shut(void)
{
    for (unsigned i = 0; i < map->passage_count; i++) {
        const Passage *p = &map->passages[i];
        Object *gate;

        if (!p->shuts || !open_now[i] || p->right != here || player_x() / DOT < p->x + VIEW_SCREEN_WIDTH / 2)
            continue;
        open_now[i] = false;
        keep(here);
        bring(p->left);
        gate = gate_of_room();
        if (gate)
            gate_shuts(gate);
        keep(p->left);
        bring(here);
    }
}

/* The map's own gates come down behind him. */
static void bars_fall(void)
{
    for (unsigned i = 0; i < map->portcullis_count; i++) {
        const Portcullis *p = &map->portcullises[i];

        if (is_through(p))
            bars_fell[i] = true;
        if (!bars_fell[i] || bars_down[i] == BARS_HEIGHT)
            continue;
        bars_down[i] = (uint8_t)(bars_down[i] + BARS_FALL + bars_down[i] / BARS_FALL);
        if (bars_down[i] < BARS_HEIGHT)
            continue;
        bars_down[i] = BARS_HEIGHT;
        sound_play(BARS_SOUND);
    }
}

int world_bars_down(unsigned portcullis)
{
    return bars_down[portcullis];
}

bool world_room_is_his(void)
{
    return !map || turn == here;
}

bool world_fight_waits(const Object *boss)
{
    if (!map)
        return false;
    for (unsigned i = 0; i < map->passage_count; i++)
        if (map->passages[i].shuts && map->passages[i].right == turn && open_now[i])
            return true;
    for (unsigned i = 0; i < map->portcullis_count; i++)
        if (map->portcullises[i].room == turn && !bars_fell[i])
            return true;
    return turn != here || object_px_x_signed(boss) >= VIEW_SCREEN_WIDTH + VIEW_REACH;
}

/* He stands at a shut gate from the other side and goes on: it opens for him. */
static void gate_from_behind(void)
{
    const Object *o = the_player();

    if ((int16_t)object_px_x(o) > EDGE_LEFT || !(g.pad_held & PAD_LEFT) || camera_level_x() != (int)g.scroll_x_min_screen * 256)
        return;
    for (unsigned i = 0; i < map->passage_count; i++) {
        const Passage *p = &map->passages[i];
        Object *gate;
        int y = player_y();

        if (p->right != here || !p->gated || p->shuts || open_now[i] || !awake[p->left] || y < p->y0 || y >= p->y1)
            continue;
        keep(here);
        bring(p->left);
        gate = gate_of_room();
        if (gate)
            gate_opens_for_return(gate);
        keep(p->left);
        bring(here);
    }
}

static int between(int at, int from, int to, int first, int last)      /* `first` where `at` is at `from`, `last` where it is at `to` */
{
    if (at <= from)
        return first;
    if (at >= to)
        return last;
    return first + (last - first) * (at - from) / (to - from);
}

/* The height the picture is to stand at: the player's room's own, going over into the next room's as he walks, climbs or falls there. */
static int view_wanted(void)
{
    int x = player_x() / DOT, y = player_y(), own = camera_y(here);

    for (unsigned i = 0; i < map->passage_count; i++) {
        const Passage *p = &map->passages[i];
        unsigned other = p->left == here ? p->right : p->left;

        if ((p->left != here && p->right != here) || !way_open(p, y) || x < p->slope_x0 || x >= p->slope_x1)
            continue;
        return p->left == here ? between(x, p->slope_x0, p->slope_x1, own, camera_y_of(other))
                               : between(x, p->slope_x0, p->slope_x1, camera_y_of(other), own);
    }
    for (unsigned i = 0; i < map->drop_count; i++) {
        const Drop *d = &map->drops[i];

        if ((d->upper != here && d->lower != here) || x < d->x0 || x >= d->x1)
            continue;
        if (d->stair && climbing())
            return between(y, d->top, d->landing, room(d->upper)->world_y, room(d->lower)->world_y);
        if (d->upper == here && y > room(here)->world_y + ROOM_ROWS - VIEW_REACH)
            return room(d->lower)->world_y;
    }
    return own;
}

/* The part of the way `far` that the picture goes in a frame. */
static int view_step(int far)
{
    return camera_step_to(far > 0 ? (far + VIEW_EASE - 1) / VIEW_EASE : -((-far + VIEW_EASE - 1) / VIEW_EASE), VIEW_FASTEST);
}

/* The picture's height goes on to where it is to be, softly. In a jump it goes with him, dot for dot, up into the room over his and down again:
   where he stands it is the room's own. */
static void view_goes_on(void)
{
    int high = player_y() - camera_y(here);      /* his height on his room's own screen */
    int lifted = view_rest - view_y;            /* what is left of the last jump: he has come down higher up than he was */

    view_rest += view_step(view_wanted() - camera_y(here) - view_rest);
    view_y = view_rest;
    if (in_the_air()) {
        if (world_goes_on_above() && high - stood_high < view_y)
            view_y = high - stood_high;
    } else {
        if (lifted > 0)
            view_y -= lifted + view_step(-lifted);
        stood_high = VIEW_OVER_HIM;
        if (stands() && high - view_rest < VIEW_OVER_HIM)
            stood_high = high - view_rest;
    }
}

bool world_takes_way_out(void)
{
    if (!map || g.sub_step != SUB_STEP_LEAVE || !gated_from(here))
        return false;
    gate_may_open();
    return true;
}

bool world_leads_on(uint8_t entry)
{
    return map && room_of_entry(map, g.stage, entry) >= 0;
}

/* A development aid: every enemy of the rooms that are alive, where it stands in the world. */
static void dev_cast_said(void)
{
    if (!dev_cast_wanted())
        return;
    keep(here);
    for (unsigned i = 0; i < map->count; i++) {
        if (i != here && !awake[i])
            continue;
        bring(i);
        dev_cast(i, camera_x(i), camera_y(i));
        keep(i);
    }
    bring(here);
}

void world_play_frame_ends(void)
{
    int to_x, to_y;

    if (!map)
        return;
    if (dev_camera_put(&to_x, &to_y)) { /* a development aid: his camera elsewhere in the room */
        static Object player[OBJECT_FIRST_ENEMY];

        memcpy(player, g.objects, sizeof player);
        travel(to_x, to_y);
        memcpy(g.objects, player, sizeof player);
    }
    dev_cast_said();
    gate_tended();
    if (g.game_sub_mode == 1 && g.sub_step == 0 && !g.dying) {
        int to = room_come_into();

        if (to >= 0)
            hand_over((unsigned)to);
        gates_shut();
        gate_from_behind();
        world_music_frame();
    }
    bars_fall();
    view_goes_on();
    was_x = player_x();
    was_y = player_y() * DOT;
}
