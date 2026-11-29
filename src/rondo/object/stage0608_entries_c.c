/*
 * Routines of the overlays of stages 06 to 08 whose entries the code map also decodes a byte or two off (jump tables
 * read past their end): each place here was settled from the bytes as the real instruction stream.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "stage08_calls_c.h"
#include "stage0608_entries_c.h"

enum {
    DEBRIS_SOUND = 0x19, LOADED_WAIT = 0x50
};

/*
 * @routine 0A8E:0FB ReloadStageEntryAndScroll0A8E
 * @run 6B:88FB
 * WHAT IT DOES: Reloads the stage's entry with the scroll's place kept: the screen and X low byte of the scroll
 * into zBiosAl and zBiosAh, the scroll's tables zeroed, the player's sprite flip cleared, the entry loaded
 * (zField8E kept across it), the bank mapped and the scroll set up; where the raster effect's table says so, the
 * tables are zeroed and the entry loaded again with the effect's scroll; at the end the tables are zeroed and the
 * entry loaded a last time (Stage 06's $8000 overlay; stages 07 and 08 hold the same bytes here).
 * HOW: TAI from the kernel's zero bytes; the calls to the routines loaded at $8952, $80B7, $A94C and $A9B1, each to
 * the one the overlay holds; a table read by zRasterEffect.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: as LoadStageEntryI at $8952, which it runs on into.
 */
enum {
    ReloadStageEntryAndScroll0A8ERasterReload = 0x88CE,   /* nonzero for the raster effects that load twice */
};

/* The registers the block moves push and the callees are entered with, set where the assembly loads them. */
static void reload_a_shim(uint8_t value)
{
    cpu.a = value;
    abi_nz(value);
}

static void reload_y_shim(uint8_t value)
{
    cpu.y = value;
    abi_nz(value);
}

/* The scroll's tables zeroed from the kernel's zero bytes. */
static void clear_scroll_tables(void)
{
    tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0x00]), 0x0030);
    tai(KernelZeros, ADDR_OF(SCROLLE->f3e66[0x00]), 0x0088);
}

/* LoadStageEntryI at $8952 with zField8E kept across it. */
static void load_entry_keeping_field8e(uint16_t ret)
{
    uint8_t kept = RD8(ZP->field8e);

    reload_a_shim(kept);
    push8(kept);
    call_routine(ret, 0x8952);
    kept = pull8();
    reload_a_shim(kept);
    WR8(ZP->field8e, kept);
}

void ReloadStageEntryAndScroll0A8E(void)
{
    uint8_t value, effect;

    value = RD8(SCROLLE->x_hi_screen[0x00]);
    WR8(ZP->bios_a.lo, value);
    value = RD8(SCROLL->x_lo[0x00]);
    reload_a_shim(value);
    WR8(ZP->bios_a.hi, value);
    clear_scroll_tables();
    WR8(OBJ->sprite_flip[0x00], 0);
    load_entry_keeping_field8e(0x891B);
    call_routine(0x8921, 0x80B7);
    call_routine(0x8924, 0xA94C);
    effect = RD8(ZP->raster_effect);
    reload_y_shim(effect);
    value = rd8((uint16_t)(ReloadStageEntryAndScroll0A8ERasterReload + effect));
    reload_a_shim(value);
    if (value != 0) {
        clear_scroll_tables();
        load_entry_keeping_field8e(0x893E);
        call_routine(0x8944, 0xA9B1);
    }
    clear_scroll_tables();
    /* falls into $8952 */
    run_routine(0x8952);
}

void abi_ReloadStageEntryAndScroll0A8E(void)
{
    ReloadStageEntryAndScroll0A8E();
}

/*
 * @routine 0A9A:0BC DebrisFlightStep0A9A
 * @run 70:A8BC
 * WHAT IT DOES: One frame of a debris piece's flight: sound $19 and a burst, then OBJ_WORK_D counts the flight's
 * steps; until the count of its record (OBJ_WORK_E) it moves by the step's speeds; then it sets its OBJ_START_ARG's
 * bit in zField8F, turns into the record's next kind and stops (Stage 06's overlay).
 * HOW: SoundCommand, StartDebrisBurst, table reads by the record and the step, ApplyVelocity; BitMaskFromIndex.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the sound command keeps it). Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    DebrisFlightStep0A9ASteps = 0xB677,   /* the number of steps of each record */
    DebrisFlightStep0A9AKinds = 0xB67C,   /* the kind each record turns into */
    DebrisFlightStep0A9ASpeeds = 0xB67D,   /* X and Y speed high bytes per step */
};

void DebrisFlightStep0A9A(uint8_t slot, uint8_t y)
{
    uint8_t record, step, speeds, arg, bit, kind;

    jsr_push(0xA8C1);
    (void)SoundCommand(DEBRIS_SOUND, slot, y);
    jsr_pop();
    jsr_push(0xA8C6);
    (void)StartDebrisBurst(slot, 1, y);
    jsr_pop();
    record = RD8(OBJ->work_e[slot]);
    INC8(OBJ->work_d[slot]);
    step = RD8(OBJ->work_d[slot]);
    if (step < rd8((uint16_t)(DebrisFlightStep0A9ASteps + record))) {
        step = RD8(OBJ->work_d[slot]);
        speeds = (uint8_t)((step - 1) << 1);
        speeds = (uint8_t)(speeds + RD8(OBJ->work_e[slot]));
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(DebrisFlightStep0A9ASpeeds + speeds)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(DebrisFlightStep0A9ASpeeds + 1 + speeds)));
        jsr_push(0xA8ED);
        (void)ApplyVelocity(slot);
        jsr_pop();
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    jsr_push(0xA8F4);
    bit = BitMaskFromIndex(arg);
    jsr_pop();
    bit = (uint8_t)(bit | RD8(ZP->field8f));
    WR8(ZP->field8f, bit);
    record = RD8(OBJ->work_e[slot]);
    kind = rd8((uint16_t)(DebrisFlightStep0A9AKinds + record));
    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_DebrisFlightStep0A9A(void)
{
    DebrisFlightStep0A9A(cpu.x, cpu.y);
}

/*
 * @routine 0A9E:125 LoadWaitAndClearWork0A9E
 * @run 71:C925
 * WHAT IT DOES: Loads the object's record, sets a wait of $50 in OBJ_WORK_D and clears OBJ_WORK_E and OBJ_WORK_F
 * (Stage 06's overlay).
 * HOW: LoadObjectRecord, three stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadWaitAndClearWork0A9E(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    jsr_push(0xC928);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
    WR8(OBJ->work_d[slot], LOADED_WAIT);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_f[slot], 0);
}

void abi_LoadWaitAndClearWork0A9E(void)
{
    LoadWaitAndClearWork0A9E(cpu.x);
}

/*
 * @routine 0BFA:0BC DebrisFlightStep0BFA
 * @run 70:A8BC
 * WHAT IT DOES: One frame of a debris piece's flight: sound $19 and a burst, then OBJ_WORK_D counts the flight's
 * steps; until the count of its record (OBJ_WORK_E) it moves by the step's speeds; then it sets its OBJ_START_ARG's
 * bit in zField8F, turns into the record's next kind and stops (Stage 07's overlay).
 * HOW: SoundCommand, StartDebrisBurst, table reads by the record and the step, ApplyVelocity; BitMaskFromIndex.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the sound command keeps it). Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    DebrisFlightStep0BFASteps = 0xB036,   /* the number of steps of each record */
    DebrisFlightStep0BFAKinds = 0xB03B,   /* the kind each record turns into */
    DebrisFlightStep0BFASpeeds = 0xB03C,   /* X and Y speed high bytes per step */
};

void DebrisFlightStep0BFA(uint8_t slot, uint8_t y)
{
    uint8_t record, step, speeds, arg, bit, kind;

    jsr_push(0xA8C1);
    (void)SoundCommand(DEBRIS_SOUND, slot, y);
    jsr_pop();
    jsr_push(0xA8C6);
    (void)StartDebrisBurst(slot, 1, y);
    jsr_pop();
    record = RD8(OBJ->work_e[slot]);
    INC8(OBJ->work_d[slot]);
    step = RD8(OBJ->work_d[slot]);
    if (step < rd8((uint16_t)(DebrisFlightStep0BFASteps + record))) {
        step = RD8(OBJ->work_d[slot]);
        speeds = (uint8_t)((step - 1) << 1);
        speeds = (uint8_t)(speeds + RD8(OBJ->work_e[slot]));
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(DebrisFlightStep0BFASpeeds + speeds)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(DebrisFlightStep0BFASpeeds + 1 + speeds)));
        jsr_push(0xA8ED);
        (void)ApplyVelocity(slot);
        jsr_pop();
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    jsr_push(0xA8F4);
    bit = BitMaskFromIndex(arg);
    jsr_pop();
    bit = (uint8_t)(bit | RD8(ZP->field8f));
    WR8(ZP->field8f, bit);
    record = RD8(OBJ->work_e[slot]);
    kind = rd8((uint16_t)(DebrisFlightStep0BFAKinds + record));
    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_DebrisFlightStep0BFA(void)
{
    DebrisFlightStep0BFA(cpu.x, cpu.y);
}

/*
 * @routine 0D5C:113 FollowYWithOffset0D5C
 * @run 70:B913
 * WHAT IT DOES: Takes the slot OBJ_WORK_D plus OBJ_WORK_E names into Y, then follows it as FollowYAndCount0D5C does
 * (Stage 08's overlay).
 * HOW: An add into Y; it runs into FollowYAndCount0D5C.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FollowYWithOffset0D5C(uint8_t slot)
{
    uint8_t from;

    from = RD8(OBJ->work_d[slot]);
    from = (uint8_t)(from + RD8(OBJ->work_e[slot]));
    FollowYAndCount0D5C(slot, from);                      /* falls into $B91B */
}

void abi_FollowYWithOffset0D5C(void)
{
    FollowYWithOffset0D5C(cpu.x);
}
