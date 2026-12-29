/*
 * audio.h: the sound, as the rest of the game calls it (docs/rondo/native/PLAN.md section 3, stage 4).
 *
 * Three things sound in the game. The PSG driver (the original's, converted: audio/driver.c and the files beside it) is
 * music code that runs on the audio thread, a frame of the original's for each tick; the game reaches it only with
 * messages, taken in the order they were sent. CD audio is the 20 tracks of the disc as sound files, played by the
 * music player. ADPCM is the unit's memory as a sample the driver's voices play, and the long sounds the scenes play
 * straight from the disc.
 *
 * What the original did by waiting on the drive or on the ADPCM unit is not here: a load or a play is done when its
 * call returns, and a wait for a voice to end is `adpcm_playing()`, the game's own count of the play's length in
 * updates (conversion guide, section 6). The game thread has no read of the audio thread, so what ends a voice is
 * counted, never read back.
 *
 * Every function names the routine of the record it stands for; the System Card's calls (cd_play, cd_fade, ad_play...)
 * are what each was for, never kept by name.
 */
#ifndef RONDO_AUDIO_H
#define RONDO_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"

#define AUDIO_UPDATE_HZ 60              /* the game's update rate, which is also the driver's frame rate */

/* At init, on the game thread, after data_load(): reads the driver's tables, opens the tracks, starts the driver. */
void audio_init(void);
/* The music code for npce_game.music (the driver's tick, 60 a second, with room for its messages). */
npce_music audio_music(void);
/* Once at the end of each update: tells the driver whether the game is paused (g.paused, bit 0), which it follows at
   its next frame, as the original's driver read zPaused each frame. */
void audio_update(void);

/* ---- the driver's commands ---- */

/*
 * @routine 0043:393 SoundCommand
 * Gives the driver a command: an effect ($01 to $54), a piece of music ($55 to $61) or a voice ($62 up). The stage and
 * the character that choose which voice are those of the game now.
 */
void sound_play(uint8_t command);
/* While held, sound_play sends nothing: a room of the joined map gets ready where no one hears it (world/world.c). */
void sound_hold(bool on);
/* @routine 0043:33F SoundStopAll: stops every sound channel (the driver's command $FF). */
void sound_stop_all(void);
/* @routine 0045:592 SoundCommandStop (the kernel's vector at $4087, the tail of FadeAndStopSound): SoundCommand $FF, the stop
   given as a command (not SoundStopAll, which calls the driver's stop entry). */
void sound_command_stop(void);
/* SoundCommand $FE: the music fades out. */
void sound_fade_music(void);
/* The same in about so many frames: a joined map's, where one room's music goes over into the next one's (world/world_music.c). */
void sound_fade_music_in(unsigned frames);
/* SoundCommand $FD or $FC: the second or the first balance table. */
void sound_balance(bool second_table);
/* @routine 0053:233 SoundInit: starts the driver. */
void sound_init(void);
/* The driver as at power-on: all its state cleared, as the original's RAM was when the game started. */
void sound_reset(void);

/* ---- CD audio: the disc's 20 tracks, by the entry of the track table ---- */

/* @routine 0048:743 CdPlayOnce, @routine 0048:74D CdPlayRepeat: plays the track `entry` (< CD_TRACKS), once or
   repeating. An unused entry plays nothing. A play cancels a fade and a pause. */
void music_track(unsigned entry, bool repeat);
/* @routine 0048:74B CdPlayAgain: plays the last track asked for again, repeating. */
void music_track_again(void);
/* @routine 0048:79E CdSearchTrack: makes `entry` the track asked for, so that music_track_again plays it.
   There is no seek: a play starts at once. */
void music_track_select(unsigned entry);
/* A joined map's track, which he walks away from and comes back to: it fades out over `ms`; where it is now, in its file's frames; the
   track asked for goes on from such a place, repeating, and fades in. */
void music_track_fades(uint32_t ms);
uint64_t music_track_place(void);
void music_track_goes_on(uint64_t place, uint32_t ms);
/* The drive's pause (cd_pause): the track holds where it is. A play goes on from the start of its track. */
void music_pause(void);
/* The fader (cd_fade), as the fade port took it in bits: bit 3 started a fade (clear: cancel one, the volume full again), bit 2 made it
   short (2.5 s) or long (6 s), bit 1 chose the ADPCM's, else the CD audio's. The game asks for two: a cancel and the CD's short fade out. */
typedef struct MusicFade {
    bool start, short_time, adpcm;
} MusicFade;
#define MUSIC_FADE_CANCEL ((MusicFade){ false, false, false })
#define MUSIC_FADE_CD_SHORT ((MusicFade){ true, true, false })
void music_fade(MusicFade fade);

/* ---- ADPCM ---- */

/* @routine 0048:643 AdpcmLoad: loads sound `sound` into ADPCM memory unless it is the one there (the game's
   music_wanted). Stops what plays. */
void adpcm_load(uint8_t sound);
/* @routine 0048:69D AdpcmLoadFixed: loads the fixed sound into ADPCM memory. */
void adpcm_load_fixed(void);
/* @routine 0048:6EB AdpcmPlayFromDisc: plays stream `sound` (< ADPCM_STREAMS) whole, as one sample. */
void voice_play(uint8_t sound);
/* ad_stop: stops the ADPCM unit's play. */
void adpcm_stop(void);
/* ad_stat's playing: whether the game's own count says the ADPCM unit is still playing. */
bool adpcm_playing(void);

/* Save states (a development aid, system/dev_state.c): the sound's part asked for as the key is pressed, ready once the audio
   thread has given its own, then written to `out`; and a loaded state's part taken, false if it is not this build's. */
void audio_state_ask(void);
bool audio_state_ready(void);
uint32_t audio_state_save(uint8_t *out, uint32_t max);
bool audio_state_load(const uint8_t *in, uint32_t bytes);

#endif
