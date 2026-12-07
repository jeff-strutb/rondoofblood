/*
 * object_stages.h: what the generated files call each copy of the object tables. The extraction readers (read/) still key their
 * tables by the original's overlay (their ObjectOverlay, named by sector); everything the generator writes is keyed and named by
 * the stage the copy belongs to (src/data/object_tables.h ObjectTablesStage, same order). Stage 1's two routes share one copy.
 */
#ifndef TABLEGEN_OBJECT_STAGES_H
#define TABLEGEN_OBJECT_STAGES_H

#include "data/object_tables.h"

typedef struct ObjectStageName {
    const char *stem;                   /* "stage2s": the end of the generated names (object_data_<stem>, tables_<stem>) */
    const char *key;                    /* "OBJECT_TABLES_STAGE2S": the game's enum value */
} ObjectStageName;

#define OBJECT_STAGE_NAME(overlay, stem, key) [overlay] = { stem, key }

static inline const ObjectStageName *object_stage_name(ObjectOverlay overlay)
{
    static const ObjectStageName names[OBJECT_OVERLAYS] = {
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0259, "stage1", "OBJECT_TABLES_STAGE1"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0519, "stage2", "OBJECT_TABLES_STAGE2"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_07D9, "stage4", "OBJECT_TABLES_STAGE4"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0D59, "stage8", "OBJECT_TABLES_STAGE8"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0BF9, "stage7", "OBJECT_TABLES_STAGE7"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0A99, "stage6", "OBJECT_TABLES_STAGE6"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0939, "stage5", "OBJECT_TABLES_STAGE5"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0EB9, "stage9", "OBJECT_TABLES_STAGE9"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_1019, "stage10", "OBJECT_TABLES_STAGE10"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_1179, "stage11", "OBJECT_TABLES_STAGE11"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_12D9, "stage12", "OBJECT_TABLES_STAGE12"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_1619, "stage14", "OBJECT_TABLES_STAGE14"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_18D9, "stage16", "OBJECT_TABLES_STAGE16"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_05C9, "stage2s", "OBJECT_TABLES_STAGE2S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0729, "stage3s", "OBJECT_TABLES_STAGE3S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0889, "stage4s", "OBJECT_TABLES_STAGE4S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_09E9, "stage5s", "OBJECT_TABLES_STAGE5S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0B49, "stage6s", "OBJECT_TABLES_STAGE6S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0CA9, "stage7s", "OBJECT_TABLES_STAGE7S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0E09, "stage8s", "OBJECT_TABLES_STAGE8S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_0F69, "stage9s", "OBJECT_TABLES_STAGE9S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_10C9, "stage10s", "OBJECT_TABLES_STAGE10S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_13F9, "stage12s", "OBJECT_TABLES_STAGE12S"),
    OBJECT_STAGE_NAME(OVERLAY_SECTOR_16C9, "stage14s", "OBJECT_TABLES_STAGE14S"),
    };

    return &names[overlay];
}

#endif
