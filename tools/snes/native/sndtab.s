; sndtab.s -- the SA-1 sound model's tables (build/snes/sound/soundcall.bin, tools/snes/sound/flagmodel.py tables),
; in the sound bank with the model (snd.s, tools/snes/sound/sa1/soundcall.s), which reads them long.
.export SndTables
.segment "SNDBANK"
SndTables:
    .incbin "soundcall.bin"
