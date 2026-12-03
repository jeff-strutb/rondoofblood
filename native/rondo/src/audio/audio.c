/*
 * audio.c: the sound as the game calls it (game thread; audio.h).
 *
 * The driver's commands become messages to the music code (driver.c). CD audio is the music player, which the game
 * thread calls directly. ADPCM memory is an image the loads fill, handed to the driver as a sample; what a wait on the
 * unit became is counted here, in updates, from the length and rate of each play.
 */
#include <stdio.h>
#include <string.h>

#include "audio/audio.h"
#include "audio/driver.h"
#include "data/data.h"
#include "system/dev_record.h"
#include "system/state.h"

#define MUSIC_QUEUE_BYTES 4096          /* room for the messages of the updates the audio thread has not yet taken */
#define TRACK_FRAMES_PER_DISC_FRAME 588 /* the file's 44,100 Hz frames in one of the disc's 75ths of a second */
#define VOLUME_FULL 255
#define FADE_BIT 0x08                   /* the fade port: bit 3 starts a fade */
#define FADE_SHORT_BIT 0x04             /* bit 2: the short time */
#define FADE_ADPCM_BIT 0x02             /* bit 1: the ADPCM's, else the CD audio's */
#define FADE_BITS 0x0F
#define FADE_SHORT_MS 2500              /* Hudson's manual's two times (docs/hardware-rules.md A-7, OPEN) */
#define FADE_LONG_MS 6000
#define STREAM_BYTES_MAX 0xA0000u       /* the longest stream the disc plays, rounded up (653,312 bytes) */
#define CODES_PER_BYTE 2

/* ---- the driver ---- */

static VoiceUnit unit_mirror;           /* the game's own copy of the voice unit's priority and flags */
static uint64_t unit_ends;              /* the update by which the ADPCM unit's play has ended, by the game's count */
static bool pause_sent;

static void send(const AudioMessage *m)
{
    npce_music_send(m, sizeof *m);
}

static void send_kind(MessageKind kind)
{
    AudioMessage m = { 0 };

    m.kind = (uint8_t)kind;
    send(&m);
}

npce_music audio_music(void)
{
    npce_music m = { 0 };

    m.hz = AUDIO_UPDATE_HZ;
    m.tick = music_tick;
    m.queue_bytes = MUSIC_QUEUE_BYTES;
    return m;
}

/*
 * @routine 0053:233 SoundInit
 * WHAT IT DOES: Starts the driver: every channel cleared, the PSG silent, no fade, nothing playing, the LFO off.
 */
void sound_init(void)
{
    send_kind(MSG_INIT);
}

/* The driver as at power-on, its state all cleared (the original's RAM was at start); what was loaded into ADPCM memory
   stays. SoundInit does not do this: it clears the channels only, as the original's did. */
void sound_reset(void)
{
    send_kind(MSG_RESET);
    memset(&unit_mirror, 0, sizeof unit_mirror);
    unit_ends = 0;
    pause_sent = false;
}

void audio_init(void)
{
    audio_tables_load();
    memset(&unit_mirror, 0, sizeof unit_mirror);
    unit_ends = 0;
    pause_sent = false;
    sound_init();
}

static void track_follow_pause(bool paused);

void audio_update(void)
{
    bool paused = (g.paused & 1) != 0;
    AudioMessage m = { 0 };

    track_follow_pause(paused);
    if (paused == pause_sent)
        return;
    pause_sent = paused;
    m.kind = MSG_PAUSE;
    m.on = paused;
    send(&m);
    if (paused)
        unit_ends = 0;                  /* pausing stops the ADPCM unit */
}

/*
 * @routine 0043:393 SoundCommand
 * WHAT IT DOES: Gives the sound driver a command: a sound to play, or $FF stop, $FE fade, $FD and $FC to choose the
 * balance table. The original dropped it when another was going in; here none is.
 * HOW: A message to the music code, with the stage and the character that decide which voice a voice command is. A
 * voice command also asks the game's copy of the unit, to count how long the voice lasts.
 */
void sound_play(uint8_t command)
{
    AudioMessage m = { 0 };

    dev_record_event(DEV_RECORD_SOUND, command);

    m.kind = MSG_COMMAND;
    m.command = command;
    m.stage = g.stage;
    m.character = g.character & 1;
    send(&m);
    if (command >= 0x62 && command < 0xFC) {
        VoicePlay play;

        if (voice_request(&unit_mirror, adpcm_playing(), command, m.stage, m.character, &play) == VOICE_PLAY) {
            unit_mirror.flags = 0;
            unit_ends = npce_updates() + play_updates(play.length, adpcm_rate_mhz(play.rate), AUDIO_UPDATE_HZ);
        }
    }
}

/*
 * @routine 0045:592 SoundCommandStop
 * WHAT IT DOES: LDA #$FF, JMP the SoundCommand vector ($401B): the stop as a sound command. The kernel's vector at $4087 leads here;
 * FadeAndStopSound runs into it.
 */
void sound_command_stop(void)
{
    sound_play(0xFF);
}

/*
 * @routine 0043:33F SoundStopAll
 * WHAT IT DOES: Stops every sound channel.
 */
void sound_stop_all(void)
{
    AudioMessage m = { 0 };

    m.kind = MSG_COMMAND;
    m.command = 0xFF;
    send(&m);
}

void sound_fade_music(void)
{
    sound_play(0xFE);                   /* SoundCommand $FE */
}

void sound_balance(bool second_table)
{
    sound_play(second_table ? 0xFD : 0xFC);   /* SoundCommand $FD or $FC */
}

/* ---- CD audio ---- */

static struct {
    char asset[24];
    npce_track track;
} tracks[CD_TRACKS];

static bool track_run_held;             /* the game's pause holds the track (a change by Jeff's choice: DEPARTURES.md, entry 6) */
static bool track_game_held;            /* the game's own cd_pause (music_pause) holds it, until its next play */

/*
 * A change by Jeff's choice, not the original's (docs/rondo/native/DEPARTURES.md, entry 6): the game's pause (g.paused
 * bit 0) holds the CD track where it is, and going on lets it play on from there. A track the game held itself
 * (music_pause) stays held; a track played while the game is paused is held at once (music_track).
 */
static void track_follow_pause(bool paused)
{
    if (paused == track_run_held)
        return;
    track_run_held = paused;
    if (paused)
        npce_track_pause(1);
    else if (!track_game_held)
        npce_track_pause(0);
}

/* The player's handle for a track's file, opened the first time it is wanted. */
static npce_track track_file(const char *asset)
{
    unsigned free_slot = CD_TRACKS;

    for (unsigned i = 0; i < CD_TRACKS; i++) {
        if (tracks[i].asset[0] == '\0') {
            if (free_slot == CD_TRACKS)
                free_slot = i;
        } else if (strcmp(tracks[i].asset, asset) == 0) {
            return tracks[i].track;
        }
    }
    if (free_slot == CD_TRACKS) {
        npce_track none = { 0 };

        return none;
    }
    snprintf(tracks[free_slot].asset, sizeof tracks[free_slot].asset, "%s", asset);
    tracks[free_slot].track = npce_track_open(asset);
    return tracks[free_slot].track;
}

/*
 * @routine 0048:743 CdPlayOnce
 * @routine 0048:74D CdPlayRepeat
 * WHAT IT DOES: Plays a CD track, once or repeating, then cancels the fade (cd_fade 0).
 * HOW: The track's file and where the entry starts in it, from the CD track table; the player takes the start in the
 * file's frames. A repeat loops back to the start.
 */
void music_track(unsigned entry, bool repeat)
{
    CdTrack t;
    npce_track file;
    uint64_t from;

    dev_record_event(repeat ? DEV_RECORD_TRACK_REPEAT : DEV_RECORD_TRACK_ONCE, (uint8_t)entry);
    g.cd_track = (uint8_t)entry;
    if (!cd_track(entry, &t))
        return;
    file = track_file(t.asset);
    if (file.id == 0)
        return;
    from = (uint64_t)t.start_frame * TRACK_FRAMES_PER_DISC_FRAME;
    npce_track_play(file, from, repeat, from);
    track_game_held = false;            /* a play cancels the drive's pause */
    if (track_run_held)
        npce_track_pause(1);            /* played while the game is paused: held until it goes on (DEPARTURES.md, entry 6) */
    music_fade(0);
}

/*
 * @routine 0048:74B CdPlayAgain
 * WHAT IT DOES: Plays the last track asked for again, repeating.
 */
void music_track_again(void)
{
    music_track(g.cd_track, true);
}

/*
 * @routine 0048:79E CdSearchTrack
 * WHAT IT DOES: Makes a track the one asked for (the original seeked to it so that its play would start at once); $FF
 * does nothing.
 */
void music_track_select(unsigned entry)
{
    if (entry != NO_CD_TRACK)
        g.cd_track = (uint8_t)entry;
}

void music_pause(void)
{
    track_game_held = true;
    npce_track_pause(1);
}

void music_fade(uint8_t kind)
{
    kind &= FADE_BITS;
    if (!(kind & FADE_BIT)) {
        AudioMessage m = { 0 };

        m.kind = MSG_VOICE_RESTORE;
        send(&m);
        npce_track_volume(VOLUME_FULL);
        return;
    }
    {
        uint32_t ms = (kind & FADE_SHORT_BIT) ? FADE_SHORT_MS : FADE_LONG_MS;

        if (kind & FADE_ADPCM_BIT) {
            AudioMessage m = { 0 };

            m.kind = MSG_VOICE_FADE;
            m.volume = 0;
            m.ms = ms;
            send(&m);
            npce_track_volume(VOLUME_FULL);
        } else {
            AudioMessage m = { 0 };

            m.kind = MSG_VOICE_RESTORE;
            send(&m);
            npce_track_fade(0, ms);
        }
    }
}

/* ---- ADPCM ---- */

static uint8_t adpcm_memory[ADPCM_MEMORY_BYTES];      /* what the game last loaded into the unit, from address 0 */
static uint8_t stream_bytes[STREAM_BYTES_MAX];        /* a stream's bytes while its sample is made */
static npce_sample streams[ADPCM_STREAMS];            /* each stream's sample, made the first time it plays */

/* The memory as it is now, handed to the driver as the sample its voices play. */
static void adpcm_memory_changed(void)
{
    AudioMessage m = { 0 };
    npce_sample s = npce_sample_load(adpcm_memory, sizeof adpcm_memory, NPCE_SAMPLE_ADPCM);

    m.kind = MSG_ADPCM_MEMORY;
    m.sample = s.id;
    send(&m);
}

void adpcm_stop(void)
{
    send_kind(MSG_VOICE_STOP);
    unit_ends = 0;
}

bool adpcm_playing(void)
{
    return npce_updates() < unit_ends;
}

/*
 * @routine 0048:643 AdpcmLoad
 * WHAT IT DOES: Loads a sound into ADPCM memory from the disc, unless it is already there.
 * HOW: Stops the ADPCM, then the sound's sectors into the memory from address 0, which the driver's voices then play.
 * The memory past the sound keeps what was there before, as the unit's did.
 */
void adpcm_load(uint8_t sound)
{
    dev_record_event(DEV_RECORD_ADPCM_LOAD, sound);
    if (sound == g.music_wanted)
        return;
    g.music_wanted = sound;
    adpcm_stop();
    if (adpcm_sound_read(sound, adpcm_memory, sizeof adpcm_memory) != 0)
        adpcm_memory_changed();
}

/*
 * @routine 0048:69D AdpcmLoadFixed
 * WHAT IT DOES: Loads the fixed 32 sectors of ADPCM into the memory from address 0.
 */
void adpcm_load_fixed(void)
{
    adpcm_fixed_read(adpcm_memory, sizeof adpcm_memory);
    adpcm_memory_changed();
}

/*
 * @routine 0048:6EB AdpcmPlayFromDisc
 * WHAT IT DOES: Plays a sound straight from the disc as ADPCM, at rate $0E.
 * HOW: The whole stream is one sample, made the first time it plays and played whole by the driver's voice; the game
 * counts its length in updates from that rate.
 */
void voice_play(uint8_t sound)
{
    AudioMessage m = { 0 };
    uint32_t bytes;

    dev_record_event(DEV_RECORD_VOICE, sound);

    if (sound >= ADPCM_STREAMS || adpcm_stream_sectors(sound) == 0)
        return;
    if (streams[sound].id == 0) {
        bytes = adpcm_stream_read(sound, stream_bytes, sizeof stream_bytes);
        streams[sound] = npce_sample_load(stream_bytes, bytes, NPCE_SAMPLE_ADPCM);
    } else {
        bytes = adpcm_stream_sectors(sound) * ADPCM_SECTOR_BYTES;
    }
    if (streams[sound].id == 0)
        return;
    m.kind = MSG_VOICE_PLAY;
    m.sample = streams[sound].id;
    m.rate = ADPCM_STREAM_RATE;
    send(&m);
    unit_ends = npce_updates() +
                play_updates(bytes * CODES_PER_BYTE, adpcm_rate_mhz(ADPCM_STREAM_RATE), AUDIO_UPDATE_HZ);
}

/*
 * @routine 0046:40C KernelAdpcmRead
 * WHAT IT DOES: Reads bytes of ADPCM memory, from an address, into memory. (The game keeps what it loaded; the unit
 * has none to read back.)
 */
uint32_t adpcm_memory_read(uint32_t address, void *out, uint32_t bytes)
{
    if (address >= ADPCM_MEMORY_BYTES)
        return 0;
    if (bytes > ADPCM_MEMORY_BYTES - address)
        bytes = ADPCM_MEMORY_BYTES - address;
    memcpy(out, adpcm_memory + address, bytes);
    return bytes;
}
