#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int vx, vy, y, left, kind, animation, frame, timer, step;
} JumpResult;
typedef struct {
    unsigned random, wait, state, mask;
} SpawnResult;
typedef struct {
    unsigned kind, state, frame, timer, step, invulnerable, marked, piece, piece_y, piece_kind;
} BreakResult;
JumpResult reference_jump(int left, int held, int y);
JumpResult reference_control(int held,int attack);
unsigned reference_pad(unsigned held);
JumpResult reference_player_tick(void);
void reference_animation(unsigned number);
SpawnResult reference_spawn(SpawnResult before, int speed);
void reference_light_start(unsigned kind,unsigned argument, unsigned flags);
BreakResult reference_light_tick(unsigned hit, unsigned occupied);
typedef struct { int x,y,vx,vy,state,phase,frame,timer,step,dx,dy,w,h,alive; } WalkerResult;
void reference_walker_start(int x,int y,unsigned arg, unsigned char (*terrain)(int,int));
WalkerResult reference_walker_tick(int x,int y,int hit);
typedef struct { int x,y,vx,vy,state,frame,timer,step,bounces,count,alive; } BlockResult;
BlockResult reference_block_tick(int hit);
typedef struct { int x,y,vx,vy,state,frame,timer,angle,delay,taken,hearts,alive,kind,score,add,stock,picture,item,first_use; } PickupResult;
void reference_item_start(int held,int left);
void reference_score_start(int score,int add,int stock);
void reference_pickup_start(int kind,int x,int y,int hearts,unsigned char (*terrain)(int,int));
PickupResult reference_pickup_tick(int dx,int dy);
typedef struct { int y,vy,frame,step,timer,alive; } DebrisResult;
void reference_debris_start(unsigned kind);
DebrisResult reference_debris_tick(void);
typedef struct {int raw,depth,wall;} TerrainResult;
TerrainResult reference_terrain(int x,int feet,int left,int posture,unsigned char (*terrain)(int,int));
typedef struct {int px,py,vx;} MoveResult;
MoveResult reference_move(int px,int py,int vx,int vy,int posture,unsigned char (*terrain)(int,int));
typedef struct {int px,py,state,phase,left,animation,frame,timer,step,reach,turn;} ClimbResult;
ClimbResult reference_climb(int x,int feet,int left,int held,unsigned char (*terrain)(int,int));
typedef struct {int x,left,state,phase,frame,whip,hitbox,feet;} GroundResult;
void reference_ground_start(unsigned char (*terrain)(int,int));
GroundResult reference_ground(unsigned held);
typedef struct {unsigned active,frame,attr,box,step,timer,player_timer,struck,spark,sx,sy;} WhipResult;
WhipResult reference_whip(int tick,int state,int left,int pressed,int hit);
typedef struct {int px,py,vx,vy,state,phase,frame,left,script,box;} HiddenResult;
HiddenResult reference_hidden(int tick,int x,int player,unsigned arg,unsigned char (*terrain)(int,int));
HiddenResult reference_fragment(int n);
typedef struct {int px,py,vx,vy,state,phase,frame;} HurtResult;
HurtResult reference_hurt(int tick,int state,int phase,int left,int feet,unsigned char (*terrain)(int,int));
typedef struct {unsigned frame,timer,step,y,seed,flip,set;} PictureResult;
PictureResult reference_picture(unsigned tick,unsigned kind,unsigned arg,unsigned seed);
typedef struct {uint16_t rows[15][8]; unsigned writes,scripts;} WaterResult;
WaterResult reference_water(unsigned tick,unsigned camera);
uint32_t reference_random(uint32_t state);
#ifdef __cplusplus
}
#endif
