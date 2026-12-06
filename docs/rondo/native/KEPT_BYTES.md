# Kept place-within-screen and partial writes

The native port holds every value whole: positions are 16.8 pixels (`uint32_t`), speeds and steps 8.8 (`int16_t`), counters,
scores, hearts, the random state and the save file are typed native values, and every table is a typed whole-value table.

Where the original set only part of a value and left the rest as run-time state, the native code does the same thing as
whole-value arithmetic on the native field, named for what it means, never as a byte write:

- `object_set_px_x_in_screen` / `_y_` and `object_add_px_*_in_screen`: the pixel set or moved within its 256-pixel screen, the
  screen and fraction kept (the screen is set at run time).
- `scroll_with_px_in_screen`, `scroll_with_screen`: the same for scroll and band positions.
- `object_set_vx_whole` / `_vy_`, `step_with_whole`, `step_with_fraction`: a speed's or step's whole part (or fraction) set, the
  other part kept because it is live (a fall's fraction, a sequence's state).

The lists name the helpers by their earlier names: `set_x_low`/`set_y_low`/`add_*_low` are now the `_px_*_in_screen` helpers, `set_vx_high`/`set_vy_high` are `set_vx_whole`/`set_vy_whole`, `scroll_with_low`/`_high` are `scroll_with_px_in_screen`/`scroll_with_screen`.

Each use is listed below with its routine and where the kept part comes from. A use is "live" when the kept part holds run-time
state the original's result depends on, and "unproven" when the paths read did not show it fixed (it is then kept exactly as the
original did). Every other site was converted to a whole-value write, proven from the reference routine and its callers, and read
back against the reference.

## system

# GROUP=system records (kept byte ops)
src/object/chain.c:175 | @routine 0BFD:741 DragChainAndMove0BFD | kept: live | vx low byte is the previous frame's SetVelocityFromAngle result
src/object/stream.c:177 | STREAM_CALL_MARIA_NUDGE_41 | kept: live | object 0x41's x low byte is run-time position; no carry into screen
src/object/secret_pickup.c:95,99,105 | SubStepPickupStart* | kept: unproven | x fraction at state 0: placed by stream (cleared) but kinds 0x21-0x31 are also started by object_start_at_place from other overlays' code, not all traced
src/object/secret_pickup.c:404,405 | FlungObjectLaunch* (piece_launch) | kept: live | state 3 returns to state 1; vx/vy low bytes are the previous round's table speeds
src/object/tile_piece_debris.c:69,70,77,78 | DebrisFlightStep0A9A/0BFA | kept: unproven | speeds come from gate_tables.h tile_piece_record, shared with stage2_tile.c/stage5_a_tile.c (outside group); piece creation from other kinds not traced
src/hud/gauge.c:203 | 024E:474 RunStageGaugeFromFrameB | kept: unproven | slot 0x55 is also row 4's anchor object (x screen byte 0xFF after stage_spawn_rows_34); whether it is gone before the gauge not proven
src/system/stage_start.c:204,208,209,210,225 | LoadStageEntry | kept: live | also called without clear_scroll_state before it (after stage_setup_scroll_first); scroll bytes are run-time
src/system/stage_start.c:222,233 | LoadStageEntry | kept: live | player x fraction/screen run-time
src/system/stage_flow.c:314 | 024D:5FC DEC OBJ_X_LO | kept: live | player x
src/system/stage_flow.c:323,324 | StageClearedFinishByStep | kept: unproven | step_x[0] low / step_x[2] high after stage_camera_step, which can write steps by player_stage_camera
src/system/stage_substeps.c:147,181,242,314 | walk/next_room/door_walk_out | kept: live | player x low byte, no carry into the screen byte
src/system/stage_substeps.c:156 | StageWalkOutScroll | kept: unproven | step_x[0] low after camera step in later iterations
src/video/raster_bands.c (row 0) | RasterStart X_LOW band 7 | kept: unproven | only effect 13 enters at the lone X low byte of band 7
src/video/raster.c:152 | RasterEffect12 | kept: live | work Y high "as the last step left it"
src/video/raster_more.c:141,148,198,290,348,365 (work_y_low) | RasterEffect3/6/13/16/17 | kept: live | work band's Y high is the last table step's / previous band's
src/video/raster_more.c effect_31 (band_y[1] low 0x17) | RasterEffect31 | kept: live | high byte copied from scroll this frame
src/system/stage_camera_modes.c set_scroll_y_low(0,*) in camera_mode_00_set, camera_bands_y, modes 03,10,12,14,19,1B,1D | CameraMode* | kept: live | scroll_y[0] high is the entry record's y_screen&1 (run-time data)
src/system/stage_camera_modes.c set_scroll_y_high(1/2/4,*), set_scroll_y_low(1/2/3,*) , step_with_low(step_x[4..6]) | CameraMode08/09/0E/10/12/13/14/19/1B | kept: unproven | the other byte of those entries is 0 by clear_scroll_state and no other writer found in these modes, but stage object code (stage4 chain, stage1 sequence, ending credits) writes scroll_y of other entries
src/system/stage_camera_modes.c camera_mode_06 band_x[1] low | CameraMode06 | kept: unproven | high copied by bands_copy_start; order against this write not proven
# second pass
src/hud,system,player,object (BCD): hearts, hearts_shown, stock, continues, score, score_add are native numbers; BCD tables (player item costs: player_table8 PT_ITEM_*COSTS, maria MIT_ITEM_*COSTS) still BCD bytes, decoded with decimal_number at each comparison/subtract (kept: unproven-table, owned by the player generator, not in my files)
src/data/object_tables.h StageSpawnRow x_low/y_low | SpawnStageObject | kept: the spawn row's byte is the whole 8-bit place of the object (screen byte 0 by the emptied slot): a value, not a half
src/data/object_tables.h sequence_scroll_step_low/high | stage1_sequence.c | kept: file is object/stage1_sequence.c (not mine)
src/data/secret_pickup_tables.h y_low | secret_pickup.c | kept: the pixel Y in 0..255 as a whole value (object_set_px_y)
src/system/state.h union (damage_row/animation) | kept: not a byte overlay of a wider value (two names for one byte)
src/math/math.c random | next_random_carry_native | converted: uint32_t state; proof /private/tmp/claude-501/s/898996250973/scratchpad/sys/rnd4.c (all 2^32 states: state, returned byte, carry)
src/object/sense.c add chain | converted: accumulator+carry as one folded sum; proof sys/sense.c (step and final exhaustive, 300M random 14-term chains)

## Part 3 (state.h byte pairs, read-back)
- x_hi_screen/y_hi_screen: the reference's ScrollXHiScreen ("scroll X high of the level position") is its own level-screen counter (load_stage_entry sets the record's full screen, layers.c advance() counts it); not a copy of scroll_x's screen byte. Kept as its own value; the joined level position is now derived by state.h scroll_level_x(n)/scroll_level_y(n) (screen << 8 | scroll pixel byte), used at 21 join sites (stage5_d, 5s_boss, 6_a2, 6_a5, 6_b_cave, 8_lift, 8_spawners, 9_bell, 9_diver, 9_rafts, 9s_kinds, 10_g1, 10s_boss, 11_more, 12_kinds, 12s_kinds, 12s_boss, 4_s2_c, stream). Other uses (screen number compares, differently shaped arithmetic) are plain screen-number reads and stay.
- speed_x[0]/speed_y[0] as the file menu's kept scroll word: new uint16_t g.menu_scroll_kept (file_pages.c slide left/back set it to scroll_px(scroll_x); file_cursor.c shift reads and stores it). The speed bytes themselves are not written by the menu now.
- wait_timer[2]/[3] cutscene counter: new uint16_t g.scene_counter (cutscene.c, ending.c, attract.c: set 0xFFFF, ++ per frame, compared to the step time). Attract's end hold and blink step (the counter's bytes reused as a countdown and a phase in sub-modes 4 and 5) are named file statics end_hold and blink_step. title.c, title_screen.c, stage_flow.c keep wait_timer bytes (each sets before use, separate waits).
- Read-back against @routine (all paths): CollectHearts (carry -> 99), AddFiftyHearts, GiveExtraLife, StageStockTake/Check, ModeDead (continues +1, 999 cap), tally hearts/health digit cells, hearts blend, AddScoreByte/Word (cap 999999, mark bits), SaveProgress/SaveScore pack (offsets $1D continues, $1F total, 20 stage bytes), start hearts 10. No mismatch found.
- Item 2: next_random(&g.random) in 95 files, macros removed. All changed .c files syntax-check clean.

## player

# native_bytes_player: group player (src/player, player/maria/maria_d4/maria_kind/maria_kinds/player_object data)
## kept: live / unproven (file:line | @routine | kept | why)
src/player/player_place.h player_place_x_add/y_add | the one-byte INC/DEC/ADD of a pixel low byte | live | now ONE 16-bit add of the place on the screen (position low 16 bits: pixel low byte + fraction), screen number above untouched; identical to the byte op with no carry (only the delta's low 8 bits matter)
  (used for 41 sites: maria_air, maria_ground, maria_hurt, maria_items, maria_item4, maria_slide, maria_kind2, player_camera(217), player_air, player_climb, player_items_objects, player_crashes(291,1043), player_moves, player_centre, player_stand, player_hurt, maria_crashes(383 mirror))
src/player/player_place.h player_place_x_to/y_to | set of one pixel low byte | live/unproven | other bytes (screen number, fraction) of the slot are not proven: written as the 16-bit add of (new - old low); sites:
src/player/maria_attack.c:368 | MariaCrashRise | live | her Y fraction live (moving), set low byte to 0
src/player/maria_crashes.c:91,326 | MariaCrash0Start/MariaCrash1Start | unproven | slot's place made by the crash's creator in src/object; only the low byte copied from her in the original
src/player/maria_kind10.c:43,62,92 | MariaItem4Extra* | unproven | takes her X low byte each frame; screen byte/fraction of the slot not proven
src/player/maria_kind23.c:80,81 | MariaKind17 spawn | unproven | the nine piece slots are only "taken to be empty" (only kind written), place bytes not proven 0
src/player/maria_objects_kind15.c:98,289-293 | MariaKind16/MariaKind15Start | unproven | slot's place from the creating crash, not proven
src/player/maria_objects_slots.c:80,100 | MariaCompanionKind1 | unproven | Y low set each frame from her low + table, Y screen from state 0's whole px_y; X screen/fraction not proven
src/player/player_objects.c:51,71 | RichterCompanionKind1 | unproven | same as above for Richter
src/player/player_crashes.c:937,938 | RichterKind18Pair | unproven | second half slot's place bytes not proven
src/player/player_death.c:97,99 | RichterDeath | live | clamp of his X low byte; fraction and screen live
src/player/player_stage_camera.c:118-123 | CameraMode0F | unproven | step_x[2] whole part, step_x[3..6] fractions: entries start 0 but mode $11 of the same stage writes all six steps whole, so the other part is what the mode before left; written as whole-step arithmetic
src/player/maria_hurt.c:407 + 6 sites, src/player/player_hurt.c:575 + 6 sites | MariaHurtLand*/RichterHurtLand* | live | Y speed whole part set (2 or 7) with the fraction kept (set_fall_whole); fraction is the gravity-accumulated one, read after by the landing; 11 sites
src/player/player_items_objects.c:194 | RichterKind3Move | live (read) | top speed compared with the speed's whole part ((uint8_t)(vx >> 8)); table kept as bytes: the whole part of a speed, not a half of a stored value
src/player/player_items_objects.c:253 | RichterKind3Out | kept (read) | kind3_edge_screens: a screen number, a byte value
src/player/maria_objects_slots.c:104 | MariaCompanionKind1 | unproven quirk | the terrain read's Y is high=(low sum)+carry, low=low sum (the original's ADC #0 quirk, see UNCLEAR there): left as the byte pair, it is not a split value but a quirk of the read point
src/player/player_internal.h:47 object_angle/object_set_angle | RichterObjectAngle | unproven | a 24-bit 16.8 angle held as uint16 + uint8 in the packed own state; a 32-bit field would write the fourth byte (own[5]), whose other users are in other groups; not proven free
src/player/player_crashes.c:~840 | RichterKind14Frame rain count | unproven | decimal digit increment (n+1 then +6 at >= 10): equals (n+1) % 10 only for n 0..9; the start value of byte 0 is not proven to be in 0..9
src/player/player_input.c:197 player_bcd_subtract, HEARTS (g.hearts), item cost tables (PT_ITEM_COSTS etc.), START_HEARTS, ITEM4_EXTRA_HEARTS | packed BCD | for the system group | g.hearts is BCD in state.h (shared with HUD and pickups); costs are BCD table bytes; cannot become a native integer without state.h
## unions (item 4)
player.h:24,28; maria.h:45,55; player_objects_internal.h:24; player_items_objects.c:46; player_crashes.c:60-84 | kept | each union overlays the byte values of DIFFERENT KINDS (one meaning per kind of the object, never a wide value split); not byte views over a wider value. Exception player_crashes.c:78: link_width (uint16, kind $14) overlays {unused_4, wobble_count/chain_delay} (kinds $0B/$0D/8): different kinds share the storage; not split-and-read as one value; kept (moving the byte changes the own-state layout)
## byte-table maps (item 6)
maria_tables.c, player_tables.c, maria_d4_tables.c, maria_kinds_tables.c, maria_kind_tables.c: remaining B()/BYTES() byte tables hold values that really are 8-bit (frames, states, pads, animations, offsets, sounds, probe offsets, table of low-byte places) -> typed as uint8_t arrays of their real type and sizes. All half-value tables were converted (below).
## converted tables
wall_lift/wall_lift_high (player_data.h, maria_data.h) -> uint16_t wall_lifts[6]; PT_WALL_LIFTS / MT_WALL_LIFTS word tables; callers player_terrain.c, maria_e2_terrain.c
piece_vy_lo/hi (maria_d4) -> int16_t piece_vy[6], maria_d4_piece_vy(); caller maria_items.c
kind23_speeds_{y,x}_{lo,hi} -> int16_t kind23_speeds_y/x[9]; kind24_speeds (16 bytes) -> int16_t kind24_speeds_x/y[4]; maria_kind23_speed_y/x(), maria_kind24_speed_x/y(); caller maria_kind23.c
kind15_ride_speeds_hi -> int16_t kind15_ride_speeds[2] (the whole 8.8 step), maria_kind15_ride_speed(); caller maria_objects_kind15.c
kind3_deflect_speeds -> int16_t (b<<8|b); kind6_places (256 B) -> uint16_t kind6_places_x/y[64]; kind14_drops (64 B) -> uint16_t kind14_drops_y/x[16] (player_object_data.h; gen_player_object.c; callers player_items_objects.c, player_crashes.c). Gen check added: no kind-14 place has X low byte within 7 of $100, so the wobble add on the whole X is the original's byte add (max low 224).
Values verified equal to the old generated gen/*.c combined (all 13 tables OK).
## carry chains converted (identical result)
maria_attack.c maria_jump_speed: (y_hi_screen<<8)+y_low+scroll_low as one uint16 (carry of low sum into screen, wrap in byte = 16-bit wrap)
maria_objects.c:176: (her screen<<8)+low-ABOVE_HER_MORE (borrow = the step's own borrow)
maria_objects_probe.c, player_object_util.c: stage_tile_read at px_y + down (no carry out of the low byte was proven by the preceding bail)
player_camera_move.c: Axis.max_lo/max_screen -> uint16_t max; scroll_reaches_limit compares the pixel >= max (= screen first, then low byte)
## proven whole writes
player_whip.c:42-43, player_start.c:110-111, maria_twins.c:122-123 | object_clear zeroes x_hi, x_lo, x_frac (ClearObject in reference lifecycle.c:47-59): place = low byte << 8
player_camera_move.c:196,211,275,280,310,315, player_camera.c:112 | the place on the screen (low 16 bits of X) written whole with fraction 0; screen number kept (player's X screen byte can be nonzero: stage_flow.c:146)
src/player/player_camera.c:152,211 | CameraModeVertical/CameraModeFollow | live | scroll Y fraction cleared / taken from the player Y fraction (anchor object): fraction field of a 16.8 position, pixel kept; written as masks on the whole position
## leftovers (second pass)
player_internal.h object_angle: now ONE uint32_t angle field (24-bit, masked on set) at column $3568 (bytes 2-5). Users: kinds 4 and $0A and the leaves' nudge only; their views are ThrownItemOwn (bytes 0-2) and ObjectHitOwn (bytes 10-12): nothing at byte 5 (column $3670). Every access keeps its value.
player_crashes.c: link_width/link_reach/link_angle -> own view LinkOwn (kind $14); wobble_count/wobble_step -> WobbleOwn ($0B,$0D); chain_delay/chain_count -> ChainOwn (kind 8); CrashOwn keeps the shared angle/speed/rain/pair/link_stop fields (all per-kind byte meanings, no wide value split). Not live across a kind change: kind $14 links are cleared (player_clear_object_in_y_and_copy_place) before they get the kind; wobble/chain counts are assigned in the kinds' start before any read; empty slots are only made by object_clear. Nothing to record as live.
player_crashes.c rain digit: reference RichterKind14Frame (richter_objects.c:5489) is the only writer of the column for kind $0E; start 0 (ClearObject of slots 3-15 at crash start; slots emptied only by ClearObject) -> always 0..9 -> (n+1)%10.

## menu

# native bytes: GROUP=menu (records: file:line | @routine | kept: live/unproven | why)

## Kept (byte writes still present in src/menu)

## Kept after the whole-timeline trace (the only remaining byte writes in src/menu)
src/menu/scene_5a.c:56,81,84 | 2703:287 Scene5AJitterScroll, 2703:248 Scene5AQuakeScroll | kept: live | scroll Y low written every frame; the other byte, Y screen, is written every 8 frames by after_shake from a 0/1 table (two independent writers of the two bytes of one Y)
src/menu/scene_after_stage.c:145 | 267B:66B Scene58Shake / 2703:586 Scene5AShake | kept: live | Y screen from the table while Y low is the quake kinds' (scene $5A); X converted (X low has no writer, 0)

## Converted (summary; every one read back against its reference routine)
- FRESH READ-BACK FIXES: ending (every command 0 clears the whole scroll block: 010D:090 and screen_clear), so ending_objects.c scroll_up/scroll_down/window_a/b/hold/steps/hold_then_script_19/start_script_18/scroll_slide/split_scrolls/scroll_steps/scroll_right_6 and ending_credits.c credit scroll start were re-traced per scene (the first trace had carried screens across scenes); scene_0a.c ScrollRight re-proved (cleared at $0380/$03B0, X screen 0, end pixel $0100); scene_0e.c piece_swing comment; scene_after_stage.c sparkle slot comment (object $0F)
- trace follow-up (attract scenes: every scene starts with command 0's screen_clear, one kind owns each scroll entry per scene): scene_objects.c kinds 5, 6, 10, 12, 19 and kind 11's speed ($0140); scene_0a.c orbit/swoop/ScrollRight (screen 1 from command 16); scene_5c.c; cutscene.c command 16 (low bytes 0 at every command 16 of scenes 0A/0C/0E/5C); scene_after_stage.c after_shake X
- follow-up: file_shop.c FileMenuShopStart (object_set_px_x/y, screen of cursor objects 0/1 proven 0); ending_objects.c and ending_credits.c scroll/band/object placements by whole-timeline trace (ending_set_bands(a,c,b,d) takes whole pixels; each conversion carries its proof comment); no with_low/with_high/add_*_low calls remain in either file
- cleared-object placements (x/y whole): name_entry.c (00C3:599), file_map.c (00DF:068, 00DF:0CA, 00DF:148), file_notice.c (00DF:04B, 00DF:027), file_cursor.c (00C4:4D0), file_draw.c (00DD:50A), attract.c / ending.c / cutscene.c / scene_58.c place_title_object, continue_screen.c (004D:03B, 004D 'Maria', clear_for_menu, place_cursor), scene_objects.c scatter_debris, glyph_objects.c (x on text done; glide +-1 y), ending_credits.c piece spawn, scene_after_text.c line_done (command-3 object, X 0), scene_after_stage.c sparkle X
- speeds as whole values: slide speeds (cutscene, ending fly-off, scene_after, menu) -> int16_t tables (gen_cutscene.c, gen_ending.c, gen_scene_after.c, gen_menu.c), layer speeds -> uint32_t, scene_58/5a swing speeds -> int16_t, ending falling-piece speed -> int16_t table, debris y speed -> int8_t whole pixels; scene_objects.c kinds 3, 6, 9, 10, fling (15/16); ending_credits.c rise_frame_32, drop_and_bounce, falling piece
- scroll: title.c (set_up, scroll_in), continue_screen.c clear, scene_02.c (state 0/1), scene_0e.c (rise scroll, bands), scene_objects.c scroll_down_two and the constant low+high pairs, high-byte +-1 steps as 24-bit add of $10000 (exact: the high byte is the top byte), file_pages.c scroll_step_ramp (step: 16-bit with the original's high-byte-up quirk)
- hi/lo counters to one count: glyph wait (CutsceneTitle.wait, GLYPH_WAIT), continue screen frames+rounds, scene_0e hold, file_shop/file_cursor half-distance speeds (= (aim-place)*128), file_shop BCD subtract (decimal_number/decimal_pair)

## Item 6 (enum-indexed byte tables)
- none wide in the menu files. Kept as genuinely 8-bit: file_menu_tables.h FileMenuGlyphDots.rows[16][2] (1bpp bitmap bytes, 8 pixels each, FileMenuGlyph enum index); CutscenePlace.after[4] (separate operand bytes of a script command, not one value); continue/menu tables of voice, stage, frame, hold, count (each one 8-bit id/count)

## Items 4-7
- unions inspected (menu_internal.h SceneObjectOwn, scene_after.h AfterObject, continue_screen.c ContinueObject, scene_0e.c Scene0EObject, cutscene_tables.h CutsceneStep): unrelated one-byte fields sharing a column, not byte overlays of a wider value (the 16-bit counters inside them were converted, above)
- g.save_file.bytes sites (for the system group): file_slots.c:60 slot_bytes (all users), file_menu.c:145, file_shop.c (flags + score via decimal_number/decimal_pair), file_pages.c:126 menu_slot_score_reaches (3 BCD bytes compared against the price's high/low), file_draw.c draw_score / menu_draw_slot_continues_and_face (BCD bytes written as digits), file_slots.c:86 slot_completion_bcd (packed BCD result) and :124 continues
- g.speed_x[0]/g.speed_y[0] used as the byte pair of a 16-bit kept scroll word (file_cursor.c:291 menu_objects_shift_by_scroll, file_pages.c:287-328): needs a typed 16-bit field in state.h (system group)
- g.wait_timer[2]/[3] as the cutscene frame counter's two bytes (cutscene.c frame_tick/attract.c:245): needs a typed 16-bit field in state.h (system group)

## audio

src/audio/sequence.c:203 | SoundCommandVibrato (004E:33B) | kept: live | grow's low byte keeps what SoundCommandVibratoGrow ($F9, a[0]<<4) left; the reference writes SoundVibratoGrowHi only
src/audio/sequence.c:204 | SoundCommandVibrato (004E:33B) | kept: live | depth's high byte (the whole part) keeps the running depth; reference clears SoundVibratoDepthLo only
src/audio/sequence.c:224 | SoundCommandTempo (004E:45B) | kept: live | tempo's fraction (SoundTempoLo) is what a tempo slide's step added; reference writes SoundTempo (whole part) only
src/audio/sequence.c:228 | SoundCommandTempoSlide (004E:462) | kept: live | whole part kept, fraction cleared (reference clears SoundTempoLo only)
src/audio/channel.c:116 | SoundStartChannel (004D:4EE) | kept: live | modulation_mask: reference clears SoundModulationMaskLo only; high byte is the last $E5's
src/audio/channel.c:127 | SoundStartChannel (004D:4EE) | kept: live | pan_step: reference clears SoundPanStepLo only; high is 0 or $FF from the last pan slide
src/audio/channel.c:129 | SoundStartChannel (004D:4EE) | kept: live | vibrato_depth: reference clears SoundVibratoDepthLo only; whole part is the running depth
src/audio/channel.c:152 | SoundStartChannel (004D:4EE) | kept: live | tempo: reference writes SoundTempo = 1 (whole part), fraction SoundTempoLo untouched
src/audio/sequence.c:55 | SoundCommandPanSlide/VolumeSlide (start_slide) | not a split: down step high byte is the constant $FF (reference: hi - 1 from 0), low byte -by; kept as written
src/system/standins_done.c:~101 | ClearStageBitRows | kept: live (page held apart) | the address is the caller's; the original adds to its low byte only (carry not kept), so the place wraps in its page
src/video/raster.c:123 | RasterEffect2 | kept: live (high byte) | band 0's Y high byte is run-time; low byte $7F constant; now one word expression
src/system/layers.c:47 | ScrollXAddWrap | kept: unconverted, not a byte write | the pixel word is composed from x_hi_screen (its own array, masked) and the sum's low byte: two fields, no single wider value to write whole
src/object/stage9s_flyer.c:86 | (death circle from thrower waits) | kept: unconverted, not a split value | the original reuses two distinct byte counters (places 2 and 3) as the angle; native holds drop_wait/drop_reload as their own bytes
src/audio/dev_psg.c:100-102,131,212 | (dev recording file format) | kept: file/byte-stream encoding | writes/reads the PSGT record's bytes in its fixed on-disk layout; no stored split
src/audio/audio.c sound_bytes/stream_bytes | (sample data) | kept: sample byte buffers, not value halves
src/audio/channel.c fixed_whole() reads | many | kept: arithmetic | integer part of an 8.8 value (volume slide, ramp, pan, tempo, depth, modulation phase), read as value >> 8 on the whole field
src/audio/channel.c:~632 tempo_phase | SoundChannelTick | kept: 8-bit accumulator by design | phase byte summed with the tempo's whole part; carry out = tick
src/data audio_tables attack_preset_byte/balances | kept | two distinct values (rate, level) and the chip's packed balance register, not halves of one value

## s1to4

src/object/stage1_kinds.c:~292 (kind 2a case 1) | kind 2A | kept: live | vx fraction = throw table's X speed low byte by piece number (varies 0xC0/0/0x30)
src/object/stage1_kinds.c:50 | 025B:148 kind 21 | kept: unproven | y low = table byte; Y screen and fraction are the sequence object's place (object_start_at_place copies them), not shown 0
src/object/stage1_kinds.c:92,110 | 025B:229/1A1 kinds 23,24 | kept: unproven | y low + SEQUENCE_FALL (table byte): carry out of the low byte not excluded; screen/fraction from the place
src/object/stage1_kinds.c:165 | kind 22/25 (025B:1BC..) | kept: unproven | y low + 1 unguarded: wrap at $FF not excluded
src/object/stage1_kinds.c:198,203 | 025B:308 kind 26 jitter | kept: live | x/y low + random 0..15 wrapping without carry; the low byte is run-time state
src/object/stage1_kinds.c:219 | 025A:6BA kind 2C | kept: live | player's X low set to $BF; player's fraction/screen are run-time
src/object/stage1_kinds.c:339-340 | 025B:182 kind 31 | kept: unproven | takes slot 0's low bytes only; own screen/fraction from its place copy not shown
src/object/stage1_kinds.c:~292 (kind 2A state 1) | 025C:534 | kept: live | vx fraction = the throw table's low byte by piece number (0xC0,0xC0,0,0xC0,0,0xC0,0x30); written as (vx & 0xFF) | $FC00
src/object/stage2_a_big.c:~108,119,430 | 051C:765/792, 051D:08D | kept: live | vy fraction accumulated by gravity; written (vy & 0xFF) | whole part
src/object/stage2_tile.c:~68,140 | 072A:0A8 etc (shared tile piece) | kept: live | fractions unproven; table tile_piece_record is shared with other stages (not in my group)
src/object/stage2_c_misc.c:107 | 051E:090 kind 2D | kept: live | y low restored from TIMER, fraction was moved by $FE80 adds
src/object/stage2_c_misc.c:136-137 | 051F:454 | kept: unproven | x/y low from player (+$D8); own screen/fraction not shown
src/object/stage2_c_misc.c (kind 2D, 'o->y + 0xFE80 & 0xFFFF') | 051E:090 | left: carries fraction+low byte as 16 bits without the screen; not a byte-pair store
src/object/stage2_b_raft.c:151 | 051D:66E raft bob | kept: live | y low from bob table, raft's fraction/screen run-time
src/object/stage2_b_kinds.c:79 | rubble | kept: unproven | y low + drop, carry not excluded
src/object/stage2_c_head.c:361 | 0520:045 | kept: unproven | y low - 1, borrow not excluded
src/object/stage2s_kinds.c:185,208,327 | 05CC:134/1B9/3BA | kept: unproven | y low set to a constant when y low >= floor; Y screen/fraction live
src/object/stage2s_kinds.c:393 | 05CC:430 | kept: unproven | the original writes slot 11's Y low (a quirk); that slot's screen/fraction live
src/object/stage2s_kinds.c (follower, player vx/vy aim bytes) | 05CC:294 | kept: live | player's speed fractions stay; written as (v & 0xFF) | aim<<8
src/object/stage2s_boss.c:364 | SINK_FLOOR | kept: unproven | y low constant, screen/fraction live
src/object/stage2s_boss.c:443 | 05CB:6D0 | kept: unproven | scroll_with_low(g.scroll_x[7],1): scroll entry 7's pixel high byte and fraction not shown
src/object/stage3s_chain.c:~265-266 | 072C:1F0 | kept: live | head's vx/vy fractions moved by add_vx/add_vy; written (v & 0xFF) | whole part
src/object/stage3s_chain.c:603 | y low $7F | kept: unproven | screen/fraction live
src/object/stage4_s2_c.c:~221 | 07DD:0DB | kept: live | vx fraction = last frame's halved X speed; (vx & 0xFF) | $3400
src/object/stage4_s2_d.c:~57 | 07DD swing | kept: live | vy fraction = last frame's halved Y speed
src/object/stage4_s2_d.c:121,124 | tail | kept: unproven | y low set / bobbed, screen/fraction live
src/object/stage4_s2_e.c:207,385 | 07DE | kept: unproven | y low constants/guarded by y low only
src/object/stage4_s2_e.c:~272 | 07DE:029 follow_carrier | kept: live | the callers' kinds also set the Y speed whole elsewhere (167,202)
src/object/stage4_a.c:466 | y low $BC | kept: unproven
src/object/stage4_a.c:~390 | 07DB:010 kind 47 | kept: live | vy fraction = last angle velocity; (vy & 0xFF) | $0800
src/object/stage4_a.c clamp_swing_angle | 07DB:151 | kept: live | swing phase fraction accumulates; the angle written as (phase & 0xFF) | angle<<8 inline (set_swing_angle removed)
src/object/stage4_a_walkers.c:172,462 | 07DB charge, WalkWhileFrameChanges | kept: live | vx fraction not proven 0 across the walkers' states; (vx & 0xFF) | whole table speed (tables are now whole int16)
src/object/stage4_s3_bone.c:86 | y low from edge row | kept: unproven | screen stays (unknown), fraction live
src/object/stage4_s4.c:267,404 | 07DF:4A5 etc | kept: unproven | y low - 1 / - 2, borrow not excluded
src/object/stage4_s4_chain.c:124,173,175,294,305-307 | 07DF chain | kept: unproven | x/y low arithmetic; carry/borrow and screen/fraction run-time; 304 scroll_with_low(shake): scroll y band pixel high byte/fraction not shown
src/object/stage4s_boss.c:264-273,669 | 088A/088B bounds | kept: unproven | x/y low constants at bounds checks that test the low byte only; screen/fraction live
src/object/stage4s_boss.c:~112 | walk | kept: live | vx fraction from dashes/flights/bounces (unproven 0); table now whole speed, written (vx & 0xFF) | table
src/object/stage4s_boss.c:~467,564 | 088B:06C, 088B:37A | kept: live | vy fraction: 564 follows random_flight's table Y speed (has fraction); 467 not proven
src/object/stage4s_kinds.c:24 | 088C scroll_y_screen_set | kept: unproven | scroll_with_high(scroll_y[0], 1): the scroll's low byte/fraction not shown
src/object/stage4s_kinds.c:47-48,75-76 | 088C:3FB rider, 088C:43C | kept: unproven | x/y low only; screen/fraction of the object from its row place
src/object/stage4s_kinds.c:311 | echo x_screen = 0 | kept | object_set_x_screen byte write (not in the helper list): the whole X pixel is set right after in the same routine only for COPY/SHADOW modes
src/object/stage4s_boss.c (send_numbered, start in slot $40 when no free slot) | 088B | note | the original starts in slot $40 unemptied; bobber vx written whole assumes an emptied slot
src/object/stage4_s2_c.c:291 | object_word(g.x_hi_screen[0], scroll_low(g.scroll_x[0])) | kept | pair assembled from two system arrays (screen byte and scroll low byte); the system group owns those

## s5to6

# native_bytes_s5to6 (stage 5, 5s, 6, 6s). Line numbers as of the end of this run (native/rondo/src/object/).
# Every kept site is whole-value arithmetic on the native field (a merge `(v & 0x00FF) | n<<8` for speeds, `px = (px & 0xFF00) | low` via object_set_px_* for positions): no byte-write helper remains. "live" = the other byte holds run-time state that varies.
stage5_a.c:610-611 | banner placement (stage5_a) | kept: live | the low pixel byte only is written: the object's screen and fraction come from the lift platform/the stream
stage5_b2.c:449 | SlashAlongList093D | kept: live | vx fraction = the walker's last X speed (leap table with fractions $40/$C0, turned)
stage5_extra.c:25 | ride_owner | kept: live | y screen byte is the object's own (stream place) and fraction stays
stage5_shared.c:366 | follow-parent y | kept: live | y screen byte is the object's own
stage5_shared.c:403 | start_charge vy | kept: live | fraction left by the chase's pull ($10) and halving
stage5_shared.c:623 | walk vx | kept: live | fraction from the last leap/hop speed
stage5_e.c:247 | float_to_line y | kept: live | y screen byte stays the object's own
stage5_e.c:515-516 | fish x/y | kept: live | screens are the stream place's
stage5s_kinds.c:252,257 | swimmer y writes | kept: live | y screen byte is the stream place's
stage5s_kinds.c:594 | rain x state 0 | kept: live | low pixel byte is the stream's (only the screen byte is cleared, written as px-form)
stage5s_boss.c:400 | player y-2 | kept: live | the player's y screen byte
stage6_a1.c:115 | ring x at placement | kept: live | fraction of x stays (stream place); screen 0 written
stage6_a1.c:393 | rise y-1 | kept: live | y screen byte is the object's own, no borrow into it
stage6_a4.c:148 | follow-parent y | kept: live | y screen byte
stage6_a4.c:256-257 | carry: held->vx/vy | kept: unproven | the held object keeps the fractions of the speeds it had when picked up; checked the kinds that can be held (no path found that zeroes them), could not bound them
stage6_b_cave.c:469 | lunge vx | kept: live | fraction $80 left by the walk phases' speeds
stage6_b_platform.c:115-121,144-145,255-261,332 | platform y/x low writes | kept: live | screen bytes are the stage's/stream's
stage6_b_platform.c:130 | move_pair vy | kept: live | fraction from the rise's pull and the dip
stage6_b_platform.c:287 | kind 43 drop vy | kept: live | fraction added by DROP_PULL gravity
stage6s_kinds.c:78,175,189,361 | scatter/kind y low writes (0xBE, wall pieces, gate +1) | kept: live | y screen byte
stage6s_boss.c:76 | LAND_Y | kept: live | y screen byte
stage6s_boss.c:102 | walk vx | kept: live | fraction from last leap/struck X speed
stage6s_boss.c:339 | jab vx | kept: live | fraction from leap/struck throw-back
stage6s_boss.c:413 | charge-step vx | kept: live | same
stage6s_boss.c:521 | topple vy | kept: live | fraction added by the dying fall's gravity after vy was zeroed
# Items 4-6: no byte-overlay unions or enum-indexed byte tables in these files. Carry chains converted: stage6_a2/a5 map_x, stage6_b_cave player_x_in_range, stage5_d map_x, stage5s_boss walk_bounds, timer/angle and speed pair assemblies. Item 7: no g.save_file.bytes use in these files.
# Kept byte tables (their sites are live): stage5_b2_slash_speed, stage5_shared_walk_speed, stage6_carry_offset_x/y, stage6_lunge_speed (int8), stage6s boss_walk_vx_highs/boss_charge_steps/boss_jab_steps.
stage6s_kinds.c:433-437 | FlyFromSlot10_0B4C (kind $25 flame) | kept: unproven | started in slot $51 by object_start_at_place without emptying it (stage6s_boss.c:394, no clear on that path); the other bytes of vx/vy are the slot's earlier occupant's, so the table's whole parts are merged into the existing fractions (reverted from a whole write)
# start_at_place audit (all calls in s5to6 files): every target slot is emptied by object_find_free/object_clear before, or kind==0 found (stage5_e:107), except stage6s_boss.c:394 (flame, above), stage6s_kinds.c:627 (kind $21 in slot $11, no speed written by this group) and stage5s_boss.c:334 (kind $29 over slots $12-$19: slot $12 was cleared in state 6 and is the only one whose speeds are written by hi-only writes (tail_follow); the rest are set whole by angle or table)

## s7to8

stage7_hopper.c:88,91,94 | 0BFB:48A DebrisAboveAndBelow0BFB | kept: live | vy low is the fall/leap fraction when beaten mid-air (beaten from any state; vy zeroed only on landing)
stage7_crawlers.c:79 | 0BFC (start_from_screen_edge) set_y_low FLIER_LOWEST_START | kept: live | Y screen byte comes from the player's place, run-time
stage7_thrown.c:44 | 0BFD:3C0 FollowOwnerY0BFD | kept: live | copies the owner's Y low byte only; screen byte is the object's own
stage7s_boss.c:409 | 0CAB (death float) y_low + 1 | kept: unproven | wrap with no carry into the screen; the boss's Y low at the start of the float not shown to be < $FF
stage7_opener.c:111 | 0BFB:58D RiseToListEnd0BFB y_low RISEN_Y_LOW | kept: live | Y screen byte is run-time (rises through the level)
stage7_walls.c:117 | 0BFF:471 LoadRecordScreenY0BFF y_low - scroll low | kept: live | wrap with no borrow; screen byte is the record's
stage7_walls.c:232 | door DOOR_REST_Y | kept: live | Y screen byte is run-time
stage7_walls.c:690 | hearts HEARTS_Y_LOW | kept: live | Y screen byte is run-time
stage7_walls.c:172 | g.save_file.bytes[GATE_SAVE_BYTE] | left for the system group | not edited
stage8_bank0c.c:128,278 | 0D6C:200 kind_59 / weak floor y_low | kept: live | Y screen byte is run-time
stage8_burners.c:33 | 0D5F:5DA KeepYOfWorkFSlot0D5F | kept: live | copies owner's Y low only
stage8_bank19.c:271 | hidden item rise, add_y_low(-1) | kept: unproven | wrap with no borrow into screen; low byte at start not shown >= 1
stage8_lift.c:373 | lift restart set_x_low LIFT_START_X | kept: unproven | lift's X screen is 0 where it starts but its swing drift not proven to stay in screen 0
stage8_spawners.c:49,86 | 0D60:4FB SpawnKindC5WhenClear0D60 set_x_low | kept: live | X screen byte copied from the sender's place
stage8_spawners.c:230 | add_y_low(-1) | kept: unproven | wrap with no borrow; low byte not shown >= 1
stage8s_kinds.c:275,299,314 | 0E0C kinds $2B/$27 set_y_low | kept: live | Y screen byte is run-time (copied place)
stage8_cart.c:143,145 | 0D60:29E MoveXAndBounceOffWalls0D60 add_x_low | kept: unproven | the original wraps the low byte with no borrow; with pixel X $x00 and across > 0 a whole-pixel subtract would differ
stage8s_boss.c:470 | 0E0B:661 drop_stone set_x_low | kept: live | X screen byte copied from the boss's place
stage8_blocks.c:222,240,276,286,459,460 | 0D5D sinking/slider file-local set_y_low/set_x_low | kept: unproven | byte-wrap writes of the pixel low byte; screen byte run-time, no bound shown on the low byte near $FF/$00
stage8_still.c:77, stage8_nest.c:201 | file-local y low writes (o->y & ~0xFF00 | ...) | kept: live | screen byte run-time
CONVERTED (proof: slot emptied by object_clear/find_free or state-0 start, nothing else writes the speed, or landing zeroes both speeds):
 stage7: blocks:103 vy_low; column:106-110,194,196; hopper:53,58; crawlers:76,215,304; thrower:63,151,156; knight:77,223; thrown:146; opener:211-212,313-314; walls:458,715-716,748; stage7s_kinds:75,183,214-215,266,475-476,358(set_x_screen+set_x_low->set_px_x); stage7s_boss:178,274-276,493
 stage8: blocks:338,393,415; bank0c:97-101,218-220,285-287; bank19:105,139-140 (angle fraction too),53; nest:295 (angle fraction); pillar:67-71,234,236; lobber:66; burners:141; cart:178 and carry_player (one 16-bit expression, checked over all 65536 vx); lift:188,211,238,282-283,417,423,430,502,513; section:94-96; thrower:213-214,322-326,348-349,356,439-440; stage8s_kinds:64,136,252-253,300,302,376; stage8s_boss:341
 Reasoning notes: stage7 hopper/thrower/knight/lobber walk steps: vx fraction 0 because every leap speed ends in object_stop_on_landing (zeroes vx and vy) and walk-state writes are whole; stage8s boss lunge: attack begins after a walk step (+-$0500) or landing (0).

## s9to11

file:line | @routine | kept: live/unproven | why (the other byte's source)
## kept speed-byte writes (vx/vy high), live or unproven
src/object/stage9_chain.c:324 | 0EBC:61F FallWithoutPrevious0EBC | live | chain's Y fraction: it may have fallen under gravity (ChainFall) before the slot before empties
src/object/stage9_bell.c:414 | 0EBB (bell load, the player's vy) | live | the player's own Y fraction
src/object/stage9_bell.c:563 | 0EBC:3E2 HangByRope0EBC | live | hanging bell in the air has gravity's Y fraction (drop_or_nudge, substate 1)
src/object/stage9_diver.c:339 | 0EBE:508 BurstIntoSix0EBE | live | a hit in the air (gravity ran in StopOnLanding) leaves a Y fraction
src/object/stage9s_boss.c:258 | 0F6C:6F7 leap_away | live | boss lands under gravity ($20 a frame): Y fraction run-time
src/object/stage9s_boss.c:517 | 0F6D:08F lunge | live | same
src/object/stage10_g1.c:542,553 | 101B:62A / 101B:5F5 leap_low/leap_high | kept: live | object_move_and_land applies gravity every frame, so a walker that leaves a ledge in states 2/8/9 (callers at :645 and :818) reaches the leap in the air with a Y fraction from gravity; the leap sets the high byte only
src/object/stage10s_boss.c:209-210 | 10CB:45F (boss arc in) | live | boss vy falls $10 a frame (fraction run-time), vx from its sway
## kept as arithmetic on the native field (a byte merge, live)
src/object/stage10_g4.c:483-484 (piece_follow) | 101E:42B FollowPreviousWithSlot16_101E | live | piece 0's speeds hold the fractions piece_lead's angle-velocity left last frame; table now whole 8.8, merged `(v & 0x00FF) | table`
src/object/stage11_more_boss.c:~287 (guard lunge) | 117E:3E6 | live | the guard's X fraction from its last write (walks $FC80/$FB00, strike words)
## kept x/y low-byte writes (object_set_x_low/_y_low/object_add_x_low/_y_low): live (screen byte, and the fraction, are run-time)
All of them keep the pixel's screen byte (set by the stream from the scroll, or copied by object_start_at_place from another object) and the
fraction; no whole value exists to write. Not converted (61 sites):
 stage9_bell.c:109,110,113,278,623,626,721,744,745 | stage9_diver.c:141 | stage9_hover.c:91 | stage9_rafts.c:251 | stage9_message.c:57,58 |
 stage9_water.c:80 | stage9_walkers.c:147 | stage9_switch.c:75,193,194 | stage9_kinds.c:100,102,135,198,200,220,395,449,454,699,700,931,989,1254,1314 |
 stage9s_kinds.c:67,93,135,142,168,237,336,339,424,495 | stage9s_boss.c:444,451 | stage9s_flyer.c:183,186 | stage10_g1.c:1036 | stage10_g2.c:531,565,568,660,767 |
 stage11_bank4.c:71 | stage11_more.c:67,131 | stage11_more_boss.c:1348 | stage10s_kinds.c:127,129,132
Of these, stage9_riser.c place_at_random WAS converted (stream-born, fractions 0, screens cleared there): proven whole writes.
stage10s_boss.c set_x/set_y converted to object_set_px_x/_px_y (the whole pixel was written).
## unions / split stored values
stage9_riser.c: union {long_wait | {unused, weave}} -> uint16_t long_wait + separate uint8_t weave (never live together: long_wait read in state 5 only, weave in state 2)
stage11_flyer.c: same pattern (timer / weave)
stage9s_flyer.c: dead flyer's circle angle reused places 2,3 (drop_wait/drop_reload bytes): now its own uint16_t `circle`, set once at death from the two bytes (a live join, one place)
stage9.h Stage9HangingBell: drop_fraction + int16 drop -> one 24-bit `uint32_t drop : 24` (16.8) field
stage9_chain.c: offset_y(+fraction) and offset_x(+fraction) -> two `uint32_t : 24` 16.8 fields; the swing clamp (low byte kept to $EE..$18) written as the whole signed limit with fraction kept (offset stays within -18..+24 px, so the byte above is the sign)
## carry chains / byte-pair assemblies
stage9_bell.c push_reaches/push_to_limit: `scroll_low<<8|scroll_fraction` == (uint16_t)scroll (scroll_low = bits 8..15, fraction = bits 0..7)
stage9_bell.c drop_or_nudge: the 24-bit drop add is one add (above); the original's "second add's carry" quirk (drop fraction + Y fraction twice) kept as written on the two fractions
`object_x_screen<<8|object_x_low` pairs -> object_px_x/_px_y (13 sites in stage9_kinds, stage9s_boss, stage9s_kinds, stage10_g1, stage10s_boss, stage10s_kinds)
Not converted, other storage (outside my files): `g.x_hi_screen[0] << 8 | scroll_low(g.scroll_x[0])` (stage9_bell, stage9_diver, stage9_rafts, stage9s_kinds, stage10_g1, stage11_more): the level X is two stored bytes in state.h (g.x_hi_screen + g.scroll_x): for the system group
stage9s_boss.c bcd_less_one (g.hearts, packed BCD byte in state.h): for the system group
## enum-indexed byte tables
None in my files (the stage9..11 data headers hold typed or genuinely byte-valued tables: waits, frames, counts).

src/object/stage10s_kinds.c:272-276 | 10CC:7A4 LaunchByArg10CC | kept: live | the chip with a start argument is started by 10CC:550 in the first slot of $13 to $1F whose kind is 0, with no clear, so its speed fractions are not proven 0: high bytes merged, low bytes kept (reverted from a whole write)
src/object/stage9_riser.c:place_at_random | 0EBF:648 PlaceAtRandom0EBF | kept: live | kind $42's pieces start the riser at a place, so its fractions come with it: x/y = (old fraction) | (random low byte << 8), one whole-value operation (the earlier 'stream only' whole write was wrong and is replaced)

## s12to16

src/object/stage14_boss.c:116-117 | @routine 161D (dragon_hold_player) | kept: live | the player's vx/vy low byte: slot 0's own speed, last written whole (p->vx = dragon vx) a frame before and moved by its game; the held offset is only the high byte
src/object/stage14s_boss.c:~247 | @routine 16CB:3C8 | kept: live | boss vx/vy low bytes come from set_velocity_from_angle (case 6), `o->vy + 0x20` gravity and table words; run-time
src/object/stage12_flyers.c:125-126 | @routine 12DD:20F ScatterFromSlot16_12DD | kept: live | the scatter piece's vx/vy low bytes are the previous frame's set_velocity_from_angle result (every frame rewrites the speed whole); table scatter_steps stays a high-byte table
src/object/stage12_lead.c:758-759 | @routine 12DD:0B3/14D FollowSlot16Piece | kept: live | streamer speeds are rewritten whole by set_velocity_from_angle each frame; the low bytes read here are the last frame's; stage12_streamer_offset_x/y stay high-byte tables
src/object/stage14_boss.c:116-117 | @routine 161D dragon_hold_player | kept: live | the player's vx/vy low bytes (live run-time speed)
src/object/stage14s_kinds.c:265-266 | @routine 16CC grab | kept: live | the player's vx/vy low bytes
src/object/stage14s_kinds.c:91,93 | @routine 16CB thrown item | kept: live (fallback only) | slot 0x40 is used when no free slot is found and is not emptied; its vx low byte is the old object's
src/object/stage14s_kinds.c:144,147 | @routine 16CC:112 arm_follow | kept: live | segment vy low byte is the last frame's set_velocity_from_angle result
src/object/stage14s_boss.c:247-248 | @routine 16CB:3C8 | kept: live | boss speeds' low bytes from set_velocity_from_angle / gravity adds
src/object/stage14_blocks.c:672 | @routine 161E:6B8 PushWithin | kept: live | g.push_x low byte: other kinds write g.push_x whole earlier in the frame (system state, byte-write of a 16-bit g field)
src/object/stage14_boss.c:149 | @routine 161D HeadForPoint | kept (not a 16-bit subtraction) | each byte of the point less the scroll taken alone, no borrow; a 16-bit subtract would differ
src/object/stage14_boss.c:~165 | @routine 161D | kept (byte-pair compare) | own->speed high and low compared byte by byte against the top, not a 16-bit compare
position low-byte writes kept (object_set_x_low/y_low/add_*_low): the other bytes (screen byte, fraction) are the object's run-time place, copied from another object or set by the stream from the scroll; no local test of the screen byte | kept: unproven | checked: the routine's guards and the creating path (start_at_place copies the creator's place, the stream sets the pixel from record minus scroll)
 src/object/stage12_walker.c:155,577,811; stage12_kinds.c:78; stage12_boss.c:365; stage12_more.c:232; stage12_lead.c:196; stage12s_kinds.c:114; stage12s_boss.c:112; stage12s_twins.c:314,328
 src/object/stage14_spawn.c:40; stage14_blocks.c:179,283,284,302,304; stage14_stage.c:503,504; stage14s_boss.c:164,195,353; stage14s_kinds.c:88,352,422,467
 src/object/stage16_boss.c:227,315,316,1049

