# Findings on the original from the native-C port session (rondo-native), checked against the asm by that session

Read before writing anything for these stages or routines.

- The stage overlay ($8000-$9FFF) has TWO builds. First build: main stages 0, 2, 4-11, 14 (024D 050D 07CD 092D 0A8D 0BED 0D4D 0EAD 100D 116D 160D). Long
  build: main stages 12, 16 (12CD 18CD) and every secret route (05BD 071D 087D 09DD 0B3D 0C9D 0DFD 0F5D 10BD 13ED 16BD): $312 bytes inserted at $933F, so
  every address from $933F on (code, tables, and code addresses inside tables) is $312 higher. Identical before $933F (HUD tables $8C19-$8F8B, ending tables
  $9049/$9056/$9149, clear-bit masks $9327/$932F, tick $8B6D). Moved: spawn code $93B0 -> $96C2 and its tables $93D0 -> $96E2; hit handler table $9525 ->
  $9837 (values +$312); tile handler table $971A -> $9A2C (values +$312); LoadRecordThenFrameByKind $99DB -> $9CED; gate/flash tables $99EB/$99ED ->
  $9CFD/$9CFF (long build only). Tell them apart by the bytes at $93B0: BD D0 93 = first build.
- Objects' terrain probes: TerrainLookupB (024F:5AB, `0A A8 B9 lo hi` at $95AB; table operand at $95AE, +$312 in the long build) names a per-stage table in the
  objects overlay: first build 0 $C11F, 2 $CBE0, 4 $D9DE, 5 $B547, 6 $BD92, 7 $D658, 8 $D771, 9 $B23F, 10 $D2CF, 11 $D9A2, 14 $D6C8; long build 12 $D09B,
  16 $C285, s2 $BCEC, s14 $BDA9. (Our snes/game/terrain.s has per-overlay copies with their own tables.)
- Stream handler 6 (StreamCallOverlay) calls code in the stream's FIRST bank (bank 7 at $A000: the four sectors before the objects overlay): stage 5 $BFF2
  SelectRasterStage1 (0938:7F2); stage 10 $BCD7 PlaySound58A (1018:4D7) and $BCDC (plays $FE); stage 11 $BE7A PlaySound58B (1178:67A) and $BE7F (plays $FE).
  (Our port converts these at 6F:BFF2 / 6F:BCD7.)
- In every VRAM-to-VRAM copy, class the SOURCE and the DESTINATION each by its own address: file-screen copy list 1 copies patterns ($1200/$13D0) into
  the map ($0FF0-$0FFF); a mixed copy moves the word as tile | palette << 12. The 24 mixed stage lists (list 108, the continue screen) are this case.
- Classify every video-memory write by its ORIGINAL address, never by routine: below $1000 the map; above, patterns; sprite cells where a frame names the cell.
  Sprite-cell writers that look like map writers: the HUD digit blend (BlendStageTileRows; StageTileVramAddress tables: $8E96 in 024E/050E at :687,
  $8E4C at :63D, $8D09 at :4FA; stage 1 values $6448 $6408 $6048 $6008 $6546 $6506), the stage fade at $6C00/$6D40/$6D80/$6DC0 (024E:866 / 024F:0B1).
- Sprite frame tables span three windows: set table at $81A3; pointers into MPR3 = base+0 ($6000), MPR4 = base+$0A ($8000), MPR5 = base+7 ($A000).
  Stage 0: sets 3 at $864F, 5 at $83C7, 4 at $6000, 7 at $6CB8, 8 at $604E, 6 at $AAC4.
- ClearStageBitRows (024F:2DF, run four times by 024F:2D9, the stage overlay's $8009 vector): StageClearBitLo $9327 and StageClearBitHi $932F overlap
  (Lo 7F BF DF EF F7 FB FD FE FF x8; Hi FF x8 then 7F..FE), the same in all 24 stage overlays; the row step $10 adds to the address's low byte only (rows wrap
  inside a 256-word page); the progress byte steps $23.
- Stage 12 main (12CD/12D9) carries the SECRET routes' gate code: DispatchByKind12D9 table $ABAF (kinds $01-$3C) names kind $19 at $9CCD (not $99BB); gate
  tables at $9CFD: 05 09 61 5D. Shares kinds $20 (D087 = C444), $21 (D026 = C458, 97 bytes) with 13F9; kind $22 (AE6E) differs only in its table ($AECE here,
  $AE96 in 13F9). Hits $AC28/$ACB7/$ACB0/$AC88/$AC90; stream $ACF7, section record $9F7E (58 AF 00 01, FF FF); tile pieces $AEDE/$AEFE.
- Stage 16 main (18CD/18D9) also carries the secret routes' code set: gate $9CCD, tables at $9CFD (= stage 10's $99EB); secret pickup kind $30 (AF04), flung
  pieces kind $31 (B09A). Dispatch $AAD5, kinds $01-$32. Hits AB3A/ABA9/ABA2/AB7A/AB82; stream $AC49, sections $9F31; tile pieces $AE84/$AEC4.
  The pickup's erosion (ErodePatterns18DA272, table $AA8F) works on eight 64-word blocks at VRAM $5000-$51C0, step $40 (PATTERNS, not map).
  Kind numbering shifted by one from stage 10. Kind $2B (C134, stage-end shade) uses a 112-byte buffer $3F90-$3FFF, overlapping the raster marks $3F8F-$3F99.
- The reference C (src/rondo) has a bug in stage04_objects_a.c BounceOffWallsHigh07DA (inverted floor test); the asm is right. Our port follows the asm.
- Overlay 12D1 / 13F1 / 0EB1: the VRAM-list second table (lists $80 and up) is at $8FBB.
- Section order tables are zero-padded: a section exists only when its entry number is below the stage's entry-record count (entry table = operand of the
  stage start's LDA at $8958, a word per record, ending where its first record begins). Counts: main 00 1, 02 9, 04 15, 05 11, 06 14, 07 16, 08 22, 09 12,
  0A 13, 0B 8, 0C 2, 0E 20, 10 7; secret 82 1, 8A 3, 83 84-89 8C 8E 2 each. To start any room in the original: poke $2082 (section) / $2083 (entry) about
  frame 95 after RUN from the game menu, after the stage entry clears them.
- Stage 5 kind $32 (state table 093B:3E9: D2 40 EF B3 4D B4): state 0 is $40D2 LoadObjectRecord; check every "by state" kind whose table names $40D2.
- Stage 6 stream call $DFF8 (physical bank $74 at $1FF8): LDA #1 / STA $9E / RTS, sets the raster stage (sprite draw order); fires in stage 6 section 2
  (entry 4) at stream positions $0010 and $05E0.
- Stage 4 stream call $BD8B (07D8:58B, stream bank tags 07D5-07D8): LDA #1 / STA $92 / RTS; fires in section 3 (the boss), sets $2092, read by the shards' wait
  (07DA:7A5), BossSetUp07DD (07DD:0A7) and the stage-clear test.
- Stage 0 has only section 0 (one entry record). Its list-record table at $9B98 (F7 9A 1E 9B 1E 9B F7 9A) points sections 1 and 2 at $9B1E (string pointers and
  Shift-JIS text): not sections. Stage 0C has one stream section record ($9F7E: 58 AF 00 01, FF FF FF FF); the game never forces section 2.
- SetUpStageObjects (024E:25F, every overlay's copy) ends `jsr VecStreamFullWalk / jmp StepScrollAndRunObjects`: the objects' first frame runs inside the set-up
  (zGameSubMode still 0), before StageStart's `inc zGameSubMode`; restart in place, section change and room change all call it. Confirmed case: stage 0A kind $46
  in section 2 (ChannelScriptThenClear101F) starts channel 6 kind 2 list $88 (BG and sprite patterns at VRAM $2000/$3000) and script $82, then clears itself.
- RunStageFrame's fourth call is $80BF StageCameraStep (JSR MapOverlayBank7 / JMP CameraStep: $A08D in 22 overlays, $A416 stage 0C (12CD), $A41D secret 10 (10BD)).
- 24 object state tables name $40D2 (VecLoadObjectRecord) for state 0: 07DC:78E 093B:3D7 07DD:2AB 093C:612 0AA0:4BD 07DB:1F0 07DB:261 07DE:134 07DE:231
  07DF:52D 07E0:129 0EBE:652, and the 12 FlungObject copies (05CB:02A 072B:05A 088D:166 09EC:6AF 0B4B:2B5 0CAB:076 0E0A:63A 0F6A:766 10CB:0C2 13FB:084
  16CB:092 18DB:09A). The peer had stage 5 kind $32, stage 4 exit door (kind $40/$C0) and chain (kind $39) wrong.
