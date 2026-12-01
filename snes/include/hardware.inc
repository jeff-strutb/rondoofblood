; The SNES's ports, the SA-1's and the MSU-1's, by the names their makers gave them.

; S-PPU
INIDISP     = $2100     ; bit 7 blanks the screen, bits 0-3 are the brightness
OBSEL       = $2101     ; OBJ: bits 0-2 tile base / $2000 words, 3-4 the second table's gap, 5-7 sizes
OAMADD      = $2102     ; the OAM address (word)
OAMDATA     = $2104
BGMODE      = $2105     ; bits 0-2 the mode, bits 4-7 16 x 16 tiles on layers 1-4
BG1SC       = $2107     ; layer 1's tilemap: bits 2-7 its word address / $400, bits 0-1 its size
BG12NBA     = $210B     ; layers 1 and 2's tiles: bits 0-3 layer 1's word address / $1000
BG1HOFS     = $210D     ; layer 1's scroll, written twice: low byte, then high
BG1VOFS     = $210E
VMAIN       = $2115
VMADD       = $2116     ; the VRAM word address (word)
VMDATA      = $2118     ; the word written there ($2118 low, $2119 high)
CGADD       = $2121
CGDATA      = $2122
TM          = $212C     ; layers on the main screen
SETINI      = $2133

; S-CPU
NMITIMEN    = $4200     ; bit 7 the vblank NMI, bit 0 the automatic pad read
WRIO        = $4201
MDMAEN      = $420B     ; a bit for each DMA channel to run now
MEMSEL      = $420D
RDNMI       = $4210     ; read to acknowledge the NMI

; DMA channel 0 (channel n is $10 * n further on)
DMAP0       = $4300     ; the transfer's pattern: bits 0-2 the ports and order written
BBAD0       = $4301     ; the port, as $21xx
A1T0        = $4302     ; the source address (word)
A1B0        = $4304     ; the source bank
DAS0        = $4305     ; the byte count (word; 0 is 65536)

; MSU-1 (S-CPU side only)
MSU_STATUS  = $2000     ; read: bit 7 data busy, 6 audio busy, 5 repeating, 4 playing, 3 track error
MSU_READ    = $2001     ; read: the next data byte
MSU_ID      = $2002     ; read: "S-MSU1" in $2002-$2007
MSU_SEEK    = $2000     ; write: the data offset, low byte first; the fourth byte starts the seek
MSU_TRACK   = $2004     ; write: the track number, low byte first; the second byte opens the track
MSU_VOLUME  = $2006
MSU_CONTROL = $2007     ; write: bit 0 play, bit 1 repeat, bit 2 remember the place when stopping

; SA-1, written by the S-CPU
SA1_CCNT    = $2200     ; bit 7 interrupt the SA-1, bit 5 hold it in reset
SA1_SIE     = $2201     ; which SA-1 interrupts reach the S-CPU
SA1_SIC     = $2202     ; acknowledge them
SA1_CRV     = $2203     ; the SA-1's reset vector (word)
SA1_CNV     = $2205     ; its NMI vector (word)
SA1_CIV     = $2207     ; its IRQ vector (word)
SA1_CXB     = $2220     ; which megabyte of ROM is at banks $00-$1F and $C0-$CF
SA1_DXB     = $2221     ; at $20-$3F and $D0-$DF
SA1_EXB     = $2222     ; at $80-$9F and $E0-$EF
SA1_FXB     = $2223     ; at $A0-$BF and $F0-$FF
SA1_BMAPS   = $2224     ; which 8 KB of BW-RAM the S-CPU sees at $6000-$7FFF
SA1_SWBE    = $2226     ; bit 7 lets the S-CPU write BW-RAM
SA1_BWPA    = $2228     ; the write-protected part of BW-RAM
SA1_SIWP    = $2229     ; a bit for each 256 bytes of internal RAM the S-CPU may write

; SA-1, written by the SA-1
SA1_SCNT    = $2209     ; bit 7 interrupt the S-CPU
SA1_CIE     = $220A     ; bit 7 lets the S-CPU's interrupt in
SA1_CIC     = $220B     ; bit 7 acknowledges it
SA1_BMAP    = $2225     ; which 8 KB of BW-RAM the SA-1 sees at $6000-$7FFF
SA1_CBWE    = $2227     ; bit 7 lets the SA-1 write BW-RAM
SA1_CIWP    = $222A     ; a bit for each 256 bytes of internal RAM the SA-1 may write
