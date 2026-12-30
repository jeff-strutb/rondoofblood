/*
 * residents.c: the enemies of a joined map (residents.h).
 */
#include "object/object.h"
#include "object/residents.h"
#include "video/view.h"
#include "world/world.h"

#define DEAD 0x80u                      /* hit_status: its last hit has been taken */
#define KIND_NUMBER 0x7Fu
#define STATE_HIDDEN 4u                 /* the kinds that stand behind a wall till it breaks: until then they are the wall */

enum { SKELETON = 0x22, HANGING = 0x24, HANGING_PART = 0x25, SKELETON_BARREL = 0x32, FLYING_HEAD = 0x49, FLYING_BODY = 0x4A, BIG_SKELETON = 0x4E };

bool resident_stays(const Object *o, ObjectTablesStage stage)
{
    if (!world_joined() || stage != OBJECT_TABLES_STAGE2)
        return false;
    switch (o->kind & KIND_NUMBER) {
    case SKELETON:
    case BIG_SKELETON:
        return o->state != STATE_HIDDEN || o->substate > 1;
    case HANGING:
    case HANGING_PART:
    case SKELETON_BARREL:
    case FLYING_HEAD:
    case FLYING_BODY:
        return true;
    default:
        return false;
    }
}

static bool within(const Object *o, int reach)
{
    int x = object_px_x_signed(o);

    return x >= -reach && x < VIEW_SCREEN_WIDTH + reach;
}

bool resident_rests(const Object *o)
{
    unsigned kind = o->kind & KIND_NUMBER;

    if (kind == FLYING_HEAD || kind == FLYING_BODY)     /* it goes round where it is and keeps its own place in the level */
        return false;
    return world_travels() || !within(o, view_reach());
}

bool resident_unseen(const Object *o)
{
    return world_joined() && (world_travels() || !within(o, view_reach()));
}

bool resident_waits(Object *o)
{
    if (!world_joined() || o->met)
        return false;
    if (world_travels())
        return true;
    if (within(o, VIEW_REACH) || (o->hit_status & DEAD) != 0 || o->hurt_timer != 0)
        o->met = true;
    return !o->met;
}
