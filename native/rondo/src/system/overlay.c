#include "system/overlay.h"

static const Overlay *current;

void overlay_set(const Overlay *overlay)
{
    current = overlay;
}

WaitRun overlay_frame(unsigned entry)
{
    if (!current || entry >= OVERLAY_ENTRIES || !current->entry[entry])
        return WAIT_DONE;
    return current->entry[entry]();
}
