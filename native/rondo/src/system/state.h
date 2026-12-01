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

#include <stdint.h>

#define OBJECT_SLOTS 88                 /* the object table's columns are 88 slots (hex 58) long */
#define SOUND_CHANNELS 8
#define SCRIPT_SLOTS 12
#define LIST_CHANNELS 8
#define HITBOX_SLOTS 16
#define SAVE_SLOTS 3
#define SAVE_FILE_BYTES 0x90
#define SAVE_STAGE_BYTES 10             /* the stage bits a slot keeps for a character (StagesReached to StagesVisited) */
#define SCROLL_ENTRIES 8                /* the scroll's per-entry columns (the layers) */
#define SCROLL_BANDS 9                  /* the raster bands' scroll columns */
#define RASTER_MARKS 11

/* ObjFlags: the bits of Object.scroll_band */
#define OBJ_SCROLL_BAND_MASK 0x7F       /* the scroll-speed band the object moves with */
#define OBJ_RECORDS_EVENT 0x80          /* records an event when told to */

/* ---- objects (src/rondo/object, system/objects) ------------------------------------------------------------------
   One record per slot; the original held each field as a column of OBJECT_SLOTS bytes, slot s at the column's address
   plus s. work_a to work_p are the kinds' own bytes: each kind's code names its use of them (the record's OBJ_*
   aliases, e.g. a pickup's timer is work_d) and wraps them in its own accessors.
   The stage overlays keep their own state in the last two slots (86 and 87) of seven columns: state_350e is
   objects[86].work_d and objects[87].work_d, state_3566 work_e, state_35be work_f, state_3616 work_g, blend_on
   work_h, blend_step work_i, state_371e work_j. Their owner names them where it converts the overlay. */
typedef struct Object {
    uint8_t kind;                       /* $2750 0 an empty slot; it picks the object's code */
    uint8_t state;                      /* $27A8 stepped, compared, doubled to pick a handler */
    uint8_t substate;                   /* $2800 the step within the state; cleared when the state changes */
    uint8_t sprite_set;                 /* $2A10 the sprite pattern set (3 to 7) */
    uint8_t frame;                      /* $2A68 the animation frame */
    uint8_t facing_left;                /* $2AC0 1 when it faces left */
    uint8_t sprite_attr;                /* $2B18 sprite colour and attribute byte */
    uint8_t x_hi;                       /* $2B70 position X, high, low and fraction */
    uint8_t x_lo;                       /* $2BC8 */
    uint8_t x_frac;                     /* $2C20 */
    uint8_t y_hi;                       /* $2C78 position Y */
    uint8_t y_lo;                       /* $2CD0 */
    uint8_t y_frac;                     /* $2D28 */
    uint8_t vx_hi;                      /* $2D80 velocity X, high and low */
    uint8_t vx_lo;                      /* $2DD8 */
    uint8_t vy_hi;                      /* $2E30 velocity Y */
    uint8_t vy_lo;                      /* $2E88 */
    uint8_t work_a;                     /* $2EE0 a kind's own byte (the player's animation) */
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
    uint8_t work_b;                     /* $3300 */
    uint8_t work_c;                     /* $3358 */
    uint8_t hit_taken;                  /* $33B0 the hit it has taken this frame; 5 or more is damaging */
    uint8_t anim_step;                  /* $3408 the step in its frame list */
    uint8_t anim_timer;                 /* $3460 frames left on the step */
    uint8_t work_d;                     /* $34B8 */
    uint8_t work_e;                     /* $3510 */
    uint8_t work_f;                     /* $3568 */
    uint8_t work_g;                     /* $35C0 */
    uint8_t work_h;                     /* $3618 */
    uint8_t work_i;                     /* $3670 */
    uint8_t work_j;                     /* $36C8 */
    uint8_t work_k;                     /* $3720 */
    uint8_t work_l;                     /* $3778 */
    uint8_t work_m;                     /* $37D0 */
    uint8_t work_n;                     /* $3828 */
    uint8_t work_o;                     /* $3880 */
    uint8_t work_p;                     /* $38D8 */
    uint8_t hitbox_dx;                  /* $3930 the hitbox centre's X offset */
    uint8_t hitbox_half_w;              /* $3988 its half width; 0 with the half height: none */
    uint8_t hitbox_dy;                  /* $39E0 the centre's Y offset */
    uint8_t hitbox_half_h;              /* $3A38 its half height */
    uint8_t invuln_timer;               /* $3A90 frames it is not hit-tested after a damaging hit */
    uint8_t saved_attr;                 /* $3AE8 sprite_attr saved over a hit's flash */
} Object;

/* The hitbox centres of the first HITBOX_SLOTS slots, as the hit tests make them each frame. */
typedef struct HitboxPos {
    uint8_t x_lo[HITBOX_SLOTS];         /* $2710 X low plus the hitbox X offset */
    uint8_t y_lo[HITBOX_SLOTS];         /* $2720 */
    uint8_t hi[HITBOX_SLOTS];           /* $2730 X high plus the offset's sign, ORed with Y high plus its sign */
} HitboxPos;

/* ---- sound (src/rondo/audio) ------------------------------------------------------------------------------------
   The driver's record per channel, field for field as the original's columns (a 16-bit value is its low and high
   bytes, as there; the music code of stage 4 may merge them with the comparison's own mask). */
typedef struct SoundChannel {
    uint8_t sequence_lo;                /* $22F0 the place in the channel's sequence */
    uint8_t sequence_hi;                /* $22F8 */
    uint8_t tempo_slide_by;             /* $2300 */
    uint8_t tempo_lo;                   /* $2308 */
    uint8_t tempo_target;               /* $2310 */
    uint8_t tempo_phase;                /* $2318 */
    uint8_t tempo;                      /* $2320 */
    uint8_t note_length;                /* $2328 */
    uint8_t gate_timer;                 /* $2330 */
    uint8_t channel_default_arg;        /* $2338 */
    uint8_t gate;                       /* $2340 */
    uint8_t loop_a_count;               /* $2348 */
    uint8_t loop_b_count;               /* $2350 */
    uint8_t volume_add_a;               /* $2358 */
    uint8_t volume_add_b;               /* $2360 */
    uint8_t detune_a_fine;              /* $2368 */
    uint8_t detune_b_fine;              /* $2370 */
    uint8_t detune_a_note;              /* $2378 */
    uint8_t detune_b_note;              /* $2380 */
    uint8_t loop_a_start_lo;            /* $2388 */
    uint8_t loop_b_start_lo;            /* $2390 */
    uint8_t loop_a_start_hi;            /* $2398 */
    uint8_t loop_b_start_hi;            /* $23A0 */
    uint8_t repeat_state;               /* $23A8 */
    uint8_t repeat_mark_lo;             /* $23B0 */
    uint8_t repeat_mark_hi;             /* $23B8 */
    uint8_t repeat_return_lo;           /* $23C0 */
    uint8_t repeat_return_hi;           /* $23C8 */
    uint8_t slide_step_lo;              /* $23D0 */
    uint8_t slide_step_hi;              /* $23D8 */
    uint8_t slide_lo;                   /* $23E0 */
    uint8_t slide_hi;                   /* $23E8 */
    uint8_t slide_target;               /* $23F0 */
    uint8_t volume_base;                /* $23F8 */
    uint8_t pan_step_lo;                /* $2400 */
    uint8_t pan_step_hi;                /* $2408 */
    uint8_t pan_lo;                     /* $2410 */
    uint8_t pan;                        /* $2418 */
    uint8_t pan_target;                 /* $2420 */
    uint8_t pan_set;                    /* $2428 */
    uint8_t start_mark_unread;          /* $2430 written by SoundStartChannel, never read */
    uint8_t glide_frames;               /* $2438 */
    uint8_t glide_delay;                /* $2440 */
    uint8_t pitch_fine;                 /* $2448 */
    uint8_t pitch_note;                 /* $2450 */
    uint8_t glide_step_lo;              /* $2458 */
    uint8_t glide_step_hi;              /* $2460 */
    uint8_t glide_target_fine;          /* $2468 */
    uint8_t glide_target_note;          /* $2470 */
    uint8_t glide_frames_set;           /* $2478 */
    uint8_t glide_delay_set;            /* $2480 */
    uint8_t glide_from_last;            /* $2488 */
    uint8_t glide_offset_fine;          /* $2490 */
    uint8_t glide_offset_note;          /* $2498 */
    uint8_t vibrato_wait;               /* $24A0 */
    uint8_t vibrato_phase;              /* $24A8 */
    uint8_t vibrato_depth_lo;           /* $24B0 */
    uint8_t vibrato_depth;              /* $24B8 */
    uint8_t vibrato_depth_max;          /* $24C0 */
    uint8_t vibrato_delay;              /* $24C8 */
    uint8_t vibrato_speed;              /* $24D0 */
    uint8_t vibrato_grow_lo;            /* $24D8 */
    uint8_t vibrato_grow_hi;            /* $24E0 */
    uint8_t modulation_phase_lo;        /* $24E8 */
    uint8_t modulation_phase;           /* $24F0 */
    uint8_t modulation_speed;           /* $24F8 */
    uint8_t modulation_mask_lo;         /* $2500 */
    uint8_t modulation_mask_hi;         /* $2508 */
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
    uint8_t ramp_lo;                    /* $2560 */
    uint8_t ramp_hi;                    /* $2568 */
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
    uint8_t return_lo;                  /* $25D0 */
    uint8_t return_hi;                  /* $25D8 */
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
    uint8_t field_18;                   /* $3C18 not yet identified */
    uint8_t field_24;                   /* $3C24 not yet identified */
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
    uint8_t word_lo;                    /* $3CA0 the channel's word, low (AddToListWord adds a byte with carry) */
    uint8_t word_hi;                    /* $3CA8 high */
} ListChannel;

/* ---- the save file (system/disc_load.c BackupRead/BackupWrite, system/game_mode.c SaveProgress) -----------------
   The backup file as the original kept it in RAM, SAVE_FILE_BYTES bytes (saved as the one native save). A slot lies
   save_slot_offset(slot) (data/data.h) bytes in. Named offsets inside a slot, from the routines that read and write them: */
#define SAVE_CHARACTER 0x00             /* the character (ProgressCharacter) */
#define SAVE_STAGES_REACHED 0x01        /* SAVE_STAGE_BYTES bytes (StagesReached) */
#define SAVE_CONTINUES 0x1D             /* continues used, 2 bytes BCD low first */
#define SAVE_SCORE_TOTAL 0x1F           /* total score, 3 bytes BCD low first */
#define SAVE_BONUS_SEEN 0x25            /* SaveBonusSeen (game_mode.c:45): score total plus 6 */
typedef struct SaveFile {
    uint8_t bytes[SAVE_FILE_BYTES];     /* $7D00 (144) */
} SaveFile;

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
    uint8_t wait_timer[4];              /* $2078 (4) frames or steps left in each of four waits */
    uint8_t demo_pad_last;              /* $207C the pad a demo's record gave the frame before */
    uint8_t demo_pad_frames;            /* $207D frames left of the demo record's current pad */
    uint8_t wave_counter;               /* $208B a counter the water effects move with */
    uint8_t mode_events;                /* $209A bits that ask a mode for something when its overlay is done */
    uint8_t fade_count;                 /* $209B the stage's fade countdown, two a frame */
    uint8_t cd_track;                   /* $209C the last CD track asked for */
    uint8_t fade_sound;                 /* $209D the sound the fade sends at its end */
    uint8_t music_wanted;               /* $20A2 set to hex FF at start */
    uint8_t random[4];                  /* $2020 (4) the generator's state, low byte first (math/next_random) */

    /* -- stage: which stage, who plays, what the player holds (system/stage_*.c) -- */
    uint8_t score[3];                   /* $2024 (3) the score, BCD, low byte first */
    uint8_t save_slot;                  /* $2027 the save slot in use; negative none */
    uint8_t stage_field_80;             /* $2080 cleared on entering a stage */
    uint8_t stage;                      /* $2081 the stage; bit 7 secret; bit 6 asks for a restart */
    uint8_t stage_field_82;             /* $2082 cleared on entering a stage */
    uint8_t stage_field_83;             /* $2083 read on entering stage hex 85 */
    uint8_t clear_kind;                 /* $2084 how a cleared stage plays out, 1 to 4 */
    uint8_t stage_field_85;             /* $2085 cleared on entering a stage */
    uint8_t stage_field_86;             /* $2086 the stage overlay's byte copied to stage_field_83 */
    uint8_t stage_field_87;             /* $2087 the blend row byte the stage overlay stores */
    uint8_t fall_step;                  /* $2088 the step of the player's fall after death */
    uint8_t stage_field_89;             /* $2089 cleared on entering a stage */
    uint8_t stage_start;                /* $208A how the stage starts */
    uint8_t stage_field_8c;             /* $208C decides a secret stage's route at 5 or more */
    uint8_t stock;                      /* $208D the player's stock */
    uint8_t stage_flags_8e;             /* $208E set by the stage load; bits 3 and 4 keep the CD playing */
    uint8_t stage_field_8f;             /* $208F cleared on entering a stage */
    uint8_t stage_field_90;             /* $2090 cleared on entering a stage */
    uint8_t stage_field_91;             /* $2091 cleared on entering a stage */
    uint8_t stage_field_92;             /* $2092 cleared on entering a stage */
    uint8_t stage_field_93;             /* $2093 cleared with the score */
    uint8_t hearts;                     /* $2094 hearts, BCD; set when the player starts */
    uint8_t stage_field_95;             /* $2095 set to 5 on entering a stage */
    uint8_t score_add[2];               /* $2096 (2) score to add to the save, BCD, low first */
    uint8_t player_health;              /* $2098 the player's health */
    uint8_t stage_field_99;             /* $2099 cleared on entering a stage */
    uint8_t character;                  /* $209F which character plays */
    uint8_t character_loaded;           /* $20A0 whose scene is loaded; hex FF none */
    uint8_t stage_requested;            /* $20A1 the stage as it was asked for */
    uint8_t stage_field_a3;             /* $20A3 goes to stage_field_83 after a screen */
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
    uint8_t raster_marks[RASTER_MARKS]; /* $3F8F (11) one byte per band for the marked raster effects */
    uint8_t saved_colours_lo[16];       /* $3C60 (16) sprite colours a raster effect keeps */
    uint8_t saved_colours_hi[16];       /* $3C70 (16) */

    /* -- scroll and camera (system/scroll, camera) -- */
    uint8_t scroll_x_frac[SCROLL_ENTRIES]; /* $3E00 (8) the scroll the game sets, by entry */
    uint8_t scroll_x_lo[SCROLL_ENTRIES];   /* $3E08 (8) */
    uint8_t scroll_x_hi[SCROLL_ENTRIES];   /* $3E10 (8) */
    uint8_t scroll_y_frac[SCROLL_ENTRIES]; /* $3E18 (8) */
    uint8_t scroll_y_lo[SCROLL_ENTRIES];   /* $3E20 (8) */
    uint8_t scroll_y_hi[SCROLL_ENTRIES];   /* $3E28 (8) */
    uint8_t band_first[SCROLL_BANDS];      /* $3E30 (9) the first of the six scroll bytes, by band */
    uint8_t band_bgx_lo[SCROLL_BANDS];     /* $3E39 (9) background X by raster band */
    uint8_t band_bgx_hi[SCROLL_BANDS];     /* $3E42 (9) */
    uint8_t band_fourth[SCROLL_BANDS];     /* $3E4B (9) the fourth of the six scroll bytes, by band */
    uint8_t band_bgy_lo[SCROLL_BANDS];     /* $3E54 (9) background Y by raster band */
    uint8_t band_bgy_hi[SCROLL_BANDS];     /* $3E5D (9) */
    uint8_t column_blocks[SCROLL_ENTRIES]; /* $3E66 (8) a layer entry's column: bits 0 to 6 the blocks a column draws */
    uint8_t step_y_lo[SCROLL_ENTRIES];     /* $3E6E (8) this frame's scroll along Y, by entry */
    uint8_t step_y_hi[SCROLL_ENTRIES];     /* $3E76 (8) */
    uint8_t step_x_lo[SCROLL_ENTRIES];     /* $3E7E (8) */
    uint8_t step_x_hi[SCROLL_ENTRIES];     /* $3E86 (8) */
    uint8_t y_hi_screen[SCROLL_ENTRIES];   /* $3E8E (8) scroll Y high of the level position */
    uint8_t x_hi_screen[SCROLL_ENTRIES];   /* $3E96 (8) */
    uint8_t speed_x[SCROLL_ENTRIES];       /* $3E9E (8) scroll speed along X this frame */
    uint8_t speed_y[SCROLL_ENTRIES];       /* $3EA6 (8) */
    uint8_t camera_screen_byte;         /* $3EAE the level map's byte for the screen layer entry 0 has reached */
    uint8_t camera_mode;                /* $3EB6 index of the section's camera mode */
    uint16_t level_y_word;              /* $3EB8 (2) the level's Y word, low byte first; also the water line wanted */
    uint8_t scroll_y_offset;            /* $3EBB fixed Y offset of a horizontal level */
    uint8_t water_line;                 /* $3EBC the water line this frame */
    uint8_t camera_wave_phase;          /* $3EBD the phase of the water camera's wave */
    uint8_t scroll_x_min_hi;            /* $3EBE the scroll's start along X */
    uint16_t scroll_x_max;              /* $3EC6 (2) the scroll's limit along X, high byte first */
    uint8_t scroll_y_min_hi;            /* $3ECE the scroll's start along Y */
    uint16_t scroll_y_max;              /* $3ED6 (2) the scroll's limit along Y, high byte first */
    uint8_t band_y_frac_step[8];        /* $3EE6 (8) by band: the scroll's Y fraction less the band's */

    /* -- level stream, terrain and hits (system/level, object/terrain) -- */
    uint16_t level_stream;              /* $26D0 (2) the object stream's position, low byte first */
    uint8_t level_axis;                 /* $26D2 1: the level runs vertically; 2: its height is fixed */
    uint8_t event_flags[32];            /* $26D3 (32) bit set of events the save remembers */
    uint8_t tile_hit[4];                /* $26F3 (4) attributes of the columns a terrain lookup read */
    uint8_t tile_depth_x[4];            /* $26F7 (4) pixels into a wall per column */
    uint8_t tile_depth_y[4];            /* $26FB (4) pixels into a floor per column */
    uint16_t stream_count;              /* $26FF (2) the stream walk's count, high byte first */
    uint16_t stream_step;               /* $2701 (2) the stream walk's step, low byte first */
    uint8_t object_cue_index;           /* $270F counts 0 to 9: the cue the object loop starts every fourth wave tick */
    HitboxPos hitbox_pos;               /* $2710 (48) */
    uint8_t hit_attack_flags;           /* $2740 bits 0 and 1 mark the player attacks that hit objects this frame */
    uint8_t stage_flash_active;         /* $2741 1 while the screen flash object runs */
    uint8_t field_2742;                 /* $2742 a stage overlay byte; the boss gauge's value in the boss stages */
    uint8_t stage_door_held;            /* $2743 1 while the stage holds its doors shut */
    uint8_t level_full_walk;            /* $2744 set during a whole-screen stream walk */
    uint8_t hit_store_gate;             /* $2745 nonzero keeps the first object from taking the hitter's bytes; the boss bar's length in the 152D programs */
    uint8_t hit_store_gate_b;           /* $2748 as hit_store_gate in the 152D programs */
    uint8_t stage_hit_report[4];        /* $3BEB (4) the stage overlay's hit report */
    uint8_t stage_mask_buffer[128];     /* $3B40 (128) the stage overlay's mask routines work in place */
    uint8_t stage_vram_buffer[256];     /* $3D00 (256) the stage overlay's VRAM copy buffer */

    /* -- the player (object/richter*, maria*, player_*) -- */
    uint8_t pad_held;                   /* $20C0 the pad as the player reads it */
    uint8_t pad_pressed;                /* $20C1 the pad's new presses */
    uint8_t pad_previous;               /* $20C2 the pad before a forced input */
    uint8_t player_field_c4;            /* $20C4 cleared on starting to climb */
    uint8_t player_field_c6;            /* $20C6 cleared on a knock-back or a jump */
    uint8_t player_push;                /* $20C9 what pushes the player this frame */
    uint8_t player_field_ca;            /* $20CA read by the floor check; its sign says a push does not lift the player */
    uint8_t player_push_depth;          /* $20CB how deep a push counts as a wall */
    uint16_t push_x;                    /* $20CC (2) push along X, low byte first */
    uint16_t push_y;                    /* $20CE (2) push along Y, low byte first */
    uint8_t crash_kind;                 /* $20D0 her item crash's kind less hex 0D */
    uint8_t crash_phase;                /* $20D1 her item crash's phase */
    uint8_t crash_field_d2;             /* $20D2 cleared when her item crash starts; the crash's phases wait on it */
    uint8_t player_field_d3;            /* $20D3 cleared with the player's pad overrides */
    uint8_t column_hit[5];              /* $3BC3 (5) the attribute each of the five columns read */
    uint8_t column_row[5];              /* $3BC8 (5) how far into its tile each column read */
    uint8_t column_x[5];                /* $3BCD (5) the pixel across its tile each column read */
    uint8_t climb_reach;                /* $3BD2 how far across he has to go to the edge of the ledge he climbs */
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
    uint8_t feet_on_mark;               /* $3BE4 1 when one of her three columns 4 rows below her reads bit 2 */
    uint8_t slow_timer_lo;              /* $3BE8 low byte of the timer a hit sets while it slows the scroll */
    uint8_t slow_timer_hi;              /* $3BE9 high byte */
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
    uint16_t continues;                 /* $3F41 (2) continues used, BCD, low byte first */
    uint8_t stages_reached[SAVE_STAGE_BYTES]; /* $3F43 (10) stage bits by character */
    uint8_t stages_visited[SAVE_STAGE_BYTES]; /* $3F4D (10) the stages visited, bits by character */
    uint8_t continue_choice;            /* $3F24 what the continue screen chose */

    /* -- objects (object/) -- */
    Object objects[OBJECT_SLOTS];       /* $2750 each field a column of OBJECT_SLOTS bytes */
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

#endif
