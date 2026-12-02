/*
 * harness.h: what the unit harness's parts share (native/checks/unit/README.md).
 *
 * The record's side is src/rondo, unedited, linked against machine.c. The native side is native/rondo/src, linked
 * as it is. A unit pairs one routine of each; a case is a staged state that both are given.
 */
#ifndef UNIT_HARNESS_H
#define UNIT_HARNESS_H

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ---------------------------------------------------------------- the machine (machine.c) */

void machine_init(const char *disc_dir);        /* the directory tools/rondo/disc.py wrote (track02.bin) */
/* Makes the sectors a case names resident, from the disc's own bytes: "kernel" (sectors 0043 to 004A at $4000, banks 69
   and 6A), or a list "0043-004A,0100" of sectors the generated residency table knows (residency.gen.c), `stage:NN` (every sector filed
   under a file whose name has "stageNN_", NN in hex: the stage's object overlay) or `file:TEXT` (every sector filed under
   a file whose name has TEXT), or a block "4D+12@75:8000". 0 on success,
   -1 with machine_error() set. Cumulative until machine_clear_resident(). */
int machine_resident(const char *spec);
void machine_clear_resident(void);
const char *machine_error(void);
const char *machine_disc_dir(void);             /* where track02.bin is */
/* Back to the start of a case: work RAM and the I/O page zero, the resident banks as their sectors were loaded, the
   mapping at its default, the registers zero with S at $FF, the PSG log empty. */
void machine_reset(void);
void machine_map(unsigned mpr, uint8_t bank);   /* MPR `mpr` (0 to 7) to `bank` */
int machine_sector_resident(unsigned sector);
/* A byte of RAM by bank and logical address, for staging and for the field map: no port, no log, no reach. A bank the
   machine holds only (F8 to FB, 68 to 87). */
uint8_t *machine_bank_memory(uint8_t bank);     /* the live 8 KB of a bank the machine holds, or NULL */
uint8_t machine_peek(uint8_t bank, uint16_t addr);
void machine_poke(uint8_t bank, uint16_t addr, uint8_t value);

typedef struct PsgWrite {
    uint32_t tick;
    uint8_t reg;                                /* 0 to 9: $0800 to $0809 */
    uint8_t value;
} PsgWrite;
extern uint32_t machine_tick;                   /* stamped on each PSG write; a case that wants time advances it */
unsigned machine_psg_count(void);
void machine_psg_clear(void);                  /* forget the log so far (the sound check decodes it every tick) */
const PsgWrite *machine_psg_log(void);
/* The log in the form nativepce/tools/npce-check reads: `music HZ`, then a line a write, `TICK REG VALUE`. */
void machine_psg_write_file(FILE *out, unsigned hz);

/* ---------------------------------------------------------------- reaches (machine.c) */

/* A reach outside the machine: a hardware port, the System Card, original code, an interrupt wait. It ends the case. */
void harness_reach(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));
extern jmp_buf *harness_jump;                   /* where a reach lands; NULL outside a case (it then aborts) */
extern char harness_reach_text[256];            /* the reach that ended the case */
extern const char *harness_routine;             /* the record's routine the case runs, named in every report */

/* ---------------------------------------------------------------- logged services (services.c, services.csv) */

#define SERVICE_ARGS 4
typedef struct ServiceCall {
    uint16_t id;                                /* index into service_names */
    uint32_t arg[SERVICE_ARGS];
} ServiceCall;
extern const char *const service_names[];       /* services_table.gen.c */
extern const unsigned service_name_count;
void service_reset(void);                       /* both logs empty, at the start of a case */
void service_record(unsigned id, uint32_t a, uint32_t b, uint32_t c, uint32_t d);   /* the record's routine called it */
void service_native(unsigned id, uint32_t a, uint32_t b, uint32_t c, uint32_t d);   /* the native routine called it */
unsigned service_count(int native);
const ServiceCall *service_get(int native, unsigned i);
const char *service_name(unsigned id);
int service_differ(char *out, size_t max);     /* 0 same, else the first difference in words */

/* ---------------------------------------------------------------- the generated tables */

typedef struct RoutineEntry {                   /* routines.gen.c: every @routine with an abi_ wrapper */
    uint16_t sector, offset;
    uint8_t bank;
    uint16_t run;
    void (*fn)(void);
    const char *name;
} RoutineEntry;
extern const RoutineEntry routine_table[];
extern const unsigned routine_count;

typedef struct ResidentSector {                 /* residency.gen.c: from the @routine/@run tags and overlay_sectors.csv */
    uint16_t sector;
    uint8_t bank;
    uint16_t base;                              /* the run address of the sector's first byte in that bank */
    const char *files;                          /* the record files filed in the sector (";" between), for stage:NN and file: */
} ResidentSector;
extern const ResidentSector resident_table[];
extern const unsigned resident_count;

/* fieldmap.gen.c: state_fields.csv as C. */
typedef struct FieldDef {
    const char *name;
    uint16_t address;
    uint8_t size, bank, big_endian;
    uint16_t count, stride;
    void *(*where)(unsigned element);           /* the element's place in g */
    unsigned csize;                             /* its width in g, bytes */
} FieldDef;
extern const FieldDef field_table[];
extern const unsigned field_count;
void fields_g_clear(void);                      /* g to zero, before a case */
void fields_mem_to_g(void);                    /* the machine's memory, through the map, into g */
void fields_g_to_mem(uint8_t *image);           /* g, through the map, into an image of the mapped bytes */
void fields_mem_image(uint8_t *image);          /* the machine's memory over the same bytes */
unsigned fields_image_bytes(void);
/* Names the field a byte of the image belongs to, for a report: "objects[].kind[5]". */
void fields_describe(unsigned image_offset, char *out, unsigned max);

/* ---------------------------------------------------------------- units (unit_*.c, run.c) */

#define UNIT_MAX_IN 8
#define UNIT_MAX_OUT 8

typedef struct UnitIn {
    const char *name;
    uint32_t max;                               /* the input's range is 0 to max */
} UnitIn;

typedef struct Unit {
    const char *name;                           /* what a case file calls it */
    const char *record;                         /* the record's routine: its name in the report */
    const char *native;                         /* the native routine or routines */
    int nin;
    UnitIn in[UNIT_MAX_IN];
    int nout;
    const char *out[UNIT_MAX_OUT];              /* the results both sides give, by name */
    int compare_state;                          /* also compare every field of g's map, written by either side */
    int expect;                                 /* unused (0): what a case must give is on its line (expect=), default pass */
    /* The record's side: stage the machine (memory by the record's own names, registers), run its routine, read
       its results. */
    void (*stage)(const uint32_t *in);
    void (*run_record)(void);
    void (*read_record)(uint32_t *out);
    /* The native side: its routine from the same inputs; g (compare_state) is loaded from the staged memory first. */
    void (*run_native)(const uint32_t *in, uint32_t *out);
} Unit;

/* Each unit file lists its units; run.c finds them by these names. */
extern const Unit *const math_units[];
extern const unsigned math_unit_count;
/* Stage 5 groups (cases/system/unit_system.c, cases/video/unit_video.c): present when build.py finds them (HAVE_SYSTEM,
   HAVE_VIDEO). */
extern const Unit *const system_units[];
extern const unsigned system_unit_count;
extern const Unit *const video_units[];
extern const unsigned video_unit_count;
extern const Unit *const menu_units[];       /* cases/menu/unit_menu.c (HAVE_MENU) */
extern const unsigned menu_unit_count;
extern const Unit *const hud_units[];        /* cases/hud/unit_hud.c (HAVE_HUD) */
extern const unsigned hud_unit_count;
extern const Unit *const player_units[];     /* cases/player/unit_player.c (HAVE_PLAYER) */
extern const unsigned player_unit_count;
extern const Unit *const object_units[];     /* cases/object/unit_object.c (HAVE_OBJECT) */
extern const unsigned object_unit_count;
extern const Unit *const proof_units[];
extern const unsigned proof_unit_count;

#endif
