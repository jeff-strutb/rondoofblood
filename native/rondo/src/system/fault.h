/*
 * fault.h: the one place the game answers a value its own code never makes (a table index past the table's end, an object state no
 * code sets, a resume point past the last). Every such check in the game calls here, and then goes on its defined way: the caller
 * says what that way is (fault_index gives entry 0; a dispatch does nothing for the state).
 *
 * A development build (RONDO_STOP_ON_FAULT, the CMake option of that name; on by default in Debug builds) ends the run at the first
 * fault, naming it, so that a play or a trace comparison stops where the port went wrong. A release build writes each fault's place
 * to the log once and the game goes on.
 *
 * Missing or damaged data at the start is not a fault of the game's logic: fault_fatal ends the run with its message in every build,
 * since no game can run without it.
 */
#ifndef RONDO_FAULT_H
#define RONDO_FAULT_H

/* A value outside what the code makes: `where` the routine, `what` the value's name, `value` and `limit` the value and the bound it
   broke. Returns in a release build; the caller goes on its defined way. */
void fault(const char *where, const char *what, unsigned value, unsigned limit);

/* An index into a table of `count` entries: `index` when it is inside, else a fault and 0 (the first entry; 0 too when the table is
   empty, and the caller of an empty table must not read it). */
unsigned fault_index(const char *where, const char *what, unsigned index, unsigned count);

/* Missing or damaged data at the start (an asset, a package file): the message and the end of the run, in every build. */
_Noreturn void fault_fatal(const char *where, const char *message);

#endif
