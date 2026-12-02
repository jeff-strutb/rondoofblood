/*
 * run.c: unit_check, the harness's runner (README.md has the case format).
 *
 * For each case: the machine is reset (work RAM zero, the resident sectors as loaded, the mapping at its default), the
 * unit stages the record's memory and registers from the case's inputs, and the record's routine runs on it. A reach
 * outside the machine ends the case there ("reaches outside", with the routine and the reach). Otherwise, for a unit
 * that compares state, `g` is filled from the staged memory through state_fields.csv, the native routine runs, and `g`
 * is mapped back; the unit's results and every byte of the map are then compared, record against native.
 *
 * A case's line may say what it must give (expect=pass|differ|reach). The planted-fault proof says differ and reach;
 * every other case is expected to pass. Anything else is "unexpected" and makes the run exit 1.
 */
#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"

void data_load(void);
void npce_shim_disc(const char *disc_dir);
#ifdef HAVE_SOUND
int sound_check_main(unsigned max_reports, const char *only, const char *dir);
#endif

typedef enum { R_PASS, R_DIFFER, R_REACH } Result;
static const char *const result_name[] = { "pass", "differ", "reach" };

typedef struct Counts {
    unsigned cases, pass, differ, reach, unexpected;
} Counts;

typedef struct Ctx {
    const Unit *unit;
    char resident[256];
    char applied[256];                          /* the residency the machine holds now */
    int map[8];                                 /* -1: the default */
} Ctx;

static bool verbose;
static const char *psg_dir;
static unsigned max_reports = 10;
static unsigned case_number;
static uint8_t *img_before, *img_record, *img_native;
static unsigned img_bytes;

/* ---------------------------------------------------------------- the cases' values */

static uint64_t rng_state = 1;

static uint32_t rnd(uint32_t max)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint32_t)((rng_state >> 11) % ((uint64_t)max + 1u));
}

static int by_value(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;

    return x < y ? -1 : x > y;
}

/* The edges of one input's range: the values the code's branches turn on (0, 1, the sign and carry boundaries of a
   byte and a word) and the range's own ends and middle, deduplicated, never past the maximum. */
static unsigned edge_values(uint32_t max, uint32_t *out)
{
    static const uint32_t cand[] = { 0, 1, 2, 3, 0x7F, 0x80, 0x81, 0xFE, 0xFF, 0x100, 0x101, 0x7FFF, 0x8000, 0x8001,
                                     0xFFFE, 0xFFFF };
    uint32_t all[32];
    unsigned n = 0, m = 0;

    for (unsigned i = 0; i < sizeof cand / sizeof cand[0]; i++)
        if (cand[i] <= max)
            all[n++] = cand[i];
    all[n++] = max;
    if (max > 1)
        all[n++] = max - 1;
    all[n++] = max / 2;
    all[n++] = max / 2 + 1 <= max ? max / 2 + 1 : max;
    qsort(all, n, sizeof all[0], by_value);
    for (unsigned i = 0; i < n; i++)
        if (m == 0 || out[m - 1] != all[i])
            out[m++] = all[i];
    return m;
}

/* ---------------------------------------------------------------- one case */

static void put(char *detail, size_t max, size_t *at, const char *fmt, ...)
{
    va_list ap;
    int n;

    if (*at >= max)
        return;
    va_start(ap, fmt);
    n = vsnprintf(detail + *at, max - *at, fmt, ap);
    va_end(ap);
    if (n > 0)
        *at += (size_t)n < max - *at ? (size_t)n : max - *at;
}

static Result run_case(const Ctx *c, const uint32_t *in, char *detail, size_t dmax)
{
    const Unit *u = c->unit;
    uint32_t rout[UNIT_MAX_OUT] = { 0 }, nout[UNIT_MAX_OUT] = { 0 };
    jmp_buf jb;
    size_t at = 0;
    bool differ = false;

    detail[0] = '\0';
    machine_reset();
    service_reset();
    for (unsigned i = 0; i < 8; i++)
        if (c->map[i] >= 0)
            machine_map(i, (uint8_t)c->map[i]);
    harness_routine = u->record;
    harness_jump = &jb;
    if (setjmp(jb)) {
        harness_jump = NULL;
        put(detail, dmax, &at, "%s reaches outside: %s", u->record, harness_reach_text);
        return R_REACH;
    }
    if (u->stage)
        u->stage(in);
    if (u->compare_state) {
        fields_g_clear();
        fields_mem_to_g();
        fields_mem_image(img_before);
    }
    u->run_record();
    if (u->read_record)
        u->read_record(rout);
    harness_jump = NULL;
    if (u->compare_state)
        fields_mem_image(img_record);
    if (!u->run_native) {
        put(detail, dmax, &at, "the record's routine ran without reaching outside, and the unit has no native routine");
        return R_DIFFER;
    }
    u->run_native(in, nout);
    if (u->compare_state)
        fields_g_to_mem(img_native);
    {
        char text[300];

        if (service_differ(text, sizeof text)) {      /* the services each side called, in order */
            differ = true;
            put(detail, dmax, &at, "%s; ", text);
        }
    }
    for (int i = 0; i < u->nout; i++)
        if (rout[i] != nout[i]) {
            differ = true;
            put(detail, dmax, &at, "%s: record %X, native %X; ", u->out[i], rout[i], nout[i]);
        }
    if (u->compare_state) {
        unsigned shown = 0;

        for (unsigned i = 0; i < img_bytes; i++)
            if (img_record[i] != img_native[i]) {
                char name[96];

                differ = true;
                if (shown++ < 6) {
                    fields_describe(i, name, sizeof name);
                    put(detail, dmax, &at, "%s: staged %02X, record %02X, native %02X; ", name, img_before[i],
                        img_record[i], img_native[i]);
                }
            }
    }
    return differ ? R_DIFFER : R_PASS;
}

static void write_psg(const Ctx *c)
{
    char path[512];
    FILE *f;

    if (!psg_dir || machine_psg_count() == 0)
        return;
    snprintf(path, sizeof path, "%s/%s-%u.psg", psg_dir, c->unit->name, case_number);
    f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "unit_check: cannot write %s\n", path);
        return;
    }
    machine_psg_write_file(f, 60);
    fclose(f);
}

/* Runs one case, tallies it against what it must give, and says so when it is not what was expected. */
static void process(const Ctx *c, const uint32_t *in, int expect, Counts *k)
{
    char detail[512], inputs[256];
    size_t at = 0;
    Result r;
    bool ok;

    inputs[0] = '\0';
    for (int i = 0; i < c->unit->nin; i++)
        put(inputs, sizeof inputs, &at, "%s%s=%X", i ? " " : "", c->unit->in[i].name, in[i]);
    r = run_case(c, in, detail, sizeof detail);
    write_psg(c);
    case_number++;
    k->cases++;
    (r == R_PASS ? &k->pass : r == R_DIFFER ? &k->differ : &k->reach)[0]++;
    ok = (int)r == expect;
    if (!ok)
        k->unexpected++;
    if ((!ok && k->unexpected <= max_reports) || verbose || (ok && expect != R_PASS))
        printf("  %s %s [%s]: %s%s%s\n", ok ? (expect == R_PASS ? "ok  " : "as expected:") : "UNEXPECTED",
               result_name[r], inputs, detail, ok ? "" : "; expected ", ok ? "" : result_name[expect]);
}

/* ---------------------------------------------------------------- the case file */

static int apply_residency(Ctx *c)
{
    if (strcmp(c->resident, c->applied) == 0)
        return 0;
    machine_clear_resident();
    if (strcmp(c->resident, "none") != 0 && machine_resident(c->resident) != 0) {
        fprintf(stderr, "unit_check: residency \"%s\": %s\n", c->resident, machine_error());
        return -1;
    }
    snprintf(c->applied, sizeof c->applied, "%s", c->resident);
    return 0;
}

static void emit_edges(const Ctx *c, Counts *k)
{
    const Unit *u = c->unit;
    uint32_t vals[UNIT_MAX_IN][32], in[UNIT_MAX_IN] = { 0 };
    unsigned n[UNIT_MAX_IN], idx[UNIT_MAX_IN] = { 0 };
    double product = 1;

    for (int i = 0; i < u->nin; i++) {
        n[i] = edge_values(u->in[i].max, vals[i]);
        product *= n[i];
    }
    if (u->nin == 0) {
        process(c, in, R_PASS, k);
        return;
    }
    if (product <= 20000) {                     /* every combination of the edges */
        for (;;) {
            int i;

            for (i = 0; i < u->nin; i++)
                in[i] = vals[i][idx[i]];
            process(c, in, R_PASS, k);
            for (i = 0; i < u->nin; i++) {
                if (++idx[i] < n[i])
                    break;
                idx[i] = 0;
            }
            if (i == u->nin)
                return;
        }
    }
    for (int i = 0; i < u->nin; i++)            /* too many: every pair of inputs at its edges, the rest zero */
        for (int j = i + 1; j < u->nin; j++)
            for (unsigned a = 0; a < n[i]; a++)
                for (unsigned b = 0; b < n[j]; b++) {
                    memset(in, 0, sizeof in);
                    in[i] = vals[i][a];
                    in[j] = vals[j][b];
                    process(c, in, R_PASS, k);
                }
    if (u->nin == 1)
        for (unsigned a = 0; a < n[0]; a++) {
            in[0] = vals[0][a];
            process(c, in, R_PASS, k);
        }
}

static void emit_seeded(const Ctx *c, uint64_t seed, unsigned count, Counts *k)
{
    uint32_t in[UNIT_MAX_IN] = { 0 };

    rng_state = seed * 0x9E3779B97F4A7C15ull + 1u;
    for (unsigned n = 0; n < count; n++) {
        for (int i = 0; i < c->unit->nin; i++)
            in[i] = rnd(c->unit->in[i].max);
        process(c, in, R_PASS, k);
    }
}

static const Unit *find_unit(const char *name)
{
    for (unsigned i = 0; i < math_unit_count; i++)
        if (strcmp(math_units[i]->name, name) == 0)
            return math_units[i];
#ifdef HAVE_SYSTEM
    for (unsigned i = 0; i < system_unit_count; i++)
        if (strcmp(system_units[i]->name, name) == 0)
            return system_units[i];
#endif
#ifdef HAVE_MENU
    for (unsigned i = 0; i < menu_unit_count; i++)
        if (strcmp(menu_units[i]->name, name) == 0)
            return menu_units[i];
#endif
#ifdef HAVE_HUD
    for (unsigned i = 0; i < hud_unit_count; i++)
        if (strcmp(hud_units[i]->name, name) == 0)
            return hud_units[i];
#endif
#ifdef HAVE_PLAYER
    for (unsigned i = 0; i < player_unit_count; i++)
        if (strcmp(player_units[i]->name, name) == 0)
            return player_units[i];
#endif
#ifdef HAVE_OBJECT
    for (unsigned i = 0; i < object_unit_count; i++)
        if (strcmp(object_units[i]->name, name) == 0)
            return object_units[i];
#endif
#ifdef HAVE_VIDEO
    for (unsigned i = 0; i < video_unit_count; i++)
        if (strcmp(video_units[i]->name, name) == 0)
            return video_units[i];
#endif
    for (unsigned i = 0; i < proof_unit_count; i++)
        if (strcmp(proof_units[i]->name, name) == 0)
            return proof_units[i];
    return NULL;
}

static void unit_summary(const Ctx *c, const Counts *k)
{
    if (!c->unit)
        return;
    printf("unit %s: %u cases, %u pass, %u differ, %u reach outside, %u unexpected  (record %s, native %s)\n",
           c->unit->name, k->cases, k->pass, k->differ, k->reach, k->unexpected, c->unit->record, c->unit->native);
}

/* 0 on success, 2 on a fault in the file or the setup. */
static int run_file(const char *path, Counts *total, unsigned *units)
{
    FILE *f = fopen(path, "r");
    char line[1024];
    Ctx c;
    Counts k = { 0 };
    unsigned lineno = 0;

    if (!f) {
        fprintf(stderr, "unit_check: cannot read %s\n", path);
        return 2;
    }
    memset(&c, 0, sizeof c);
    for (int i = 0; i < 8; i++)
        c.map[i] = -1;
    while (fgets(line, sizeof line, f)) {
        char *tok[24], *p, *save = NULL;
        int nt = 0;

        lineno++;
        if ((p = strchr(line, '#')) != NULL)
            *p = '\0';
        for (p = strtok_r(line, " \t\r\n", &save); p && nt < 24; p = strtok_r(NULL, " \t\r\n", &save))
            tok[nt++] = p;
        if (nt == 0)
            continue;
        if (strcmp(tok[0], "unit") == 0 && nt == 2) {
            const Unit *u = find_unit(tok[1]);

            unit_summary(&c, &k);
            if (c.unit) {
                total->cases += k.cases;
                total->pass += k.pass;
                total->differ += k.differ;
                total->reach += k.reach;
                total->unexpected += k.unexpected;
            }
            if (!u) {
                fprintf(stderr, "%s:%u: no unit named %s\n", path, lineno, tok[1]);
                return 2;
            }
            memset(&k, 0, sizeof k);
            c.unit = u;
            snprintf(c.resident, sizeof c.resident, "kernel");
            for (int i = 0; i < 8; i++)
                c.map[i] = -1;
            case_number = 0;
            (*units)++;
            continue;
        }
        if (!c.unit) {
            fprintf(stderr, "%s:%u: a line before any `unit NAME`\n", path, lineno);
            return 2;
        }
        if (strcmp(tok[0], "resident") == 0 && nt == 2) {
            snprintf(c.resident, sizeof c.resident, "%s", tok[1]);
        } else if (strcmp(tok[0], "map") == 0 && nt >= 3 && nt % 2 == 1) {
            for (int i = 1; i + 1 < nt; i += 2)
                c.map[strtoul(tok[i], NULL, 10) & 7u] = (int)strtoul(tok[i + 1], NULL, 16);
        } else if (strcmp(tok[0], "curated") == 0) {
            uint32_t in[UNIT_MAX_IN] = { 0 };
            int expect = R_PASS;

            if (apply_residency(&c) != 0)
                return 2;
            for (int i = 1; i < nt; i++) {
                char *eq = strchr(tok[i], '=');
                int j;

                if (!eq) {
                    fprintf(stderr, "%s:%u: \"%s\" is not name=value\n", path, lineno, tok[i]);
                    return 2;
                }
                *eq = '\0';
                if (strcmp(tok[i], "expect") == 0) {
                    for (j = 0; j < 3 && strcmp(eq + 1, result_name[j]) != 0; j++)
                        ;
                    if (j == 3) {
                        fprintf(stderr, "%s:%u: expect= is pass, differ or reach\n", path, lineno);
                        return 2;
                    }
                    expect = j;
                    continue;
                }
                for (j = 0; j < c.unit->nin && strcmp(c.unit->in[j].name, tok[i]) != 0; j++)
                    ;
                if (j == c.unit->nin) {
                    fprintf(stderr, "%s:%u: unit %s has no input %s\n", path, lineno, c.unit->name, tok[i]);
                    return 2;
                }
                in[j] = (uint32_t)strtoul(eq + 1, NULL, 16);
                if (in[j] > c.unit->in[j].max) {
                    fprintf(stderr, "%s:%u: %s=%X is past its range (0 to %X)\n", path, lineno, tok[i], in[j],
                            c.unit->in[j].max);
                    return 2;
                }
            }
            process(&c, in, expect, &k);
        } else if (strcmp(tok[0], "edges") == 0) {
            if (apply_residency(&c) != 0)
                return 2;
            emit_edges(&c, &k);
        } else if (strcmp(tok[0], "seed") == 0 && nt == 3) {
            if (apply_residency(&c) != 0)
                return 2;
            emit_seeded(&c, strtoull(tok[1], NULL, 10), (unsigned)strtoul(tok[2], NULL, 10), &k);
        } else {
            fprintf(stderr, "%s:%u: not a case line: %s\n", path, lineno, tok[0]);
            return 2;
        }
    }
    fclose(f);
    unit_summary(&c, &k);
    if (c.unit) {
        total->cases += k.cases;
        total->pass += k.pass;
        total->differ += k.differ;
        total->reach += k.reach;
        total->unexpected += k.unexpected;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *disc = "build/rondo/disc";
    const char *files[64];
    unsigned nfiles = 0, units = 0;
    Counts total = { 0 };
    bool sound = false;
    const char *only = NULL;
    char probe[512];
    FILE *f;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--disc") == 0 && i + 1 < argc) {
            disc = argv[++i];
        } else if (strcmp(argv[i], "--psg-dir") == 0 && i + 1 < argc) {
            psg_dir = argv[++i];
        } else if (strcmp(argv[i], "--max-reports") == 0 && i + 1 < argc) {
            max_reports = (unsigned)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--sound") == 0) {
            sound = true;
        } else if (strcmp(argv[i], "--only") == 0 && i + 1 < argc) {
            only = argv[++i];
        } else if (strcmp(argv[i], "-v") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "--list") == 0) {
            for (unsigned u = 0; u < math_unit_count; u++)
                printf("%s\n", math_units[u]->name);
#ifdef HAVE_SYSTEM
            for (unsigned u = 0; u < system_unit_count; u++)
                printf("%s\n", system_units[u]->name);
#endif
#ifdef HAVE_MENU
            for (unsigned u = 0; u < menu_unit_count; u++)
                printf("%s\n", menu_units[u]->name);
#endif
#ifdef HAVE_HUD
            for (unsigned u = 0; u < hud_unit_count; u++)
                printf("%s\n", hud_units[u]->name);
#endif
#ifdef HAVE_PLAYER
            for (unsigned u = 0; u < player_unit_count; u++)
                printf("%s\n", player_units[u]->name);
#endif
#ifdef HAVE_OBJECT
            for (unsigned u = 0; u < object_unit_count; u++)
                printf("%s\n", object_units[u]->name);
#endif
#ifdef HAVE_VIDEO
            for (unsigned u = 0; u < video_unit_count; u++)
                printf("%s\n", video_units[u]->name);
#endif
            for (unsigned u = 0; u < proof_unit_count; u++)
                printf("%s\n", proof_units[u]->name);
            return 0;
        } else if (argv[i][0] != '-' && nfiles < 64) {
            files[nfiles++] = argv[i];
        } else {
            fprintf(stderr, "usage: unit_check [--disc DIR] [--psg-dir DIR] [--max-reports N] [-v] [--list] CASES...\n");
            return 2;
        }
    }
    if (nfiles == 0 && !sound) {
        fprintf(stderr, "usage: unit_check [--disc DIR] [--psg-dir DIR] [--max-reports N] [-v] [--list] CASES...\n");
        return 2;
    }
    snprintf(probe, sizeof probe, "%s/track02.bin", disc);
    if (!(f = fopen(probe, "rb"))) {
        fprintf(stderr, "unit_check: %s is not there: run tools/rondo/disc.py (the disc is in references/)\n", probe);
        return 2;
    }
    fclose(f);
    machine_init(disc);
    npce_shim_disc(disc);
    data_load();
    if (sound) {
#ifdef HAVE_SOUND
        return sound_check_main(max_reports, only, psg_dir);
#else
        (void)only;
        fprintf(stderr, "unit_check: built without the sound check (native/rondo/src/audio was not in the tree)\n");
        return 2;
#endif
    }
    img_bytes = fields_image_bytes();
    img_before = malloc(img_bytes);
    img_record = malloc(img_bytes);
    img_native = malloc(img_bytes);
    if (!img_before || !img_record || !img_native) {
        fprintf(stderr, "unit_check: out of memory for the field images\n");
        return 2;
    }
    for (unsigned i = 0; i < nfiles; i++) {
        int rc = run_file(files[i], &total, &units);

        if (rc)
            return rc;
    }
    printf("unit_check: %u cases in %u units: %u pass, %u differ, %u reach outside; %u unexpected\n", total.cases, units,
           total.pass, total.differ, total.reach, total.unexpected);
    return total.unexpected ? 1 : 0;
}
