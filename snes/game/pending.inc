; The calls the converted routines make to routines not converted yet: each a named stub. Every one is
; listed here and nowhere else, with why it is not converted.
;
; PENDING defines the name and exports it. A cartridge that runs converted code under proof defines
; PROOF_STUBS and a macro ProofStub before it includes this file: the proof cartridge (snes/test/proof.s)
; makes each name a stub that replays, in a proof, the effect the original's call had in the recorded
; case. Without PROOF_STUBS, a pending name stops the SA-1 where it is called (STP), so a call to
; something not converted can never pass unnoticed.

.ifdef PROOF_STUBS
.macro PENDING name, why, aka
    ProofStub name
.endmacro
.else
.macro PENDING name, why, aka
.export name
name:
    stp
.endmacro
.endif

; snes/game/richter_state.s
PENDING VecSoundCommand, "the sound driver's command queue (audio): the port's sound is written fresh"
PENDING RichterDyingStep, "richter_state.s, his death: Stage 0 never runs it"
PENDING RichterDie, "richter_state.s, falling off the map: Stage 0 never runs it"
PENDING RichterOutOfHealth, "richter_state.s: Stage 0 never runs it"
PENDING RichterSpikeBelow, "richter_state.s, spikes under a push: Stage 0 never runs it"
PENDING RichterFallAttacking, "richter_fall.s ($A9DD): Stage 0 never runs it"
PENDING RichterToFall, "richter_state.s: Stage 0 never runs it"
PENDING RichterToHurtAir, "richter_state.s, the item crash's leap: Stage 0 never runs it"
PENDING RichterClimbStart, "richter_state.s, ledges and stairs: Stage 0 never runs it"
PENDING RichterStandStep2, "richter_state.s, standing step 2: Stage 0 never runs it"
PENDING RichterStateFall, "state 4: Stage 0 never runs it"
PENDING RichterStateClimbLow, "states 5 and 6 (richter_climb.s): Stage 0 never runs them"
PENDING RichterStateClimbHigh, "states 7 and 8 (richter_climb.s): Stage 0 never runs them"

; snes/game/richter_fall.s
PENDING RichterLandOnMarked, "richter_fall.s, landing on a marked floor: Stage 0 never runs it"
PENDING RichterLandOnMarkedFeet, "richter_fall.s: Stage 0 never runs it"
PENDING RichterKnockBack, "richter_state.s, the jump's back-flip: Stage 0 never runs it"
PENDING RichterAirStep2, "richter_fall.s, air step 2: Stage 0 never runs it"
PENDING RichterAirStep3, "richter_fall.s, air step 3: Stage 0 never runs it"
PENDING RichterStartDebrisBurst, "richter_fall.s: Stage 0 never runs it"

; snes/game/richter_hurt.s
PENDING RichterHurtDown, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtFromCrouch, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtWhileClimbing, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtKindThree, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtKindFour, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtSlideStart, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtLandOnMarked, "richter_hurt.s: Stage 0 never runs it"
PENDING RichterHurtLandOnMarkedFeet, "richter_hurt.s: Stage 0 never runs it"

; snes/game/player_terrain.s

; snes/game/player_input.s
PENDING RichterUseThrownItem, "player_input.s, items 2-5: Stage 0 never runs it (no item in hand)"
PENDING RichterUseItemSix, "player_input.s, item 6: Stage 0 never runs it"
PENDING RichterUseItemSeven, "player_input.s, item 7: Stage 0 never runs it"
PENDING RichterUseItemEight, "player_input.s, item 8: Stage 0 never runs it"

; snes/game/richter_objects.s: his objects' kinds that Stage 0 never runs
PENDING RichterCompanionKind1, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind2Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind3Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind4Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind5Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind6Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind7Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind8Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind9Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind10Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind11Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind12Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind13Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind14Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind15Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind16Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind17Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind18Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind19Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterKind20Frame, "richter_objects.s: Stage 0 never runs it"
PENDING RichterObjectSlotLast, "richter_objects.s, kind 21: Stage 0 never runs it"
