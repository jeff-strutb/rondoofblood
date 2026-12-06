#include "system/dev_state.h"
#include "system/overlay.h"

static const Overlay *current;
STATE_KEEP_POINTER(current);

void overlay_set(const Overlay *overlay)
{
    current = overlay;
}

WaitRun overlay_entry(unsigned entry)
{
    if (!current || entry >= OVERLAY_ENTRIES || !current->entry[entry])
        return WAIT_DONE;
    return current->entry[entry]();
}

WaitRun overlay_per_frame(unsigned call)
{
    if (!current || call >= OVERLAY_PER_FRAME || !current->per_frame[call])
        return WAIT_DONE;
    return current->per_frame[call]();
}
