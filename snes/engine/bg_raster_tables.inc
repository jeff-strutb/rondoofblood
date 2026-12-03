; bg_raster_tables.inc -- made by tools/snes/engine/bg_raster_data.py from the disc's kernel bank ($69).
; Every table is the original's bytes from its logical address on (asm/rondo/include/ram.inc).

Effect6Bands:                       ; $46A6
    .byte $45,$05,$06,$00,$03,$02,$27,$3F
Effect6YAdds:                       ; $46AB
    .byte $02,$27,$3F,$5F,$BF,$CF,$3F,$5F
Effect6Lines:                       ; $46B0
    .byte $CF,$3F,$5F,$AF,$BF,$CB,$AD,$33
Effect7YAdds:                       ; $4724
    .byte $2E,$45,$27,$00,$3F,$00,$5F,$00,$FF,$00,$0F,$01,$20,$64,$5B,$A5
Effect8Bands:                       ; $4832
    .byte $45,$00,$01,$1F
Effect8YAdds:                       ; $4833
    .byte $00,$01,$1F,$00,$1F,$01,$5F,$6F
Effect8Lines:                       ; $4838
    .byte $01,$5F,$6F,$BF
FlickerMasks:                       ; $483B
    .byte $BF,$FF
Effect12Bands:                       ; $4931
    .byte $45,$03,$04,$01,$3F,$4F
Effect12YAdds:                       ; $4934
    .byte $01,$3F,$4F,$7F,$B7,$AD
Effect12Lines:                       ; $4935
    .byte $3F,$4F,$7F,$B7,$AD,$33
Effect13Bands:                       ; $49C0
    .byte $45,$05,$03,$02,$01,$1F,$01,$2F
Effect13YAdds:                       ; $49C3
    .byte $02,$01,$1F,$01,$2F,$01,$5F,$01,$7F,$01,$2F,$5F
Effect13Lines:                       ; $49CC
    .byte $01,$2F,$5F,$7F,$CF,$AD,$33,$3F
WaterWave:                       ; $4AA1
    .byte $00,$00,$01,$00,$01,$00,$00,$00,$FF,$FF,$FE,$FF,$FE,$FF,$FF,$FF
Effect16Bands:                       ; $4B14
    .byte $45,$06,$05,$00,$02,$17,$1F,$3F
Effect16YAdds:                       ; $4B18
    .byte $02,$17,$1F,$3F,$9F,$1F,$3F,$9F
Effect16Lines:                       ; $4B1C
    .byte $9F,$1F,$3F,$9F,$BF,$AD,$33,$3F
Effect17Bands:                       ; $4B84
    .byte $45,$05,$06,$00,$03,$02,$27,$3F
Effect17YAdds:                       ; $4B89
    .byte $02,$27,$3F,$6F,$BF,$D7,$AD,$33
Effect17Lines:                       ; $4B8A
    .byte $27,$3F,$6F,$BF,$D7,$AD,$33,$3F
DeepWave:                       ; $4EA0
    .byte $00,$00,$02,$00,$03,$00,$02,$00,$00,$00,$FE,$FF,$FD,$FF,$FE,$FF
Effect30Bands:                       ; $5093
    .byte $45,$02,$03,$04,$4F,$5F
Effect30YAdds:                       ; $5096
    .byte $04,$4F,$5F,$7A,$AF,$AD
Effect30Lines:                       ; $5097
    .byte $4F,$5F,$7A,$AF,$AD,$33
