/*
 * reset.c: ClearScreenState and ResetGameState (src/rondo/system/video.c:354, :407), as routines that wait.
 */
#include <string.h>

#include "system/reset.h"
#include "system/state.h"
#include "video/video.h"

#define BANDS_AND_SCROLL_FIRST_FRAME_DELAY 4    /* zDisplayDelay */

static uint8_t clear_at;
static uint8_t reset_at;

/*
 * @routine 0046:3A0 ClearScreenState
 * WHAT IT DOES: Blanks the screen for a new scene: display off, no raster effect, the scroll and band tables zero, and
 * the whole background map filled with the blank tile.
 * HOW: Display off at the next blank (the one wait); then the delay, the effect and the screen mode cleared, the
 * original's block of the scroll, the bands and the limits zeroed, and the map's 4,096 words written.
 */
WaitRun screen_clear(void)
{
    if (clear_at == 0) {
        display_off();
        clear_at = 1;
        return wait_frames(1);
    }
    clear_at = 0;
    g.display_delay = BANDS_AND_SCROLL_FIRST_FRAME_DELAY;
    g.raster_effect = 0;
    screen_mode_set(0);
    memset(g.scroll_x_frac, 0, sizeof g.scroll_x_frac);
    memset(g.scroll_x_lo, 0, sizeof g.scroll_x_lo);
    memset(g.scroll_x_hi, 0, sizeof g.scroll_x_hi);
    memset(g.scroll_y_frac, 0, sizeof g.scroll_y_frac);
    memset(g.scroll_y_lo, 0, sizeof g.scroll_y_lo);
    memset(g.scroll_y_hi, 0, sizeof g.scroll_y_hi);
    memset(g.band_first, 0, sizeof g.band_first);
    memset(g.band_bgx_lo, 0, sizeof g.band_bgx_lo);
    memset(g.band_bgx_hi, 0, sizeof g.band_bgx_hi);
    memset(g.band_fourth, 0, sizeof g.band_fourth);
    memset(g.band_bgy_lo, 0, sizeof g.band_bgy_lo);
    memset(g.band_bgy_hi, 0, sizeof g.band_bgy_hi);
    memset(g.column_blocks, 0, sizeof g.column_blocks);
    memset(g.step_y_lo, 0, sizeof g.step_y_lo);
    memset(g.step_y_hi, 0, sizeof g.step_y_hi);
    memset(g.step_x_lo, 0, sizeof g.step_x_lo);
    memset(g.step_x_hi, 0, sizeof g.step_x_hi);
    memset(g.y_hi_screen, 0, sizeof g.y_hi_screen);
    memset(g.x_hi_screen, 0, sizeof g.x_hi_screen);
    memset(g.speed_x, 0, sizeof g.speed_x);
    memset(g.speed_y, 0, sizeof g.speed_y);
    g.camera_screen_byte = 0;
    g.camera_mode = 0;
    g.level_y_word = 0;
    g.scroll_y_offset = 0;
    g.water_line = 0;
    g.camera_wave_phase = 0;
    g.scroll_x_min_hi = 0;
    g.scroll_x_max = 0;
    g.scroll_y_min_hi = 0;
    g.scroll_y_max = 0;
    memset(g.band_y_frac_step, 0, sizeof g.band_y_frac_step);
    vram_fill(0, PIXEL_BLANK_TILE, MAP_WORDS);
    return WAIT_DONE;
}

void game_ram_clear(void)
{
    g.level_stream = 0;
    g.level_axis = 0;
    memset(g.tile_hit, 0, sizeof g.tile_hit);
    memset(g.tile_depth_x, 0, sizeof g.tile_depth_x);
    memset(g.tile_depth_y, 0, sizeof g.tile_depth_y);
    g.stream_count = 0;
    g.stream_step = 0;
    g.object_cue_index = 0;
    memset(&g.hitbox_pos, 0, sizeof g.hitbox_pos);
    g.hit_attack_flags = 0;
    g.stage_flash_active = 0;
    g.field_2742 = 0;
    g.stage_door_held = 0;
    g.level_full_walk = 0;
    g.hit_store_gate = 0;
    g.hit_store_gate_b = 0;
    memset(g.stage_hit_report, 0, sizeof g.stage_hit_report);
    memset(g.stage_mask_buffer, 0, sizeof g.stage_mask_buffer);
    memset(g.stage_vram_buffer, 0, 64);                  /* the original's block ended inside the buffer: its first 64 bytes */
    memset(g.column_hit, 0, sizeof g.column_hit);
    memset(g.column_row, 0, sizeof g.column_row);
    memset(g.column_x, 0, sizeof g.column_x);
    g.climb_reach = 0;
    g.may_leave_top = 0;
    g.climb_land_facing = 0;
    g.attack_kind = 0;
    g.item_first_use = 0;
    g.door_ready = 0;
    g.time_slow_mode = 0;
    memset(g.pad_overrides, 0, sizeof g.pad_overrides);
    g.forced_press = 0;
    g.invincible_timer = 0;
    g.forced_press_b = 0;
    g.item_ready = 0;
    g.whip_struck = 0;
    g.held = 0;
    g.held_count = 0;
    g.feet_on_mark = 0;
    g.slow_timer_lo = 0;
    g.slow_timer_hi = 0;
    g.kept_raster_stage = 0;
    g.kind7_caught = 0;
    g.start_pose = 0;
    g.jump_kind = 0;
    g.jump_start_y = 0;
    g.dying = 0;
    g.dying_timer = 0;
    g.anchor_object = 0;
    g.keeps_last_point = 0;
    memset(g.pad_history, 0, sizeof g.pad_history);
    memset(g.objects, 0, sizeof g.objects);
    memset(g.script_slots, 0, sizeof g.script_slots);
    memset(g.list_channels, 0, sizeof g.list_channels);
    memset(g.saved_colours_lo, 0, sizeof g.saved_colours_lo);
    memset(g.saved_colours_hi, 0, sizeof g.saved_colours_hi);
}

/*
 * @routine 0046:375 ResetGameState
 * WHAT IT DOES: Starts over from nothing: display off, the colours' first entries black, the level pointer and all game
 * RAM zero, then a blank screen.
 * HOW: The first wait is the blank with the display off; then colours 0 and 256 black and the game's RAM cleared
 * (game_ram_clear); then screen_clear, which waits once more.
 */
WaitRun game_reset(void)
{
    static const uint16_t black = 0;

    if (reset_at == 0) {
        display_off();
        reset_at = 1;
        return wait_frames(1);
    }
    if (reset_at == 1) {
        palette_write(0, 1, &black);
        palette_write(0x100, 1, &black);
        game_ram_clear();
        reset_at = 2;
    }
    if (screen_clear() == WAIT_ON)
        return WAIT_ON;
    reset_at = 0;
    return WAIT_DONE;
}
