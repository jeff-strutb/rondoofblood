/*
 * maria_d4_tables.c: the readers of the tables of Maria's crash and item objects (maria_d4_tables.h), over the tables as the game
 * holds them (maria_d4_data.h, written by tools/tablegen/gen_maria_d4.c). An index past a table's domain is a fault
 * (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/maria_d4_data.h"
#include "data/maria_d4_tables.h"
#include "system/fault.h"

#define TABLE(type, name, field) \
    type name(unsigned index) \
    { \
        return maria_d4_data.field[fault_index(#name, #field, index, sizeof maria_d4_data.field / sizeof maria_d4_data.field[0])]; \
    }

TABLE(uint8_t, maria_crash0_piece_frame, crash0_piece_frames)
TABLE(uint8_t, maria_crash1_sound, crash1_sounds)
TABLE(uint8_t, maria_item3_angle, item3_angles)
TABLE(int8_t, maria_item3_turn, item3_turns)
TABLE(int8_t, maria_item6_wall_ahead, kind2_wall_ahead)
TABLE(uint8_t, maria_piece_facing, piece_facings)
TABLE(int16_t, maria_piece_vy, piece_vy)
TABLE(uint8_t, maria_piece_speed_entry, piece_vx)
TABLE(uint8_t, maria_item8_timer, item8_timers)
TABLE(uint8_t, maria_item8_angle, item8_angles)
TABLE(uint8_t, maria_item8_animation, item8_animations)
TABLE(int16_t, maria_piece_speed_x, piece_speeds_x)
TABLE(uint16_t, maria_crash1_side, crash1_sides)
TABLE(MariaCrash0PiecePlace, maria_crash0_piece_place, crash0_piece_places)
