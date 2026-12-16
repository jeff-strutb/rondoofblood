#include "reference.h"
#include <stdlib.h>
#include <stdio.h>
#include "player/player_internal.h"
#include "player/player_state.h"
#include "object/stage2_a.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "system/fault.h"

// The test executable alone links the original routines. An invalid
// table read must fail the comparison instead of falling back to index 0.
void fault(const char* where,const char* what,unsigned i,unsigned limit) {
    fprintf(stderr,"%s %s %u/%u\n",where,what,i,limit);
    abort();
}
unsigned fault_index(const char* where,const char* what,unsigned i,unsigned limit) {
    if(i>=limit) fault(where,what,i,limit);
    return i;
}
static JumpResult snapshot(void) {
    Object* o=richter();
    return (JumpResult){o->vx,o->vy,object_px_y(o),o->facing_left,g.jump_kind,
                        o->animation,o->frame,ANIMATION_TIMER(o),ANIMATION_AT(o)};
}
JumpResult reference_jump(int left,int held,int y) {
    g=(State){0};
    richter()->facing_left=left;
    object_set_px_y(richter(),y);
    g.pad_held=held;
    player_to_air();
    return snapshot();
}
void reference_animation(unsigned number) { player_animation_set(number); }
JumpResult reference_player_tick(void) {
    player_animation_tick();
    player_fall_gravity();
    return snapshot();
}
uint32_t reference_random(uint32_t state) {
    next_random(&state);
    return state;
}
SpawnResult reference_spawn(SpawnResult before,int speed) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    Object* o=&g.objects[16];
    o->kind=0x21;
    o->state=before.state;
    stage2_a_set_wait(o,before.wait);
    g.random=before.random;
    g.speed_x[0]=speed;
    for(unsigned i=0;i<6;++i) g.objects[0x30+i].kind=(before.mask>>i)&1;
    stage2_kind_21(16);
    unsigned mask=0;
    for(unsigned i=0;i<6;++i) if(g.objects[0x30+i].kind) mask|=1u<<i;
    return (SpawnResult){g.random,stage2_a_wait(o),o->state,mask};
}
void reference_light_start(unsigned kind,unsigned argument,unsigned flags) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    Object* o=&g.objects[32];
    o->kind=kind; o->start_arg=argument; o->event_id=4; o->scroll_band=flags;
    object_set_px_y(o,160);
}
BreakResult reference_light_tick(unsigned hit,unsigned occupied) {
    Object* o=&g.objects[32];
    o->hit_taken=hit;
    for(unsigned i=0;i<4;++i) g.objects[0x50+i].kind=(occupied>>i)&1;
    switch(o->kind) {
    case 0x81: item_step_release_on_hit(32); break;
    case 0xb0: stage2_kind_30(32); break;
    case 0xb1: stage2_kind_31(32); break;
    default: abort();
    }
    unsigned piece=0, y=0;
    for(unsigned i=0;i<4;++i) if(g.objects[0x50+i].kind>=0x9b) {
        piece=0x50+i; y=object_px_y(&g.objects[piece]);
    }
    return (BreakResult){o->kind,o->state,o->frame,o->anim_timer,o->anim_step,o->invuln_timer,
        !!(g.event_flags[0]&16),piece,y,piece ? g.objects[piece].kind : 0};
}

#include "player/player_air.h"
#include "system/pad.h"
JumpResult reference_control(int held,int attack) {
    g.pad_held=held;
    richter()->substate=attack;
    if (!g.air_turn_count) player_air_control();
    return snapshot();
}
unsigned reference_pad(unsigned held) {
    npce_input in={0};
    in.controller[0].on=1;
    if(held&1) in.controller[0].buttons|=NPCE_CTL_EAST;
    if(held&2) in.controller[0].buttons|=NPCE_CTL_SOUTH;
    pad_read(&in);
    player_read_pad();
    return g.pad_pressed;
}

#include "player/player_terrain.h"
#include "system/tile_script.h"
#include "audio/audio.h"
static unsigned char (*terrain_at)(int,int);
TerrainPoint stage_tile_read(uint16_t x,uint16_t y) {
    return (TerrainPoint){terrain_at((int16_t)x,(int16_t)y),x&7,y&7};
}
static int script_item;
void draw_tile_script(const Object* writer,uint8_t item,uint8_t group) {
    if (group!=0 || (writer->kind!=0x22 && writer->kind!=0x17 && writer->kind!=0x4e && writer->kind!=0xc2)) abort();
    script_item=item;
}
void sound_play(uint8_t command) {
    switch (command) {
    case 2: case 3: case 0x0b: case 0x0c: case 0x0d:
    case 0x10: case 0x13: case 0x15: case 0x19: case 0x1a: case 0x1f:
    case 0x25: case 0x2c: case 0x31: case 0x32: case 0x3b:
    case 0x52: case 0x62: case 0x63:
    case 0x7c: case 0x7d: case 0x7e: case 0x7f: case 0x80: case 0x81: case 0x82: case 0x83:
        return;
    default: fprintf(stderr,"sound %x\n",command); abort();
    }
}
void reference_walker_start(int x,int y,unsigned arg,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    terrain_at=terrain;
    Object* o=&g.objects[0x30];
    o->x=x*256; o->y=y*256; o->kind=0x22; o->start_arg=arg;
}
WalkerResult reference_walker_tick(int x,int y,int hit) {
    Object* o=&g.objects[0x30];
    g.objects[0].x=x*256; g.objects[0].y=y*256;
    if(hit) o->hit_status|=128;
    stage2_kind_22(0x30);
    return (WalkerResult){o->x,o->y,o->vx,o->vy,o->state,o->substate,o->frame,
        o->anim_timer,o->anim_step,o->hitbox_dx,o->hitbox_dy,o->hitbox_half_w,o->hitbox_half_h,o->kind!=0};
}

#include "object/stage2_a_walker_own.h"
BlockResult reference_block_tick(int hit) {
    Object* o=&g.objects[0x31];
    if (!o->kind) return (BlockResult){0};
    if (hit) o->hit_status|=128;
    stage2_kind_32(0x31);
    const BouncingBlock* block=OBJECT_OWN(BouncingBlock,o);
    return (BlockResult){o->x,o->y,o->vx,o->vy,o->state,o->frame,
        o->anim_timer,o->anim_step,block->bounces,block->count,o->kind!=0};
}

#include "object/item_views.h"
#include "object/stage2.h"
WallResult reference_wall(unsigned argument) {
    g=(State){0};
    g.stage.level=1;
    object_tables_select(OBJECT_TABLES_STAGE2);
    Object* o=&g.objects[0x48];
    o->kind=0x17;
    o->start_arg=argument;
    o->x=o->y=128*256;
    WallResult result={0};
    stage2_kind_17(0x48);
    result.first=script_item;
    o->hit_taken=5;
    stage2_kind_17(0x48);
    result.last=script_item;
    result.reward=o->kind;
    result.delay=o->invuln_timer;
    result.mask=g.pieces_broken;
    for (unsigned i=0;i<OBJECT_SLOTS;++i) if (g.objects[i].kind==0x9a) {
        Object* child=&g.objects[i];
        unsigned row=THROWN_ROW(child);
        if (row>=6) abort();
        item_start_thrown(i);
        result.vx[row]=child->vx;
        result.vy[row]=child->vy;
        result.frame[row]=child->frame;
    }
    return result;
}
void stock_blend(void) {}
void score_add_blend(void) {} // Palette changes are outside the pickup comparison.
static HitHandler pickup_handler(uint8_t kind) {
    if (kind!=1) abort();
    return hit_store_handler;
}
void reference_pickup_start(int kind,int x,int y,int hearts,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    terrain_at=terrain;
    Object* o=&g.objects[0x30];
    o->kind=kind; o->x=x*256; o->y=y*256; o->invuln_timer=16;
    g.hearts=hearts; g.stock=3;
    hit_test_all(pickup_handler);
}
PickupResult reference_pickup_tick(int dx,int dy) {
    Object* o=&g.objects[0x30];
    if (o->kind==0x83) item_hurt_check_then_jump_by_state(0x30,item_collect_hearts);
    else if (o->kind==0x9f) item_score_marker(0x30);
    else if (o->kind>=0x8c) item_run_state(0x30,item_change_kind_from_table,NULL);
    else item_run_state(0x30,o->kind==0x84 ? item_collect_hearts : item_collect_score,NULL);
    Object* player=&g.objects[0];
    player->hitbox_on=1; HIT_KIND(player)=1;
    player->hitbox_half_w=8; player->hitbox_half_h=20;
    player->x=o->x+dx*256; player->y=o->y+dy*256;
    hit_test_all(pickup_handler);
    return (PickupResult){o->x,o->y,o->vx,o->vy,o->state,o->frame,ITEM_TIMER(o),
        item_angle(o),o->invuln_timer,o->hit_taken,g.hearts,o->kind!=0,o->kind,g.score,g.score_add,g.stock,ITEM_FRAME(o),g.item_in_hand,g.item_first_use};
}

void reference_debris_start(unsigned kind) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    g.objects[0x50].kind=kind;
    object_set_px_y(&g.objects[0x50],160);
}
DebrisResult reference_debris_tick(void) {
    Object* o=&g.objects[0x50];
    object_kind_debris(0x50);
    return (DebrisResult){o->y,o->vy,o->frame,o->anim_step,o->anim_timer,o->kind!=0};
}

void reference_score_start(int score,int add,int stock) { g.score=score; g.score_add=add; g.stock=stock; }

void reference_item_start(int held,int left) { g.item_in_hand=held; g.objects[0].facing_left=left; }

TerrainResult reference_terrain(int x,int feet,int left,int posture,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    terrain_at=terrain;
    Object* o=richter();
    o->x=x*256; o->y=(feet-22)*256;
    o->facing_left=left;
    o->state=posture==2 ? STATE_AIR : posture==1 ? STATE_CROUCH : STATE_STAND;
    PlayerWallProbe side=player_wall(left);
    player_read_columns();
    uint8_t column=0;
    int raw=player_floor_check(&column) ? g.column_row[column] : -1;
    int depth=player_floor() ? feet-22-object_px_y(o) : -1;
    return (TerrainResult){raw,depth,side.wall ? side.depth : -1};
}

#include "player/player_camera_internal.h"
PlayerWallProbe maria_wall(uint8_t side) { abort(); }
bool maria_floor(void) { abort(); }
MoveResult reference_move(int px,int py,int vx,int vy,int posture,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    terrain_at=terrain;
    Object* o=richter();
    o->x=px; o->y=py-22*256;
    o->state=posture==2 ? STATE_AIR : posture==1 ? STATE_FALL : STATE_STAND;
    o->vx=vx; o->vy=vy;
    player_move_y_if_moving();
    if ((vx<0 && !player_wall_left()) || (vx>0 && !player_wall_right()))
        object_apply_velocity_x(0);
    return (MoveResult){o->x,o->y+22*256,o->vx};
}

#include "player/player_air.h"
int reference_drop(int x,int feet,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    terrain_at=terrain;
    richter()->x=x*256;
    richter()->y=(feet-22)*256;
    return player_ladder_check();
}

ClimbResult reference_mark(int x,int feet,int left,int held,int strike,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    terrain_at=terrain;
    Object* o=richter();
    o->x=x*256+128; o->y=(feet-22)*256+64; o->facing_left=left;
    o->state=3;
    SUBSTATE(o)=strike;
    o->animation=strike ? 11 : 1;
    ANIMATION_TIMER(o)=3;
    g.pad_held=held;
    player_read_columns();
    uint8_t row=0;
    if (player_on_marked_floor()) player_land_on_marked();
    else if (player_on_marked_under_feet(&row)) player_land_on_marked_feet(row);
    return (ClimbResult){o->x,o->y+22*256,o->state,SUBSTATE(o),o->facing_left,
        o->animation,o->frame,ANIMATION_TIMER(o),ANIMATION_AT(o),0,0};
}

ClimbResult reference_climb(int x,int feet,int left,int held,unsigned char (*terrain)(int,int)) {
    Object* o;
    if (terrain) {
        g=(State){0};
        terrain_at=terrain;
        o=richter();
        o->x=x*256; o->y=(feet-22)*256; o->facing_left=left;
        player_stand();
        g.pad_held=held;
        player_read_columns();
        Ledge ledge=player_ledge_check();
        if (ledge.kind!=LEDGE_NONE) player_climb_start(&ledge);
    } else {
        o=richter();
        g.pad_pressed=(held&~g.pad_held)|g.forced_press_b;
        g.pad_held=held;
        if (o->state==5 || o->state==6) player_state_climb_low();
        else if (o->state==7 || o->state==8) player_state_climb_high();
        else abort();
        object_apply_velocity(0);
    }
    return (ClimbResult){o->x,o->y+22*256,o->state,SUBSTATE(o),o->facing_left,
        o->animation,o->frame,ANIMATION_TIMER(o),ANIMATION_AT(o),g.climb_reach,g.climb_turn_count};
}

#include "system/channels.h"
// Pose uploads are checked separately by the renderer.
void list_channel_start(uint8_t channel,ListChannelKind kind,uint8_t list) { if(channel!=7 || kind!=LIST_KIND_ONCE) abort(); }
#include "video/video.h"
static WaterResult water;
static int drawing_water;
static int testing_potion,potion_script;
void script_slot_start(uint8_t slot,uint8_t kind,uint8_t script) {
    if (testing_potion && slot==7 && kind==1) { potion_script=script; return; }
    if (!drawing_water || kind!=4 || slot!=8+water.scripts || !(script&128)) abort();
    ++water.scripts;
}
uint16_t tile_word(unsigned tile,unsigned word) {
    if (!drawing_water || tile<0x180 || tile>=0x18f || word>=8) abort();
    return water.rows[tile-0x180][word];
}
void tile_words_put(unsigned tile,unsigned word,const uint16_t *words,unsigned count) {
    if (!drawing_water || tile!=0x180+water.writes || tile>=0x18f || word || count!=8) abort();
    for (unsigned i=0;i<count;++i) water.rows[tile-0x180][i]=words[i];
    ++water.writes;
}

void reference_ground_start(unsigned char (*terrain)(int,int)) {
    g=(State){0}; terrain_at=terrain;
    richter()->x=152*256; richter()->y=178*256;
    player_stand();
}
#include "player/player_objects_internal.h"
GroundResult reference_ground(unsigned held) {
    npce_input in={0};
    in.controller[0].on=1;
    if(held&1) in.controller[0].buttons|=NPCE_CTL_EAST;
    if(held&2) in.controller[0].buttons|=NPCE_CTL_SOUTH;
    if(held&16) in.controller[0].buttons|=NPCE_CTL_UP;
    if(held&32) in.controller[0].buttons|=NPCE_CTL_RIGHT;
    if(held&64) in.controller[0].buttons|=NPCE_CTL_DOWN;
    if(held&128) in.controller[0].buttons|=NPCE_CTL_LEFT;
    pad_read(&in);
    Object* o=richter();
    player_frame();
    player_move_y_if_moving();
    if ((o->vx<0 && !player_wall_left()) || (o->vx>0 && !player_wall_right()))
        object_apply_velocity_x(0);
    if (g.objects[3].kind) player_whip_frame(3);
    return (GroundResult){object_px_x(o),o->facing_left,o->state,SUBSTATE(o),o->frame,g.objects[3].frame,g.objects[3].hitbox_on,object_px_y(o)+22,o->x,o->y+22*256,o->vx,o->vy};
}

WhipResult reference_whip(int tick,int state,int left,int pressed,int hit) {
    if (!tick) {
        g=(State){0};
        player_set_state(state,1);
        richter()->facing_left=left;
        richter()->y=120*256;
        g.objects[3].kind=1;
    }
    if (hit) {
        g.stage_hit_report[0]=161; g.stage_hit_report[1]=145;
        g.stage_hit_report[2]=126; g.stage_hit_report[3]=110;
        g.objects[16].hitbox_on=2;
        HIT_BY_SLOT(&g.objects[3])=16;
    }
    g.pad_pressed=pressed;
    player_whip_frame(3);
    Object* o=&g.objects[3];
    Object* spark=&g.objects[4];
    if (spark->kind) player_kind22_frame(4);
    return (WhipResult){o->kind,o->frame,o->sprite_attr,o->hitbox_on,
        ANIMATION_AT(o),ANIMATION_TIMER(o),ANIMATION_TIMER(richter()),g.whip_struck,spark->frame,object_px_x(spark),object_px_y(spark)};
}

HiddenResult reference_hidden(int tick,int x,int player,unsigned arg,unsigned char (*terrain)(int,int)) {
    if (!tick) {
        g=(State){0};
        terrain_at=terrain;
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[16].kind=0x22;
        g.objects[16].start_arg=arg;
        g.objects[16].y=80*256;
    }
    Object* o=&g.objects[16];
    if (o->state==0 || (o->state==4 && o->substate<2)) o->x=x*256;
    g.objects[0].x=player*256;
    g.objects[0].y=178*256;
    script_item=-1;
    stage2_kind_22(16);
    return (HiddenResult){o->x,o->y,o->vx,o->vy,o->state,o->substate,o->frame,o->facing_left,
        script_item,o->hitbox_on};
}
HiddenResult reference_fragment(int n) {
    Object* o=&g.objects[0x30+n];
    stage2_kind_33(0x30+n);
    return (HiddenResult){o->x,o->y,o->vx,o->vy,o->state,o->substate,o->frame,o->facing_left,
        PIECE_NUMBER(o),o->hitbox_on};
}

HurtResult reference_hurt_mark(int x,int feet,int left,int held,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    terrain_at=terrain;
    Object* o=richter();
    o->x=x*256+128; o->y=(feet-22)*256+64; o->facing_left=left;
    o->vy=256;
    player_set_state(STATE_HURT,2);
    g.pad_held=held;
    player_state_hurt();
    return (HurtResult){o->x,o->y+22*256,o->vx,o->vy,o->state,SUBSTATE(o),o->frame};
}
HurtResult reference_hurt(int kind,int tick,int state,int phase,int left,int feet,unsigned char (*terrain)(int,int)) {
    Object* o=richter();
    if (!tick) {
        g=(State){0}; terrain_at=terrain;
        o->x=(kind==3 ? (left ? 40 : 216) : 152)*256; o->y=(feet-22)*256;
        o->hit_taken=kind;
        HIT_BY_SLOT(o)=16;
        g.objects[16].x=o->x+(left ? -12 : 12)*256;
        player_set_state(STATE_HURT,0);
        STATE_BEFORE_HIT(o)=state;
        STEP_BEFORE_HIT(o)=phase;
    }
    if (o->state==STATE_HURT) player_state_hurt();
    else if (o->state==STATE_LAND_CROUCH) player_state_land_crouch();
    else abort();
    player_move_y_if_moving();
    if ((o->vx<0 && !player_wall_left()) || (o->vx>0 && !player_wall_right()))
        object_apply_velocity_x(0);
    return (HurtResult){o->x,o->y+22*256,o->vx,o->vy,o->state,SUBSTATE(o),o->frame};
}
void fade_and_stop_sound(void) { abort(); }

#include "object/stage2_b.h"
#include "object/stage2_c.h"
WaterResult reference_water(unsigned tick,unsigned camera) {
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[0x41].kind=0x34;
    }
    g.scroll_x[4]=camera<<8;
    g.wave_counter=tick;
    water=(WaterResult){0};
    drawing_water=1;
    stage2_kind_34(0x41);
    drawing_water=0;
    if (g.random || water.scripts!=2 || water.writes!=(tick ? 15 : 0)) abort();
    return water;
}
PictureResult reference_picture(unsigned tick,unsigned kind,unsigned arg,unsigned seed) {
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[32].kind=kind;
        g.objects[32].start_arg=arg;
        g.objects[32].y=124*256;
        g.random=seed;
    }
    if (kind==0x2d) stage2_kind_2d(32);
    else if (kind==0x3f) stage2_kind_3f(32);
    else stage2_kind_20(32);
    Object* o=&g.objects[32];
    return (PictureResult){o->frame,o->anim_timer,o->anim_step,o->y,g.random,o->sprite_flip,o->sprite_set};
}

unsigned reference_roll(const uint8_t* b,int x,int player,unsigned animation,unsigned timer) {
    g=(State){0};
    Object* s=g.objects;
    s[0].x=(uint16_t)player*256u; s[0x36].x=(uint16_t)x*256u;
    s[0].animation=animation; s[0].hurt_timer=timer;
    s[0x10].anim_step=b[0]; s[0x20].anim_timer=b[1]; s[0x11].y=b[2]*256;
    s[0x12].x=b[3]; s[0x13].y=b[4]*256; s[0x14].x=b[5]*256;
    s[0x15].kind=b[6]; s[0x16].kind=b[7]; s[0x17].x=b[8];
    s[0x30].y=b[9]*256; s[0x31].kind=b[10]; s[0x32].x=b[11]*256; s[0x33].y=b[12]*256;
    return object_player_distance_sum(0x36)&15;
}
int reference_emitter(int tick,int occupied,int available) {
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[0x12].kind=0x45;
    }
    object_first_enemy()->kind=occupied ? 0x24 : 0;
    for(unsigned i=0x30;i<0x40;++i) g.objects[i].kind=available ? 0 : 1;
    stage2_kind_45(0x12);
    return g.objects[0x30].kind==0x46;
}
FlightResult reference_flight(int tick,int camera,int player,int left) {
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[0x30].kind=0x46;
        g.x_hi_screen[0]=camera>>8;
        g.scroll_x[0]=camera*256;
        g.scroll_x_max=6*256;
        richter()->x=player*256;
        richter()->y=128*256;
        richter()->facing_left=left;
    }
    stage2_kind_46(0x30);
    Object* o=&g.objects[0x30];
    return (FlightResult){(int32_t)(o->x<<8)>>8,o->y,o->vx,o->vy,o->facing_left,o->frame,o->anim_step,o->anim_timer};
}

SerpentResult reference_serpent(int tick,int distance,int hit,unsigned seed) {
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.random=seed;
        g.objects[16].kind=0x24;
        g.objects[16].x=192*256;
        g.objects[16].y=128*256;
    }
    Object* o=&g.objects[16];
    richter()->x=o->x-distance*256;
    if (hit) o->hit_status|=128;
    g.wave_counter=tick;
    stage2_kind_24(16);
    if (g.objects[18].kind) stage2_kind_25(18);
    int shots=0,drops=0;
    for (unsigned i=0x30;i<0x57;++i) {
        if (g.objects[i].kind==0x43) ++shots;
        if (g.objects[i].kind==0x9e) ++drops;
        object_clear(i);
    }
    return (SerpentResult){o->x,o->y,o->state,o->substate,o->frame,o->anim_step,o->anim_timer,
        g.objects[18].frame,o->hitbox_dx,o->hitbox_dy,o->hitbox_half_w,o->hitbox_half_h,shots,drops,g.random};
}

SpitResult reference_spit(int tick,int row,unsigned char (*terrain)(int,int)) {
    Object* o=&g.objects[0x51];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        terrain_at=terrain;
        o->kind=0x43;
        o->start_arg=row;
        o->x=192*256; o->y=144*256;
    }
    stage2_kind_43(0x51);
    return (SpitResult){o->x,o->y,o->vx,o->vy,o->state,o->frame,o->anim_timer,o->anim_step};
}

FlightHitResult reference_flight_hit(int tick,int kind) {
    unsigned slot=kind==0x43 ? 0x51 : 0x30;
    Object* o=&g.objects[slot];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=kind;
        object_load_record(slot);
        o->hit_taken=5;
    }
    object_hit(slot,OBJECT_TABLES_STAGE2);
    if (o->hurt_timer) --o->hurt_timer;
    else object_kind_debris(slot);
    o->hit_taken=0;
    return (FlightHitResult){o->kind,o->sprite_attr==0x86,o->hurt_timer,o->frame,g.score};
}

EnemyHitResult reference_enemy_hit(int tick,int struck,int kind) {
    Object* o=&g.objects[16];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=kind;
        object_load_record(16);
    }
    object_hit(16,OBJECT_TABLES_STAGE2);
    if (o->hurt_timer) --o->hurt_timer;
    o->hit_taken=struck;
    if (o->invuln_timer) { o->hit_taken=0; --o->invuln_timer; }
    return (EnemyHitResult){(int8_t)o->health,!!(o->hit_status&128),o->sprite_attr==0x86,
        o->hurt_timer,o->invuln_timer,g.score};
}

BigResult reference_big(int tick,int x,int speed,int left,int air,int attack,int down,unsigned char (*terrain)(int,int)) {
    Object* o=&g.objects[0x18];
    if (!tick) {
        g=(State){0}; terrain_at=terrain;
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=0x4e; o->start_arg=0xcc;
        o->x=176*256; o->y=104*256;
    }
    npce_input input={0};
    input.controller[0].on=1;
    input.controller[0].buttons=down ? NPCE_CTL_DOWN : 0;
    pad_read(&input);
    richter()->x=x*256; richter()->vx=speed; richter()->state=air ? 3 : 0;
    richter()->facing_left=left;
    player_attack_object()->kind=attack;
    script_item=-1;
    stage2_kind_4e(0x18);
    return (BigResult){o->x,o->y,o->vx,o->vy,o->state,o->substate,o->facing_left,o->frame,
        o->anim_step,o->anim_timer,o->hitbox_dx,o->hitbox_dy,o->hitbox_half_w,o->hitbox_half_h,script_item};
}
RemainsResult reference_remains(int tick,int piece,int left,unsigned char (*terrain)(int,int)) {
    if (!tick) {
        g=(State){0}; terrain_at=terrain;
        object_tables_select(OBJECT_TABLES_STAGE2);
        Object* o=&g.objects[0x18];
        o->kind=0x4e; o->x=128*256; o->y=176*256; o->state=2; o->hit_status=128;
        richter()->x=(left ? 160 : 96)*256;
        stage2_kind_4e(0x18);
    }
    object_clear(0x32);
    stage2_kind_4f(0x30+piece);
    Object* part=&g.objects[0x30+piece];
    return (RemainsResult){part->x,part->y,part->vx,part->vy,part->frame,part->kind,g.objects[0x32].kind==0x50};
}
PassageResult reference_passage(unsigned argument,int pass) {
    Object* o=&g.objects[0x24];
    if (!pass) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=0xc2; o->start_arg=argument;
        o->x=o->y=128*256;
    }
    script_item=-1;
    o->hit_taken=pass ? 5 : 0;
    stage2_kind_42(0x24);
    int count=0;
    for (int i=0x30;i<0x40;++i) if (g.objects[i].kind==0x9a) {
        ++count;
        object_clear(i);
    }
    return (PassageResult){o->x,o->y,script_item,g.pieces_broken,o->kind,count,o->invuln_timer};
}
SecretResult reference_secret(int tick,int x,int y,int pressed) {
    Object* o=&g.objects[0x29];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=0x3c; o->x=32*256; o->y=128*256;
    }
    richter()->x=x*256; richter()->y=y*256;
    g.pad_pressed=pressed;
    stage2_kind_3c(0x29);
    return (SecretResult){o->frame,o->anim_step,o->anim_timer,PLAYER_PAD_FORCE_FRAMES(richter()),object_px_x(o),object_px_y(o)};
}

PotionResult reference_potion(int tick,int phase,unsigned char (*terrain)(int,int)) {
    if (!tick) {
        reference_ground_start(terrain);
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[0x30].kind=0x8a;
        stage1_item_effect(0x30);
    }
    g.wave_counter=tick+phase;
    testing_potion=1;
    potion_script=0;
    reference_ground(0);
    testing_potion=0;
    return (PotionResult){g.invincible_timer,HIT_TIMER(richter()),HIT_KIND(richter()),potion_script,g.objects[0x30].kind};
}

int reference_life(int stock) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    Object* o=&g.objects[0x48];
    o->kind=0x93;
    g.stock=stock;
    stage1_item_effect(0x48);
    return g.stock | (o->kind<<8) | (MARKER_VALUE(o)<<16) | (g.extra_life_taken<<24);
}

int reference_meat(int health) {
    g=(State){0};
    object_tables_select(OBJECT_TABLES_STAGE2);
    g.objects[0x48].kind=0x8b;
    g.player_health=health;
    stage1_item_effect(0x48);
    return g.player_health | (g.objects[0x48].kind<<8);
}
bool script_slot_start_sole(uint8_t slot,uint8_t script) { abort(); }

RaftResult reference_raft(int tick,int x,int y,int vx,int vy,int column,int scrolling,int available) {
    Object* o=&g.objects[0x18];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=0x2b; o->x=128*256; o->y=122*256;
    }
    for (unsigned i=0x30;i<0x40;i++) g.objects[i].kind=available ? 0 : 1;
    richter()->x=x*256; richter()->y=y*256;
    richter()->vx=vx; richter()->vy=vy;
    g.column_hit[0]=column;
    g.step_x[0]=scrolling;
    g.player_push=g.push_x=g.player_push_depth=g.push_floor_depth=0;
    stage2_kind_2b(0x18);
    return (RaftResult){o->x,o->y,o->vx,o->frame,o->anim_step,o->anim_timer,
        g.player_push,g.push_x,g.push_floor_depth,g.player_push_depth,
        g.objects[0x30].kind==0x4c,!o->kind};
}

PlankResult reference_plank(int tick,int index) {
    unsigned slot=index==6 ? 0x30 : 0x10+index;
    Object* o=&g.objects[slot];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=index==6 ? 0x4c : 0x4d;
        o->x=128*256; o->y=122*256;
    }
    if (index==6) stage2_kind_4c(slot);
    else stage2_kind_4d(slot);
    return (PlankResult){o->x,o->y,o->vx,o->vy,o->frame,o->kind!=0};
}

ChainResult reference_chain(int tick,int player,int strike) {
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        richter()->x=player*256;
        g.objects[16].kind=0x35;
        g.objects[16].x=128*256; g.objects[16].y=152*256;
    }
    ChainResult result={0};
    g.wave_counter=tick;
    for (int i=0;i<8;i++) {
        Object* o=&g.objects[16+i];
        if (o->kind!=0x35) continue;
        object_hit(16+i,OBJECT_TABLES_STAGE2);
        if (o->hurt_timer) --o->hurt_timer;
        else stage2_kind_35(16+i);
        if (o->kind!=0x35) { result.action=o->kind; continue; }
        result.parts[i]=(SegmentResult){o->kind,o->x,o->y,o->frame,o->anim_step,o->anim_timer,
            o->hitbox_dx,o->hitbox_dy,o->hitbox_half_w,o->hitbox_half_h,o->facing_left};
        if (i==7) {
            o->hit_taken=strike ? 5 : 0;
            if (o->invuln_timer) { --o->invuln_timer; o->hit_taken=0; }
            result.hp=(int8_t)o->health;
            result.pause=o->hurt_timer;
            result.flash=o->sprite_attr==0x86;
        }
    }
    for (int i=0x19;i<0x40;i++) if (g.objects[i].kind) {
        if (g.objects[i].kind>=0x80 && g.objects[i].kind<0x9b) result.drop=g.objects[i].kind;
        else result.action=g.objects[i].kind;
        object_clear(i);
    }
    result.score=g.score;
    return result;
}

SpitResult reference_chain_shot(int tick,int index,int left,unsigned seed,unsigned char (*terrain)(int,int)) {
    unsigned slot=index==4 ? 0x30 : 0x1c+index;
    Object* o=&g.objects[slot];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        terrain_at=terrain;
        g.random=seed;
        o->kind=index==4 ? 0x3a : 0x3b;
        o->x=128*256; o->y=190*256;
        o->facing_left=left;
    }
    if (index==4) stage2_kind_3a(slot);
    else stage2_kind_3b(slot);
    return (SpitResult){o->x,o->y,o->vx,o->vy,o->state,o->frame,o->anim_timer,o->anim_step};
}

HeadResult reference_head(int tick,int x,int y,int attack,int strike,int available) {
    Object* o=&g.objects[16],*body=&g.objects[17];
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        o->kind=0x49; o->x=128*256; o->y=88*256;
    }
    g.wave_counter=tick;
    g.pad_pressed=attack ? 2 : 0;
    richter()->x=x*256; richter()->y=y*256;
    for (int i=0x30;i<0x40;i++) {
        object_clear(i);
        if (!available) g.objects[i].kind=1;
    }
    stage2_kind_49(16);
    Object* piece=&g.objects[0x30];
    HeadResult r={o->state,o->substate,object_px_x(body),object_px_y(body),body->frame,
        body->anim_step,body->anim_timer,0,piece->kind==0x4b,piece->kind==0x9d,
        object_px_x(piece),object_px_y(piece),g.random};
    if (body->kind) {
        object_hit(17,OBJECT_TABLES_STAGE2);
        if (body->hurt_timer) --body->hurt_timer;
        else stage2_kind_4a(17);
        body->hit_taken=strike ? 5 : 0;
        if (body->invuln_timer) { --body->invuln_timer; body->hit_taken=0; }
        r.hp=(int8_t)body->health;
    }
    return r;
}

MoteResult reference_mote(int tick,int arg,int speed,unsigned seed,int available) {
    Object* source=&g.objects[0x28];
    Object* o=&g.objects[0x30];
    if (!tick) {
        g=(State){0};
        g.random=seed;
        object_tables_select(OBJECT_TABLES_STAGE2);
        source->kind=0xae;
        source->start_arg=arg;
    }
    g.speed_x[0]=speed;
    if (o->kind) o->x=(o->x-speed*256)&OBJ_POS_MASK;
    if (!o->kind) {
        if (!available) for (int i=0x30;i<0x40;i++) g.objects[i].kind=1;
        stage2_kind_2e(0x28);
        if (!available) for (int i=0x30;i<0x40;i++) object_clear(i);
    }
    if (o->kind) stage2_kind_2f(0x30);
    return (MoteResult){!!o->kind,o->x,o->y,o->vx,o->vy,o->frame,o->anim_timer,
        o->anim_step,!!(o->sprite_attr&16),g.random};
}

unsigned reference_particles(int tick,int arg,int speed,MoteResult* parts) {
    unsigned source=arg ? 0x28 : 0x40;
    if (!tick) {
        g=(State){0};
        object_tables_select(OBJECT_TABLES_STAGE2);
        g.objects[source].kind=0xae;
        g.objects[source].start_arg=arg;
    }
    g.speed_x[0]=speed;
    for (unsigned i=0x28;i<=0x40;++i) {
        Object* o=&g.objects[i];
        if (i==source) stage2_kind_2e(i);
        else if (o->kind) {
            if (o->state) o->x=(o->x-speed*256)&OBJ_POS_MASK;
            stage2_kind_2f(i);
        }
    }
    for (unsigned i=0;i<16;i++) {
        Object* o=&g.objects[0x30+i];
        parts[i]=(MoteResult){!!o->kind,o->x,o->y,o->vx,o->vy,o->frame,o->anim_timer,
                            o->anim_step,!!(o->sprite_attr&16),g.random};
    }
    return g.random;
}
