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
int reference_drop(int x,int feet,unsigned char (*terrain)(int,int));
ClimbResult reference_mark(int x,int feet,int left,int held,int strike,unsigned char (*terrain)(int,int));
ClimbResult reference_climb(int x,int feet,int left,int held,unsigned char (*terrain)(int,int));
typedef struct {int x,left,state,phase,frame,whip,hitbox,feet,px,py,vx,vy;} GroundResult;
void reference_ground_start(unsigned char (*terrain)(int,int));
GroundResult reference_ground(unsigned held);
typedef struct {unsigned active,frame,attr,box,step,timer,player_timer,struck,spark,sx,sy;} WhipResult;
WhipResult reference_whip(int tick,int state,int left,int pressed,int hit);
typedef struct {int px,py,vx,vy,state,phase,frame,left,script,box;} HiddenResult;
HiddenResult reference_hidden(int tick,int x,int player,unsigned arg,unsigned char (*terrain)(int,int));
HiddenResult reference_fragment(int n);
typedef struct {int px,py,vx,vy,state,phase,frame;} HurtResult;
HurtResult reference_hurt_mark(int x,int feet,int left,int held,unsigned char (*terrain)(int,int));
HurtResult reference_hurt(int kind,int tick,int state,int phase,int left,int feet,unsigned char (*terrain)(int,int));
typedef struct {int reward,delay,mask,first,last,vx[6],vy[6],frame[6];} WallResult;
typedef struct { int x,y,vx,vy,left,frame,step,timer; } FlightResult;
FlightResult reference_flight(int tick,int camera,int player,int left);
unsigned reference_roll(const uint8_t* bytes,int x,int player,unsigned animation,unsigned timer);
int reference_emitter(int tick,int occupied,int available);
typedef struct {int x,y,state,phase,frame,step,timer,base,dx,dy,w,h,shots,drops; unsigned random;} SerpentResult;
SerpentResult reference_serpent(int tick,int distance,int hit,unsigned seed);
typedef struct { int x,y,vx,vy,state,frame,timer,step; } SpitResult;
SpitResult reference_chain_shot(int tick,int index,int left,unsigned seed,unsigned char (*terrain)(int,int));
SpitResult reference_spit(int tick,int row,unsigned char (*terrain)(int,int));
typedef struct { int hp,dead,flash,pause,immunity,score; } EnemyHitResult;
typedef struct { int kind,flash,pause,frame,score; } FlightHitResult;
typedef struct { int x,y,vx,frame,step,timer,push,speed,depth,wall,shed,broken; } RaftResult;
typedef struct { int x,y,vx,vy,frame,alive; } PlankResult;
PlankResult reference_plank(int tick,int index);
typedef struct { int kind,x,y,frame,step,timer,dx,dy,w,h,left; } SegmentResult;
typedef struct { SegmentResult parts[8]; int action,hp,pause,flash,score,drop; } ChainResult;
typedef struct { int state,phase,x,y,frame,step,timer,hp,drip,splash,ex,ey; unsigned random; } HeadResult;
typedef struct { int alive,x,y,vx,vy,frame,timer,step,fading; unsigned random; } MoteResult;
unsigned reference_particles(int tick,int arg,int speed,MoteResult* parts);
MoteResult reference_mote(int tick,int arg,int speed,unsigned seed,int available);
HeadResult reference_head(int tick,int x,int y,int attack,int strike,int available);
ChainResult reference_chain(int tick,int player,int strike);
RaftResult reference_raft(int tick,int x,int y,int vx,int vy,int column,int scrolling,int available);
FlightHitResult reference_flight_hit(int tick,int kind);
EnemyHitResult reference_enemy_hit(int tick,int struck,int kind);
typedef struct {int x,y,vx,vy,state,phase,left,frame,step,timer,dx,dy,w,h,script;} BigResult;
BigResult reference_big(int tick,int x,int speed,int left,int air,int attack,int down,unsigned char (*terrain)(int,int));
typedef struct {int x,y,vx,vy,frame,kind,puff;} RemainsResult;
RemainsResult reference_remains(int tick,int piece,int left,unsigned char (*terrain)(int,int));
typedef struct {int x,y,script,mask,kind,chips,delay;} PassageResult;
PassageResult reference_passage(unsigned argument,int pass);
typedef struct {int frame,step,timer,forced,x,y;} SecretResult;
SecretResult reference_secret(int tick,int x,int y,int pressed);
typedef struct { int timer,recovery,hit,script,item; } PotionResult;
PotionResult reference_potion(int tick,int phase,unsigned char (*terrain)(int,int));
int reference_life(int stock);
int reference_meat(int health);
WallResult reference_wall(unsigned argument);
typedef struct {unsigned frame,timer,step,y,seed,flip,set;} PictureResult;
PictureResult reference_picture(unsigned tick,unsigned kind,unsigned arg,unsigned seed);
typedef struct {uint16_t rows[15][8]; unsigned writes,scripts;} WaterResult;
WaterResult reference_water(unsigned tick,unsigned camera);
uint32_t reference_random(uint32_t state);
#ifdef __cplusplus
}
#endif
