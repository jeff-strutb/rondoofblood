# video/ against nativepce api.md 3.1 to 3.6

Read rule by rule, 2026-12-02, in `native/rondo/src/video/` (`video.c`, `raster.c`). Each line is the rule, the answer, and where. No rule was
found broken; the open points follow the table. What the stage 1 palette showed (purple sky, cyan trees, a green Richter) was not in these
rules: the stage's own palette effects never ran (`system/stage_effects.c`, commit 4f32c63d and on).

| Rule (api.md) | Answer | Where |
|---|---|---|
| 3.2 `npce_palette_write` takes the console's word as is, blue 0-2, red 3-5, green 6-8, no repacking | kept: a word is stored `& 0x1FF` as the game gives it (the packed loader builds it as low byte plus ninth bit, effects take components as b = w&7, r = w>>3&7, g = w>>6&7) and all 512 go out in one call | video.c:119-123, 311; video.c:346-357; system/stage_effects.c |
| entries 0-255 layers, 256-511 sprites | kept: the shadow is indexed by the console's entry number, nothing is moved | video.c:28, 119-129 |
| 3.4 a sprite's x/y is the console's minus 32/64 | kept: `(x & 0x3FF) - 32`, `(y & 0x3FF) - 64` | video.c:282-283 |
| `palette` is 0-15 (256 + 16p), never the raw attribute bits | kept: `attributes & 0x0F` (the attribute word's flip, size and priority bits are read apart) | video.c:288 |
| `cell` indexes a size-16 tile set made from the sprite cells as laid out in video memory (word / 64), never the 8x8 set | kept: `cells16` is its own size-16 set; cell n is the 64 words from n * 64; the pattern field counts 32-word halves so `cell = (pattern >> 1) & 0x1FF` | video.c:39, 48, 270, 287 |
| `width`/`height` from the attribute's size bits; cells follow V-13 `cell + c + 2r` | kept: width 32 when bit 8, height 16/32/64 from bits 12-13 (code 2, undefined on the console, reads as 64); the engine lays the cells | video.c:279-285 |
| `in_front` and the flips from the attribute bits | kept: priority bit 7, horizontal flip bit 11, vertical flip bit 15 | video.c:289-291 |
| the map goes through `npce_map_write_pce` with the console's words | kept: the game's video memory from word 0 as a map of the size the memory width register gave (`screen_size_set`), written whole when it changed | video.c:134-146, 314-321 |
| `npce_lines` takes the line as raster less 64 | kept: every band's line is a picture line: a table value is already one (the original added $40 to make the compare) and a compare value is converted by `line_of_compare` | raster.c:53-55, 91, 120, 184-185 |
| 3.1 picture width and pixel width from the game's registers | kept: width = (horizontal display width + 1) * 8, pixel width from the encoder's dot clock bits (0 256, 1 341, else 512) | video.c:305-307 |
| 3.3 layer: tiles from the 8x8 set, scroll from band 0, the map repeats | kept: `tiles8` (16-word planar tiles), scroll from entry 0's band, `outside` left 0 | video.c:47, 322-331 |

## Open points (not rule breaks; for the owner of each)

1. `npce_limits_set` is never called, so the engine's default (no limit) draws every sprite on a line; the console showed 16 cells a line
   and kept sprites to the picture's width (V-18, V-11). Setting `{16, 1}` would match the console. Decision: Jeff's, since it changes what
   flicker the game shows.
2. Tiles are uploaded only from word `MAP_WORDS` up (video.c:17, 77-82, 255): a tile whose number puts it below the map's 4,096 words (tile
   numbers under 256) would never reach the set. The stage and title use tile numbers above that; a 32 x 32 or 64 x 32 map leaves words free
   that this skips.
3. The display height (`rows`, video.c:306) is the game's line count at start (start.c); the 225 lines it came to are not checked against the
   disc.
4. The smiley: nothing in these rules produces a face-shaped sprite; if it is in a sprite list, the attribute words `object_sprites.c` builds
   (`sprite.pattern`, `sprite.attributes`, object_sprites.c:96-105) are the next place: its `pattern` is `part[3] | ((part[4] & 0x70) >> 4) << 8`
   and the attribute low byte `part[4] & 0x8F`.
