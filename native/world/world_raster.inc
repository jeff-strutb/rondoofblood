/* the plan's lines for the world view (video/video.c world_soft_picture) */
typedef struct WorldLine { int32_t x, y; uint32_t from; _Bool sprites, layer; } WorldLine;
void world_plan_colours(unsigned y, uint16_t *colours)
{
    for (unsigned i = 0; i < event_count; i++)
        if (events[i].line == y && events[i].field >= NPCE_LINE_PALETTE)
            colours[events[i].field - NPCE_LINE_PALETTE] = (uint16_t)events[i].value;
}
unsigned world_plan(WorldLine *line, unsigned lines)
{
    for (unsigned y = 0; y < lines; y++) {
        if (y)
            line[y] = line[y - 1];
        for (unsigned i = 0; i < plan_count; i++)
            if (plan[i].line == y) { line[y].x = plan[i].x; line[y].y = plan[i].y; line[y].from = y; }
        for (unsigned i = 0; i < event_count; i++) {
            if (events[i].line != y)
                continue;
            if (events[i].field == NPCE_LINE_SPRITES_ON) line[y].sprites = events[i].value != 0;
            else if (events[i].field == NPCE_LINE_LAYER_ON) line[y].layer = events[i].value != 0;
        }
    }
    return lines;
}
