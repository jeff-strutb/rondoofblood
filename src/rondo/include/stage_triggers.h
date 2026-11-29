/* stage_triggers.h: the stage objects that wait for a hit (stage_triggers.c). */
#ifndef RONDO_STAGE_TRIGGERS_H
#define RONDO_STAGE_TRIGGERS_H

#include <stdbool.h>
#include <stdint.h>

/* How a trigger's frame ended, which decides what its exit shows. */
typedef enum { TRIGGER_RECORD_LOADED, TRIGGER_NOT_ALLOWED, TRIGGER_NOT_HIT, TRIGGER_HIT_TOO_OFTEN, TRIGGER_STARTED } TriggerHow;

typedef struct {
    TriggerHow how;
    uint8_t a;       /* the byte the last load or compare worked on */
    uint8_t y;       /* Y where the path sets it */
    bool y_set;
    bool carry;      /* the carry the first frame's rotates left */
    bool overflow;   /* the overflow of the first frame's add */
} TriggerEnd;

TriggerEnd StageTriggerObject(uint8_t x);
TriggerEnd StageTriggerObjectB(uint8_t x);

/* What each way of ending leaves in A, N, Z, C, V and Y. */
void trigger_exit_shim(TriggerEnd end);

#endif
