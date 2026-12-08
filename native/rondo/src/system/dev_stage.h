/*
 * dev_stage.h: a stage as the original's one byte, for the development aids only (the recorder's records, the state files' names and
 * lines, the development start, the sound replay): the stage's number (twice its level, plus 1 for the second route), bit 7 the secret
 * version, bit 6 a restart request. The game itself never forms or reads this byte (data/stage_id.h).
 */
#ifndef RONDO_DEV_STAGE_H
#define RONDO_DEV_STAGE_H

#include "data/stage_id.h"

static inline unsigned dev_stage_number(StageId s)
{
    return (s.secret ? 0x80u : 0u) | (s.restart ? 0x40u : 0u) | ((unsigned)s.level * 2u + (s.route_second ? 1u : 0u));
}

static inline StageId dev_stage_from_number(unsigned number)
{
    unsigned plain = number & 0x3Fu;

    return (StageId){ (uint8_t)(plain / 2u), (plain % 2u) != 0, (number & 0x80u) != 0, (number & 0x40u) != 0 };
}

#endif
