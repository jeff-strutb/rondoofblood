/*
 * run_log.h: the run's own log (system/run_log.c), a development aid: every run writes what it prints, the game mode's changes,
 * the pad's new presses and, when the frames stop, a stack sample of the stopped program, to ~/Library/Logs/Rondo/.
 */
#ifndef RONDO_RUN_LOG_H
#define RONDO_RUN_LOG_H

#include <stdint.h>

/* Opens the run's log (stdout and stderr go to it) and starts the watchdog that notices frames that stop. */
void run_log_open(void);

/* Called at the end of every update: the frame's place in the logic chain and the wait still running. */
void run_log_frame(unsigned logic_at, unsigned wait_left);

#endif
