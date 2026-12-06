/* dev_state.h for the extraction readers: the readers keep statics the game's save states name; here nothing is kept. */
#ifndef RONDO_DEV_STATE_H
#define RONDO_DEV_STATE_H
#define STATE_KEEP(v) typedef int state_entry_##v
#define STATE_KEEP_LOCAL(v) (void)0
#define STATE_KEEP_POINTER(v) typedef int state_entry_##v
#define STATE_TARGET(v) typedef int state_entry_##v
#endif
