/*
 * stage7_platforms.c: zStage 7's tops the player stands on (the record's stage07_calls_c.c): kind $21, a top that sinks under
 * the player and rises back when he leaves it, throwing him up if he leaves it moving.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage7_tables.h"
#include "object/contact.h"
#include "object/stage7.h"
#include "player/player.h"

/* The sinking top's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t height;                     /* the height of the top the player stands on; it sinks while stood on */
    uint8_t stood_on;                   /* 1 while the player stands on it */
    uint8_t frames;                     /* the frames stood on, counted to the first eight */
} SinkingTop;
OBJECT_OWN_FITS(SinkingTop);

static SinkingTop *top(Object *o) { return OBJECT_OWN(SinkingTop, o); }

#define PUSH_RIDING 0x10u               /* g.player_push: carried by what he stands on */
#define PUSH_SIDES 0x06u                /* g.player_push: the side pushes the contact test may set */
#define SINK_TABLE_FRAMES 8u
#define LOW_FLOOR 0xFAu                 /* the player this far down his screen is past the tops */
#define KICK_SPEED (-0x340)             /* the player's Y speed when he leaves a sunk top moving */
#define SUB_MODE_NO_KICK 4

/*
 * @routine 0BFB:1A0 RiseBackAndKick0BFB
 * WHAT IT DOES: Raises the top by 1 while it is below its full height; if the player had stood on it and now moves up or down,
 * unless the game is in sub-mode 4, halves his X speed and throws him up; then he is off it.
 */
static void rise_back_and_kick(Object *o)
{
    Object *player = &g.objects[PLAYER_SLOT];

    if (top(o)->height < stage7_sink_full_height(o->start_arg))
        top(o)->height++;
    if (top(o)->stood_on && (uint16_t)player->vy >= 0x100 && g.game_sub_mode != SUB_MODE_NO_KICK) {
        player->vx = (int16_t)(player->vx >> 1);
        player->vy = KICK_SPEED;
    }
    top(o)->stood_on = 0;
    top(o)->frames = 0;
}

/* The player stands on it: he rides it, pushed back by his own X speed; for the first eight frames it drops by the table, then
   it sinks one on every other frame and the push is halved. */
static void sink_while_stood_on(Object *o)
{
    top(o)->stood_on = 1;
    g.player_push |= PUSH_RIDING;
    g.push_x = (uint16_t)-g.objects[PLAYER_SLOT].vx;
    if (top(o)->frames < SINK_TABLE_FRAMES) {
        top(o)->height = (uint8_t)(top(o)->height - stage7_sink_first_drop(top(o)->frames));
        top(o)->frames++;
    } else if ((g.wave_counter & 1) == 0) {
        g.push_x = (uint16_t)((int16_t)g.push_x >> 1);
        top(o)->height--;
    }
}

/*
 * @routine 0BFB:127 SinkUnderPlayer0BFB
 * WHAT IT DOES: Unless the player is on his second screen down or low on his first, tests his contact with the top (its width by
 * its start argument, its height as it has sunk); the side pushes are cleared; standing on it, it sinks under him, else it rises
 * back.
 */
static void sink_under_player(Object *o, unsigned slot)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    bool on_top;

    if (object_y_screen(player) == 1 || object_px_y_in_screen(player) >= LOW_FLOOR)
        return;
    if (top(o)->height == 0)
        return;
    on_top = object_contact_with_player(slot, stage7_sink_width(o->start_arg), top(o)->height);
    g.player_push &= (uint8_t)~PUSH_SIDES;
    if (on_top)
        sink_while_stood_on(o);
    else
        rise_back_and_kick(o);
}

/*
 * @routine 0BFB:10D StartSinkingTop0BFB
 * WHAT IT DOES: Kind $21. In state 0 loads the record and gives the top its full height by its start argument; later, it sinks
 * under the player and rises back.
 */
void stage7_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        sink_under_player(o, slot);
        return;
    }
    (void)object_load_record(slot);
    top(o)->height = stage7_sink_full_height(o->start_arg);
}
