/*
 * audio.c: the sound as the game calls it (game thread; audio.h).
 *
 * The driver's commands become messages to the music code (driver.c). CD audio is the music player, which the game
 * thread calls directly. Each loaded sound is a sample of its own, handed to the driver; what a wait on the
 * unit became is counted here, in updates, from the length and rate of each play.
 */
#include <stdio.h>
#include <string.h>

#include "audio/audio.h"
#include "audio/driver.h"
#include "data/data.h"
#include "system/dev_record.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"

#define MUSIC_QUEUE_BYTES 4096          /* room for the messages of the updates the audio thread has not yet taken */
#define TRACK_FRAMES_PER_DISC_FRAME 588 /* the file's 44,100 Hz frames in one of the disc's 75ths of a second */
#define VOLUME_FULL 255
#define FADE_SHORT_MS 2500              /* the fade's short time, milliseconds */
#define FADE_LONG_MS 6000
/* The buffer a stream is read into: the longest stream is 319 sectors (adpcm_stream_bytes) of 2,048 bytes,
   653,312 bytes, and this is that rounded up; a stream over it is a fault in stream_sample, which reads the buffer's worth. */
#define STREAM_BYTES_MAX 0xA0000u
#define CODES_PER_BYTE 2

/* ---- the driver ---- */

static VoiceUnit unit_mirror;           /* the game's own copy of the voice unit's priority and flags */
static uint64_t unit_ends;              /* the update by which the ADPCM unit's play has ended, by the game's count */
static uint64_t unit_over;              /* the update from which the voice playing no longer holds the unit (voice_frames) */
static bool pause_sent;
STATE_KEEP(unit_mirror);
STATE_KEEP(pause_sent);

/* What the volumes were last set to and how: a fade from one level to another over a time, from an update. The engine's volumes
   cannot be read, so a save state takes them from here (development aid, system/dev_state.c). */
typedef struct Level {
    uint8_t from, to;
    uint32_t ms;
    uint64_t at;
} Level;

static Level track_level = { 255, 255, 0, 0 };
static Level voice_level = { 255, 255, 0, 0 };

static uint32_t level_ms_gone(const Level *l)
{
    return (uint32_t)((npce_updates() - l->at) * 1000u / AUDIO_UPDATE_HZ);
}

static uint8_t level_now(const Level *l)
{
    uint32_t gone = level_ms_gone(l);

    if (l->ms == 0 || gone >= l->ms)
        return l->to;
    return (uint8_t)(l->from + ((int)l->to - (int)l->from) * (int64_t)gone / (int64_t)l->ms);
}

static uint32_t level_ms_left(const Level *l)
{
    uint32_t gone = level_ms_gone(l);

    return gone >= l->ms ? 0 : l->ms - gone;
}

static void level_set(Level *l, uint8_t to, uint32_t ms)
{
    l->from = level_now(l);
    l->to = to;
    l->ms = ms;
    l->at = npce_updates();
}

static void track_volume(uint8_t volume)
{
    level_set(&track_level, volume, 0);
    npce_track_volume(volume);
}

static void track_fade(uint8_t to, uint32_t ms)
{
    level_set(&track_level, to, ms);
    npce_track_fade(to, ms);
}

static void send(const AudioMessage *m)
{
    if (m->kind == MSG_VOICE_RESTORE)
        level_set(&voice_level, 255, 0);
    else if (m->kind == MSG_VOICE_FADE)
        level_set(&voice_level, m->volume, m->ms);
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
    unit_over = 0;
    pause_sent = false;
}

void audio_init(void)
{
    memset(&unit_mirror, 0, sizeof unit_mirror);
    unit_ends = 0;
    unit_over = 0;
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
    if (paused) {
        unit_ends = 0;                  /* pausing stops the ADPCM unit */
        unit_over = 0;
    }
}

/*
 * @routine 0043:393 SoundCommand
 * WHAT IT DOES: Gives the sound driver a command: a sound to play, or $FF stop, $FE fade, $FD and $FC to choose the
 * balance table. The original dropped it when another was going in; here none is.
 * HOW: A message to the music code, with the stage and the character that decide which voice a voice command is. A
 * voice command also asks the game's copy of the unit, to count how long the voice lasts.
 */
static bool sound_held;

void sound_hold(bool on)
{
    sound_held = on;
}

void sound_play(uint8_t command)
{
    AudioMessage m = { 0 };

    if (sound_held)
        return;
    dev_record_event(DEV_RECORD_SOUND, command);

    m.kind = MSG_COMMAND;
    m.command = command;
    m.stage = g.stage;
    m.character = g.character & 1;
    send(&m);
    if (command >= VOICE_COMMANDS_FIRST && command < VOICE_COMMANDS_END) {
        VoicePlay play;

        if (voice_request(&unit_mirror, npce_updates() < unit_over, command, m.stage, m.character, &play) == VOICE_PLAY) {
            unit_mirror.second_set = false;
            unit_mirror.waiting = false;
            unit_ends = npce_updates() + play_updates(play.length, adpcm_rate_mhz(play.rate), AUDIO_UPDATE_HZ);
            unit_over = npce_updates() + voice_frames(play.length, adpcm_rate_mhz(play.rate));
        }
    }
}

/*
 * @routine 0045:592 SoundCommandStop
 * WHAT IT DOES: Gives the sound driver command $FF, the stop, through the sound command entry. The kernel's stop entry leads here;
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

void sound_fade_music_in(unsigned frames)
{
    AudioMessage m = { 0 };

    m.kind = MSG_MUSIC_FADE;
    m.on = (uint8_t)(frames <= FADE_STEPS ? 1u : frames / FADE_STEPS);
    send(&m);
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
STATE_KEEP(track_run_held);
STATE_KEEP(track_game_held);

/* The track last played, as music_track played it (for save states, development aid). */
static struct {
    char asset[24];
    uint64_t from;
    bool repeat;
} track_now;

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

/* The track `entry` played from `place` of its file, or from its start where that is further on: whether there is one. */
static bool track_play(unsigned entry, bool repeat, uint64_t place)
{
    CdTrack t;
    npce_track file;
    uint64_t from;

    g.cd_track = (uint8_t)entry;
    if (!cd_track(entry, &t))
        return false;
    file = track_file(t.asset);
    if (file.id == 0)
        return false;
    from = (uint64_t)t.start_frame * TRACK_FRAMES_PER_DISC_FRAME;
    npce_track_play(file, place > from ? place : from, repeat, from);
    snprintf(track_now.asset, sizeof track_now.asset, "%s", t.asset);
    track_now.from = from;
    track_now.repeat = repeat;
    track_game_held = false;            /* a play cancels the drive's pause */
    if (track_run_held)
        npce_track_pause(1);            /* played while the game is paused: held until it goes on (DEPARTURES.md, entry 6) */
    return true;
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
    dev_record_event(repeat ? DEV_RECORD_TRACK_REPEAT : DEV_RECORD_TRACK_ONCE, (uint8_t)entry);
    if (track_play(entry, repeat, 0))
        music_fade(MUSIC_FADE_CANCEL);
}

void music_track_fades(uint32_t ms)
{
    track_fade(0, ms);
}

uint64_t music_track_place(void)
{
    return npce_track_read().frame;
}

void music_track_goes_on(uint64_t place, uint32_t ms)
{
    track_volume(0);
    if (track_play(g.cd_track, true, place))
        track_fade(VOLUME_FULL, ms);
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
 * WHAT IT DOES: Makes a track the one asked for (the original seeked to it so that its play would start at once).
 */
void music_track_select(unsigned entry)
{
    g.cd_track = (uint8_t)entry;
}

void music_pause(void)
{
    track_game_held = true;
    npce_track_pause(1);
}

void music_fade(MusicFade fade)
{
    if (!fade.start) {
        AudioMessage m = { 0 };

        m.kind = MSG_VOICE_RESTORE;
        send(&m);
        track_volume(VOLUME_FULL);
        return;
    }
    {
        uint32_t ms = fade.short_time ? FADE_SHORT_MS : FADE_LONG_MS;

        if (fade.adpcm) {
            AudioMessage m = { 0 };

            m.kind = MSG_VOICE_FADE;
            m.volume = 0;
            m.ms = ms;
            send(&m);
            track_volume(VOLUME_FULL);
        } else {
            AudioMessage m = { 0 };

            m.kind = MSG_VOICE_RESTORE;
            send(&m);
            track_fade(0, ms);
        }
    }
}

/* ---- ADPCM ---- */

/* The sound the voices play: whether one is loaded yet, and then whether it is the fixed one (AdpcmLoadFixed) or a numbered one. */
static bool sound_is_loaded;
static bool sound_is_fixed;
static uint8_t sound_number;
/* each sound's sample, made the first time it is loaded: the numbered ones, then the fixed one at index ADPCM_SOUNDS */
static npce_sample sounds[ADPCM_SOUNDS + 1];
static uint8_t sound_bytes[SOUND_BYTES];              /* a sound's bytes while its sample is made */
static uint8_t stream_bytes[STREAM_BYTES_MAX];        /* a stream's bytes while its sample is made */
static npce_sample streams[ADPCM_STREAMS];            /* each stream's sample, made the first time it plays */
STATE_KEEP(sound_is_loaded);
STATE_KEEP(sound_is_fixed);
STATE_KEEP(sound_number);

/* A sound's file into `out`: a numbered one, or the fixed one; the bytes read (0: none packaged). */
static uint32_t sound_read(bool fixed, uint8_t number, void *out, uint32_t max)
{
    return fixed ? adpcm_fixed_read(out, max) : adpcm_sound_read(number, out, max);
}

/* A sound's sample, made the first time it is wanted; id 0 when none is packaged. */
static npce_sample sound_sample(bool fixed, uint8_t number)
{
    npce_sample none = { 0 };
    unsigned index = fixed ? ADPCM_SOUNDS : number;

    if (index > ADPCM_SOUNDS)               /* a number past the sounds the disc holds: no file, as adpcm_sound_read gives none */
        return none;
    if (sounds[index].id == 0) {
        uint32_t bytes = sound_read(fixed, number, sound_bytes, sizeof sound_bytes);

        if (bytes != 0)
            sounds[index] = npce_sample_load(sound_bytes, bytes, NPCE_SAMPLE_ADPCM);
    }
    return sounds[index];
}

/* The sound the voices play from now on, handed to the driver. A sound with no file leaves the one there. */
static void sound_load(bool fixed, uint8_t number)
{
    AudioMessage m = { 0 };
    npce_sample s = sound_sample(fixed, number);

    if (s.id == 0)
        return;
    sound_is_loaded = true;
    sound_is_fixed = fixed;
    sound_number = number;
    m.kind = MSG_SOUND_LOADED;
    m.sample = s.id;
    send(&m);
}

void adpcm_stop(void)
{
    send_kind(MSG_VOICE_STOP);
    unit_ends = 0;
    unit_over = 0;
}

bool adpcm_playing(void)
{
    return npce_updates() < unit_ends;
}

/*
 * @routine 0048:643 AdpcmLoad
 * WHAT IT DOES: Loads a sound into ADPCM memory from the disc, unless it is already there.
 * HOW: Stops the ADPCM; the sound is then the sample the driver's voices play. Every sound fills the unit's 64 KB
 * whole, so nothing of the one before is left to play.
 */
void adpcm_load(uint8_t sound)
{
    dev_record_event(DEV_RECORD_ADPCM_LOAD, sound);
    if (sound == g.music_wanted)
        return;
    g.music_wanted = sound;
    adpcm_stop();
    sound_load(false, sound);
}

/*
 * @routine 0048:69D AdpcmLoadFixed
 * WHAT IT DOES: Loads the fixed 32 sectors of ADPCM: the sound the voices play.
 */
void adpcm_load_fixed(void)
{
    sound_load(true, 0);
}

/* A stream's sample, made the first time it is wanted; its bytes. */
static uint32_t stream_sample(uint8_t sound)
{
    if (streams[sound].id == 0) {
        uint32_t bytes;

        if (adpcm_stream_bytes(sound) > sizeof stream_bytes)      /* a fault: the read stops at the buffer's end */
            fault("stream_sample", "stream bytes", adpcm_stream_bytes(sound), sizeof stream_bytes);
        bytes = adpcm_stream_read(sound, stream_bytes, sizeof stream_bytes);

        streams[sound] = npce_sample_load(stream_bytes, bytes, NPCE_SAMPLE_ADPCM);
        return bytes;
    }
    return adpcm_stream_bytes(sound);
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

    if (sound >= ADPCM_STREAMS || adpcm_stream_bytes(sound) == 0)
        return;
    bytes = stream_sample(sound);
    if (streams[sound].id == 0)
        return;
    m.kind = MSG_VOICE_PLAY;
    m.sample = streams[sound].id;
    m.rate = ADPCM_STREAM_RATE;
    send(&m);
    unit_ends = npce_updates() +
                play_updates(bytes * CODES_PER_BYTE, adpcm_rate_mhz(ADPCM_STREAM_RATE), AUDIO_UPDATE_HZ);
    unit_over = unit_ends;
}

/* ---- save states (a development aid, system/dev_state.c) ---- */

enum { VOICE_FROM_NONE, VOICE_FROM_MEMORY, VOICE_FROM_STREAM };

typedef struct AudioState {
    uint32_t bytes;                     /* sizeof (AudioState): a state from a build whose sound differs is not taken */
    DriverShared shared;                /* the audio thread's part; its voice's sample is named by the two below */
    uint8_t voice_from, voice_stream;
    uint64_t unit_ends_left, unit_over_left;       /* updates */
    char track_asset[24];
    uint64_t track_from, track_frame;
    uint8_t track_repeat, track_playing, track_paused;
    uint8_t track_level, track_to, voice_level_now, voice_to;
    uint32_t track_ms_left, voice_ms_left;
} AudioState;

static AudioState asked;

static uint64_t updates_left(uint64_t until)
{
    uint64_t now = npce_updates();

    return until > now ? until - now : 0;
}

/* The game thread's part as the key was pressed, and the audio thread asked for its own. */
void audio_state_ask(void)
{
    npce_track_state track = npce_track_read();

    memset(&asked, 0, sizeof asked);
    asked.bytes = sizeof asked;
    asked.unit_ends_left = updates_left(unit_ends);
    asked.unit_over_left = updates_left(unit_over);
    snprintf(asked.track_asset, sizeof asked.track_asset, "%s", track_now.asset);
    asked.track_from = track_now.from;
    asked.track_repeat = track_now.repeat;
    asked.track_frame = track.frame;
    asked.track_playing = track.playing && !track.ended;
    asked.track_paused = track.paused;
    asked.track_level = level_now(&track_level);
    asked.track_to = track_level.to;
    asked.track_ms_left = level_ms_left(&track_level);
    asked.voice_level_now = level_now(&voice_level);
    asked.voice_to = voice_level.to;
    asked.voice_ms_left = level_ms_left(&voice_level);
    driver_shared_set(DRIVER_SHARED_ASKED);
    send_kind(MSG_STATE_SAVE);
}

bool audio_state_ready(void)
{
    return driver_shared_state() == DRIVER_SHARED_READY;
}

uint32_t audio_state_save(uint8_t *out, uint32_t max)
{
    VoiceNow *v;

    if (max < sizeof asked || !audio_state_ready())
        return 0;
    asked.shared = driver_shared;
    driver_shared_set(DRIVER_SHARED_IDLE);
    v = &asked.shared.voice;
    asked.voice_from = VOICE_FROM_NONE;
    if (v->sample != 0 && v->sample == asked.shared.driver.sound.id) {
        asked.voice_from = VOICE_FROM_MEMORY;
    } else {
        for (unsigned n = 0; n < ADPCM_STREAMS && v->sample != 0; n++)
            if (streams[n].id == v->sample) {
                asked.voice_from = VOICE_FROM_STREAM;
                asked.voice_stream = (uint8_t)n;
                if (v->length == 0)
                    v->length = adpcm_stream_bytes(n) * CODES_PER_BYTE;
            }
    }
    memcpy(out, &asked, sizeof asked);
    return sizeof asked;
}

/* A loaded state's sound: the driver and the chip as they were, the loaded sound as this run's sample, the voice that played played
   on, the unit's waits, the CD track from where it was heard, and both volumes. */
bool audio_state_load(const uint8_t *in, uint32_t bytes)
{
    AudioState st;
    VoiceNow *v;

    if (bytes != sizeof st)
        return false;
    memcpy(&st, in, sizeof st);
    if (st.bytes != sizeof st)
        return false;
    v = &st.shared.voice;
    st.shared.driver.sound = sound_is_loaded ? sound_sample(sound_is_fixed, sound_number) : (npce_sample){ 0 };
    if (st.voice_from == VOICE_FROM_MEMORY) {
        v->sample = st.shared.driver.sound.id;
    } else if (st.voice_from == VOICE_FROM_STREAM && st.voice_stream < ADPCM_STREAMS) {
        (void)stream_sample(st.voice_stream);
        v->sample = streams[st.voice_stream].id;
    } else {
        v->sample = 0;
        v->playing = 0;
    }
    driver_shared = st.shared;
    send_kind(MSG_STATE_LOAD);
    unit_ends = npce_updates() + st.unit_ends_left;
    unit_over = npce_updates() + st.unit_over_left;

    {
        AudioMessage m = { 0 };

        m.kind = MSG_VOICE_FADE;
        m.volume = st.voice_level_now;
        send(&m);
        if (st.voice_ms_left != 0) {
            m.volume = st.voice_to;
            m.ms = st.voice_ms_left;
            send(&m);
        }
    }

    npce_track_stop();
    if (st.track_playing && st.track_asset[0] != '\0') {
        npce_track file = track_file(st.track_asset);

        if (file.id != 0) {
            npce_track_play(file, st.track_frame, st.track_repeat, st.track_from);
            snprintf(track_now.asset, sizeof track_now.asset, "%s", st.track_asset);
            track_now.from = st.track_from;
            track_now.repeat = st.track_repeat != 0;
            if (st.track_paused || track_run_held || track_game_held)
                npce_track_pause(1);
        }
    }
    track_volume(st.track_level);
    if (st.track_ms_left != 0)
        track_fade(st.track_to, st.track_ms_left);
    return true;
}
