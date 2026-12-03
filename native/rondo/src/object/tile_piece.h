/*
 * tile_piece.h: the tile piece that bursts into debris when broken (kind $17 of stages 6 and 7; tile_piece_debris.c). Stage 2's piece,
 * which throws pieces instead, is stage2_kind_17 (stage2.h).
 */
#ifndef RONDO_OBJECT_TILE_PIECE_H
#define RONDO_OBJECT_TILE_PIECE_H

void tile_piece_with_debris(unsigned slot);

#endif
