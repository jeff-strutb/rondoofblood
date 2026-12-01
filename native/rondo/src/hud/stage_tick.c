/*
 * stage_tick.c: one tick of a stage (the record's stage_tick.c: StepStageFrame, StageScriptByWave, SetHealthBarAddress).
 */
#include "audio/audio.h"
#include "data/hud_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "system/channels.h"
#include "system/scene.h"
#include "system/stage.h"
#include "video/video.h"

#define OVERLAY_WINDOW 0x8000u          /* the stage overlay's window (stage_at) */
#define STAGE_SECOND_BANK 0x11          /* the second of the stage's two banks above the RAM base (MapStageBanks) */
#define WAVE_MASK 0x07
#define SCRIPT_SLOT 1
#define SCRIPT_KIND 4
#define FRAME_Y_DEFAULT 0x24            /* the frame object's Y by the first character, and the second's two other cases */
#define FRAME_Y_FOR_B 0x28
#define CHARACTER_STAGE_A 0x0D          /* the second character shows another frame in two of the stage's states */
#define CHARACTER_STAGE_B 0x11
#define FRAME_FOR_A 0x72
#define FRAME_FOR_B 0x71
#define FLAG_GAUGE 0x04                 /* g.stage_flags_8e: the stage runs the gauge's frame after the tick */
#define FLAG_HEALTH_SHOWN 0x20          /* the bar has caught up with the health once */
#define FLAG_SOUND_DONE 0x40            /* the bar's rising sound has played */
#define SOUND_HEALTH_UP 0x0F
#define SOUND_HEALTH_DOWN 0x54
#define BAR_FULL 0x5E                   /* the bar's cell counts down from here by the health shown */
#define BAR_FIRST_WORD 0x6500u          /* the map word of the bar's first cell */
#define BAR_ROW_WORDS 0x80u             /* the words from one row of cells to the next */
#define BAR_ON_BITS 0x0F00u             /* the bits of the cell's word that show a point of health */
#define HEARTS_LOW_STEP 8               /* the tile steps of the hearts */
#define HEARTS_HIGH_STEP 9
#define OTHER_ROW 5

void hud_bind(void)
{
    hud_tables_bind(stage_at(OVERLAY_WINDOW), data_bank(STAGE_SECOND_BANK));
}

/*
 * @routine 024E:422 StageScriptByWave
 * WHAT IT DOES: Starts the stage's script in slot 1 that the wave counter names, when it is not the one already shown.
 * HOW: The counter's low three bits, masked with the item ready, index a table of eight script numbers; when the one
 * found differs from the one shown (SCRIPT_SHOWN) it goes there and the script starts in slot 1.
 */
void stage_script_by_wave(void)
{
    uint8_t script;

    hud_bind();
    script = hud_wave_script(g.wave_counter & WAVE_MASK & g.item_ready);

    if (script == SCRIPT_SHOWN)
        return;
    SCRIPT_SHOWN = script;
    script_slot_start(SCRIPT_SLOT, SCRIPT_KIND, script);
}

/*
 * @routine 024E:443 SetHealthBarAddress
 * @routine 09DE:443 SetHealthBarAddressLong
 * WHAT IT DOES: The map word of the health bar's cell for the health shown (g.stage_field_99): the cell counts down
 * from $5E by the health, its high nibble in rows of $80 words and its low nibble in words; 0 when none is shown.
 * HOW: The two copies the record holds (the overlay groups') are this one function.
 */
static uint16_t health_bar_word(void)
{
    unsigned cell = (unsigned)(BAR_FULL - g.stage_field_99) & 0xFF;

    if (g.stage_field_99 == 0)
        return 0;
    return (uint16_t)(BAR_FIRST_WORD + (cell >> 4) * BAR_ROW_WORDS + (cell & 0x0F));
}

/* The bar's cell for the health shown, its point lit or put out (AndVramData and OrVramData on that word). */
static void health_bar_set(bool lit)
{
    uint16_t at = health_bar_word();
    uint16_t word;

    if (at == 0)
        return;
    word = vram_read(at);
    word = lit ? (uint16_t)(word | BAR_ON_BITS) : (uint16_t)(word & ~BAR_ON_BITS);
    vram_write(at, &word, 1);
}

/* The bar one step towards the health: a point put out or lit, with a sound each way. */
static void health_bar_step(void)
{
    bool check_sound = true;

    if (g.player_health == g.stage_field_99) {
        g.stage_flags_8e |= FLAG_HEALTH_SHOWN;
    } else if (g.player_health < g.stage_field_99) {
        health_bar_set(false);
        g.stage_field_99--;
    } else {
        check_sound = false;
        if ((g.stage_flags_8e & FLAG_HEALTH_SHOWN) && !(g.stage_flags_8e & FLAG_SOUND_DONE)) {
            sound_play(SOUND_HEALTH_UP);
            g.stage_flags_8e |= FLAG_SOUND_DONE;
        }
        g.stage_field_99++;
        health_bar_set(true);
    }
    if (check_sound && (g.stage_flags_8e & FLAG_SOUND_DONE)) {
        g.stage_flags_8e &= (uint8_t)~FLAG_SOUND_DONE;
        sound_play(SOUND_HEALTH_DOWN);
    }
}

/* The frame the stage's frame object shows: the table's by the stage's state, the second character's in two states. */
static void frame_object_set(void)
{
    uint8_t frame = hud_frame_for_state(g.stage_field_93);

    g.objects[FRAME_OBJECT].y_lo = FRAME_Y_DEFAULT;
    if (g.character != 0) {
        if (frame == CHARACTER_STAGE_A) {
            frame = FRAME_FOR_A;
        } else if (frame == CHARACTER_STAGE_B) {
            g.objects[FRAME_OBJECT].y_lo = FRAME_Y_FOR_B;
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
WaitRun stage_tick(void)
{
    hud_bind();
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
    if (g.hearts != g.stage_field_95) {
        g.stage_field_95 = g.hearts;
        tile_rows_blend(HEARTS_LOW_STEP, g.hearts & 0x0F, OTHER_ROW);
        tile_rows_blend(HEARTS_HIGH_STEP, g.hearts >> 4, OTHER_ROW);
    }
    if (g.stage_flags_8e & FLAG_GAUGE)
        return stage_gauge_frame();
    return WAIT_DONE;
}
