/*
 * stage_tick.c: one tick of a stage (the record's stage_tick.c: StepStageFrame, StageScriptByWave, SetHealthBarAddress).
 */

#include "audio/audio.h"
#include "data/hud_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/fault.h"
#include "system/stage.h"
#include "video/picture_places.h"
#include "video/video.h"

#define WAVE_MASK 0x07
#define SCRIPT_SLOT 1
#define SCRIPT_KIND 4
#define FRAME_Y_DEFAULT 0x24            /* the frame object's Y by the first character, and the second's two other cases */
#define FRAME_Y_FOR_B 0x28
#define CHARACTER_STAGE_A 0x0D          /* the second character shows another frame in two of the stage's states */
#define CHARACTER_STAGE_B 0x11
#define FRAME_FOR_A 0x72
#define FRAME_FOR_B 0x71
#define FLAG_GAUGE 0x04                 /* g.stage_flags: the stage runs the gauge's frame after the tick */
#define FLAG_HEALTH_SHOWN 0x20          /* the bar has caught up with the health once */
#define FLAG_SOUND_DONE 0x40            /* the bar's rising sound has played */
#define SOUND_HEALTH_UP 0x0F
#define SOUND_HEALTH_DOWN 0x54
#define BAR_FULL 0x5E                   /* the bar's cell counts down from here by the health shown */
#define BAR_ON_BITS 0x0F00u             /* the bits of the cell's word that show a point of health */
#define HEARTS_LOW_STEP 8               /* the tile steps of the hearts */
#define HEARTS_HIGH_STEP 9
#define OTHER_ROW 5

/*
 * @routine 024E:422 StageScriptByWave
 * WHAT IT DOES: Starts the stage's script in slot 1 that the wave counter names, when it is not the one already shown.
 * HOW: The counter's low three bits, masked with the item ready, index a table of eight script numbers; when the one
 * found differs from the one shown (SCRIPT_SHOWN) it goes there and the script starts in slot 1.
 */
void stage_script_by_wave(void)
{
    uint8_t script;

    script = hud_wave_script(g.wave_counter & WAVE_MASK & g.item_ready);

    if (script == SCRIPT_SHOWN)
        return;
    SCRIPT_SHOWN = script;
    script_slot_start(SCRIPT_SLOT, SCRIPT_KIND, script);
}

/*
 * @routine 024E:443 SetHealthBarAddress
 * @routine 09DE:443 SetHealthBarAddressLong
 * WHAT IT DOES: The tile word of the health bar's cell for the health shown (g.health_shown): the cell counts down
 * from $5E by the health, its high nibble in rows of eight tiles and its low nibble in words; false when none is shown.
 * HOW: The two copies the record holds (the overlay groups') are this one function.
 */
static bool health_bar_word(TileWord *at)
{
    unsigned cell = (unsigned)(BAR_FULL - g.health_shown) & 0xFF;

    if (g.health_shown == 0)
        return false;
    at->tile = HEALTH_BAR_FIRST_TILE + (cell >> 4) * HEALTH_BAR_ROW_TILES;
    at->word = cell & 0x0Fu;
    return true;
}

/* The bar's cell for the health shown, its point lit or put out (AndVramData and OrVramData on that word).
   @routine 024F:392 AndVramData
   @routine 024F:3A1 OrVramData
   @routine 05BF:6A4 AndVramDataLong
   @routine 05BF:6B3 OrVramDataLong */
static void health_bar_set(bool lit)
{
    TileWord at;
    uint16_t word;

    if (!health_bar_word(&at))
        return;
    word = tile_word(at.tile, at.word);
    word = lit ? (uint16_t)(word | BAR_ON_BITS) : (uint16_t)(word & ~BAR_ON_BITS);
    tile_words_put(at.tile, at.word, &word, 1);
}

/* The bar one step towards the health: a point put out or lit, with a sound each way. */
static void health_bar_step(void)
{
    bool check_sound = true;

    if (g.player_health == g.health_shown) {
        g.stage_flags |= FLAG_HEALTH_SHOWN;
    } else if (g.player_health < g.health_shown) {
        health_bar_set(false);
        g.health_shown--;
    } else {
        check_sound = false;
        if ((g.stage_flags & FLAG_HEALTH_SHOWN) && !(g.stage_flags & FLAG_SOUND_DONE)) {
            sound_play(SOUND_HEALTH_UP);
            g.stage_flags |= FLAG_SOUND_DONE;
        }
        g.health_shown++;
        health_bar_set(true);
    }
    if (check_sound && (g.stage_flags & FLAG_SOUND_DONE)) {
        g.stage_flags &= (uint8_t)~FLAG_SOUND_DONE;
        sound_play(SOUND_HEALTH_DOWN);
    }
}

/* The frame the stage's frame object shows: the table's by the stage's state, the second character's in two states. */
static void frame_object_set(void)
{
    uint8_t frame = hud_frame_for_state(g.item_in_hand);

    /* The frame object came from SpawnStageObject, which emptied its slot and wrote only the Y low byte: its Y screen byte and
       fraction are 0, and nothing moves it, so its whole Y is the byte as the pixel. */
    g.objects[FRAME_OBJECT].y = (uint32_t)FRAME_Y_DEFAULT << 8;
    if (g.character != 0) {
        if (frame == CHARACTER_STAGE_A) {
            frame = FRAME_FOR_A;
        } else if (frame == CHARACTER_STAGE_B) {
            g.objects[FRAME_OBJECT].y = (uint32_t)FRAME_Y_FOR_B << 8;
            frame = FRAME_FOR_B;
        }
    }
    g.objects[FRAME_OBJECT].frame = frame;
}

/*
 * @routine 024E:36D StepStageFrame
 * @routine 05BE:36D StepStageFrameLong
 * @routine 024E:36C StepStageFrameIdle
 * WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
 * number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
 * the health (with a sound each way) and blends the two rows of the hearts when they changed; with the stage's flag
 * set, goes on to the gauge's frame.
 * HOW: The frame object is slot 87's frame. The sequence runs when paused bit 1 is set or the count in STOCK_TIMER
 * runs out; the blends are the stock, the score added and the score.
 */
static WaitRun tick(void)
{
    /* Slots 86 and 87 hold no object (the stage spawn rows set no kind, and no kind's spawn range reaches them: NOTES fix5_state item 2); the
       original kept the HUD's state in their own columns, so a kind there would have overwritten it, which g.hud cannot follow: a
       fault, and the tick goes on with g.hud as it is. */
    if (g.objects[HUD_SLOT_SHOWN].kind != 0)
        fault("stage_tick", "object kind in HUD slot 86", g.objects[HUD_SLOT_SHOWN].kind, 1);
    if (g.objects[HUD_SLOT_SEQUENCE].kind != 0)
        fault("stage_tick", "object kind in HUD slot 87", g.objects[HUD_SLOT_SEQUENCE].kind, 1);
    if (g.objects[FRAME_OBJECT_NEXT].frame == 0)
        return WAIT_DONE;
    if ((g.paused & PAUSED_SEQUENCE) || (STOCK_TIMER != 0 && --STOCK_TIMER == 0)) {
        g.paused |= PAUSED_SEQUENCE;
        (void)stage_sequence_step();
    } else {
        stock_blend();
        score_add_blend();
        score_blend();
    }
    stage_script_by_wave();
    frame_object_set();
    health_bar_step();
    BLEND_RUNNING = 0;
    if (g.hearts != g.hearts_shown) {
        g.hearts_shown = g.hearts;
        tile_rows_blend(HEARTS_LOW_STEP, g.hearts % 10u, OTHER_ROW);          /* the digits, made where they are shown */
        tile_rows_blend(HEARTS_HIGH_STEP, g.hearts / 10u, OTHER_ROW);
    }
    if (g.stage_flags & FLAG_GAUGE)
        return stage_gauge_frame();
    return WAIT_DONE;
}

WaitRun stage_tick(void)
{
    WaitRun run;

    video_shared_writing(true);         /* what it writes to the tiles is the status bar's: it goes with the player to the next room */
    run = tick();
    video_shared_writing(false);
    return run;
}
