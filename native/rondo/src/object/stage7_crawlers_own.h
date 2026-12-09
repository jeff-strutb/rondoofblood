/*
 * stage7_crawlers_own.h: the own-state views of object/stage7_crawlers.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_CRAWLERS_OWN_H
#define RONDO_OBJECT_STAGE7_CRAWLERS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The flier's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t swing;                      /* the angle of its swing, 2 a frame */
} Flier;
OBJECT_OWN_FITS(Flier);

/* The crawler spawner's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* its frames to the next crawler */
} CrawlerSpawner;
OBJECT_OWN_FITS(CrawlerSpawner);

/* A crawler piece's own state, which the crawler sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* 0 to 7: its row of starts */
} CrawlerPiece;
OBJECT_OWN_FITS(CrawlerPiece);

#endif
