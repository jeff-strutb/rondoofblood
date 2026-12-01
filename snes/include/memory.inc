; Where the port's memory is. The SA-1 runs the game and cannot reach the console's work RAM,
; so the game's state lives in the cartridge: the SA-1's internal RAM (2 KB, its fastest) and
; BW-RAM (256 KB, battery backed). The S-CPU's own bookkeeping is in work RAM.

IRAM            = $3000     ; internal RAM, $3000-$37FF in banks $00-$3F for both processors
IRAM_STACK_TOP  = $37FF     ; the SA-1's stack grows down from here
BWRAM           = $6000     ; the 8 KB of BW-RAM mapped at $6000-$7FFF

; The boot record, BW-RAM block 0: what each processor found, for the harness to read.
BootSignature   = BWRAM + $00   ; 9 bytes, "RONDO SA1", written by the SA-1
BootMsuFound    = BWRAM + $10   ; 1 when $2002-$2007 read "S-MSU1"
BootMsuData     = BWRAM + $11   ; the first 4 bytes of the MSU-1 data file
BootMsuOpened   = BWRAM + $15   ; the MSU-1 status after track 1 is opened
BootMsuPlaying  = BWRAM + $16   ; and after it is told to play, repeating
BootSa1Ready    = BWRAM + $18   ; 1 once the SA-1 takes the S-CPU's frame interrupt
Sa1FrameCount   = BWRAM + $20   ; word: frames the SA-1 has been told of

; S-CPU work RAM
NmiCount        = $0000     ; word: vblanks the S-CPU has taken
