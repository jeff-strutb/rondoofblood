# Partial writes: every site and how it is written

The native port holds every value whole: positions are 16.8 pixels (`uint32_t`), speeds and steps 8.8 (`int16_t`), counters,
scores, hearts, the random state and the save file are typed native values, and every table is a typed whole-value table.
No site is left as a byte write, a byte mask or an unproven case. Each site the original wrote in part ends as one of:

- **A, whole value**: proven from the reference routine and every path into it that the other part is fixed (an emptied slot,
  a whole write just before, a bounded motion), so the whole value is written, with the proof in a comment.
- **B, named whole-value operation**: the other part is run-time state the original keeps (a screen number copied from another
  object's place, a gravity fraction), so the code says what the game does on the whole value:
  `object_set_px_x/_y` (pixel, fraction kept), `object_set_px_*_in_screen` / `object_add_px_*_in_screen` (place within the
  screen, screen and fraction kept), `object_set_vx_whole/_vy_whole` (speed's whole part, fraction kept),
  `scroll_with_px_in_screen`, `fixed_with_whole/_fraction` (audio). The proof of what the kept part holds is in a comment.
- **C, one typed value**: stored splits, half-byte tables and carry chains made one integer with the identical result
  (exhaustive checks where the expression changed).

Level screen and display scroll (`g.x_hi_screen`/`g.y_hi_screen` and the scroll's screen byte) are two values, not one split:
the scroll's screen byte drives the display (only bit 0 reaches the 512-pixel map), the level screen drives map drawing, object
placement and the camera. The original sets them apart (stage 4 secret moves the display Y to screen 1 with the level screen 0;
camera mode $15's water wave drives the display Y to screen $FF with the level row forced even), so both are kept, each whole;
the level position is derived by `scroll_level_x/_y`.

Packed decimal exists only at the save file's disk boundary (`system/save.c`) and the debug RAM export (`dev_record.c`), which keep
the original's byte layout; every value in the game is a number and its digits are made where they are shown.

Not values (left as they are): tile graphics bitplane merges (`stage2_b_water.c` merge_eight_words, `scene_objects.c`
MirrorVramBlock), byte-sized values that are whole 8-bit quantities (spawn row places, angles), and the original's two-part
compares written on the whole speed (`speed / 256`, `speed % 256`, stage 10).

The per-group lists follow (file:line, routine, outcome, proof).


## system

# GROUP=system records, final (pass 2)
Outcome letters: A whole value proven, B named whole-value operation (kept part proven), C stored split/table/carry chain made typed.
No byte-write helper (set_*_low/high, *_with_low/high, object_*_x_low, work_y_low) remains in src (grep clean).

## system files
src/system/stage_start.c load_stage_entry | @routine 024E:152 LoadStageEntry | A | scroll_x[0..7], scroll_y[0], scroll_x_max, scroll_y_max written whole. Proof: every load but one follows clear_scroll_state (zeroes scroll_x/y, step_x, limits); the one that does not (stage_entry_reload narrow-camera branch, after stage_setup_scroll_first) finds scroll_x[1..7]/scroll_y/limits untouched by the set-up, and entry 0's X fraction 0 (the set-up's step is $2000 and no scroll_x_add_wrap runs for the narrow modes). The limits' low byte is 0 on every path (nothing but object code, after the load, writes it).
src/system/stage_start.c saved-X branch | LoadStageEntry | A | scroll_x[0] = ((saved_screen&1)<<8 | saved_x) << 8, fraction 0 as above.
src/system/stage_start.c player x writes | LoadStageEntry | B | object_set_px_x_in_screen / object_set_px_y / object_set_px_x: the player's screen byte/fraction are run-time (set by the caller's earlier frames), named operations.
src/system/stage_flow.c step_x[2] | StageClearedFinishByStep / ScrollToEnd | A | this overlay is stage 1's one section (camera mode $0F); the stage_camera_step just before wrote step_x[2] whole as $0040 (player_stage_camera.c), nothing else writes entry 2; the original clears its fraction byte: step_x[2] = 0.
src/system/stage_flow.c:314 | DEC OBJ_X_LO | B | object_set_px_x_in_screen (the pixel within the screen, screen byte and fraction kept: the original's DEC has no borrow).
src/system/stage_flow.c step_x[0] | A | written whole $0100 earlier in the same frame.
src/system/stage_substeps.c | walk / next_room / door_walk_out / StageWalkOutScroll | B and A | player x via object_set_px_x_in_screen; step_x[0] whole (written whole at the frame start, fraction 0).
src/system/stage_camera_modes.c, scroll_speeds.c, layers.c | CameraMode* | B/A | set_scroll_y_in_screen (place within the screen, the entry record's screen bit kept), set_scroll_y_px / scroll_with_px (whole pixel, fraction kept as the original left it), step_* whole steps; camera_mode_parallax_fixed writes steps 2..6 whole (proof in its comment).

## sites in other groups' files, now whole in the tree
src/hud/gauge.c:203 | RunStageGaugeFromFrame | A | slot $55 is filled only by spawn rows 2 and 4, both emptying it; X written whole (comment in code).
src/object/tile_piece_debris.c:69-78 | DebrisFlightStep | A | kinds $17/$97 of stages 6 to 8 start only from the stream (slot emptied): fractions 0; speeds written whole.
(chain.c, stream.c, secret_pickup.c, raster*.c, stage_camera sites: converted by their groups' passes; no helper left.)

## tables
src/data/object_data.h / object_tables.c / tools/tablegen/gen_object.c kind_scores | ScoreForKind (nnnn:2A3, 24 overlays) | C | table is now only the real points (numbers), length per overlay in score_count[] (gen_object.c), new field kind_score_count; the reader stops on a kind whose word is past the table. Generator fails on a non-decimal digit in a counted word, and fails if any record with a word past the table lacks health bit 7 (ObjectHit returns before damage/score) or has loop-flags bit 6 (kill-outright). Passed. gen/object_*_data.c (24) replaced (they were also stale: raw BCD words).
src/data/object_tables.h StageSpawnRow x_low/y_low | SpawnStageObject | kept as value | the row's byte is the object's whole 8-bit place (screen byte 0 by the emptied slot).
src/data/secret_pickup_tables.h y_low | the pixel Y 0..255, whole (object_set_px_y).

## g.save_file.bytes
No `.bytes[` site remains anywhere in src (SaveFile is typed slots; stage7_walls.c uses save_gate_mark_clear).

## earlier passes (unchanged)
BCD hearts/stock/continues/score/score_add native; random state uint32_t (proof sys/rnd4.c); sense.c add chain folded (proof sys/sense.c); menu_scroll_kept, scene_counter, end_hold/blink_step; scroll_level_x/y derive the joined level position (x_hi_screen itself untouched, a later pass).

## player

B (named whole-value ops; the other part is run-time state, proof in the code comment):
maria_kind10.c:62,92 object_set_px_x_in_screen | slot 9's screen number moves with the scroll (maria_object_move carries into it), fraction 0; her X screen byte audit not closed (see final message), B is exact whatever it is
maria_kind23.c:80,81, maria_objects_kind15.c:302,303 (followers 6-8), player_crashes.c kind18_pair | slots taken by writing the kind alone: may hold an item in flight, place kept
maria_objects_slots.c:80, player_objects.c:51 companion Y | screen set in state 0 from her whole Y + offset, kept
player_death.c:97,99, maria_attack.c:369 | his X / her Y fraction and screen live, kept
player_items_objects.c:675 flame: flame->x = o->x; object_set_px_x(flame, angle >> 8) (live mix of two sources, no mask)
secret_pickup.c:95,99: object_set_px_x(o, pixel) (screen 0, boss's fraction kept); :105 LEVEL case uses g.x_hi_screen, left as is
C: maria_objects_slots.c:104 read point = (sum&FF)*0x101 + carry*0x100 (one value, same as (low+carry)<<8|low, low+carry<=FF checked)
   player_probe_boxes.c:114 second look: low byte chain = low-8 (low>=8) or low-9 (low<8) mod 256, screen kept: y - low + look; shown equal
   maria_crashes.c:178 whole add: all table X low bytes <= $E0, +7 never carries
   player_death.c:127 PT_DEATH_PIECE_Y_SPEED byte table -> uint16 whole speed table (0xFF00|b) via gen_player.c, player_data.h, player_tables.c/.h (values checked: 16 entries 0xFF80.. = 0xFF00|old)
A: maria_kind23 none; player_place_x_to/y_to removed from player_place.h (no users left); player_place_x_add/y_add stay (one 16-bit add of the place)

## s1to4

GROUP s1to4 - pass 2 final. Outcome A = proven whole value, B = named whole-value op (fraction/screen kept, proved live), C = typed value/table/carry chain.
Out of scope, untouched: g.x_hi_screen / scroll low assemblies (stage2_a_things.c:395, stage4_s2_e.c:110, stage2_b_raft.c:185), stage1_sequence.c.

stage1_kinds.c:52-53 kind 21 (025B:148) | A | only the sequence-started kind 21 gets here; its place is the sequence object's, Y 1/fraction 0, never moved: screens and fractions 0 (comment in code)
stage1_kinds.c:70,94,111,130 kinds 22-25 | C | x - 0x10000 & OBJ_POS_MASK: whole 24-bit screen step
stage1_kinds.c:95,113,168,206 kinds 23/24/22/25 | B | object_set_px_y_in_screen / add within the screen
stage1_kinds.c:200-206 kind 26 jitter | B | object_set_px_*_in_screen with the random, screen kept
stage1_kinds.c:221 kind 2C | B | object_set_px_x_in_screen(player, 0xBF)
stage1_kinds.c:~383 kind 2A state 1 (025C:534) | B | object_set_vx_whole(o,-4): vx fraction = the throw table's low byte by piece number (varies), kept
stage1_kinds.c:343-344 kind 31 (025B:182) | A | made only by the sequence's state 8, which empties the slot with no place: screens/fractions 0
stage1_boss.c:120-121 SpinOnCircle (025B:6E7) | B | pixel within screen + fraction written; the screen is the piece's own (copied from the boss place): o->x = screen<<16 | $D54C, o->y = screen<<16 | $2F83 (no raw mask)
stage2_a_big.c:108,119,430 (051C:765/792, 051D:08D) | B | object_set_vy_whole(o,-4/-6/-4): vy fraction is gravity's
stage2_tile.c finish_breaking, break_piece (072A:0A8/0BC, shared tile piece) | A | piece started by the stream only (place_object empties the slot), nothing adds to its speeds, break_piece writes both whole, object_apply_velocity leaves them: fractions 0 -> vx/vy written whole (0; record byte << 8)
stage2_c_misc.c:81-82 spawn point (051E) | B | object_set_px_x/y(point) then object_add_px_*_in_screen(random 0..7): same wrap-in-screen as the old (hi | (u8)(rnd+lo)); slot emptied by object_find_free; X's random first
stage2_c_misc.c:105 kind 2D (051E:090) | B | y = screen<<16 | (u16)(y + $FE80): the add on the place within the screen (8.8), carry not into the screen; 49 frames x 1.5 px can wrap within the screen (kind $AD starts from the stream at in-screen Y $38..$7C), so it is not a plain 24-bit add
stage2_b_raft.c:151,104-105 (051D:66E) | A/C | fraction dropped written o->x = px<<8; vx = ((0 - diff) << 8) as a 16-bit value (identical to the old double byte cast)
stage2_b_kinds.c:228, stage2_c_util.c:89 scroll_x_max | A | the limit's low byte is 0: stage_start.c:220 writes it whole (x_max_high << 8), nothing in stage 2 writes it -> g.scroll_x_max = screen << 8
stage2_b_water.c:50 MergeEightWordsToVram (051D:58F) | NOT A VALUE SPLIT | merges the low bitplane bytes of tile data words (graphics), no numeric value is written by byte; left as it is, see final message
stage2s_kinds.c:142-143 (05CC:294) | B | object_set_vx_whole/vy_whole(player, aim): the player's fractions stay (they move him this frame)
stage2s_kinds.c:185,208,327,393 | B | object_set_px_y_in_screen (earlier pass)
stage2s_boss.c:443 (05CB:6D0) | C | g.scroll_x[7] = 1<<8 whole (earlier pass)
stage3s_kinds.c:39,42 (072B:153 WrapVerticalDrift) | B | object_set_px_y(o, 0x0100 + in-screen) / (0xFF00 + in-screen): screen set, place within it and fraction kept
stage3s_chain.c:~188 lift_chain (072C:1CF) | C | carry chain: sum = y + $E0, carry = (sum>>8)-(y>>8) (pixel change), head keeps sum - carry<<8, slot t's pixel + carry; identical to the fraction byte add with carry (head's own pass takes the carry back)
stage3s_chain.c:~265 (072C:1F0) | A | start_chain (072B:42E) clears vx and vy in full immediately before: vx = table speed, vy = $F700 whole
stage3s_chain.c:~496 | C | whole-part tests as 16-bit compares ((u16)vx >= $0200 && < $FE00)
stage3s_chain.c:603-609 | A/B | y in-screen $7F via object_set_px_y_in_screen; vy $FF00 whole (earlier pass)
stage4_s2_c.c:221 (07DD:0DB) | B | object_set_vx_whole(o,0x34): fraction = last frame's halved X speed (live)
stage4_s2_c.c:291 | C | (sum>>8)==0 && (u8)sum >= $D0 -> sum >= $D0 && sum < $100
stage4_s2_d.c:57 (07DD swing) | B | object_set_vy_whole(o,0x23): fraction = last frame's halved Y speed (live)
stage4_s2_d.c:121,124 tail | B | object_set_px_y_in_screen (earlier pass)
stage4_s2_e.c:64 (07DD:586) | A | emitter started by the stream only: its 16-bit wait's high byte is 0 -> object_set_emit_wait(o, 0x0040)
stage4_s2_e.c:272 (07DE:03D) | B | object_set_vy_whole(o,4): vy fraction is live (bounce gravity in state 0, bob_slowly_on_cosine's product the frame before)
stage4_s2_e.c:207,385 | B/A | earlier pass (px in screen / whole)
stage4_a.c:~389 (07DB:010) | B | object_set_vy_whole(o,8): fraction = last angle velocity
stage4_a.c clamp_swing_angle (07DB:151) | B | set_swing_angle_whole(o, $80 / 0): the phase's fraction accumulates the swing speed every frame (live); named helper, no raw mask
stage4_a.c damp_swing_at_turn/side_before (07DB:0ED) | C | the stored speed high byte (read only for its sign) is now the sign flag
stage4_a.c:235 lantern limit | C | y_limit table field is now a whole uint16_t 8.8 (gen_stage4.c a_lanterns, stage4_a_tables.h); compare (u16)vy < y_limit (old byte compare of the high byte); values = old byte << 8 verified for all 32 rows (scratch generator run)
stage4_a.c:466 | B | object_set_px_y_in_screen (earlier pass)
stage4_a_walkers.c:172 bat charge (07DB:398) | A | state 1 only from state 0 (record load), bat started by the stream alone, state 0 writes no speed: vx 0 whole
stage4_a_walkers.c:462 walker (07DB:7F1) | A | stream-started; its vx is written only from whole tables or zeroed by landing, object_apply_velocity leaves it: fraction always 0
stage4_a_walkers.c clamp_speed_x_to_two (07DB:5FD) | C | whole-part byte test as signed compares (vx >= -$200 / vx < $200)
stage4_s3_bone.c:86, stage4_s4.c:267,404, stage4_s4_chain.c:124-175,294-308 | B/A | earlier pass (px in screen / whole with stream proofs in code comments)
stage4_s4_chain.c:73 | C | SCROLL_SLOT_DOOR_X_HI/SCROLL_X_LO_LIMIT byte pair -> one constant SCROLL_DOOR_X 0x06B0
stage4s_boss.c:~107 walk (088A:750) | A | walk (states 4-7) is entered only by state 3, state 3 only by a landing (stop_on_landing zeroes both speeds), the swoop landing (zeroed) or the dash end (vx 0, vy never moved): X fraction 0 -> vx = whole table speed
stage4s_boss.c:~463 hop (088B:06C) | A | state 8 comes from next_move, called from the walk only, where vy is 0 (landing zeroed, states 3-7 leave it): vy = $FD00
stage4s_boss.c:~560 (088B:37A) | B | object_set_vy_whole(o,-10): random_flight just set the table's Y speed with its fraction
stage4s_boss.c:264-273,669 | B | object_set_px_*_in_screen (earlier pass)
stage4s_kinds.c:24 | C | scroll_with_px whole (earlier pass)
stage4s_kinds.c:47-48,75-76 | B | object_set_px_*_in_screen (earlier pass)
stage4s_kinds.c:311-315 echo (088C) | B | object_set_x_screen/y &= removed: object_set_px_x(o, in-screen) / object_set_px_y(o, in-screen): both screens 0, place within screen and fractions kept
stage4_s2.h:44 stage4_bounce_off_walls_high | name only (a "high" wall test, not a byte op)

## s5to6

# native_bytes_s5to6 pass 2: every site and its outcome. A = whole value; B = named whole-value op, other part proven run-time state; C = typed value/table.
# Position low-byte writes (all B: object_set_px_x/y_in_screen, which keep the screen byte and the fraction; identical to the old (px & 0xFF00) | low):
stage5_a.c:610-611 | banner placement | B | screen+fraction come from the lift platform's place it was started at
stage5_extra.c:25, stage5_shared.c:366, stage6_a4.c:148 | follow-parent/ride y | B | the object's own y screen stays
stage5_e.c:247,515,516 | float_to_line y, fish x/y | B | screens are the object's/stream place's
stage5s_kinds.c:252,257 | swimmer y | B | y screen is the stream place's
stage5s_boss.c:400 | player y-2 | B | the player's y screen stays
stage6_a1.c:393 | rise y-1 | B | no borrow into the screen
stage6_a1.c:115 | ring x | A/B | object_set_px_x(o, place.x): the whole pixel (screen 0) is written, the x fraction stays (stream's place)
stage6_b_platform.c:115-121,144-145,255-261,332 | platform/shaker x,y | B | screens are the stage's/stream's
stage6s_kinds.c:78,175,189,361 | scatter/wall piece/gate y | B | y screen byte stays
stage6s_boss.c:76 | LAND_Y | B | y screen byte stays
# Speed whole-part writes (all B: object_set_vx_whole/vy_whole; the whole-part tables are now int8_t typed values, no half-byte tables):
stage5_b2.c:449 (b2_slash_speeds int8_t), stage5_shared.c:623 (shared_walk_speeds int8_t), stage5_shared.c:403 (SPEED_Y 3) | B | fraction left by leap/hop tables, chase pull and halving
stage6_a4.c:256-257 | carry held vx/vy | B | carry_offsets_x/y now int8_t; the held kind's own steps decide its fractions between carries (zeroed after each carry); whole-part-only write is identical whatever they hold
stage6_b_cave.c:469 | lunge vx | B | lunge_speeds int8_t; fraction $80 left by walk phases
stage6_b_platform.c:130 (move_pair, SINK_SPEED 3 / RISE_SPEED -3), :287 (DROP_SPEED 3) | B | fractions from the rise's pull/dip and DROP_PULL gravity
stage6s_boss.c:102 (boss_walk_speeds int8_t, renamed from boss_walk_vx_highs), :339 (boss_jab_steps int8_t), :413 (boss_charge_steps int8_t) | B | fractions from leap/struck speeds
stage6s_boss.c:521 | topple vy | B | object_set_vy_whole(o, -6); fraction from the dying fall's gravity
stage6s_kinds.c:437 | flame vx | A | table values are whole speeds (no fraction); mask removed; flame slot's occupants never have fractions (proof comment in stage6s_boss.c:386-391) and vy 0x0800 is written whole
# Items 4-6: no byte-overlay unions or enum-indexed byte tables in these files. Carry chains converted earlier (stage6_a2/a5 map_x, stage6_b_cave in-range sum, stage5_d map_x, stage5s_boss walk_bounds). Item 7: no g.save_file.bytes use.
# stage6_b_cave.c stage6_player_x_in_range (PlayerXInRange0A9D): C. Kind $26 (stage 6, overlay 0A99) is created only by the stream record slot $19 kind $26 start_arg 0 (gen/object_0A99_data.c, section 4); no other record has kind $26 or start_arg $26, light_become_kinds and item_change_kind hold no $26, no start_at_place($26) in stage 6 (the one in stage6s_boss is the other overlay's own kind). Only x_ranges[0] = {$0420,$0760} is used; the byte comparison equals from <= x < to for all 65536 x (scratch C check, 0 differences). Written as the whole 16-bit comparison; the table was already typed uint16_t from/to.

## s7to8

GROUP s7to8 final. No byte ops remain (grep of set_/add_ x/y_low, _vx/_vy high/low, with_high/low, 0xFF00 masks: none; remaining hits are map_tile_low / fall_then_clear_low, names of whole-value things, and x_hi_screen lines left out of scope).
A (proven whole value): all earlier converted sites (slot emptied by object_clear/start, whole-value speeds, landing zeroes both speeds), stage7s_boss float, stage8_bank19:271, stage8_spawners:230, stage8_lift restart, stage8_blocks 2F/30 sink/rise (step_y, no pixel wrap), stage8_cart:143,145 (object_add_px_x_in_screen).
B (run-time part kept, named op): stage7 hopper/crawlers/thrown/opener/walls, stage8_bank0c, burners, spawners:49,86, stage8s_kinds, stage8s_boss:470 and others converted earlier via object_set_px_*/_in_screen.
B this pass: stage8_blocks slider ride (object_set_px_x/y_in_screen; screen byte and fraction kept, identical to the old 0xFF00 mask write), stage8_nest:201 bounce floor (object_set_px_y_in_screen; y screen already checked 0), stage8_still:77 held block Y (object_set_px_y_in_screen). File-local set_x_low/set_y_low helpers removed from stage8_blocks.c.
Left for system group: stage7_walls.c:172 g.save_file.bytes[GATE_SAVE_BYTE].
- stage8_nest.c bounce floor: A (screen byte checked 0 just before: `object_set_px_y`).

## s9to11

# GROUP s9to11 records, pass 2 final. Outcome A (whole value) / B (named whole-value op, kept part is run-time state) / C (stored split or chain, one typed value).
Note: the x/y low-byte helpers were already gone from these files (object_set_px_*_in_screen etc. in use); every site below was traced now.

## speed whole-part writes (object_set_vx_whole/_vy_whole), outcome B (fraction is run-time)
stage9_chain.c:323 FallWithoutPrevious0EBC | B | gravity ran in ChainFall before its slot-before empties: Y fraction nonzero
stage9_bell.c:416 (player's vy) | B | the player's own Y fraction; (:415 the bell's own vy is whole: stream-born, state 0)
stage9_bell.c:565 HangByRope0EBC | B | gravity's Y fraction (drop_or_nudge)
stage9_diver.c:339 BurstIntoSix0EBE | B | hit in the air after StopOnLanding's gravity
stage9s_boss.c:253,512 | B | lands under gravity ($20 a frame)
stage10_g1.c:542,553 leap_low/leap_high | B | object_move_and_land gravity every frame; a walker leaving a ledge has a fraction
stage10s_boss.c:209-210 | B | vy falls $10 a frame, vx from the sway
stage10_g4.c piece_follow (101E:42B) | B | was `(v & 0x00FF) | table`; now object_set_vx_whole/_vy_whole (table whole parts, low byte 0); piece 0's fractions from piece_lead's angle velocity
stage10s_kinds.c LaunchByArg10CC | B | was masked merge; now object_set_vx_whole/_vy_whole (chip started by 10CC:550 in a slot not cleared)
stage11_more_boss.c guard lunge (117E:3E6) | B | was masked merge; now object_set_vx_whole (guard's X fraction from its last write)

## x/y low-byte sites (the 61), each traced
B (the object's screens/fractions are run-time or copied; only the place within the screen is the original's write; comment at each site):
 stage9_bell.c:109,110,113 (bell fell/bobbed), 278 (copied place), 623,626 (bell), 721,744,745 (player)
 stage9_diver.c:141 | stage9_hover.c:91 (stream Y screen) | stage9_rafts.c:251 | stage9_message.c:57,58 (stream screens) | stage9_water.c:80 (player)
 stage9_switch.c:75 (eased), 193,194 (copied place)
 stage9_kinds.c:100 (copied place from bell), 220, 395, 449,454 (copied), 699,700, 931, 989, 1254, 1314
 stage9s_kinds.c:67,93,135,142 (copied place: now whole px ops), 237, 336,339, 424, 495 | stage9s_boss.c:444,451 | stage9s_flyer.c:186,189 (+ fraction cleared as whole pixel<<8)
 stage10_g1.c:1036 | stage10_g2.c:533,570,662,769 | stage11_bank4.c:71 | stage11_more.c:67,131 | stage11_more_boss.c:1348 | stage10s_kinds.c:127,129,132
A (whole value, proven):
 stage9_walkers.c:147 (Y screen 0 cleared in the routine; now object_set_px_y whole; fraction the stream's 0)
 stage10_g2.c:567 (slot just emptied by object_clear: whole px)
 stage9_kinds.c:198-200, 135, 100/102 x: object_set_px_x whole pixel (screen byte + low as one 16-bit value); fraction kept
 stage10s_kinds.c:127-132 x: one object_set_px_x(o, x)
 stage9_riser.c place_at_random: object_set_px_x/_y (random byte whole, screen 0, fraction kept: kind $42's pieces copy the place)
 stage10s_boss.c set_x/set_y: take one 16-bit pixel (was screen,low pairs)

## raw byte masks removed
stage9_chain.c sum_x_velocity (0EBC:6B7): C. clamp written as the whole signed limit + kept fraction; proof: offset starts 0 (emptied), moves only by vx +-$0080, clamped to $EE..$18 each frame: always a small signed pixel count, its byte above is its sign
stage9s_flyer.c:103 scroll_x_max | A | limit = $0280: the only entry with x_screen 2 has x_max_high 2; low byte 0 from the entry load
stage9s_flyer.c:188 swing | A | angle tested $80 just above: swing = $8000
stage10s_kinds.c:48 g.push_y | A | $FF00: push_y is 0 each frame (player_camera_frame clears; nothing in this stage writes the low byte)
stage10s_kinds.c:57, stage10_g4.c:1464, stage10_g2.c:1037 scroll_x_max | A | whole limit; low byte 0 from the entry load, no writer in these stages
stage10s_kinds.c:52 scroll_y fraction | A | whole pixel (>>8<<8)
stage9_rafts.c:159 CarryPlayerY | B | 16-bit in-screen add (carry into his Y screen dropped, as the original), written as (y - in_screen) + (in_screen + vy), no mask
stage9_rafts.c:230 | A | x = pixel<<8 (fraction 0)
stage9_kinds.c:44 | A | vy = $0020 (kind $21 stream-born only; vy 0)
stage9_kinds.c:811 | A | arc = $5000 (stream-born only; fraction 0)
stage9s_kinds.c:394 | C | vy rounded to whole part ((vy>>8)*0x100)
stage10_g2.c:46 | A | object_set_px_y
stage10_g2.c:546 | B | X screen $FF -> 1 as whole pixel, low and fraction kept
stage11_more.c:806 | A | angle = $4000 (segments emptied by object_clear before start; nothing writes the angle before)
stage9s_kinds.c:135-142, 165-168, stage9_kinds.c:100-103,135-136,198-201: object_set_x_screen pairs replaced by one object_set_px_x

## unions / splits / chains (earlier pass, unchanged): stage9_riser long_wait/weave, stage11_flyer timer/weave, Stage9HangingBell drop (24-bit), stage9_chain offsets (24-bit), stage9_bell scroll pair, 13 screen<<8|low pairs -> object_px_x/_y

## reads of two bytes of one value, kept as the original tests them (not writes)
stage10s_boss.c:281,288 (speed's high >= 2 AND low >= $40: bytes tested separately in the reference (10CB:4B3 work_h/work_i), speed $0400 set at :310 makes it differ from a 16-bit compare) and stage10_g1.c:399-407 same shape
stage9s_flyer.c:86 circle = drop_wait<<8 | drop_reload: the original reuses two byte waits as the dead flyer's angle; a join of two genuinely separate byte values (a live join at one place)
stage9_bell.c:569 base = bell Y screen<<8 | HANG_LINE (reads: a 16-bit pixel from the bell's screen and the line)
- Settled after this list: stage10s_boss.c and stage10_g1.c speed tests written on the whole 8.8 speed (whole part and fraction each, as the original; the floor tests are one compare); stage9s_flyer.c circle angle is one value computed at death from the two waits.

## s12to16

Group s12to16, pass 2 final. Outcome A = whole value, B = named whole-value op (screen/fraction kept as run-time state), C = typed value/arithmetic.
stage12_more.c:232 thrower stop | B | Y screen is the thrower's (flight stays on screen 0 for 198 frames; stop frame follows the player's X scroll, unbounded)
stage12_more.c:~529 carrier mirrored X | A | only creator w1_start_small: start args 0-2, X $B0/$D0/$F0 (screen 0): negated low byte = $0100 - X
stage12_walker.c:155,577 | A / B pixel | (earlier pass: rush Y 58 screen 0; W2 screen 0, fraction live)
stage12_walker.c:811 drip X | B | X screen is W2's, moves with the X scroll
stage12_kinds.c:78, stage12s_kinds.c:114 | A | whole y = A8<<8
stage12_boss.c:365, stage12_lead.c:196, stage12s_boss.c:112 | B pixel | screen 0 proven, fraction live
stage12_flyers.c:125-126, stage12_lead.c:758-759 | B | object_set_vx/vy_whole: low bytes are the previous frame's set_velocity_from_angle result
stage12s_twins.c:314,328 | B | twin's Y screen run-time (0 only if homing reached the core); debris takes the twin's place
stage12s_twins.c:351,353 hold_screens Y | C | screen $FE->$FF / $02->$01 written as whole 24-bit +/- $10000 (OBJ_POS_MASK)
stage14_spawn.c:40 | B | player's X screen byte NOT proven always 0 (see audit in final message)
stage14_blocks.c:179,283,302,304 | A | column blocks Y A0 screen 0 frac 0; steps never wrap
stage14_blocks.c:284 | B | X screen follows the X scroll
stage14_blocks.c:675 push_x | STOPPED (live) | only the high byte written; low byte = another pusher's word written earlier in the frame (kinds $24/$41/$42 with this lift in section 6); cleared to 0 by player camera each frame otherwise
stage14_boss.c:116-118, stage14s_kinds.c:265-266 | B | object_set_vx/vy_whole, player's own run-time speed
stage14_boss.c:149 point_y | STOPPED (not a 16-bit subtract) | bytes subtracted without borrow; dragon section 4 is vertical, Y scroll low byte takes every value
stage14_boss.c:154,160 speed compares | C | speed in 0..$0257 (starts 0, grows $18 only under $0240): "high>=2 && low>=$40" == speed>=$0240; "high==0 && low<$E0" == speed<$E0
stage14_stage.c:503,504 | A | whole subtract differs only where bit 7 is set either way and the object is cleared
stage14s_boss.c:164,195 | B pixel / A | float Y screen 0; X 7C whole
stage14s_boss.c:247-248 | B | whole parts, fractions are set_velocity_from_angle / gravity
stage14s_boss.c:353 recoil | B | pursuit flight Y screen not bounded to 0
stage14s_kinds.c:88 | B pixel | kind 27 throws at Y F6 screen 0
stage14s_kinds.c:91,93 | B | fallback slot $40 keeps old object's fraction
stage14s_kinds.c:144,147 | B | segment vy fraction from last set_velocity_from_angle
stage14s_kinds.c:352,422,467 | B | places come from the pursuit flight (Y screen unbounded)
stage16_boss.c:227,315,316 | A | X 80 / Y A0 whole
stage16_boss.c:1049 | B | dying from a mid-air hop; Y screen not held to 0
- Settled after this list: stage14_blocks.c lift push is B (`push = whole * 256 + push % 256`, the other pusher's fraction kept); stage14_boss.c dragon point_y is C (screens and places within the screen subtracted with no borrow, written as the whole difference plus the borrow given back; exhaustive check over every point and scroll: 0 mismatches).

## menu

# native bytes: GROUP=menu, final (pass 2). Outcome A = whole value proven, B = named whole-value op keeping run-time part, C = typed value / arithmetic

## Pass 2 changes (this run)
- src/menu/file_pages.c:278 (FileMenuSlideLeft 00C4:23A) | B->A | `scroll_x &= 0xFF0000` now `scroll_screen(x) << 16` (pixel-in-screen and fraction zeroed = the screen alone)
- src/menu/file_pages.c:315 (FileMenuSlideBack 00C4:367) | A | same for `travel`

## Final state of every previously "kept" site
- src/menu/scene_5a.c:56,81,84 (2703:287 Scene5AJitterScroll, 2703:248 Scene5AQuakeScroll) | B | scroll_with_px_in_screen: Y in-screen written every frame, the screen is the shake's (written every 8 frames by after_shake): two writers of one Y, each keeps the other's part via the named op; no raw mask
- src/menu/scene_after_stage.c:145 (267B:66B / 2703:586 after_shake) | A for X (X pixel has no writer but this, game_reset zeroed it: whole pixel = table value << 8), B for Y (scroll_with_screen: in-screen is the quake kinds')
- scene_58.c place_title_object_low | A | object_clear zeroed the position: y = $40<<8, x pixel $FF00 whole (name only says "low")
- file_text.c:70 PLANE_HIGH | C | a 16-bit tile row word built whole as $FF00 + the glyph's 1bpp row byte (the byte is the glyph bitmap row, 8 pixels; no stored split)
- scene_objects.c:170 (00C2:286 MirrorVramBlock) | CANNOT be a single whole-value op: the original reverses the bit order of the low plane byte of each tile word and leaves the high plane byte; it is a bitplane transform of the tile data (word & 0xFF00 | reverse8(low)), already a whole-word expression with no stored half; reported to caller

## Converted earlier (summary, unchanged)
Cleared-object placements whole; speeds as whole-value tables; scroll words whole; hi/lo counters one count; BCD subtract as decimal numbers (details in earlier pass: name_entry, file_map, file_notice, file_cursor, file_draw, attract, ending*, cutscene, scene_*, glyph_objects, title, continue_screen, file_shop).

## Items 4-7
- unions are unrelated one-byte fields in a shared column, not byte overlays; enum byte tables are genuinely 8-bit (FileMenuGlyphDots 1bpp rows, script operand bytes, ids/counts)
- For the system group: g.save_file.bytes sites (file_slots.c slot_bytes, file_menu.c:145, file_shop.c flags+score, file_pages.c:126, file_draw.c draw_score/continues, file_slots.c slot_completion_bcd/continues); g.speed_x[0]/g.speed_y[0] as kept scroll word (file_cursor.c:291, file_pages.c:287-328); g.wait_timer[2]/[3] as cutscene frame counter (cutscene.c frame_tick, attract.c:245) need typed 16-bit fields in state.h

## audio

# native bytes: GROUP=audio (+video, non-stage object files), final (pass 2)

## Audio (src/audio): 8.8 channel values
- sequence.c:55 (SoundCommandPanSlide/VolumeSlide start_slide) | C | down step = one value: -by for 1..255, $FF00 (-256) for 0 (original: hi written 0 then 0-1=$FF, lo 0-by); proof in comment
- sequence.c:203 (004E:33B SoundCommandVibrato) grow | B | fixed_with_whole(grow, a[2]): fraction is what $F9 (a[0]<<4) left; reference writes SoundVibratoGrowHi only
- sequence.c:204 | B | fixed_with_fraction(depth, 0): whole part is the running depth (reference clears SoundVibratoDepthLo only)
- sequence.c:224 (004E:45B SoundCommandTempo) | B | fixed_with_whole(tempo, a[0]): fraction = a running tempo slide's (mid-slide $EA keeps it)
- sequence.c:228 (004E:462 SoundCommandTempoSlide) | B | fixed_with_fraction(tempo, 0)
- channel.c:116 (004D:4EE SoundStartChannel) modulation_mask | A | whole mask cleared: the mask is read only while modulation_speed != 0, speed is cleared in the same routine and set only by $E5 which writes the whole mask: old high byte never read
- channel.c:127 pan_step | B | fixed_with_fraction(pan_step, 0): high byte = 0/$FF sign of the last pan-slide step (slide_on runs a nonzero step) - run-time
- channel.c:129 vibrato_depth | B | fixed_with_fraction(depth, 0): whole part read by pitch_tick_plain without a max check until note_pitch clears it
- channel.c:152 tempo | A | whole value written: fraction read only by tempo_slide_step, which needs tempo_slide_by != 0 (cleared in the same routine; only $EB sets it and $EB clears the fraction first)
- helpers added in src/audio/driver.h: fixed_with_whole, fixed_with_fraction
- unchanged, not splits: channel.c fixed_whole() reads (arithmetic on the whole field); channel.c tempo_phase (the original's single 8-bit accumulator, carry out = tick); dev_psg.c (PSGT file layout bytes); audio.c sound_bytes/stream_bytes (sample buffers); data attack_preset/balances (distinct values / chip balance register)

## Video (src/video)
- raster.c:123 (RasterEffect2) | B | scroll_screen(band_y[0])*256 + $7F (screen run-time, in-screen constant)
- raster_more.c:300 (RasterEffect14) | B | scroll_screen(band_y[0])*256 + $2F
- raster_more.c:320 (RasterEffect15) | B | screen kept, in-screen + step wraps (uint8_t), then +$8F whole
- raster_more.c:528 | B | scroll_with_px_in_screen(band_x[WORK], in-screen + mark&$7F) carry dropped
- raster_more.c:482 `scroll_with_px(band_x[2], 0x00FF)` | A | whole pixel $FF, not a byte op

## Objects (non-stage files)
- chain.c:479 | B | speed whole part kept, fraction (easing's run-time) cleared, written as (speed>>8)<<8
- chain.c:90 set_heading | B | angle*256 + fraction kept
- contact.c:54 | B | pixel X with offset added to the in-screen pixel only, screen kept (object_px_x_in_screen)
- loop.c:25,28 scroll_axis | C | speed as int8_t sign-extended; pixel replaced via *256 + fraction
- sense.c byte distances/sums | C | the original's 8-bit distance/sum chain (already one number, proof in file); not splits
- stage_hits.c report_low/high | none | names of pace-bit selectors, not byte ops
- stream.c 91/288/310 (y_hi_screen / a.low|a.screen<<8 assemblies) | left: x/y_hi_screen assembly, out of scope; stream.c StreamRecord left as told
- items.c:366 | already whole (score_add held at 9999)
- src/data / tablegen: no split tables remain for these files (spawn_rows x_low/y_low belong to system/stage)
