/*
 * dev_state.c: save states and the invincibility switch (dev_state.h), a development aid. Not part of the game.
 *
 * A state file: "RNDS", a version word, then records to its end, each a key (a 16-bit length and its bytes), a kind byte and
 * the data (a 32-bit length and its bytes). A plain static's data is its bytes; a pointer's is the key of the place it points
 * into (empty for none) and its offset there (64 bits); the audio's record is audio.c's (audio_state_save). A load takes each
 * record whose key and size match a static of this build and says which it could not take.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#if defined(__APPLE__)
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#endif

#include "audio/audio.h"
#include "system/dev_stage.h"
#include "system/dev_state.h"
#include "system/state.h"
#include "video/video.h"

#define KEY_1 0x31
#define KEY_9 0x39
#define PLAYER_SLOT 0u
#define STATE_VERSION 2u              /* 2: song places are command numbers (audio_tables.h) */
#define KEY_BYTES_MAX 256u
#define AUDIO_KEY "audio"
#define AUDIO_WAIT_UPDATES 30u          /* a save whose audio part has not come by then is written without it */
#define AUDIO_BYTES_MAX 65536u + 4096u

enum { RECORD_PLAIN = 0, RECORD_POINTER = 1, RECORD_AUDIO = 2 };

/* ---- the kept statics ---- */

#if defined(__APPLE__)
static const StateEntry *entries(size_t *count)
{
    unsigned long bytes = 0;
    const StateEntry *e = (const StateEntry *)getsectiondata(&_mh_execute_header, "__DATA", "rondo_state", &bytes);

    *count = e ? bytes / sizeof *e : 0;
    return e;
}
#elif defined(__ELF__)
extern const StateEntry __start_rondo_state[] __attribute__((weak));
extern const StateEntry __stop_rondo_state[] __attribute__((weak));

static const StateEntry *entries(size_t *count)
{
    *count = __start_rondo_state ? (size_t)(__stop_rondo_state - __start_rondo_state) : 0;
    return __start_rondo_state;
}
#else
static const StateEntry *entries(size_t *count)
{
    *count = 0;
    return NULL;
}
#endif

/* An entry's key: its file from src/ on, its function and its name. */
static void entry_key(const StateEntry *e, char *key, size_t size)
{
    const char *file = e->file, *p;

    for (p = e->file; (p = strstr(p, "/src/")) != NULL; p++)
        file = p + 5;
    snprintf(key, size, "%s:%s:%s", file, e->function, e->name);
}

static const StateEntry *entry_by_key(const char *key)
{
    size_t count;
    const StateEntry *e = entries(&count);
    char k[KEY_BYTES_MAX];

    for (size_t i = 0; i < count; i++) {
        entry_key(&e[i], k, sizeof k);
        if (strcmp(k, key) == 0)
            return &e[i];
    }
    return NULL;
}

/* The kept static or constant a pointer points into (or just past), and how far in. */
static const StateEntry *entry_holding(const void *pointer, uint64_t *offset)
{
    size_t count;
    const StateEntry *e = entries(&count);
    const uint8_t *p = pointer;

    for (size_t i = 0; i < count; i++) {
        const uint8_t *at = e[i].kind == STATE_PLACE ? e[i].at.target : e[i].at.data;

        if (e[i].kind != STATE_POINTER && p >= at && p <= at + e[i].bytes) {
            *offset = (uint64_t)(p - at);
            return &e[i];
        }
    }
    return NULL;
}

/* ---- the file ---- */

typedef struct Buffer {
    uint8_t *bytes;
    size_t used, size;
} Buffer;

static bool put(Buffer *b, const void *data, size_t n)
{
    if (b->used + n > b->size) {
        size_t size = b->size ? b->size : 1u << 20;
        uint8_t *bigger;

        while (size < b->used + n)
            size *= 2;
        bigger = realloc(b->bytes, size);
        if (!bigger)
            return false;
        b->bytes = bigger;
        b->size = size;
    }
    memcpy(b->bytes + b->used, data, n);
    b->used += n;
    return true;
}

static bool put_record(Buffer *b, const char *key, uint8_t kind, const void *data, uint32_t n)
{
    uint16_t key_bytes = (uint16_t)strlen(key);

    return put(b, &key_bytes, sizeof key_bytes) && put(b, key, key_bytes) && put(b, &kind, 1) && put(b, &n, sizeof n) &&
           put(b, data, n);
}

/* The game's part of a state: every kept static as it is now. */
static bool state_gather(Buffer *b)
{
    size_t count;
    const StateEntry *e = entries(&count);
    uint32_t version = STATE_VERSION;
    char key[KEY_BYTES_MAX];
    bool ok = put(b, "RNDS", 4) && put(b, &version, sizeof version);

    for (size_t i = 0; ok && i < count; i++) {
        entry_key(&e[i], key, sizeof key);
        if (e[i].kind == STATE_PLAIN) {
            ok = put_record(b, key, RECORD_PLAIN, e[i].at.data, (uint32_t)e[i].bytes);
        } else if (e[i].kind == STATE_POINTER) {
            const void *pointer;
            uint8_t data[KEY_BYTES_MAX + sizeof(uint16_t) + sizeof(uint64_t)];
            uint16_t place_bytes = 0;
            uint64_t offset = 0;
            const StateEntry *place;
            char place_key[KEY_BYTES_MAX] = "";

            memcpy(&pointer, e[i].at.data, sizeof pointer);     /* the kept pointer, whatever it points to */
            place = pointer ? entry_holding(pointer, &offset) : NULL;

            if (pointer && !place)
                fprintf(stderr, "rondo: state: %s points at no kept place: saved as none\n", key);
            if (place) {
                entry_key(place, place_key, sizeof place_key);
                place_bytes = (uint16_t)strlen(place_key);
            }
            memcpy(data, &place_bytes, sizeof place_bytes);
            memcpy(data + sizeof place_bytes, place_key, place_bytes);
            memcpy(data + sizeof place_bytes + place_bytes, &offset, sizeof offset);
            ok = put_record(b, key, RECORD_POINTER, data, (uint32_t)(sizeof place_bytes + place_bytes + sizeof offset));
        }
    }
    return ok;
}

/* Takes a state's records into the kept statics; the audio's record is handed to audio_state_load after the rest. */
static bool state_apply(const uint8_t *bytes, size_t size, const char *path)
{
    size_t at = 8, taken = 0, refused = 0, count;
    const StateEntry *all = entries(&count);
    const uint8_t *audio = NULL;
    uint32_t audio_bytes = 0, version;
    bool *seen = calloc(count ? count : 1, sizeof *seen);

    if (size < 8 || memcmp(bytes, "RNDS", 4) != 0) {
        fprintf(stderr, "rondo: state: %s is not a state file\n", path);
        free(seen);
        return false;
    }
    memcpy(&version, bytes + 4, sizeof version);
    if (version != STATE_VERSION) {
        fprintf(stderr, "rondo: state: %s is version %u, this build reads %u\n", path, version, STATE_VERSION);
        free(seen);
        return false;
    }
    while (at + sizeof(uint16_t) <= size) {
        uint16_t key_bytes;
        uint32_t n;
        uint8_t kind;
        char key[KEY_BYTES_MAX];
        const StateEntry *e;
        const uint8_t *data;

        memcpy(&key_bytes, bytes + at, sizeof key_bytes);
        at += sizeof key_bytes;
        if (key_bytes >= sizeof key || at + key_bytes + 1u + sizeof n > size)
            break;
        memcpy(key, bytes + at, key_bytes);
        key[key_bytes] = '\0';
        at += key_bytes;
        kind = bytes[at++];
        memcpy(&n, bytes + at, sizeof n);
        at += sizeof n;
        if (at + n > size)
            break;
        data = bytes + at;
        at += n;
        if (kind == RECORD_AUDIO) {
            audio = data;
            audio_bytes = n;
            continue;
        }
        e = entry_by_key(key);
        if (!e) {
            fprintf(stderr, "rondo: state: %s is not kept by this build: not taken\n", key);
            refused++;
            continue;
        }
        if (seen)
            seen[e - all] = true;
        if (kind == RECORD_PLAIN && e->kind == STATE_PLAIN) {
            if (n != e->bytes) {
                fprintf(stderr, "rondo: state: %s is %u bytes here, %llu in the file: not taken\n", key, n,
                        (unsigned long long)e->bytes);
                refused++;
                continue;
            }
            memcpy(e->at.data, data, n);
            taken++;
        } else if (kind == RECORD_POINTER && e->kind == STATE_POINTER && n >= sizeof(uint16_t)) {
            uint16_t place_bytes;
            uint64_t offset;
            char place_key[KEY_BYTES_MAX];
            const StateEntry *place;

            memcpy(&place_bytes, data, sizeof place_bytes);
            if (place_bytes >= sizeof place_key || n != sizeof place_bytes + place_bytes + sizeof offset) {
                refused++;
                continue;
            }
            memcpy(place_key, data + sizeof place_bytes, place_bytes);
            place_key[place_bytes] = '\0';
            memcpy(&offset, data + sizeof place_bytes + place_bytes, sizeof offset);
            if (place_bytes == 0) {
                const void *none = NULL;

                memcpy(e->at.data, &none, sizeof none);
                taken++;
                continue;
            }
            place = entry_by_key(place_key);
            if (!place || offset > place->bytes) {
                fprintf(stderr, "rondo: state: %s points into %s, which this build does not keep at that size: not taken\n", key,
                        place_key);
                refused++;
                continue;
            }
            {
                const void *into = (const uint8_t *)(place->kind == STATE_PLACE ? place->at.target : place->at.data) + offset;

                memcpy(e->at.data, &into, sizeof into);     /* the kept pointer, whatever it points to */
            }
            taken++;
        } else {
            fprintf(stderr, "rondo: state: %s is of another kind here: not taken\n", key);
            refused++;
        }
    }
    for (size_t i = 0; seen && i < count; i++)
        if (!seen[i] && all[i].kind != STATE_PLACE) {
            char key[KEY_BYTES_MAX];

            entry_key(&all[i], key, sizeof key);
            fprintf(stderr, "rondo: state: %s is not in the file: left as the start left it\n", key);
        }
    free(seen);
    video_state_loaded();
    if (!audio || !audio_state_load(audio, audio_bytes))
        fprintf(stderr, "rondo: state: no sound in the file: the sound starts silent\n");
    fprintf(stderr, "rondo: state: loaded %s: %zu taken, %zu not taken (mode %02X sub-mode %02X, stage %02X)\n", path, taken,
            refused, g.game_mode, g.game_sub_mode, dev_stage_number(g.stage));
    return true;
}

static void state_load(const char *path)
{
    FILE *f = fopen(path, "rb");
    uint8_t *bytes = NULL;
    long size;

    if (!f) {
        fprintf(stderr, "rondo: state: %s: %s\n", path, strerror(errno));
        return;
    }
    if (fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0 && (bytes = malloc((size_t)size)) &&
        fread(bytes, 1, (size_t)size, f) == (size_t)size)
        (void)state_apply(bytes, (size_t)size, path);
    else
        fprintf(stderr, "rondo: state: %s could not be read\n", path);
    free(bytes);
    fclose(f);
}

/* ---- saving: the game's part at the key, the audio thread's when it comes ---- */

static Buffer pending;
static unsigned pending_wait;
static char pending_path[1200];
static char pending_place[256];         /* the index line's fields after the file's name (place_line) */
static bool invincible;

/* Where the game is, for the states' index: the same fields from the same places as pceplay writes for the original's states
   (each column named by what it holds). */
#define INDEX_HEADER "file\ttime\tmode\tsub_mode\tsub_step\tstage\tsection\tentry" \
                     "\tcharacter\thealth\thearts\tx\ty\tframe_tick\tcd_track\tinvincible\n"

static void place_line(char *line, size_t size, const char *stamp)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    snprintf(line, size, "%s\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%02u\t%04X\t%04X\t%02X\t%02X\t%d", stamp,
             g.game_mode, g.game_sub_mode, g.sub_step, dev_stage_number(g.stage), g.section_index, g.section_entry, g.character, g.player_health,
             (unsigned)g.hearts, (unsigned)(player->x >> 8) & 0xFFFFu, (unsigned)(player->y >> 8) & 0xFFFFu, g.frame_tick, g.cd_track,
             invincible ? 1 : 0);
}

/* A line for the save just written in INDEX.tsv beside it. */
static void index_add(void)
{
    char index[1300];
    const char *slash = strrchr(pending_path, '/');
    FILE *f;
    bool fresh;

    snprintf(index, sizeof index, "%.*s/INDEX.tsv", slash ? (int)(slash - pending_path) : 1, slash ? pending_path : ".");
    f = fopen(index, "r");
    fresh = f == NULL;
    if (f)
        fclose(f);
    if (!(f = fopen(index, "a")))
        return;
    if (fresh)
        fputs(INDEX_HEADER, f);
    fprintf(f, "%s\t%s\n", slash ? slash + 1 : pending_path, pending_place);
    fclose(f);
}

static void state_dir(char *dir, size_t size)
{
    const char *home = getenv("HOME");

    if (getenv("RONDO_STATE_DIR") && *getenv("RONDO_STATE_DIR")) {
        snprintf(dir, size, "%s", getenv("RONDO_STATE_DIR"));
    } else {
        snprintf(dir, size, "%s/Library/Logs/Rondo", home ? home : ".");
        mkdir(dir, 0755);
        snprintf(dir, size, "%s/Library/Logs/Rondo/states", home ? home : ".");
    }
    mkdir(dir, 0755);
}

static void save_begin(void)
{
    char dir[1024], stamp[32];
    time_t now = time(NULL);
    struct tm local;

    if (pending.bytes) {
        fprintf(stderr, "rondo: state: the last save is still being written: key 1 ignored\n");
        return;
    }
    state_dir(dir, sizeof dir);
    localtime_r(&now, &local);
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &local);
    snprintf(pending_path, sizeof pending_path, "%s/port-%s-mode%02X-stage%02X.rstate", dir, stamp, g.game_mode, dev_stage_number(g.stage));
    {
        char when[32];

        strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", &local);
        place_line(pending_place, sizeof pending_place, when);
    }
    if (!state_gather(&pending)) {
        fprintf(stderr, "rondo: state: no room to gather the state: not saved\n");
        free(pending.bytes);
        pending = (Buffer){ 0 };
        return;
    }
    audio_state_ask();
    pending_wait = 0;
}

static void save_finish(void)
{
    static uint8_t audio[AUDIO_BYTES_MAX];
    uint32_t audio_bytes = 0;
    FILE *f;

    if (!pending.bytes)
        return;
    if (!audio_state_ready() && ++pending_wait < AUDIO_WAIT_UPDATES)
        return;
    if (audio_state_ready())
        audio_bytes = audio_state_save(audio, sizeof audio);
    else
        fprintf(stderr, "rondo: state: the audio thread did not answer: saved without the sound\n");
    if (audio_bytes != 0)
        (void)put_record(&pending, AUDIO_KEY, RECORD_AUDIO, audio, audio_bytes);
    f = fopen(pending_path, "wb");
    if (f && fwrite(pending.bytes, 1, pending.used, f) == pending.used && (index_add(), true))
        fprintf(stderr, "rondo: state: saved %s (%zu bytes; mode %02X sub-mode %02X, stage %02X)\n", pending_path, pending.used,
                g.game_mode, g.game_sub_mode, dev_stage_number(g.stage));
    else
        fprintf(stderr, "rondo: state: %s could not be written\n", pending_path);
    if (f)
        fclose(f);
    free(pending.bytes);
    pending = (Buffer){ 0 };
}

/* ---- each update ---- */

void dev_state_update(const npce_input *input)
{
    static bool started;

    if (!started) {
        const char *path = getenv("RONDO_STATE");

        started = true;
        if (path && *path)
            state_load(path);
    }
    save_finish();
    if (NPCE_KEY_PRESSED(input, KEY_9)) {
        invincible = !invincible;
        fprintf(stderr, "rondo: invincibility %s\n", invincible ? "on" : "off");
    }
    if (invincible)
        g.objects[PLAYER_SLOT].hit_taken = 0;   /* the hit given last frame taken away before this frame's logic reads it */
    if (NPCE_KEY_PRESSED(input, KEY_1))
        save_begin();
}
