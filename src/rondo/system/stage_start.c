/* Starting a stage's lists: the list channel and the script slot its section names. */
#include "machine.h"
#include "access.h"
#include "routines.h"
#include "ram.h"
#include "stage_map.h"

enum { SCRIPT_SLOT = 6, LISTS_AT = 0x88B1, LIST_RETURN_1 = 0x03, LIST_RETURN_2 = 0x0B, LIST_RETURN_3 = 0x0E };

/*
 * Clears the list channels, starts channel 0 as kind 2 with the list the overlay names for the
 * section, expands the section's stage lists, and starts script slot 6 with the script the
 * overlay names for the section and the character playing (two scripts a section). at is the address
 * the build runs at; slot the script slot it starts.
 */
/* The registers the list channel start leaves: the callee's block move saves them on the stack. */
static void channel_registers_shim(uint8_t a, uint8_t x)
{
    cpu.a = a;
    cpu.x = x;
}

StageStartEnd StartStageListsAt(uint16_t at, uint16_t lists_at, uint16_t scripts_at, StageListEnd (*expand)(void),
                               uint8_t slot)
{
    StageStartEnd end;
    uint8_t x;
    uint8_t list;
    uint8_t script;
    uint8_t section;

    jsr_push((uint16_t)(at + LIST_RETURN_1));
    ClearListChannels();
    jsr_pop();
    x = RD8(ZP->field82);
    list = rd8((uint16_t)(lists_at + x));
    jsr_push((uint16_t)(at + LIST_RETURN_2));
    channel_registers_shim(StartListChannel0Kind2(list), 0);
    jsr_pop();
    jsr_push((uint16_t)(at + LIST_RETURN_3));
    expand();
    jsr_pop();
    section = RD8(ZP->field82);
    end.index = add_bytes((uint8_t)(section << 1), RD8(ZP->character), false);
    script = rd8((uint16_t)(scripts_at + end.index.value));
    end.script = StartScriptSlotKind1(script, slot);
    return end;
}

void StartStageListsExitShim(StageStartEnd end, uint8_t slot)
{
    script_slot_exit_shim(end.script);
    cpu.x = slot;
    abi_flag(P_C, end.index.carry);
    abi_flag(P_V, end.index.overflow);
}

/*
 * @routine 024E:0B1 StartStageLists
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageLists(void)
{
    return StartStageListsAt(LISTS_AT, 0x9B86, 0x9B8E, ExpandStageLists, SCRIPT_SLOT);
}

void abi_StartStageLists(void)
{
    StartStageListsExitShim(StartStageLists(), SCRIPT_SLOT);
}

/*
 * @routine 050E:0B1 StartStageListsB
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9C12 and $9C1A.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsB(void)
{
    return StartStageListsAt(LISTS_AT, 0x9C12, 0x9C1A, ExpandStageListsB, SCRIPT_SLOT);
}

void abi_StartStageListsB(void)
{
    StartStageListsExitShim(StartStageListsB(), SCRIPT_SLOT);
}

/*
 * @routine 05BE:0B1 StartStageListsC
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9E6D and $9E75.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsC(void)
{
    return StartStageListsAt(LISTS_AT, 0x9E6D, 0x9E75, ExpandStageListsC, SCRIPT_SLOT);
}

void abi_StartStageListsC(void)
{
    StartStageListsExitShim(StartStageListsC(), SCRIPT_SLOT);
}

/*
 * @routine 071E:0B1 StartStageListsD
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9F31 and $9F39.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsD(void)
{
    return StartStageListsAt(LISTS_AT, 0x9F31, 0x9F39, ExpandStageListsD, SCRIPT_SLOT);
}

void abi_StartStageListsD(void)
{
    StartStageListsExitShim(StartStageListsD(), SCRIPT_SLOT);
}

/*
 * @routine 07CE:0B1 StartStageListsE
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9CC6 and $9CCA.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsE(void)
{
    return StartStageListsAt(LISTS_AT, 0x9CC6, 0x9CCA, ExpandStageListsE, SCRIPT_SLOT);
}

void abi_StartStageListsE(void)
{
    StartStageListsExitShim(StartStageListsE(), SCRIPT_SLOT);
}

/*
 * @routine 087E:0B1 StartStageListsF
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9E61 and $9E62.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsF(void)
{
    return StartStageListsAt(LISTS_AT, 0x9E61, 0x9E62, ExpandStageListsF, SCRIPT_SLOT);
}

void abi_StartStageListsF(void)
{
    StartStageListsExitShim(StartStageListsF(), SCRIPT_SLOT);
}

/*
 * @routine 092E:0B1 StartStageListsG
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9CC3 and $9CCB.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsG(void)
{
    return StartStageListsAt(LISTS_AT, 0x9CC3, 0x9CCB, ExpandStageListsG, SCRIPT_SLOT);
}

void abi_StartStageListsG(void)
{
    StartStageListsExitShim(StartStageListsG(), SCRIPT_SLOT);
}

/*
 * @routine 09DE:0B1 StartStageListsH
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9EA8 and $9EA9.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsH(void)
{
    return StartStageListsAt(LISTS_AT, 0x9EA8, 0x9EA9, ExpandStageListsH, SCRIPT_SLOT);
}

void abi_StartStageListsH(void)
{
    StartStageListsExitShim(StartStageListsH(), SCRIPT_SLOT);
}

/*
 * @routine 0A8E:0B1 StartStageListsI
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9C9C and $9CA4.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsI(void)
{
    return StartStageListsAt(LISTS_AT, 0x9C9C, 0x9CA4, ExpandStageListsI, SCRIPT_SLOT);
}

void abi_StartStageListsI(void)
{
    StartStageListsExitShim(StartStageListsI(), SCRIPT_SLOT);
}

/*
 * @routine 0B3E:0B1 StartStageListsJ
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9E73 and $9E74.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsJ(void)
{
    return StartStageListsAt(LISTS_AT, 0x9E73, 0x9E74, ExpandStageListsJ, SCRIPT_SLOT);
}

void abi_StartStageListsJ(void)
{
    StartStageListsExitShim(StartStageListsJ(), SCRIPT_SLOT);
}

/*
 * @routine 0BEE:0B1 StartStageListsK
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9CBB and $9CBE.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsK(void)
{
    return StartStageListsAt(LISTS_AT, 0x9CBB, 0x9CBE, ExpandStageListsK, SCRIPT_SLOT);
}

void abi_StartStageListsK(void)
{
    StartStageListsExitShim(StartStageListsK(), SCRIPT_SLOT);
}

/*
 * @routine 0C9E:0B1 StartStageListsL
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9E76 and $9E77.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsL(void)
{
    return StartStageListsAt(LISTS_AT, 0x9E76, 0x9E77, ExpandStageListsL, SCRIPT_SLOT);
}

void abi_StartStageListsL(void)
{
    StartStageListsExitShim(StartStageListsL(), SCRIPT_SLOT);
}

/*
 * @routine 0D4E:0B1 StartStageListsM
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9CDB and $9CDF.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsM(void)
{
    return StartStageListsAt(LISTS_AT, 0x9CDB, 0x9CDF, ExpandStageListsM, SCRIPT_SLOT);
}

void abi_StartStageListsM(void)
{
    StartStageListsExitShim(StartStageListsM(), SCRIPT_SLOT);
}

/*
 * @routine 0DFE:0B1 StartStageListsN
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9EA4 and $9EA5.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsN(void)
{
    return StartStageListsAt(LISTS_AT, 0x9EA4, 0x9EA5, ExpandStageListsN, SCRIPT_SLOT);
}

void abi_StartStageListsN(void)
{
    StartStageListsExitShim(StartStageListsN(), SCRIPT_SLOT);
}

/*
 * @routine 0EAE:0B1 StartStageListsO
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9DEA and $9DEE.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsO(void)
{
    return StartStageListsAt(LISTS_AT, 0x9DEA, 0x9DEE, ExpandStageListsO, SCRIPT_SLOT);
}

void abi_StartStageListsO(void)
{
    StartStageListsExitShim(StartStageListsO(), SCRIPT_SLOT);
}

/*
 * @routine 0F5E:0B1 StartStageListsP
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9F19 and $9F1A.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsP(void)
{
    return StartStageListsAt(LISTS_AT, 0x9F19, 0x9F1A, ExpandStageListsP, SCRIPT_SLOT);
}

void abi_StartStageListsP(void)
{
    StartStageListsExitShim(StartStageListsP(), SCRIPT_SLOT);
}

/*
 * @routine 100E:0B1 StartStageListsQ
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9C6C and $9C6F.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsQ(void)
{
    return StartStageListsAt(LISTS_AT, 0x9C6C, 0x9C6F, ExpandStageListsQ, SCRIPT_SLOT);
}

void abi_StartStageListsQ(void)
{
    StartStageListsExitShim(StartStageListsQ(), SCRIPT_SLOT);
}

/*
 * @routine 10BE:0B1 StartStageListsR
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9F03 and $9F04.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsR(void)
{
    return StartStageListsAt(LISTS_AT, 0x9F03, 0x9F04, ExpandStageListsR, SCRIPT_SLOT);
}

void abi_StartStageListsR(void)
{
    StartStageListsExitShim(StartStageListsR(), SCRIPT_SLOT);
}

/*
 * @routine 116E:0B1 StartStageListsS
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9C65 and $9C6B.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsS(void)
{
    return StartStageListsAt(LISTS_AT, 0x9C65, 0x9C6B, ExpandStageListsS, SCRIPT_SLOT);
}

void abi_StartStageListsS(void)
{
    StartStageListsExitShim(StartStageListsS(), SCRIPT_SLOT);
}

/*
 * @routine 12CE:0B1 StartStageListsT
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9F27 and $9F2F.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsT(void)
{
    return StartStageListsAt(LISTS_AT, 0x9F27, 0x9F2F, ExpandStageListsT, SCRIPT_SLOT);
}

void abi_StartStageListsT(void)
{
    StartStageListsExitShim(StartStageListsT(), SCRIPT_SLOT);
}

/*
 * @routine 160E:0B1 StartStageListsU
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9C9C and $9C9F.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsU(void)
{
    return StartStageListsAt(LISTS_AT, 0x9C9C, 0x9C9F, ExpandStageListsU, SCRIPT_SLOT);
}

void abi_StartStageListsU(void)
{
    StartStageListsExitShim(StartStageListsU(), SCRIPT_SLOT);
}

/*
 * @routine 16BE:0B1 StartStageListsV
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9F3F and $9F40.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsV(void)
{
    return StartStageListsAt(LISTS_AT, 0x9F3F, 0x9F40, ExpandStageListsD, SCRIPT_SLOT);
}

void abi_StartStageListsV(void)
{
    StartStageListsExitShim(StartStageListsV(), SCRIPT_SLOT);
}

/*
 * @routine 18CE:0B1 StartStageListsW
 * @run 6B:88B1
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
 * lists built into the list buffer, and the section's script in script slot 6.
 * HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
 * names for zField82, builds the section's lists, then starts slot 6 with the script from the
 * overlay's second table at twice zField82 plus the character.
 * The same code as StartStageLists; this overlay's tables are at $9EA0 and $9EA1.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
 * index add.
 */
StageStartEnd StartStageListsW(void)
{
    return StartStageListsAt(LISTS_AT, 0x9EA0, 0x9EA1, ExpandStageListsV, SCRIPT_SLOT);
}

void abi_StartStageListsW(void)
{
    StartStageListsExitShim(StartStageListsW(), SCRIPT_SLOT);
}
