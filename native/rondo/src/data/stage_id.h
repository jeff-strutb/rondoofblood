/*
 * stage_id.h: a stage as a typed whole. The original held it in one byte (zStage, zStageRequested): the stage's number (twice its
 * level, plus 1 for the second route), bit 7 the secret version, bit 6 a restart request. Here each is its own field: the level
 * (the original's number halved), the route, the secret flag and the restart flag. Nothing computes with the packed byte; the
 * generator (tools/tablegen) reads the disc's numbers and writes the typed keys of the tables.
 */
#ifndef RONDO_STAGE_ID_H
#define RONDO_STAGE_ID_H

#include <stdbool.h>
#include <stdint.h>

typedef struct StageId {
    uint8_t level;                      /* 0 to 8: the stage's level */
    bool route_second;                  /* the second route of the level (stages 5, 7, 9, 11 and the secret stages the second route reaches) */
    bool secret;                        /* the level's secret version */
    bool restart;                       /* a request to run the stage again, with no change of stage (a request only) */
} StageId;

#define STAGE_ID(level_, route_second_, secret_, restart_) ((StageId){ (level_), (route_second_), (secret_), (restart_) })
/* The same as an initializer, for a table's entry (a compound literal is not a constant there). */
#define STAGE_ID_INIT(level_, route_second_, secret_, restart_) { (level_), (route_second_), (secret_), (restart_) }

static inline bool stage_equal(StageId a, StageId b)
{
    return a.level == b.level && a.route_second == b.route_second && a.secret == b.secret && a.restart == b.restart;
}

/* The stage as a table's key: its level, route and secret flag, with the restart request left out. */
static inline bool stage_same_route(StageId a, StageId b)
{
    return a.level == b.level && a.route_second == b.route_second && a.secret == b.secret;
}

#endif
