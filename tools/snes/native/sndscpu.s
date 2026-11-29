; sndscpu.s -- the S-CPU's side of the sound (tools/snes/sound/scpu/sound.s: the SPC700 driver's upload and its
; commands, the MSU-1's CD tracks and voice lines, the in-game voices streamed into the SPC700), assembled for the
; native cart: the mailbox where snd.s (the SA-1's side) posts, BW-RAM $40:0700, and the voices' file in the
; MSU-1's data file (VOX_MSU). scpu.s calls SpcUpload, SoundInit and VoiceInit at boot and SoundService once a frame.
SND_MBOX = $400700
VOX_MSU = 1
FAST_LOAD = 1                   ; the driver's image through the SPC700 loader, three bytes a handshake
.ifdef DIAG
SND_LOG = 1                     ; diagnosis: the mailbox's entries logged as taken (WRAM $7F2000)
SND_VBLANKS = $0032C3           ; and the vertical blanks each SoundService run saw (scpu.s NmiCount, I-RAM)
.endif
.include "sound.s"
