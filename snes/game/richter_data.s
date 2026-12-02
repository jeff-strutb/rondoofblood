; Richter's constant tables, read from the user's disc at build time by tools/snes/logic/gamedata.py
; (build/snes/logic/gen/richter_data.inc): each under the original's name, the animation lists as one
; block with their pointers turned into its SNES addresses.

.p816
.segment "CODE"
.include "richter_data.inc"
