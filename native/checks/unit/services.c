/*
 * services.c: the log of the game's own services a routine calls (README.md, "Logged services"), one for each side.
 *
 * A service is a call into the game's own code that the harness cannot run and that is not hardware or the card: a sound
 * request, say. The record's routine is wrapped at link time (services_record.gen.c: its callers reach a function that
 * logs the call and its arguments and does nothing else); the native routine's counterpart is a stub that logs the same
 * (services_stubs.c). A case compares the two logs in order, beside the fields.
 */
#include <stdarg.h>
#include <string.h>

#include "harness.h"

#define LOG_MAX 4096

static ServiceCall log_[2][LOG_MAX];
static unsigned count_[2];
static unsigned overflow_;

void service_reset(void)
{
    count_[0] = count_[1] = 0;
    overflow_ = 0;
}

static void add(int native, unsigned id, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    ServiceCall *s;

    if (count_[native] >= LOG_MAX) {
        overflow_ = 1;
        return;
    }
    s = &log_[native][count_[native]++];
    s->id = (uint16_t)id;
    s->arg[0] = a;
    s->arg[1] = b;
    s->arg[2] = c;
    s->arg[3] = d;
}

void service_record(unsigned id, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    add(0, id, a, b, c, d);
}

void service_native(unsigned id, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    add(1, id, a, b, c, d);
}

unsigned service_count(int native)
{
    return count_[native != 0];
}

const ServiceCall *service_get(int native, unsigned i)
{
    return &log_[native != 0][i];
}

const char *service_name(unsigned id)
{
    return id < service_name_count ? service_names[id] : "?";
}

/* 0 when the two logs are the same, else the first difference in words. */
int service_differ(char *out, size_t max)
{
    unsigned r = count_[0], n = count_[1], i;

    if (overflow_) {
        snprintf(out, max, "services: more than %u calls in a case", LOG_MAX);
        return 1;
    }
    for (i = 0; i < r && i < n; i++)
        if (log_[0][i].id != log_[1][i].id || memcmp(log_[0][i].arg, log_[1][i].arg, sizeof log_[0][i].arg) != 0) {
            snprintf(out, max, "service call %u: record %s(%X, %X, %X, %X), native %s(%X, %X, %X, %X)", i,
                     service_name(log_[0][i].id), log_[0][i].arg[0], log_[0][i].arg[1], log_[0][i].arg[2],
                     log_[0][i].arg[3], service_name(log_[1][i].id), log_[1][i].arg[0], log_[1][i].arg[1],
                     log_[1][i].arg[2], log_[1][i].arg[3]);
            return 1;
        }
    if (r != n) {
        const ServiceCall *s = &log_[r > n][i];

        snprintf(out, max, "services: record made %u calls, native %u; the first only one side made is %s(%X, %X, %X, %X)",
                 r, n, service_name(s->id), s->arg[0], s->arg[1], s->arg[2], s->arg[3]);
        return 1;
    }
    return 0;
}
