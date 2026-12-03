; snes/game/hit_handling.s
PENDING VecRecordObjectEvent, "system/progress.s (the kernel's vector, to RecordObjectEvent): not converted"
PENDING VecAddScoreWord, "system/progress.s (the kernel's vector, to AddScoreWord): not converted"
PENDING GiveExtraLife, "hit_handling.s's ScoreForKind: the score carried over; Stage 0 never runs it"

; snes/game/hit_test.s: the hit handlers of the stage's hit table that Stage 0 never runs
PENDING StageHitReportLow, "object/stage_attack.s ($955B): Stage 0 never runs it"
PENDING StageHitReportHigh, "object/stage_attack.s ($9587): Stage 0 never runs it"
PENDING StageHitReportTop, "object/stage_attack.s ($9593): Stage 0 never runs it"

; snes/game/object_dispatch.s: the code the kind table of the objects' dispatch (DispatchByKind0259) names, for each
; kind it names one, the kinds 1-49
PENDING StepReleaseOnHit, "object/object_dispatch.s ($A329): the handler of kind 1; Stage 0 never runs it"
PENDING StageObjectRemove, "object/stage_pickups.s ($A36A): the handler of kind 2; Stage 0 never runs it"
PENDING HurtCheckThenJumpByState, "object/object_dispatch.s ($A449): the handler of kind 3; Stage 0 never runs it"
PENDING RunObjectState, "object/object_dispatch.s ($A703): the handler of kinds 4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19; Stage 0 never runs it"
PENDING TilePieceObject025A, "object/enemies_stage06_temp.s ($A81D): the handler of kind 23; Stage 0 never runs it"
PENDING StageGateByState, "object/stage00_objects_a.s ($99BB): the handler of kind 25; Stage 0 never runs it"
PENDING StartThrownItem, "object/object_dispatch.s ($A92E): the handler of kind 26; Stage 0 never runs it"
PENDING StepFallingItem, "object/object_dispatch.s ($A36D): the handler of kinds 27,28,29,30; Stage 0 never runs it"
PENDING JumpByStateTable051A190, "object/enemies_l6_tables.s ($A990): the handler of kind 31; Stage 0 never runs it"
PENDING FlyInAndAnnounce025B, "object/stage00_objects_a.s ($B36F): the handler of kind 43; Stage 0 never runs it"
PENDING LoadRecordFlashByNumberThenMoveOrClear, "object/enemies_l8_st14.s ($C040): the handler of kind 47; Stage 0 never runs it"
PENDING DispatchKindWithoutHandler, "object_dispatch.s: the kinds 50 up have no handler in the original's table (its words there are not code addresses); no object has one"
