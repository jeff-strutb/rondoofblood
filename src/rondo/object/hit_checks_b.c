/*
 * The checks stages $09 to $10 and the secret stages make on their objects before the state's handler: most change
 * the state once bit 7 of OBJ_HIT_STATUS is set, some spawn or count.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "hit_checks_b.h"

static bool hit_bit(uint8_t slot)
{
    return (RD8(OBJ->hit_status[slot]) & 0x80) != 0;
}

static bool state_under(uint8_t slot, uint8_t limit)
{
    return RD8(OBJ->state[slot]) < limit;
}

static void sta_state(uint8_t slot, uint8_t value)
{
    WR8(OBJ->state[slot], value);
}

static void sound(uint8_t command, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    sound_command_exit_shim(command, SoundCommand(command, slot, 0));
    jsr_pop();
}

static void hit_to_state(uint8_t slot, uint8_t frame, uint8_t state)
{
    if (!state_under(slot, state) || !hit_bit(slot)) {
        return;
    }
    WR8(OBJ->frame[slot], frame);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    sta_state(slot, state);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0);
}

static void hit_to_state_only(uint8_t slot, uint8_t state)
{
    if (!state_under(slot, state) || !hit_bit(slot)) {
        return;
    }
    sta_state(slot, state);
    WR8(OBJ->substate[slot], 0);
}

/*
 * @routine 0EBD:45F HitToState4Frame0EBD
 * @run 71:C45F
 * WHAT IT DOES: Under state 4, once hit: frame $05, no vertical speed, state 4, substate 0 and the hit box off.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
 */
void HitToState4Frame0EBD(uint8_t slot)
{
    hit_to_state(slot, 0x05, 4);
}

void abi_HitToState4Frame0EBD(void)
{
    HitToState4Frame0EBD(cpu.x);
}

/*
 * @routine 101E:68F HitToState2Frame101E
 * @run 71:CE8F
 * WHAT IT DOES: Under state 2, once hit: frame $21, no vertical speed, state 2, substate 0 and the hit box off.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
 */
void HitToState2Frame101E(uint8_t slot)
{
    hit_to_state(slot, 0x21, 2);
}

void abi_HitToState2Frame101E(void)
{
    HitToState2Frame101E(cpu.x);
}

/*
 * @routine 101B:088 HitToState4_101B
 * @run 70:B088
 * WHAT IT DOES: Once hit, an object under state 4 goes to state 4 (Stage 0A's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
 */
void HitToState4_101B(uint8_t slot)
{
    if (!hit_bit(slot) || !state_under(slot, 4)) {
        return;
    }
    sta_state(slot, 4);
}

void abi_HitToState4_101B(void)
{
    HitToState4_101B(cpu.x);
}

/*
 * @routine 101B:46C HitToState11_101B
 * @run 70:B46C
 * WHAT IT DOES: Under state 11, once hit: state 11 and substate 0.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
 */
void HitToState11_101B(uint8_t slot)
{
    hit_to_state_only(slot, 0x0B);
}

void abi_HitToState11_101B(void)
{
    HitToState11_101B(cpu.x);
}

/*
 * @routine 12DB:43A HitToState4_12DB
 * @run 70:B43A
 * WHAT IT DOES: Under state 4, once hit: state 4 and substate 0.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
 */
void HitToState4_12DB(uint8_t slot)
{
    hit_to_state_only(slot, 0x04);
}

void abi_HitToState4_12DB(void)
{
    HitToState4_12DB(cpu.x);
}

/*
 * @routine 161B:341 HitSpawn92_161B
 * @run 70:B341
 * WHAT IT DOES: Under state 4, once hit (Stage 0E's overlay): the next slot cleared and started as kind $92 at this place, rising,
 * not hit-tested for 22 frames; this object takes frame 9, state 4 and no hit box.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 4 or as the test; Y the next slot; X kept.
 */
void HitSpawn92_161B(uint8_t slot)
{
    uint8_t piece;

    if (!state_under(slot, 4) || !hit_bit(slot)) {
        return;
    }
    piece = (uint8_t)(slot + 1);
    jsr_push(0xB355);
    ClearObjectInY(piece);
    jsr_pop();
    jsr_push(0xB35A);
    (void)StartObjectAtPlace(0x92, slot, piece);
    jsr_pop();
    WR8(OBJ->vy_hi[piece], 0xFC);
    WR8(OBJ->vy_lo[piece], 0);
    WR8(OBJ->invuln_timer[piece], 0x16);
    WR8(OBJ->frame[slot], 0x09);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    sta_state(slot, 4);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0);
}

void abi_HitSpawn92_161B(void)
{
    HitSpawn92_161B(cpu.x);
}

/*
 * @routine 161B:625 HitHold32_161B
 * @run 70:B625
 * WHAT IT DOES: Once hit (Stage 0E's overlay): the hit box off, OBJ_WORK_H 32, frame 0, state 3.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 3 or 0; X, Y, C and V kept.
 */
void HitHold32_161B(uint8_t slot)
{
    if (!hit_bit(slot)) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_h[slot], 0x20);
    WR8(OBJ->frame[slot], 0);
    sta_state(slot, 3);
}

void abi_HitHold32_161B(void)
{
    HitHold32_161B(cpu.x);
}

/*
 * @routine 0EBD:44D MarkWhenPlayerNear0EBD
 * @run 71:C44D
 * WHAT IT DOES: While OBJ_WORK_G's bit 7 is clear, sets it to 1 once the player is within $30 dots along X (Stage 09's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load; X kept.
 */
void MarkWhenPlayerNear0EBD(uint8_t slot)
{
    PlayerDistance near;

    if ((RD8(OBJ->work_g[slot]) & 0x80) != 0) {
        return;
    }
    jsr_push(0xC455);
    near = DistanceXToPlayer(slot);
    jsr_pop();
    if (near.distance < 0x30) {
        WR8(OBJ->work_g[slot], 1);
    }
}

void abi_MarkWhenPlayerNear0EBD(void)
{
    MarkWhenPlayerNear0EBD(cpu.x);
}

/*
 * @routine 101C:2AE HitSoundToState4_101C
 * @run 70:BAAE
 * WHAT IT DOES: Once hit (Stage 0A's overlay): sound $DD and state 4.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 4 or 0; X kept.
 * The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
 */
void HitSoundToState4_101C(uint8_t slot)
{
    if (!hit_bit(slot)) {
        return;
    }
    sound(0xDD, slot, 0xBABA);
    sta_state(slot, 4);
}

void abi_HitSoundToState4_101C(void)
{
    HitSoundToState4_101C(cpu.x);
}

/*
 * @routine 101C:2C0 HitBoxSizeByFrame101C
 * @run 70:BAC0
 * WHAT IT DOES: Gives the object the hit box size of its frame, from $74 on (Stage 0A's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A the half height, N and Z from it, Y the size's offset, C from the shift, V from the subtract.
 */
void HitBoxSizeByFrame101C(uint8_t slot)
{
    uint8_t size, at;

    size = rd8((uint16_t)(0xBAD9 + (uint8_t)(RD8(OBJ->frame[slot]) - 0x74)));
    at = (uint8_t)(size << 1);
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(0xBB01 + at)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(0xBB02 + at)));
}

void abi_HitBoxSizeByFrame101C(void)
{
    HitBoxSizeByFrame101C(cpu.x);
}

/*
 * @routine 101C:790 CycleWhileUnderState2_101C
 * @run 70:BF90
 * WHAT IT DOES: The first of its kind (OBJ_START_ARG 0), from state 2 (Stage 0A's overlay): every 224 frames OBJ_WORK_M names the
 * next of 14 slots from the table at $BFD2 (at once again when slot $11 plus it is not kind $36), else $FF.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load; X kept.
 */
void CycleWhileUnderState2_101C(uint8_t slot)
{
    uint8_t step, which, y;

    if (RD8(OBJ->start_arg[slot]) != 0 || state_under(slot, 2)) {
        return;
    }
    WR8(OBJ->work_m[slot], 0xFF);
    if (DEC8(OBJ->work_i[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_i[slot], 0xE0);
    step = RD8(OBJ->work_l[slot]);
    which = rd8((uint16_t)(0xBFD2 + step));
    WR8(OBJ->work_m[slot], which);
    y = (uint8_t)(which + 0x11);
    if (RD8(OBJ->kind[y]) != 0x36) {
        WR8(OBJ->work_i[slot], 1);
    }
    (void)INC8(OBJ->work_l[slot]);
    if (RD8(OBJ->work_l[slot]) >= 0x0E) {
        WR8(OBJ->work_l[slot], 0);
    }
}

void abi_CycleWhileUnderState2_101C(void)
{
    CycleWhileUnderState2_101C(cpu.x);
}

/*
 * @routine 101D:40F ToState4WhenPlayerClose101D
 * @run 71:C40F
 * WHAT IT DOES: Under state 4, with the player within 8 dots along X and $20 along Y (Stage 0A's overlay): sound $D7, the animation
 * restarted, state 4.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call or compare; X kept.
 * The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
 */
void ToState4WhenPlayerClose101D(uint8_t slot)
{
    PlayerDistance distance;

    if (!state_under(slot, 4)) {
        return;
    }
    jsr_push(0xC419);
    distance = DistanceXToPlayer(slot);
    jsr_pop();
    if (distance.distance >= 0x08) {
        return;
    }
    jsr_push(0xC420);
    distance = DistanceYToPlayer(slot);
    jsr_pop();
    if (distance.distance >= 0x20) {
        return;
    }
    sound(0xD7, slot, 0xC429);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    sta_state(slot, 4);
    WR8(OBJ->substate[slot], 0);
}

void abi_ToState4WhenPlayerClose101D(void)
{
    ToState4WhenPlayerClose101D(cpu.x);
}

/*
 * @routine 101D:438 HitToState5_101D
 * @run 71:C438
 * WHAT IT DOES: Under state 5, once hit (Stage 0A's overlay): the hit box off, OBJ_WORK_G $60, frame 1, state 5, substate 0.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
 */
void HitToState5_101D(uint8_t slot)
{
    if (!state_under(slot, 5) || !hit_bit(slot)) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_g[slot], 0x60);
    WR8(OBJ->frame[slot], 0x01);
    sta_state(slot, 5);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitToState5_101D(void)
{
    HitToState5_101D(cpu.x);
}

/*
 * @routine 101C:7E0 HitBringDownSlots101C
 * @run 70:BFE0
 * WHAT IT DOES: Under state 4, once hit (Stage 0A's overlay): slot $11 plays sounds $DE and $FE and marks slots $12 to $1D hit
 * (OBJ_HIT_TAKEN 5, OBJ_WORK_N 1); the object stops, its hit box off, state 4.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load; X kept.
 * The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
 */
void HitBringDownSlots101C(uint8_t slot)
{
    uint8_t other;

    if (!state_under(slot, 4) || !hit_bit(slot)) {
        return;
    }
    if (slot == 0x11) {
        sound(0xDE, slot, 0xBFF7);
        sound(0xFE, slot, 0xBFFC);
        for (other = 0x12; other != 0x1E; other++) {
            WR8(OBJ->hit_taken[other], 0x05);
            WR8(OBJ->work_n[other], 0x01);
        }
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    sta_state(slot, 4);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitBringDownSlots101C(void)
{
    HitBringDownSlots101C(cpu.x);
}

/*
 * @routine 12DD:37F DropAndShake12DD
 * @run 71:C37F
 * WHAT IT DOES: While OBJ_WORK_I counts, every fourth frame of OBJ_WORK_D a kind $36 object starts at its place; else a hit of 5
 * or more under state 5 starts the count and halves OBJ_WORK_F (Stage 0C's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test, call or shift; X kept.
 */
void DropAndShake12DD(uint8_t slot)
{
    uint8_t found_a, to;
    bool found;

    if (RD8(OBJ->work_i[slot]) != 0) {
        (void)DEC8(OBJ->work_i[slot]);
        if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
            return;
        }
        jsr_push(0xC391);
        to = FindFreeSlotFrom30(&found_a, &found);
        jsr_pop();
        if (found) {
            (void)StartObjectAtPlace(0x36, slot, to);
        }
        return;
    }
    if (RD8(OBJ->state[slot]) >= 0x05 || RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    WR8(OBJ->work_i[slot], 0x08);
    (void)LSR8(OBJ->work_f[slot]);
}

void abi_DropAndShake12DD(void)
{
    DropAndShake12DD(cpu.x);
}

/*
 * @routine 12DE:273 HalveWhenHit12DE
 * @run 71:CA73
 * WHAT IT DOES: Under state 5, a hit of 5 or more halves OBJ_WORK_F (Stage 0C's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last compare or the shift; X and Y kept.
 */
void HalveWhenHit12DE(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x05 || RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    (void)LSR8(OBJ->work_f[slot]);
}

void abi_HalveWhenHit12DE(void)
{
    HalveWhenHit12DE(cpu.x);
}

/*
 * @routine 161C:2EF HitToState7_161C
 * @run 70:BAEF
 * WHAT IT DOES: Once hit, under state 7 (Stage 0E's overlay): the sound OBJ_WORK_K names (table at $BB18) when on the first screen,
 * the hit box off, the animation restarted, state 7.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or load; X kept.
 * The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
 */
void HitToState7_161C(uint8_t slot)
{
    uint8_t which;

    if (!hit_bit(slot) || !state_under(slot, 7)) {
        return;
    }
    which = RD8(OBJ->work_k[slot]);
    jsr_push(0xBB06);
    (void)SoundIfOnFirstScreen(rd8((uint16_t)(0xBB18 + which)), slot, 0);
    jsr_pop();
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    sta_state(slot, 7);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitToState7_161C(void)
{
    HitToState7_161C(cpu.x);
}

/*
 * @routine 12DD:3AF HitStopAll12DD
 * @run 71:C3AF
 * WHAT IT DOES: Under state 5, once hit (Stage 0C's overlay): slot $11 cleared, the raster effect off, the object stopped
 * with no hit box, its animation restarted, state 5.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 5 or as the test; Y $11 when taken; X kept.
 */
void HitStopAll12DD(uint8_t slot)
{
    if (!state_under(slot, 5) || !hit_bit(slot)) {
        return;
    }
    jsr_push(0xC3C2);
    ClearObjectInY(0x11);
    jsr_pop();
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    sta_state(slot, 5);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitStopAll12DD(void)
{
    HitStopAll12DD(cpu.x);
}

/*
 * @routine 12DE:285 HitStopAll12DE
 * @run 71:CA85
 * WHAT IT DOES: Under state 5, once hit (Stage 0C's overlay): slot $11 cleared, the water line off, the object stopped
 * with no hit box, its animation restarted, state 5.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 5 or as the test; Y $11 when taken; X kept.
 */
void HitStopAll12DE(uint8_t slot)
{
    if (!state_under(slot, 5) || !hit_bit(slot)) {
        return;
    }
    jsr_push(0xCA98);
    ClearObjectInY(0x11);
    jsr_pop();
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    wr8(RasterWaterWanted + 1, 0);
    wr8(RasterWaterWanted, 0);
    sta_state(slot, 5);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitStopAll12DE(void)
{
    HitStopAll12DE(cpu.x);
}

/*
 * @routine 18DB:6FE SpawnAtRandom18DB
 * @run 70:B6FE
 * WHAT IT DOES: One time in 32, starts a kind $32 object at this place in the first empty slot from $40 to $4F (Stage 10's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 0 and as the last call, or as the random's mask or the last compare; X kept.
 */
void SpawnAtRandom18DB(uint8_t slot)
{
    uint8_t to;
    RandomResult random;

    jsr_push(0xB701);
    random = NextRandom();
    jsr_pop();
    if ((random.value & 0x1F) != 0) {
        return;
    }
    for (to = 0x40; RD8(OBJ->kind[to]) != 0; ) {
        if (++to >= 0x50) {
            return;
        }
    }
    jsr_push(0xB715);
    ClearObjectInY(to);
    jsr_pop();
    jsr_push(0xB71A);
    (void)StartObjectAtPlace(0x32, slot, to);
    jsr_pop();
}

void abi_SpawnAtRandom18DB(void)
{
    SpawnAtRandom18DB(cpu.x);
}

/*
 * @routine 18DB:71B HealthByFirstHit18DB
 * @run 70:B71B
 * WHAT IT DOES: The first of slots $11 to $13 with a hit of 5 or more gives this object's OBJ_HURT_TIMER half the table's byte for
 * it (Stage 10's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last test or the shift; X kept.
 */
void HealthByFirstHit18DB(uint8_t slot)
{
    uint8_t other, taken;

    for (other = 0x11; (taken = RD8(OBJ->hit_taken[other])) == 0; ) {
        if (++other >= 0x14) {
            return;
        }
    }
    if (taken < 0x05) {
        return;
    }
    WR8(OBJ->hurt_timer[slot], (uint8_t)(rd8((uint16_t)(0xA27D + taken)) >> 1));
}

void abi_HealthByFirstHit18DB(void)
{
    HealthByFirstHit18DB(cpu.x);
}

/*
 * @routine 0EBF:110 StartSixAt0EBF
 * @run 71:D110
 * WHAT IT DOES: Starts six kind $3E objects at this place in free slots from $30, each with its OBJ_WORK_D, OBJ_WORK_E and speed
 * high bytes from the table at $D146 (Stage 09's overlay).
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; as the last compare, or C clear with no free slot.
 */
void StartSixAt0EBF(uint8_t slot)
{
    uint8_t count, at, found_a, to;
    bool found;

    for (count = 0; count < 0x06; count++) {
        WR8(ZP->spread_count, count);
        jsr_push(0xD116);
        to = FindFreeSlotFrom30(&found_a, &found);
        jsr_pop();
        if (!found) {
            return;
        }
        jsr_push(0xD11D);
        (void)StartObjectAtPlace(0x3E, slot, to);
        jsr_pop();
        WR8(ZP->spread_source, slot);
        at = (uint8_t)(RD8(ZP->spread_count) << 2);
        WR8(OBJ->work_d[to], rd8((uint16_t)(0xD146 + at)));
        WR8(OBJ->work_e[to], rd8((uint16_t)(0xD147 + at)));
        WR8(OBJ->vx_hi[to], rd8((uint16_t)(0xD148 + at)));
        WR8(OBJ->vy_hi[to], rd8((uint16_t)(0xD149 + at)));
        slot = RD8(ZP->spread_source);
        count = RD8(ZP->spread_count);
    }
}

void abi_StartSixAt0EBF(void)
{
    StartSixAt0EBF(cpu.x);
}

/*
 * @routine 0EBF:0EB HitSoundAndSix0EBF
 * @run 71:D0EB
 * WHAT IT DOES: Once hit, not yet in state 6 (Stage 09's overlay): sound $C7, six pieces, the hit box off, the animation restarted,
 * state 6.
 * HOW: The tests and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: A 6 or as the test; C from the state's compare; X kept.
 * The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
 */
void HitSoundAndSix0EBF(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0x06 || !hit_bit(slot)) {
        return;
    }
    sound(0xC7, slot, 0xD0FE);
    jsr_push(0xD101);
    StartSixAt0EBF(slot);
    jsr_pop();
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    sta_state(slot, 6);
}

void abi_HitSoundAndSix0EBF(void)
{
    HitSoundAndSix0EBF(cpu.x);
}
