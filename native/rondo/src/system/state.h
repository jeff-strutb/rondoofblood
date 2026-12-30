/*
 * state.h: the game's shared state, `g` (docs/rondo/native/PLAN.md section 3, "The state").
 *
 * Built from src/rondo/include/ram.h and config/rondo/records.csv (the names and the records) read against the
 * routines that write each field. Shared variables are fields of `g` under the area that mostly writes them; a
 * variable only one file uses stays `static` there. Records are records: the object slots are `Object`, the sound
 * channels `SoundChannel`, the save file `SaveFile`. Each field carries its original address in its comment as
 * `$XXXX` (the first byte; a count in brackets for a run of bytes, or the record's column base for a per-slot
 * field), only for the recorder and the comparison, which read native/checks/state_fields.csv. Never in game code.
 *
 * To add a field: search this file and state_fields.csv for the address first; edit with a small exact match; add its
 * row to the CSV in the same change (tools/data_check.py checks the two agree).
 *
 * Left out, each with its reason (the comparison masks them, saying why):
 *   scratch   zero page $2000-$2017 and the routine scratch bytes zTemp, zProduct, zMultiplier: locals;
 *   registers the card's call arguments (zBios*) and play mode (zCdPlayMode), its pad bytes (the engine gives the pad), the interrupt and
 *             video-controller shadows (zFrameBusy, zSoundBusy, zVdcStatus, zVdcCr*, zVdcReg, zVideoMode,
 *             VdcCrShadow, ScreenWideFlag), the mapper's saved banks (SavedMpr*), zRamBaseBank: no native meaning;
 *   driver    the sound driver's own scratch (zSound*, $2050-$205D, $2071): locals of the music code (stage 4);
 *   stubs     the generated block-move and ADPCM-read stubs ($22E7-$22EE, $26CC-$26CF): the copies are C;
 *   overlaps  PaletteWork and its spare ($3B00-$3B3F) lie over the last object slots' saved attributes: a local of
 *             the palette routines;
 *   wanted    zScriptPtr (a position in a script: becomes an index where the scene engine is converted), the
 *             overlay tables' per-stage variables not listed here (their owners add them), StagesVisited (its count
 *             is not read yet), and ScrollBandYFracStep's neighbours.
 */
#ifndef RONDO_STATE_H
#define RONDO_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"
#include "object/object_own_views.h"
#include "system/exit_route.h"

#define OBJECT_SLOTS 88                 /* the object table's columns are 88 slots (hex 58) long */
#define SOUND_CHANNELS 8
#define SCRIPT_SLOTS 12
#define LIST_CHANNELS 8
#define HITBOX_SLOTS 16
#define SAVE_SLOTS 3
#define SAVE_FILE_BYTES 0x90
#define SAVE_STAGE_BYTES 10             /* one table of stage bits by character (StagesReached, or StagesVisited) */
#define SCROLL_ENTRIES 8                /* the scroll's per-entry columns (the layers) */
#define SCROLL_BANDS 9                  /* the raster bands' scroll columns */
#define SCREEN_MAP_SIDE 16             /* the stage's screen map is 16 rows of 16 screens */
#define RASTER_MARKS 0x71

#define OBJ_POS_MASK 0xFFFFFFu          /* positions are 24 bits: the original wraps there */

/* ObjFlags: the bits of Object.scroll_band */
#define OBJ_SCROLL_BAND_MASK 0x7F       /* the scroll-speed band the object moves with */
#define OBJ_RECORDS_EVENT 0x80          /* records an event when told to */

/* ---- objects (src/rondo/object, system/objects) ------------------------------------------------------------------
   One record per slot; the original held each field as a column of OBJECT_SLOTS bytes, slot s at the column's address
   plus s. A kind's own state is Object.own, which each kind reads through its typed view (object/object_own.h).
   The stage HUD's state is not in these slots: it is g.hud (HudState). */

typedef struct Object {
    uint8_t kind;                      /* $2750 0 an empty slot; it picks the object's code */
    uint8_t state;                      /* $27A8 stepped, compared, doubled to pick a handler */
    uint8_t substate;                   /* $2800 the step within the state; cleared when the state changes */
    uint8_t sprite_set;                 /* $2A10 the sprite pattern set (3 to 7) */
    uint8_t frame;                      /* $2A68 the animation frame */
    uint8_t facing_left;                /* $2AC0 1 when it faces left */
    uint8_t sprite_attr;                /* $2B18 sprite colour and attribute byte */
    uint32_t x;                         /* $2B70 position X, 16.8: bits 8 to 23 the pixel, bits 0 to 7 its fraction; $2B70 high, $2BC8 low, $2C20 fraction */
    uint32_t y;                         /* $2C78 position Y, as X; $2C78 high, $2CD0 low, $2D28 fraction */
    int16_t vx;                         /* $2D80 velocity X, 8.8 signed; $2D80 high, $2DD8 low */
    int16_t vy;                         /* $2E30 velocity Y, 8.8 signed; $2E30 high, $2E88 low */
    union {                             /* $2EE0 the high nibble of the record's fourth byte: */
        uint8_t damage_row;             /* an enemy's: the row of the damage table its hits are taken by */
        uint8_t animation;              /* the player's and Maria's: the animation in play */
    };
    uint8_t scroll_band;                /* $2F38 bits 0 to 6 the scroll band; bit 7 OBJ_RECORDS_EVENT */
    uint8_t hurt_timer;                 /* $2F90 frames held after a damaging hit */
    uint8_t sprite_flip;                /* $2FE8 flip bits for the attribute word */
    uint8_t start_arg;                  /* $3040 the value its creator gave it */
    uint8_t event_id;                   /* $3098 the event it records */
    uint8_t loop_flags;                 /* $30F0 how RunObjects treats it: stays put, not cleared far off, held off screen */
    uint8_t pace;                       /* $3148 how it runs when the time-slowing mode is on */
    uint8_t hit_status;                 /* $31A0 bit 7 dead; bits 5 and 6 the player's attack marks */
    uint8_t hit_reaction;               /* $31F8 flash frames, item it may drop, sound it plays */
    uint8_t hitbox_on;                  /* $3250 whether it is hit-tested */
    uint8_t health;                     /* $32A8 damage takes from it; negative, it has none */
    uint8_t touch_value;                /* $3300 the record's second byte: what its touch's hit carries (the player's health byte takes it) */
    uint8_t touch_hit;                  /* $3358 the record's first byte: the hit its touch gives the player; 0 none */
    uint8_t hit_taken;                  /* $33B0 the hit it has taken this frame; 5 or more is damaging */
    uint8_t anim_step;                  /* $3408 the step in its frame list */
    uint8_t anim_timer;                 /* $3460 frames left on the step */
    /* $34B8 to $38D8: the kind's own state, thirteen of the original's columns. Each kind reads and writes it only through its
       own typed view (object/object_own.h OBJECT_OWN), a member of this union, whose fields keep the original's places: byte 0
       the column at $34B8, byte 1 $3510 and so on to byte 12 at $38D8; a value the original split over two columns is one native
       field there. */
    ObjectOwn own;
    int8_t hitbox_dx;                   /* $3930 the hitbox centre's X offset, signed */
    uint8_t hitbox_half_w;              /* $3988 its half width; 0 with the half height: none */
    int8_t hitbox_dy;                   /* $39E0 the centre's Y offset, signed */
    uint8_t hitbox_half_h;              /* $3A38 its half height */
    uint8_t invuln_timer;               /* $3A90 frames it is not hit-tested after a damaging hit */
    uint8_t saved_attr;                 /* $3AE8 sprite_attr saved over a hit's flash */
    bool met;                           /* a joined map's: he has come near enough for it to begin (object/residents.h) */
} Object;

/* The hitbox centres of the first HITBOX_SLOTS slots, as the hit tests make them each frame: the object's pixel plus the
   hitbox's offset (16 bits, wrapping). A centre is on the first screen when both its coordinates are under $100. */
typedef struct HitboxPos {
    uint16_t x[HITBOX_SLOTS];           /* $2710 X: the low bytes; the high byte lives in $2730, ORed with Y's */
    uint16_t y[HITBOX_SLOTS];           /* $2720 Y: the low bytes; $2730 is the OR of both high bytes (not zero: off the first screen) */
} HitboxPos;

/* ---- sound (src/rondo/audio) ------------------------------------------------------------------------------------
   The driver's record per channel, field for field as the original's columns, a 16-bit value (the original's low byte and
   high byte, or its note and fine part) as one uint16_t, the high byte of the original's pair the high byte of the value.
   The driver keeps its own typed state (audio/driver.h); this one is what the comparison reads. */
typedef struct SoundChannel {
    uint16_t sequence;                  /* $22F0 low, $22F8 high: the place in the channel's sequence */
    uint8_t tempo_slide_by;             /* $2300 */
    uint8_t tempo_target;               /* $2310 */
    uint8_t tempo_phase;                /* $2318 */
    uint16_t tempo;                     /* $2320 high, $2308 low (the fraction) */
    uint8_t note_length;                /* $2328 */
    uint8_t gate_timer;                 /* $2330 */
    uint8_t channel_default_arg;        /* $2338 */
    uint8_t gate;                       /* $2340 */
    uint8_t loop_a_count;               /* $2348 */
    uint8_t loop_b_count;               /* $2350 */
    uint8_t volume_add_a;               /* $2358 */
    uint8_t volume_add_b;               /* $2360 */
    uint16_t detune_a;                  /* $2378 high (the note), $2368 low (the fine part) */
    uint16_t detune_b;                  /* $2380 high, $2370 low */
    uint16_t loop_a_start;              /* $2398 high, $2388 low */
    uint16_t loop_b_start;              /* $23A0 high, $2390 low */
    uint8_t repeat_state;               /* $23A8 */
    uint16_t repeat_mark;               /* $23B8 high, $23B0 low */
    uint16_t repeat_return;             /* $23C8 high, $23C0 low */
    uint16_t slide_step;                /* $23D8 high, $23D0 low */
    uint16_t slide;                     /* $23E8 high, $23E0 low */
    uint8_t slide_target;               /* $23F0 */
    uint8_t volume_base;                /* $23F8 */
    uint16_t pan_step;                  /* $2408 high, $2400 low */
    uint16_t pan;                       /* $2418 high, $2410 low */
    uint8_t pan_target;                 /* $2420 */
    uint8_t pan_set;                    /* $2428 */
    uint8_t start_mark_unread;          /* $2430 written by SoundStartChannel, never read */
    uint8_t glide_frames;               /* $2438 */
    uint8_t glide_delay;                /* $2440 */
    uint16_t pitch;                     /* $2450 high (the note), $2448 low (the fine part) */
    uint16_t glide_step;                /* $2460 high, $2458 low */
    uint16_t glide_target;              /* $2470 high (the note), $2468 low (the fine part) */
    uint8_t glide_frames_set;           /* $2478 */
    uint8_t glide_delay_set;            /* $2480 */
    uint8_t glide_from_last;            /* $2488 */
    uint16_t glide_offset;              /* $2498 high (the note), $2490 low (the fine part) */
    uint8_t vibrato_wait;               /* $24A0 */
    uint8_t vibrato_phase;              /* $24A8 */
    uint16_t vibrato_depth;             /* $24B8 high, $24B0 low */
    uint8_t vibrato_depth_max;          /* $24C0 */
    uint8_t vibrato_delay;              /* $24C8 */
    uint8_t vibrato_speed;              /* $24D0 */
    uint16_t vibrato_grow;              /* $24E0 high, $24D8 low */
    uint16_t modulation_phase;          /* $24F0 high, $24E8 low */
    uint8_t modulation_speed;           /* $24F8 */
    uint16_t modulation_mask;           /* $2508 high, $2500 low */
    uint8_t tremolo_phase;              /* $2510 */
    uint8_t tremolo_wait;               /* $2518 */
    uint8_t tremolo_depth;              /* $2520 */
    uint8_t tremolo_speed;              /* $2528 */
    uint8_t tremolo_delay;              /* $2530 */
    uint8_t channel_wave;               /* $2538 */
    uint8_t transpose;                  /* $2540 */
    uint8_t fine_tune;                  /* $2548 */
    uint8_t resting;                    /* $2550 1 while a rest sounds */
    uint8_t ramp_by;                    /* $2558 */
    uint16_t ramp;                      /* $2568 high, $2560 low */
    uint8_t attack_rate;                /* $2570 */
    uint8_t attack_level;               /* $2578 */
    uint8_t decay_rate;                 /* $2580 */
    uint8_t release_rate;               /* $2588 */
    uint8_t sustain_level;              /* $2590 */
    uint8_t envelope_phase;             /* $2598 */
    uint8_t envelope_timer;             /* $25A0 */
    uint8_t envelope_level;             /* $25A8 */
    uint8_t init_cleared_unread;        /* $25B0 cleared by init and start, never read */
    uint8_t channel_command;            /* $25B8 the command playing on the channel */
    uint8_t gate_set;                   /* $25C0 */
    uint8_t volume_default;             /* $25C8 */
    uint16_t call_return;               /* $25D8 high, $25D0 low: where a called sequence returns to */
    uint8_t start_cleared_unread;       /* $25E0 cleared by start, never read */
    uint8_t channel_priority;           /* $25F0 */
} SoundChannel;

typedef struct SoundState {
    uint8_t command_in;                 /* $22D0 the command it is taking */
    uint8_t fading;                     /* $22DA 1 while the music fades */
    uint8_t fade_step;                  /* $22DB the fade's step */
    uint8_t in_command;                 /* $22E0 1 while a command goes in */
    uint8_t paused;                     /* $22E1 the pause bit as it last saw it */
    uint8_t command_byte;               /* $22E2 the sequence command being read */
    uint8_t command_args[3];            /* $22E3 (3) the command's argument bytes */
    uint8_t full_tempo;                 /* $22E6 bit 0 set plays every channel at tempo hex FF */
    uint8_t voice_priority;             /* $25F8 the priority of the voice playing; 0 none */
    uint8_t voice_flags;                /* $25F9 bit 7 second set; bit 0 one waiting to play */
    uint8_t voice_index;                /* $25FC the voice within its set */
} SoundState;

/* ---- scripts and list channels (menu/scene engine, system/list channels) ---------------------------------------- */
typedef struct ScriptSlot {
    uint8_t kind;                       /* $3C00 */
    uint8_t script;                     /* $3C0C */
    uint8_t cursor;                     /* $3C18 a palette fade's place in its list of palettes */
    uint8_t rounds;                     /* $3C24 the rounds a palette fade has run */
    uint8_t timer;                      /* $3C30 hold timer */
    uint8_t field_3c;                   /* $3C3C not yet identified */
    uint8_t field_48;                   /* $3C48 not yet identified */
    uint8_t field_54;                   /* $3C54 not yet identified */
} ScriptSlot;

typedef struct ListChannel {
    uint8_t kind;                       /* $3C80 */
    uint8_t list;                       /* $3C88 */
    uint8_t place;                      /* $3C90 position in the list */
    uint8_t hold;                       /* $3C98 hold timer */
    uint16_t word;                      /* $3CA0 low, $3CA8 high: the channel's word (AddToListWord adds a byte with carry) */
} ListChannel;

/* ---- the save file (system/disc_load.c BackupRead/BackupWrite, system/game_mode.c SaveProgress) -----------------
   The backup file as the original kept it in RAM: SAVE_SLOTS slots of SAVE_SLOT_BYTES bytes each on the disk. Here each slot is a
   typed struct; the disk bytes are made from it and read into it explicitly (system/save.c save_pack, save_unpack), so the file stays
   byte for byte the original's. The numbers (the continues, the score total) are numbers here and packed decimal on the disk. */
typedef struct SaveSlot {
    uint8_t character_bits;             /* disk +$00 the progress character and the flags of what the slot has (bit 0 data, bit 2 a game begun...) */
    uint8_t reached[SAVE_STAGE_BYTES];  /* +$01 StagesReached: the stage bits by character (the bit 0 of the first is "used") */
    uint8_t visited[SAVE_STAGE_BYTES];  /* +$0B StagesVisited (SaveProgress copies the $14 bytes of both) */
    uint8_t name[8];                    /* +$15 the name, eight tile numbers */
    uint16_t continues;                 /* +$1D the continues used, a number 0 to 999 (two packed decimal bytes on the disk, low first) */
    uint32_t score_total;               /* +$1F the total score, a number 0 to 999999 (three packed decimal bytes, low first) */
    uint8_t bought[2];                  /* +$22 the bought bits of the shop's entries (entries 0 to 7, then 8 and up) */
    uint8_t intro_seen;                 /* +$24 1 once its first game has been started */
    uint8_t bonus_seen;                 /* +$25 SaveBonusSeen: 1 once its game has seen the bonus stage */
    uint8_t spare[10];                  /* +$26 to +$2F nothing names them (stage 12 and the stage 14 blocks write marks over the file's bytes here) */
} SaveSlot;
#define SAVE_SLOT_BYTES 0x30
typedef struct SaveFile {
    SaveSlot slots[SAVE_SLOTS];
} SaveFile;

/* ---- scroll and band positions ------------------------------------------------------------------------------------
   A scroll entry's X or Y and a raster band's X or Y are 16.8 values like an object's position: bits 8 to 23 the pixel, bits
   0 to 7 its fraction. The pixel lies on a 256-pixel screen: its place within the screen and the screen. The original often set
   the place within the screen, or the screen, leaving the rest as it was; these read and write them so, as whole-value
   arithmetic. A step is 8.8, signed (int16_t): its whole pixels a frame and its fraction. */
static inline uint16_t scroll_px(uint32_t pos) { return (uint16_t)(pos >> 8); }
static inline uint8_t scroll_px_in_screen(uint32_t pos) { return (uint8_t)(scroll_px(pos) % 256u); }
/* The pixel within the screen as a signed number of pixels (-128 to 127), for a sum that takes the byte with its sign. */
static inline int8_t scroll_px_in_screen_signed(uint32_t pos) { return (int8_t)scroll_px_in_screen(pos); }
static inline uint8_t scroll_screen(uint32_t pos) { return (uint8_t)(scroll_px(pos) / 256u); }
static inline uint8_t scroll_fraction(uint32_t pos) { return (uint8_t)(pos % 256u); }
static inline uint32_t scroll_with_px(uint32_t pos, uint16_t pixel) { return (uint32_t)pixel * 256u + scroll_fraction(pos); }
static inline uint32_t scroll_with_px_in_screen(uint32_t pos, uint8_t px)
{
    return scroll_with_px(pos, (uint16_t)(scroll_screen(pos) * 256u + px));
}
static inline uint32_t scroll_with_screen(uint32_t pos, uint8_t screen)
{
    return scroll_with_px(pos, (uint16_t)(screen * 256u + scroll_px_in_screen(pos)));
}
/* The pixel within the screen, or the screen, moved on by `delta` the way the original moved its byte (a byte add: the other part is left). */
static inline uint32_t scroll_add_px_in_screen(uint32_t pos, int delta)
{
    return scroll_with_px_in_screen(pos, (uint8_t)(scroll_px_in_screen(pos) + delta));
}
static inline uint32_t scroll_add_screen(uint32_t pos, int delta)
{
    return scroll_with_screen(pos, (uint8_t)(scroll_screen(pos) + delta));
}
static inline uint32_t scroll_with_fraction(uint32_t pos, uint8_t fraction) { return pos - scroll_fraction(pos) + fraction; }
/* A step's whole pixels and its fraction, read and set apart. */
static inline int8_t step_whole(int16_t step) { return (int8_t)(step >> 8); }
static inline uint8_t step_fraction(int16_t step) { return (uint8_t)(step & 0xFF); }
static inline int16_t step_with_whole(int16_t step, int8_t whole) { return (int16_t)(whole * 256 + step_fraction(step)); }
static inline int16_t step_with_fraction(int16_t step, uint8_t fraction) { return (int16_t)(step_whole(step) * 256 + fraction); }
/* The screen (the high byte) of a level position and its pixel within the screen (the low byte). */
static inline uint8_t level_screen(uint16_t level) { return (uint8_t)(level / 256u); }
static inline uint8_t level_in_screen(uint16_t level) { return (uint8_t)(level % 256u); }
/* An object's health is a byte the original compares unsigned nearly everywhere (CMP against a threshold); its sign alone says "none left"
   (BMI). The sign is read here, by name. */
static inline bool object_health_none(const Object *o) { return (int8_t)o->health < 0; }
/* A scroll limit (scroll_x_max, scroll_y_max: screen and a low byte, one 16-bit value): its screen, and the limit with its screen or its low
   byte set alone, the other part kept (the original wrote ScrollXMaxHi and ScrollXMaxLo apart). */
static inline uint8_t scroll_limit_screen(uint16_t limit) { return (uint8_t)(limit / 256u); }
static inline uint16_t scroll_limit_with_screen(uint16_t limit, uint8_t screen) { return (uint16_t)(screen * 256u + (limit & 0xFFu)); }
static inline uint16_t scroll_limit_with_low(uint16_t limit, uint8_t low) { return (uint16_t)((limit & 0xFF00u) + low); }

/* A score or a count is a number; its decimal digits matter only where it is shown or written to the save. The pair of digits n (0 the
   units and tens, 1 the hundreds and thousands, 2 the tens of thousands and up) of a number as the original's packed byte held them. */
static inline uint8_t decimal_pair(uint32_t value, unsigned n)
{
    unsigned pair;

    for (; n != 0; n--)
        value /= 100u;
    pair = (unsigned)(value % 100u);
    return (uint8_t)((pair / 10u) << 4 | (pair % 10u));
}
/* The number of packed decimal digits (a table's or a file's BCD bytes, the low byte first in the low bits). */
static inline uint32_t decimal_number(uint32_t bcd)
{
    uint32_t value = 0;

    for (unsigned place = 1; bcd != 0; bcd >>= 4, place *= 10u)
        value += (bcd & 0x0Fu) * place;
    return value;
}

/* The save slot in use: a slot chosen (its index, 0 to SAVE_SLOTS - 1) or none. The original held none as a negative byte. */
typedef struct SaveSlotChoice {
    bool chosen;
    uint8_t index;
} SaveSlotChoice;

/* The stage HUD's own state (hud/): the number display's shown values and the opening sequence's and blends' switches. The original
   held it in the own columns of the object slots 86 and 87; object_clear of those slots (and the wipe of the objects) clears it here. */
typedef struct HudState {
    uint32_t shown_score;               /* the score as the tile rows show it, a number as g.score */
    uint8_t shown_stock;
    bool blend_running;                 /* while a blend slides one row into another */
    uint8_t blend_step;                 /* the score blend's step, 0 to 5 */
    uint8_t sequence_count;             /* the opening sequence's count */
    uint8_t script_shown;               /* the wave script started last */
    bool sequence_flag;                 /* toggled at the end of the sequence */
    uint8_t stock_timer;                /* frames until the stock's change is shown, counted down */
    bool score_blend_on;                /* while the score blend is wanted, clear for the others */
} HudState;
#define HUD_SLOT_SHOWN 86               /* the object slots whose own columns held the HudState's first five and last five fields */
#define HUD_SLOT_SEQUENCE 87

/* ---- the whole state --------------------------------------------------------------------------------------------- */
typedef struct State {
    /* -- system: the frame, the game mode, waits, fades (system/game_mode.c, kernel) -- */
    uint8_t idle_flag;                  /* $202F cleared at start */
    uint8_t game_mode;                  /* $2030 the mode the frame logic dispatches on */
    uint8_t game_sub_mode;              /* $2031 the mode's sub-mode */
    uint8_t frame_tick;                 /* $2032 counts game frames */
    uint8_t game_running;               /* $2035 counts demos and runs; not zero while one runs */
    uint8_t mode_done;                  /* $2037 set by an overlay when its mode has finished */
    uint8_t sub_step;                   /* $2038 the sub-mode's step */
    uint8_t display_delay;              /* $2039 frames left before the display is enabled */
    uint8_t paused;                     /* $203B bit 0 set while the game is paused */
    uint8_t fade_active;                /* $203C 1 while the stage's fade runs */
    uint8_t attract_step;               /* $203E which demo stage comes next */
    uint8_t frame_count;                /* $2047 counts vertical blanks */
    int16_t menu_scroll_kept;           /* $3E9E and $3EA6 (the original's g.speed_x[0] and g.speed_y[0], low and high byte): the file menu's kept scroll word (its X word, then the shift); the menu never runs the stage camera's ScrollSpeedsFromBands, so nothing reads them as speeds meanwhile */
    uint16_t scene_counter;             /* $207A and $207B (the original's wait timers 2 and 3, low and high byte): the cutscene, ending and attract scenes' frame counter, one 16-bit number; the title's own uses of those timers (title.c) run in a different mode and set them before reading */
    int8_t wait_timer[4];               /* $2078 (4) frames or steps left in each of four waits (the title's counts run down past 0 to -1 as their end) */
    uint8_t demo_pad_last;              /* $207C the pad a demo's record gave the frame before */
    uint8_t demo_pad_frames;            /* $207D frames left of the demo record's current pad */
    uint8_t wave_counter;               /* $208B a counter the water effects move with */
    uint8_t mode_events;                /* $209A bits that ask a mode for something when its overlay is done */
    uint8_t fade_count;                 /* $209B the stage's fade countdown, two a frame */
    uint8_t cd_track;                   /* $209C the last CD track asked for */
    uint8_t fade_sound;                 /* $209D the sound the fade sends at its end */
    uint8_t music_wanted;               /* $20A2 set to hex FF at start */
    uint32_t random;                    /* $2020 (4) the generator's state, a 32-bit number (the original's four bytes, low first; math/next_random) */

    /* -- stage: which stage, who plays, what the player holds (system/stage_*.c) -- */
    uint32_t score;                     /* $2024 (3) the score, a number 0 to 999999 (the original kept it as three BCD bytes, low first) */
    SaveSlotChoice save_slot;           /* $2027 the save slot in use: chosen false is none (the original's negative byte), else index 0 to SAVE_SLOTS - 1 */
    uint8_t mode_step;                  /* $2080 the step of the mode's part that runs: the stage death's step, the file menu page's step, the continue screen's fade mark; cleared on entering a stage */
    StageId stage;                      /* $2081 the stage (level, route, secret flag; restart is set only in a request) */
    uint8_t section_index;              /* $2082 which section of the stage is played (counted on by StageSectionNext); cleared on entering a stage */
    uint8_t section_entry;              /* $2083 the entry record the stage loads, the order's value for section_index; read on entering stage hex 85 */
    uint8_t clear_kind;                 /* $2084 how a cleared stage plays out, 1 to 4 */
    uint8_t exit_step;                  /* $2085 the step of the stage's way out (the cleared stage's finish, the room changes), counted on as each step is done; cleared on entering a stage */
    uint8_t restart_entry;              /* $2086 the entry record the stage was last started at: section_entry's value, which a restart after a death loads again */
    uint8_t entrance_kind;              /* $2087 how the player enters: 0 and 1 a forced walk in, 2 a fall to the right, 3 to the left */
    uint8_t fall_step;                  /* $2088 the step of the player's fall after death */
    uint8_t death_done;                 /* $2089 set to 1 when the player's death piece has run out (StageDeathByStep counts on at it); cleared on entering a stage and at each sub-step's start */
    uint8_t stage_start;                /* $208A how the stage starts */
    ExitRoute exit_route;               /* $208C the way out a gate or a door asked for (system/exit_route.h; 5 or more decides a secret stage's route) */
    uint8_t stock;                      /* $208D the player's stock */
    uint8_t stage_flags;                /* $208E set by the stage load; bit 0 the stage's ending effect is done (also: no rows 3 and 4, no plain start), bit 1 a room change (the entry record's start place is skipped), bit 2 the boss gauge runs, bit 3 the fade's end sends fade_sound, bit 4 keeps the CD playing, bit 5 the health bar has caught up once, bit 6 the bar's rising sound has played, bit 7 the walk to the screen's middle */
    uint8_t pieces_broken;              /* $208F a bit for each start argument of the stage's breaking pieces (and bits the stage 2 scroll limits test) that have broken; cleared on entering a stage */
    uint8_t extra_life_taken;           /* $2090 1 once a 1-up has been taken (a kind hex 93 object then starts as kind hex 84); cleared on entering a stage and by the continue screen */
    uint8_t boss_beaten;                /* $2092 stage 4: 1 once its boss is beaten (the shards wait while it is not 0); 0 at the section's start; cleared on entering a stage; the second room keeps the ADPCM when it is 4 */
    uint8_t item_in_hand;               /* $2093 0 and 1 the whip, 2 to 5 a thrown item, 6 to 8 a special; cleared with the score */
    uint8_t hearts;                     /* $2094 hearts, a number 0 to 99 (the original kept BCD); set when the player starts */
    uint8_t hearts_shown;               /* $2095 the hearts as the stage's tile rows last drew them; set to 5 on entering a stage */
    uint16_t score_add;                 /* $2096 (2) score to add to the save, a number 0 to 9999 (the original kept two BCD bytes, low first) */
    uint8_t player_health;              /* $2098 the player's health */
    uint8_t health_shown;               /* $2099 the health as the stage's bar last drew it (counts toward player_health); cleared on entering a stage */
    uint8_t character;                  /* $209F which character plays */
    uint8_t character_loaded;           /* $20A0 whose scene is loaded; hex FF none */
    StageId stage_requested;            /* $20A1 the stage as it was asked for */
    uint8_t entry_after_screen;         /* $20A3 goes to section_entry after a screen */
    uint8_t raft_rider;                 /* $20D5 stage 09's rafts: facing while riding, and whether he rode one */
    uint8_t richter_object;             /* $20D9 the slot of the object of Richter's that is being run */
    uint8_t hit_slot;                   /* $20DA the hit object's slot kept across a jump */

    /* -- video and raster state the game sets (system/raster.c, scroll) -- */
    uint8_t raster_effect;              /* $2045 raster effect requested for the next frame */
    uint8_t raster_arg;                 /* $2046 the raster effect's first line */
    uint8_t raster_stage;               /* $209E stage value one raster effect tests */
    uint8_t raster_effect_now;          /* $3F31 the raster effect this frame */
    uint8_t raster_line;                /* $3F32 the raster line this frame starts from */
    uint8_t raster_step;                /* $3F33 the raster band the handler is on */
    uint8_t raster_marks[RASTER_MARKS]; /* $3F8F ($71) one byte per band: its low seven bits, the amount (bit 7 is raster_marked) for the marked raster effects 26 and 27 (steps 1 to $70, $3F90 to $3FFF); stage 16's shade (kind $2B) marks them */
    bool raster_marked[RASTER_MARKS];   /* bit 7 of each $3F8F byte: the band follows the deep wave (marked) or stands still */
    uint16_t saved_colours[16];         /* $3C60 low, $3C70 high (16) sprite colours a raster effect keeps */

    /* -- scroll and camera (system/scroll, camera) -- */
    uint32_t scroll_x[SCROLL_ENTRIES];     /* $3E00 (8 x 3) the scroll the game sets, by entry; 16.8 like an object's X: bits 8 to 23 the pixel (low byte $3E08, high $3E10), bits 0 to 7 the fraction ($3E00) */
    uint32_t scroll_y[SCROLL_ENTRIES];     /* $3E18 (8 x 3) as scroll_x: fraction $3E18, pixel low $3E20, high $3E28 */
    uint32_t band_x[SCROLL_BANDS];         /* $3E30 (9 x 3) background X by raster band, 16.8: fraction $3E30, pixel low $3E39, high $3E42 */
    uint32_t band_y[SCROLL_BANDS];         /* $3E4B (9 x 3) background Y by raster band: fraction $3E4B, pixel low $3E54, high $3E5D */
    uint8_t column_blocks[SCROLL_ENTRIES]; /* $3E66 (8) a layer entry's column: bits 0 to 6 the blocks a column draws */
    int16_t step_y[SCROLL_ENTRIES];        /* $3E6E (8 x 2) this frame's scroll along Y, by entry; 8.8 signed: low byte $3E6E, high $3E76 */
    int16_t step_x[SCROLL_ENTRIES];        /* $3E7E (8 x 2) along X: low byte $3E7E, high $3E86 */
    uint8_t y_hi_screen[SCROLL_ENTRIES];   /* $3E8E (8) scroll Y high of the level position */
    uint8_t x_hi_screen[SCROLL_ENTRIES];   /* $3E96 (8) */
    int8_t speed_x[SCROLL_ENTRIES];        /* $3E9E (8) scroll speed along X this frame, whole pixels, signed */
    int8_t speed_y[SCROLL_ENTRIES];        /* $3EA6 (8) as speed_x */
    uint8_t camera_screen_byte;         /* $3EAE the level map's byte for the screen layer entry 0 has reached */
    uint8_t camera_mode;                /* $3EB6 index of the section's camera mode */
    uint16_t level_y_word;              /* $3EB8 (2) the level's Y word, low byte first; also the water line wanted */
    uint8_t scroll_y_offset;            /* $3EBB fixed Y offset of a horizontal level */
    uint8_t water_line;                 /* $3EBC the water line this frame */
    uint8_t camera_wave_phase;          /* $3EBD the phase of the water camera's wave */
    uint8_t scroll_x_min_screen;        /* $3EBE the screen the scroll starts on along X (the original's high byte of a limit whose low byte is 0) */
    uint16_t scroll_x_max;              /* $3EC6 (2) the scroll's limit along X, high byte first */
    uint8_t scroll_y_min_screen;        /* $3ECE the screen the scroll starts on along Y */
    uint16_t scroll_y_max;              /* $3ED6 (2) the scroll's limit along Y, high byte first */
    uint8_t band_y_frac_step[8];        /* $3EE6 (8) by band: the scroll's Y fraction less the band's */

    /* -- level stream, terrain and hits (system/level, object/terrain) -- */
    uint16_t level_stream;              /* $26D0 (2) the object stream's position, low byte first */
    uint8_t level_axis;                 /* $26D2 1: the level runs vertically; 2: its height is fixed */
    uint8_t event_flags[32];            /* $26D3 (32) bit set of events the save remembers */
    uint8_t tile_hit[4];                /* $26F3 (4) attributes of the columns a terrain lookup read */
    uint8_t tile_depth_x[4];            /* $26F7 (4) pixels into a wall per column */
    int8_t tile_depth_y[4];             /* $26FB (4) pixels into a floor per column, signed (a lift by the depth reads it so) */
    uint8_t dissolve_first;             /* $26FF the first pattern a secret-stage boss's dissolve walks */
    uint8_t dissolve_end;               /* $2700 the pattern it stops before */
    uint16_t stream_step;               /* $2701 (2) the stream walk's step, low byte first */
    uint8_t object_cue_index;           /* $270F counts 0 to 9: the cue the object loop starts every fourth wave tick */
    HitboxPos hitbox_pos;               /* $2710 (48) */
    uint8_t hit_attack_flags;           /* $2740 bits 0 and 1 mark the player attacks that hit objects this frame */
    uint8_t stage_flash_active;         /* $2741 1 while the screen flash object runs */
    uint8_t boss_gauge_shown;           /* $2742 the value the boss's gauge is drawn at */
    uint8_t stage_door_held;            /* $2743 1 while the stage holds its doors shut */
    uint8_t level_full_walk;            /* $2744 set during a whole-screen stream walk */
    uint8_t hit_store_gate;             /* $2745 nonzero keeps the first object from taking the hitter's bytes; the boss bar's length in the 152D programs */
    uint8_t hit_store_gate_b;           /* $2748 as hit_store_gate in the 152D programs */
    uint8_t stage_hit_report[4];        /* $3BEB (4) the stage overlay's hit report */
    uint8_t stage_mask_buffer[128];     /* $3B40 (128) the stage overlay's mask routines work in place */
    uint8_t screen_map[SCREEN_MAP_SIDE][SCREEN_MAP_SIDE]; /* $3D00 (256) the stage's map of screens: [row][column], the byte a screen shows */
    /* Stage 8's roamers (kind $4F): each one's last 64 speeds (8.8), newest first, by its start argument, which its seven trailing
       parts (kind $50) move by. The original kept them as four byte buffers in its objects' overlay at $B2F4 to $B4F3. */
    int16_t roamer_vx_history[2][64];
    int16_t roamer_vy_history[2][64];
    /* Stage 3 secret's boss chain (kind $24): its last 192 speeds (8.8), newest first, which its 22 segments (kind $25) move by.
       The original kept them as four byte buffers in its objects' overlay at $B46E to $B76D. */
    int16_t chain_vx_history[192];
    int16_t chain_vy_history[192];
    /* Stage 4 secret's boss (kind $20): its last 64 places on the first screen (X and Y pixels), newest first, which its echoes
       (kind $26) stand at. The original kept them in its objects' overlay at $BB66 and $BBA6. */
    uint8_t trail_x_history[64];
    uint8_t trail_y_history[64];

    /* -- the player (object/richter*, maria*, player_*) -- */
    uint8_t pad_held;                   /* $20C0 the pad as the player reads it */
    uint8_t pad_pressed;                /* $20C1 the pad's new presses */
    uint8_t pad_previous;               /* $20C2 the pad before a forced input */
    uint8_t climb_turn_count;           /* $20C4 frames counted toward a turn on the climb; cleared on starting to climb */
    uint8_t air_turn_count;             /* $20C6 turns counted in the air; cleared on a knock-back or a jump */
    uint8_t player_push;                /* $20C9 what pushes the player this frame */
    int8_t push_floor_depth;            /* $20CA the depth a contact gave a push, signed; read by the floor check; a negative one says a push does not lift the player */
    uint8_t player_push_depth;          /* $20CB how deep a push counts as a wall */
    int16_t push_x;                     /* $20CC (2) push along X, 8.8 signed, low byte first */
    int16_t push_y;                     /* $20CE (2) push along Y, 8.8 signed, low byte first */
    uint8_t crash_kind;                 /* $20D0 her item crash's kind less hex 0D */
    uint8_t crash_phase;                /* $20D1 her item crash's phase */
    uint8_t crash_meeting;              /* $20D2 cleared when her item crash starts; the crash's phases wait on it */
    uint8_t pad_override_spare;         /* $20D3 only ever cleared, with the player's pad overrides */
    uint8_t column_hit[5];              /* $3BC3 (5) the attribute each of the five columns read */
    uint8_t column_row[5];              /* $3BC8 (5) how far into its tile each column read */
    uint8_t column_x[5];                /* $3BCD (5) the pixel across its tile each column read */
    int8_t climb_reach;                 /* $3BD2 how far across he has to go to the edge of the ledge he climbs, signed: negative is to the left */
    uint8_t may_leave_top;              /* $3BD3 not zero: the player may go above the map */
    uint8_t climb_land_facing;          /* $3BD4 the facing kept while a landing on a marked floor looks for the side */
    uint8_t attack_kind;                /* $3BD5 the attack under way: 0 the whip; else the thrown item's */
    uint8_t item_first_use;             /* $3BD6 not zero: the item in hand has not been used */
    uint8_t door_ready;                 /* $3BD7 1 while a flagged door may take him */
    uint8_t time_slow_mode;             /* $3BD8 the time-slowing mode */
    uint8_t pad_overrides[4];           /* $3BD9 (4) bytes that force the pad */
    uint8_t forced_press;               /* $3BDD ORed into pad_pressed each frame */
    uint8_t invincible_timer;           /* $3BDE the potion's invincibility: counts down every fourth frame */
    uint8_t forced_press_b;             /* $3BDF ORed into pad_pressed each frame */
    uint8_t item_ready;                 /* $3BE0 hex 0F when the player has the hearts for the item in hand */
    uint8_t whip_struck;                /* $3BE1 1 once the whip has struck an enemy in this attack */
    uint8_t held;                       /* $3BE2 not zero while a hit's hold is on him */
    uint8_t held_count;                 /* $3BE3 the hold's count; at 8 it ends */
    bool feet_on_mark;                  /* $3BE4 1 when one of her three columns 4 rows below her reads bit 2 */
    uint16_t slow_timer;                /* $3BE8 low byte, $3BE9 high byte: the timer a hit sets while it slows the scroll; each frame the low byte counts down, and when it reaches 0 the high byte does; the timer ends when that reaches 0 (so $01FF lasts 255 frames) */
    uint8_t kept_raster_stage;          /* $3BEA raster_stage kept while Richter's kind hex 0E runs */
    uint8_t kind7_caught;               /* $3BEF 1 when a stage object has caught Richter's kind 7 in slot 5 */
    uint8_t start_pose;                 /* $3BF0 1 from the stage's start until its forced pad has run out */
    uint8_t jump_kind;                  /* $3BF1 how the jump in the air started */
    uint16_t jump_start_y;              /* $3BF2 (2) her Y on the map when the jump started, low byte first */
    uint8_t dying;                      /* $3BF4 not zero while the player's death runs */
    uint8_t dying_timer;                /* $3BF5 frames left in a step of the death */
    uint8_t anchor_object;              /* $3BF6 the object whose Y fraction the player takes when pushed */
    uint8_t keeps_last_point;           /* $3BF7 1: a hit that takes the last of his health leaves him one point */
    uint8_t pad_history[4];             /* $3BF8 (4) the pad over the last four frames */
    uint8_t progress_character;         /* $3F40 saved to the slot's first byte */
    uint16_t continues;                 /* $3F41 (2) continues used, a number 0 to 999 (the original kept two BCD bytes) */
    uint8_t stages_reached[SAVE_STAGE_BYTES]; /* $3F43 (10) stage bits by character */
    uint8_t stages_visited[SAVE_STAGE_BYTES]; /* $3F4D (10) the stages visited, bits by character */
    uint8_t continue_choice;            /* $3F24 what the continue screen chose */

    /* -- objects (object/) -- */
    Object objects[OBJECT_SLOTS];       /* $2750 each field a column of OBJECT_SLOTS bytes */
    HudState hud;                       /* the HUD's state, the own columns of slots 86 and 87 in the original (HudState) */
    ScriptSlot script_slots[SCRIPT_SLOTS]; /* $3C00 each field a column of SCRIPT_SLOTS bytes */
    ListChannel list_channels[LIST_CHANNELS]; /* $3C80 each field a column of LIST_CHANNELS bytes */

    /* -- sound (audio/) -- */
    SoundState sound;                   /* $22D0 */
    SoundChannel sound_channels[SOUND_CHANNELS]; /* $22F0 each field a column of SOUND_CHANNELS bytes */

    /* -- menu, title and the save file (menu/) -- */
    SaveFile save_file;                 /* $7D00 */
    uint8_t title_save_read;            /* $3F83 1 once the title has read the backup file */
    uint8_t title_seen;                 /* $3F84 1 once the title has run to its end; then Run skips it */
    uint8_t menu_music_playing;         /* $7DDA the file menu's music select: the track playing; hex FF paused */
    uint8_t menu_show_records;          /* $7DDC nonzero: the slot page shows the records; 0: the music select */
    uint8_t menu_slot_music[SAVE_SLOTS];     /* $7DDD (3) each slot's music selection, 0 to 12 */
    uint8_t menu_slot_character[SAVE_SLOTS]; /* $7DE0 (3) each slot's character */
    uint8_t menu_slot_progress[SAVE_SLOTS];  /* $7DE3 (3) each slot's progress */
    uint8_t menu_copy_to;               /* $7DE6 the slot a copy is made to; the name page's grid row */
    uint8_t menu_copy_from;             /* $7DE7 the slot a copy is made from; the name page's grid column */
    uint8_t menu_name_length;           /* $7DE8 characters typed */
    uint8_t menu_name[8];               /* $7DE9 (8) the name being typed */
    uint8_t menu_selected_slot;         /* $7DF1 the slot the file pages picked */
    uint8_t menu_pad_repeat_bits;       /* $7DFA the pad bits that count this frame, with key repeat */
    uint8_t menu_chosen_item;           /* $7DFF the item picked on page 9 */
} State;

extern State g;

/* The player, Richter or Maria: the table's first object, so the first the object loop runs each frame. */
#define PLAYER_SLOT 0u
static inline Object *the_player(void) { return &g.objects[PLAYER_SLOT]; }
/* The player's attack, Richter's whip or the first of Maria's: the object the player starts in the table's fourth place. */
#define PLAYER_ATTACK_SLOT 3u
static inline Object *player_attack_object(void) { return &g.objects[PLAYER_ATTACK_SLOT]; }

/* The level position along X or Y of a scroll entry: its screen number (x_hi_screen / y_hi_screen, a value of its own that
 * the scroll advance counts) with the scroll's pixel byte; derived on each read. */
static inline uint16_t scroll_level_x(unsigned entry) { return (uint16_t)(g.x_hi_screen[entry] << 8 | scroll_px_in_screen(g.scroll_x[entry])); }
static inline uint16_t scroll_level_y(unsigned entry) { return (uint16_t)(g.y_hi_screen[entry] << 8 | scroll_px_in_screen(g.scroll_y[entry])); }
/* The fixed Y offset of a horizontal level with the screen of scroll Y entry 0 as one 16-bit value (the original's ScrollYOffset and
   ScrollYHiScreen, which its place-an-object routine subtracts as a pair). */
static inline uint16_t scroll_y_offset_level(void) { return (uint16_t)(g.y_hi_screen[0] << 8 | g.scroll_y_offset); }

#endif
