/* ---- a helper's objects (system/world.h): everything the section's stream sets up before the screen, then the objects that
   belong in this screen, and no others ---- */
#include "system/stage.h"
#include "system/world.h"
WaitRun stage_channels_frame(void);
WaitRun stage_effects_frame(void);
void world_stream_place(void)
{
    StreamSection s = stream_section(stream_section_number);
    uint16_t scroll = level_axis_scroll().scroll;
    g.level_full_walk = 1;
    for (unsigned i = 0; i < s.count; i++) {
        const StreamRecord *r = &s.records[i];
        if (r->position == END_MARK || r->position > scroll + 256u)
            break;
        switch (r->handler) {
        case HANDLER_SPAWN_IF_FREE:
        case HANDLER_SPAWN_IF_OTHER: {
            Object kept = g.objects[r->slot];
            int x, y;
            if (r->position < scroll || r->position >= scroll + 256u)
                break;
            place_object(r);
            x = (int16_t)object_px_x(&g.objects[r->slot]);
            y = (int16_t)object_px_y(&g.objects[r->slot]);
            if (x < 0 || x >= 256 || (world_job.h > 256 && (y < -16 || y >= 248)))
                g.objects[r->slot] = kept;
            break;
        }
        case HANDLER_CALL:
            break;
        default:
            run_record(r);
            (void)stage_channels_frame();
            (void)stage_effects_frame();
            break;
        }
    }
    g.level_full_walk = 0;
}
