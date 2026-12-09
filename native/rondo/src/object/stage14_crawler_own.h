/*
 * stage14_crawler_own.h: the own-state views of object/stage14_crawler.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14_CRAWLER_OWN_H
#define RONDO_OBJECT_STAGE14_CRAWLER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $37's own state: the piece of the crawler that falls. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0 (work_d): its list (stage14_toss_list) */
    uint8_t frames;                     /* place 1 (work_e): its frames before it becomes debris */
} Stage14TossOwn;
OBJECT_OWN_FITS(Stage14TossOwn);

/* Kind $35's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames it goes on before it stops, set after a throw */
    uint8_t side;                       /* place 1 (work_e): which way it drifts: 1 when it is left of the player, 0 right */
    uint8_t throws;                     /* place 2 (work_f): throws made */
} Stage14CrawlerOwn;
OBJECT_OWN_FITS(Stage14CrawlerOwn);

#endif
