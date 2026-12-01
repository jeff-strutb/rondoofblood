/*
 * sound_check.c: the stage 4 voice-event check (unit_check --sound). The record's driver and the native driver are given
 * the same commands on the same ticks, and the effective voice state at the end of every tick and the ADPCM events of
 * every tick are compared (sound.h). The scenarios are the ones n-sound's hand-over note lists
 * (side-session-notes/.../stage4-sound-handover.md, "Stage 4 check"); each starts from a fresh init, one tick is one
 * frame, and at most one command goes in a tick.
 *
 * It names no header of the record or of native/rondo/src. A difference is printed with the scenario, the tick and what
 * differed; the first of a scenario is shown and the rest of its ticks counted. The four differences the note calls known
 * and intended are not filtered: they are reported if seen.
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sound.h"

void nat_sound_load(void);

enum { A_COMMAND, A_PAUSE, A_AD_END, A_AD_STATUS };

typedef struct Action {
    unsigned tick;
    int kind;
    uint8_t arg;
} Action;

#define ACTIONS_MAX 8

typedef struct Scenario {
    char name[48];
    uint8_t stage, character;
    unsigned ticks;
    unsigned n;
    Action a[ACTIONS_MAX];
} Scenario;

static Scenario *list;
static unsigned count, capacity;

static Scenario *scenario(unsigned ticks, uint8_t stage, uint8_t character, const char *fmt, ...)
{
    va_list ap;
    Scenario *s;

    if (count == capacity) {
        capacity = capacity ? capacity * 2 : 256;
        list = realloc(list, capacity * sizeof *list);
        if (!list) {
            fprintf(stderr, "sound_check: out of memory\n");
            exit(2);
        }
    }
    s = &list[count++];
    memset(s, 0, sizeof *s);
    va_start(ap, fmt);
    vsnprintf(s->name, sizeof s->name, fmt, ap);
    va_end(ap);
    s->ticks = ticks;
    s->stage = stage;
    s->character = character;
    return s;
}

static void act(Scenario *s, unsigned tick, int kind, unsigned arg)
{
    if (s->n < ACTIONS_MAX) {
        s->a[s->n].tick = tick;
        s->a[s->n].kind = kind;
        s->a[s->n].arg = (uint8_t)arg;
        s->n++;
    } else {
        fprintf(stderr, "sound_check: scenario %s has too many actions\n", s->name);
        exit(2);
    }
}

#define CMD(s, t, c) act(s, t, A_COMMAND, c)

/* The scenarios of the note, in its order (1 to 8). */
static void build(void)
{
    static const uint8_t effects_set[] = { 0x01, 0x02, 0x03, 0x10, 0x20, 0x30, 0x3D, 0x40, 0x50, 0x54 };
    static const uint8_t effects_three[] = { 0x01, 0x02, 0x3D };
    static const uint8_t stages[] = { 0x00, 0x0B, 0x0C, 0x10 };
    static const uint8_t voice_pair[] = { 0x62, 0x65, 0x6A, 0x70 };
    Scenario *s;

    scenario(60, 0, 0, "1 init idle");                                                  /* 1 */
    for (unsigned m = 0x55; m <= 0x61; m++) {                                           /* 2 */
        s = scenario(700, 0, 0, "2 music %02X", m);
        CMD(s, 1, m);
        s = scenario(700, 0, 0, "2 music %02X fade at 300", m);
        CMD(s, 1, m);
        CMD(s, 300, 0xFE);
        s = scenario(700, 0, 0, "2 music %02X stop at 300", m);
        CMD(s, 1, m);
        CMD(s, 300, 0xFF);
        s = scenario(700, 0, 0, "2 music %02X balance 2 at 100, 1 at 200", m);
        CMD(s, 1, m);
        CMD(s, 100, 0xFD);
        CMD(s, 200, 0xFC);
    }
    s = scenario(200, 0, 0, "3 music 60 holds effect 01 and music 55, then stop");     /* 3 */
    CMD(s, 1, 0x60);
    CMD(s, 20, 0x01);
    CMD(s, 21, 0x55);
    CMD(s, 120, 0xFF);
    for (unsigned e = 0x01; e <= 0x54; e++) {                                           /* 4 */
        s = scenario(400, 0, 0, "4 effect %02X", e);
        CMD(s, 1, e);
    }
    for (unsigned i = 0; i < 2; i++) {                                                  /* 5 */
        unsigned e = i ? 0x3D : 0x01;

        s = scenario(400, 0, 0, "5 music 55 then effect %02X at 50", e);
        CMD(s, 1, 0x55);
        CMD(s, 50, e);
    }
    s = scenario(200, 0, 0, "6 effects 01 02 01 02 in a row");                          /* 6 */
    for (unsigned i = 0; i < 4; i++)
        CMD(s, 1 + i, i % 2 ? 0x02 : 0x01);
    for (unsigned i = 0; i < sizeof effects_set; i++)
        for (unsigned j = 0; j < sizeof effects_set; j++) {
            s = scenario(200, 0, 0, "6 effect %02X then %02X", effects_set[i], effects_set[j]);
            CMD(s, 1, effects_set[i]);
            CMD(s, 5, effects_set[j]);
        }
    for (unsigned i = 0; i < sizeof effects_three; i++)
        for (unsigned j = 0; j < sizeof effects_three; j++)
            for (unsigned k = 0; k < sizeof effects_three; k++) {
                s = scenario(200, 0, 0, "6 effects %02X %02X %02X", effects_three[i], effects_three[j],
                             effects_three[k]);
                CMD(s, 1, effects_three[i]);
                CMD(s, 5, effects_three[j]);
                CMD(s, 9, effects_three[k]);
            }
    s = scenario(300, 0, 0, "7 music 55, pause 100 to 200");                            /* 7 */
    CMD(s, 1, 0x55);
    act(s, 100, A_PAUSE, 1);
    act(s, 200, A_PAUSE, 0);
    s = scenario(300, 0, 0, "7 effect 05, pause 20 to 120");
    CMD(s, 1, 0x05);
    act(s, 20, A_PAUSE, 1);
    act(s, 120, A_PAUSE, 0);
    s = scenario(300, 0, 0, "7 music 55 and effect 01, pause 100 to 200");
    CMD(s, 1, 0x55);
    CMD(s, 50, 0x01);
    act(s, 100, A_PAUSE, 1);
    act(s, 200, A_PAUSE, 0);
    for (unsigned si = 0; si < sizeof stages; si++)                                     /* 8 */
        for (unsigned ch = 0; ch < 2; ch++) {
            unsigned last = stages[si] >= 0x0C ? 0x81 : 0x71;

            for (unsigned c = 0x62; c <= last; c++) {
                s = scenario(80, stages[si], (uint8_t)ch, "8 voice %02X stage %02X character %u", c, stages[si], ch);
                CMD(s, 1, c);
                act(s, 40, A_AD_END, 0);
            }
        }
    for (unsigned i = 0; i < 3; i++) {                  /* a voice asked while the unit says busy, then idle */
        s = scenario(80, 0x00, 0, "8 voice %02X while the unit says busy until 30", voice_pair[i]);
        act(s, 1, A_AD_STATUS, 2);
        CMD(s, 2, voice_pair[i]);
        act(s, 30, A_AD_STATUS, 1);
    }
    for (unsigned i = 0; i < sizeof voice_pair; i++)
        for (unsigned j = 0; j < sizeof voice_pair; j++)
            for (unsigned ended = 0; ended < 2; ended++) {
                s = scenario(80, 0x00, 0, "8 voice %02X then %02X %s", voice_pair[i], voice_pair[j],
                             ended ? "after it ended" : "while it plays");
                CMD(s, 1, voice_pair[i]);
                if (ended)
                    act(s, 20, A_AD_END, 0);
                CMD(s, 30, voice_pair[j]);
            }
}

/* ---- comparing ---- */

static void say(char *out, size_t max, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(out, max, fmt, ap);
    va_end(ap);
}

/* The first difference between the two ticks, in words; 0 if none. */
static int differ(const STick *r, const STick *n, char *out, size_t max)
{
    for (unsigned v = 0; v < SOUND_VOICES; v++) {
        const SVoice *a = &r->state.v[v], *b = &n->state.v[v];

        if (a->on != b->on) { say(out, max, "voice %u on: record %u, native %u", v, a->on, b->on); return 1; }
        if (a->level != b->level) { say(out, max, "voice %u level: record %u, native %u", v, a->level, b->level); return 1; }
        if (a->left != b->left || a->right != b->right) {
            say(out, max, "voice %u balance: record %u/%u, native %u/%u", v, a->left, a->right, b->left, b->right);
            return 1;
        }
        if (a->period != b->period) { say(out, max, "voice %u period: record %03X, native %03X", v, a->period, b->period); return 1; }
        if (a->noise_on != b->noise_on || a->noise_rate != b->noise_rate) {
            say(out, max, "voice %u noise: record %u rate %u, native %u rate %u", v, a->noise_on, a->noise_rate,
                b->noise_on, b->noise_rate);
            return 1;
        }
        for (unsigned i = 0; i < 32; i++)
            if (a->wave[i] != b->wave[i]) {
                say(out, max, "voice %u wave step %u: record %u, native %u", v, i, a->wave[i], b->wave[i]);
                return 1;
            }
    }
    if (r->state.main_left != n->state.main_left || r->state.main_right != n->state.main_right) {
        say(out, max, "main balance: record %u/%u, native %u/%u", r->state.main_left, r->state.main_right,
            n->state.main_left, n->state.main_right);
        return 1;
    }
    if (r->state.lfo_on != n->state.lfo_on) {
        say(out, max, "modulation on: record %u, native %u", r->state.lfo_on, n->state.lfo_on);
        return 1;
    }
    if (r->events != n->events) {
        say(out, max, "ADPCM events: record %u, native %u", r->events, n->events);
        return 1;
    }
    for (unsigned i = 0; i < r->events; i++) {
        const AdEvent *a = &r->event[i], *b = &n->event[i];

        if (a->kind != b->kind || a->start != b->start || a->length != b->length || a->rate != b->rate) {
            say(out, max, "ADPCM event %u: record %s start %u length %u rate %u, native %s start %u length %u rate %u", i,
                a->kind == AD_EVENT_PLAY ? "play" : "stop", a->start, a->length, a->rate,
                b->kind == AD_EVENT_PLAY ? "play" : "stop", b->start, b->length, b->rate);
            return 1;
        }
    }
    return 0;
}

typedef enum { S_SAME, S_DIFFER, S_REACH } Outcome;

static Outcome run_scenario(const Scenario *s, int force, char *detail, size_t max, unsigned *bad_ticks)
{
    unsigned next = 0;
    int paused = 0;
    Outcome result = S_SAME;

    *bad_ticks = 0;
    detail[0] = '\0';
    sound_tick = 0;
    sound_ad_force = force;
    if (rec_sound_begin(s->stage, s->character) != 0) {
        say(detail, max, "the record's driver reaches outside at init: %s", rec_sound_error());
        return S_REACH;
    }
    nat_sound_begin(s->stage, s->character);
    for (unsigned t = 1; t <= s->ticks; t++) {
        STick r, n;
        char what[300];

        for (; next < s->n && s->a[next].tick == t; next++) {
            const Action *a = &s->a[next];

            if (a->kind == A_COMMAND) {
                rec_sound_command(a->arg);
                nat_sound_command(a->arg);
            } else if (a->kind == A_PAUSE) {
                paused = a->arg;
            } else if (a->kind == A_AD_STATUS) {
                sound_ad_force = a->arg;
            } else {
                sound_ad_playing = 0;
                sound_ad_playing_nat = 0;
            }
        }
        sound_tick = t;
        rec_sound_tick(paused, &r);
        nat_sound_tick(paused, &n);
        if (rec_sound_failed()) {
            say(detail, max, "tick %u: %s reaches outside: %s", t, harness_routine, rec_sound_error());
            return S_REACH;
        }
        if (differ(&r, &n, what, sizeof what)) {
            if (result == S_SAME)
                say(detail, max, "tick %u: %s", t, what);
            result = S_DIFFER;
            (*bad_ticks)++;
        }
    }
    return result;
}

int sound_check_main(unsigned max_reports, const char *only, const char *dir)
{
    unsigned same = 0, differs = 0, reaches = 0, shown = 0, run = 0;
    char detail[400];

    nat_sound_load();
    build();
    for (unsigned i = 0; i < count * 3; i++) {
        static const char *const answer_name[] = { "tracked", "idle", "busy" };
        const unsigned force = i % 3, k = i / 3;          /* each scenario with the unit's status as the plays leave it, idle, busy */
        unsigned bad;
        Outcome o;
        char title[96];

        snprintf(title, sizeof title, "%s [%s]", list[k].name, answer_name[force]);
        if (only && !strstr(title, only))
            continue;
        run++;
        if (dir) {                              /* the two recordings, for tools/npce-check (writes, then compare) */
            char path[512];

            snprintf(path, sizeof path, "%s/%03u-record.txt", dir, i);
            sound_rec_log = fopen(path, "w");
            snprintf(path, sizeof path, "%s/%03u-native.txt", dir, i);
            sound_nat_log = fopen(path, "w");
            if (sound_rec_log)
                fprintf(sound_rec_log, "# %s\nmusic 60\n", title);
            if (sound_nat_log)
                fprintf(sound_nat_log, "# %s\nmusic 60\n", title);
        }
        o = run_scenario(&list[k], (int)force, detail, sizeof detail, &bad);
        if (sound_rec_log)
            fclose(sound_rec_log);
        if (sound_nat_log)
            fclose(sound_nat_log);
        sound_rec_log = sound_nat_log = NULL;
        if (o == S_SAME) {
            same++;
            continue;
        }
        if (o == S_DIFFER)
            differs++;
        else
            reaches++;
        if (shown++ < max_reports)
            printf("  %s [%s]: %s%s\n", o == S_DIFFER ? "DIFFER" : "REACH", title, detail,
                   o == S_DIFFER ? (bad > 1 ? " (and later ticks)" : "") : "");
    }
    sound_active = 0;
    printf("sound_check: %u cases: %u identical, %u differ, %u reach outside\n", run, same, differs, reaches);
    return differs || reaches ? 1 : 0;
}
