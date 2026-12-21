#include "reference.h"
#include <stdlib.h>
#include <stdio.h>
#include "player/player_internal.h"
#include "player/player_air.h"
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
    if(held&4) in.controller[0].buttons|=NPCE_CTL_BACK;
    pad_read(&in);
    player_read_pad();
    return g.pad_pressed;
}

#include "player/player_terrain.h"
#include "system/tile_script.h"
#include "audio/audio.h"
static unsigned char (*terrain_at)(int,int);
static unsigned char (*scroll_grid)(int,int);
TerrainPoint stage_tile_read(uint16_t x,uint16_t y) {
    if (terrain_at==scroll_grid && scroll_grid) x+=scroll_level_x(0);
    return (TerrainPoint){terrain_at((int16_t)x,(int16_t)y),x&7,y&7};
}
static int script_item;
void draw_tile_script(const Object* writer,uint8_t item,uint8_t group) {
    if (group!=0 || (writer->kind!=0x22 && writer->kind!=0x17 && writer->kind!=0x4e && writer->kind!=0xc2)) abort();
    script_item=item;
}
#include "audio/audio.h"
static int testing_death,testing_prize,prize_script;
void music_fade(MusicFade fade) { if (!testing_death && !testing_prize) abort(); }
void sound_command_stop(void) { if (!testing_death && !testing_prize) abort(); }
static uint8_t commands[64];
static unsigned sound_count;
int reference_sound(unsigned index) { return index<sound_count ? commands[index] : 0; }
void sound_play(uint8_t command) {
    if (sound_count<sizeof commands) commands[sound_count++]=command;
    if (testing_prize && (command==0x51 || command==0x5c)) return;
    switch (command) {
    case 0x23: case 0x88: case 0x89: case 0x8a:
    case 0x18: case 0x29: case 0x2a: case 0x84: case 0x85: case 0x86: case 0x87:
    case 0x60: case 0xf: case 0x54:
    case 2: case 3: case 5: case 6: case 7: case 8: case 9: case 0x11: case 0x0b: case 0x0c: case 0x0d:
    case 0x10: case 0x13: case 0x15: case 0x19: case 0x1a: case 0x1f:
    case 0x25: case 0x2c: case 0x31: case 0x32: case 0x33: case 0x35: case 0x36: case 0x3b: case 0x3d: case 0x3e:
    case 0x52: case 0x5f: case 0x62: case 0x63: case 0x65:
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
void reference_throw(int x,int y,int vx,int vy,unsigned char (*terrain)(int,int)) {
    reference_walker_start(0,0,0,terrain);
    Object* o=&g.objects[0x31];
    o->kind=0x32;
    o->state=3;
    o->x=x; o->y=y; o->vx=vx; o->vy=vy;
}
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
    sound_count=0;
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
#include "hud/hud.h"
#include "data/system_data.h"
static uint16_t gauge_words[512];
void object_spawn_stage_row(unsigned index) {
    const SystemSpawnRow* row=&system_stages[13].spawn_rows[index];
    Object* o=&g.objects[row->slot];
    o->frame=row->frame;
    o->x=row->x_in_screen*256;
    o->y=row->y_in_screen*256;
}
GaugeResult reference_gauge(int t,int health,uint32_t seed) {
    if (!t) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true;
        g.stage_flags=4;
        g.random=seed;
        for (int i=0;i<512;++i) gauge_words[i]=seed;
    }
    g.wave_counter=t; g.objects[16].health=health;
    stage_gauge_frame();
    const Object* o=&g.objects[85];
    return (GaugeResult){o->x>>8,o->y,o->vy,g.boss_gauge_shown,!!o->frame,g.random,gauge_words};
}
static int hud_list;
static uint16_t panel[0x800];
uint16_t* reference_hud_start(void) {
    g=(State){0};
    g.stage.level=1;
    g.objects[87].frame=1;
    g.hearts_shown=5;
    g.hud.stock_timer=192;
    g.game_sub_mode=1;
    hud_list=0;
    return panel;
}
int reference_hud_frame(void) { return g.objects[87].frame; }
int reference_hud_list(void) { return hud_list; }
int reference_hud(int health,int score,int hearts,int item,int wave,int stock,int add) {
    g.stock=stock;
    g.score_add=add;
    hud_list=0;
    g.player_health=health;
    g.score=score;
    g.hearts=hearts;
    g.item_in_hand=item;
    g.wave_counter=wave;
    player_check_item_hearts();
    stage_tick();
    return g.objects[86].frame;
}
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
void reference_life_taken(int taken) { g.extra_life_taken=taken; }
PickupResult reference_pickup_tick(int dx,int dy) {
    sound_count=0;
    Object* o=&g.objects[0x30];
    if (o->kind==0x83) item_hurt_check_then_jump_by_state(0x30,item_collect_hearts);
    else if (o->kind==0x9f) item_score_marker(0x30);
    else if (o->kind==0x93) item_run_state(0x30,stage1_item_effect,NULL);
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
#include "player/player_camera.h"
void maria_read_columns(void) { abort(); }
PlayerWallProbe maria_wall(uint8_t side) { abort(); }
bool maria_floor(void) { abort(); }
MoveResult reference_move(int px,int py,int vx,int vy,int posture,unsigned char (*terrain)(int,int)) {
    g=(State){0};
    terrain_at=terrain;
    Object* o=richter();
    o->x=px; o->y=py-22*256;
    o->state=posture==2 ? STATE_AIR : posture==1 ? STATE_FALL : STATE_STAND;
    o->vx=vx; o->vy=vy;
    player_camera_frame();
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
static int testing_loop,dispatch_count;
static void count_step(unsigned slot) { ++dispatch_count; }
int reference_skip(int kind,int tick,int slow) {
    const ObjectStage stage={OBJECT_TABLES_STAGE2,count_step};
    g=(State){0};
    object_tables_select(stage.tables);
    Object* o=&g.objects[16];
    o->kind=kind;
    o->x=128*256; o->y=100*256;
    object_load_record(16);
    g.wave_counter=tick;
    g.time_slow_mode=slow;
    testing_loop=1;
    dispatch_count=0;
    objects_run_with(&stage);
    testing_loop=0;
    return !dispatch_count;
}
static UseResult use;
static int testing_use;
UseResult reference_use(int item,int hearts,int first,unsigned occupied,int pressed,int held,int climbing) {
    g=(State){0};
    g.item_in_hand=item;
    g.item_first_use=first;
    g.hearts=hearts;
    g.pad_pressed=pressed;
    g.pad_held=held;
    for (int i=5;i<16;++i) if (occupied&(1u<<i)) g.objects[i].kind=1;
    use=(UseResult){.kind=-1};
    testing_use=1;
    if (climbing ? player_use_item_or_up_press() : player_use_item()) {
        use.kind=g.attack_kind;
        if (use.kind) {
            player_attack_with_animation(player_attack_animation(use.kind));
            for (int i=5;i<16;++i) if (g.objects[i].kind==item) use.slot=i;
        }
    }
    testing_use=0;
    use.hearts=g.hearts;
    use.first=g.item_first_use;
    return use;
}
UseResult reference_crash(int item,int hearts,int first,unsigned occupied,int pressed) {
    g=(State){0};
    g.item_in_hand=item;
    g.item_first_use=first;
    g.hearts=hearts;
    g.pad_pressed=pressed;
    for (int i=3;i<16;++i) if (occupied&(1u<<i)) g.objects[i].kind=1;
    use=(UseResult){0};
    testing_use=1;
    use.kind=player_try_item_crash();
    testing_use=0;
    use.hearts=g.hearts;
    use.first=g.item_first_use;
    return use;
}
void list_channel_start(uint8_t channel,ListChannelKind kind,uint8_t list) {
    if (testing_prize && channel==5 && list==0x81) return;
    if (channel==5 && kind==LIST_KIND_ONCE && list>=0x82 && list<=0xad) return;
    if (channel==2 && kind==LIST_KIND_ONCE && list>=0x61 && list<=0x65) { hud_list=list; return; }
    if (testing_death && channel==6 && list==0x60 && kind==LIST_KIND_ONCE) return;
    if (testing_use && channel==6 && kind==LIST_KIND_ONCE) { use.list=list; return; }
    if (channel!=7 || kind!=LIST_KIND_ONCE) abort();
}
#include "video/video.h"
static WaterResult water;
static int drawing_water;
static int testing_potion,potion_script;
void script_slot_start(uint8_t slot,uint8_t kind,uint8_t script) {
    if (testing_prize && slot==5 && kind==1) { prize_script=script; return; }
    if ((slot==2 || slot==11) && kind==4 && script>=6 && script<=18) return;
    if (testing_death && slot==7 && kind==1 && (script==1 || script==11)) return;
    if (slot==1 && kind==4 && script>=19 && script<=23) return;
    if (testing_loop && slot==0 && kind==4) return;
    if (testing_use && slot==6 && kind==1) { use.script=script; return; }
    if (!testing_potion && testing_use && slot==7 && kind==1 && (script==12 || script==9)) return;
    if (testing_potion && slot==7 && kind==1) { potion_script=script; return; }
    if (!drawing_water || kind!=4 || slot!=8+water.scripts || !(script&128)) abort();
    ++water.scripts;
}
static uint16_t bridge_picture[512];
static uint16_t boss_picture[0x1000];
static uint16_t dissolve[44][16];
uint16_t tile_word(unsigned tile,unsigned word) {
    if (tile>=608 && tile<640 && word<16) return bridge_picture[(tile-608)*16+word];
    if (tile>=0x7e0 && (tile-0x7e0)*16+word<512) return gauge_words[(tile-0x7e0)*16+word];
    if (tile>=0x500 && tile<0x600 && word<16) return boss_picture[(tile-0x500)*16+word];
    if (tile>=0x600 && tile<0x680 && word<16) return panel[(tile-0x600)*16+word];
    if (tile>=0x6c0 && tile<0x6ec && word<16) return dissolve[tile-0x6c0][word];
    if (!drawing_water || tile<0x180 || tile>=0x18f || word>=8) abort();
    return water.rows[tile-0x180][word];
}
void tile_words_put(unsigned tile,unsigned word,const uint16_t *words,unsigned count) {
    if (tile>=608 && tile<640 && word<16 && count==1) { bridge_picture[(tile-608)*16+word]=*words; return; }
    if (tile>=0x7e0 && (tile-0x7e0)*16+word<512 && count==1) {
        gauge_words[(tile-0x7e0)*16+word]=*words;
        return;
    }
    if (tile>=0x500 && tile<0x600 && word<16 && count==1) {
        boss_picture[(tile-0x500)*16+word]=*words;
        return;
    }
    if (tile>=0x600 && tile<0x680 && word<16 && count==1) {
        panel[(tile-0x600)*16+word]=*words;
        return;
    }
    if (tile>=0x6c0 && tile<0x6ec && word<16 && count==1) {
        dissolve[tile-0x6c0][word]=*words;
        return;
    }
    if (!drawing_water || tile!=0x180+water.writes || tile>=0x18f || word || count!=8) abort();
    for (unsigned i=0;i<count;++i) water.rows[tile-0x180][i]=words[i];
    ++water.writes;
}

void reference_place(int x,int feet) {
    richter()->x=x*256;
    richter()->y=(feet-22)*256;
}
void reference_ground_start(unsigned char (*terrain)(int,int)) {
    scroll_grid=NULL;
    g=(State){0}; terrain_at=terrain;
    richter()->x=152*256; richter()->y=178*256;
    player_stand();
}
void reference_follow(int scroll,int limit) {
    scroll_grid=terrain_at;
    richter()->x-=scroll*256;
    g.scroll_x[0]=scroll*256;
    g.scroll_x_max=limit;
}
#include "player/player_objects_internal.h"
void reference_death_start(int x,int y,int left) {
    g=(State){0};
    testing_death=1;
    g.stage.level=1;
    richter()->x=x; richter()->y=y; richter()->facing_left=left;
    player_leap_clearing_others();
}
int reference_death_step(int frame) {
    g.frame_tick=frame;
    player_death_objects();
    if (g.death_done) testing_death=0;
    return g.death_done;
}
ProjectileResult reference_death_slot(int slot) {
    Object* o=&g.objects[slot];
    return (ProjectileResult){!!o->kind,o->x,o->y,o->vx,o->vy,o->animation,
        ANIMATION_AT(o),ANIMATION_TIMER(o),o->frame,o->state};
}
ProjectileResult reference_returning(int t,int left,int deflect) {
    Object* o=&g.objects[5];
    if (!t) {
        g=(State){0};
        o->kind=3;
        richter()->x=128*256;
        richter()->y=156*256;
        richter()->facing_left=left;
    }
    ANIMATION_AT(richter())=t;
    if (deflect) HIT_RESULT(o)=HIT_DEFLECTED;
    sound_count=0;
    player_kind3_frame(5);
    return reference_projectile_slot(5);
}

ProjectileResult reference_arc(int t,int left,int hurt,int deflect) {
    Object* o=&g.objects[5];
    if (!t) {
        g=(State){0};
        o->kind=2;
        richter()->x=128*256;
        richter()->y=156*256;
    }
    richter()->state=hurt ? STATE_HURT : 0;
    richter()->facing_left=left;
    ANIMATION_AT(richter())=t;
    if (deflect) HIT_RESULT(o)=HIT_DEFLECTED;
    player_kind2_frame(5);
    return (ProjectileResult){!!o->kind,o->x,o->y,o->vx,o->vy,o->animation,ANIMATION_AT(o),
        ANIMATION_TIMER(o),o->frame,o->hitbox_on};
}

void reference_equip(int item,int hearts) {
    richter()->x=128*256;
    g.item_in_hand=item;
    g.hearts=hearts;
}
int reference_companion(int tick) {
    player_companion_by_kind(1);
    const Object* o=&g.objects[1];
    return o->kind && (!(o->sprite_attr&16) || !(tick&1)) ? o->frame : 0;
}
#include "player/player_crashes_own.h"
int reference_dissolve(void) {
    Object* o=&g.objects[5];
    return o->state==6 ? 64-OBJECT_OWN(CrashOwn,o)->pair_rows_left : 0;
}
int reference_visible(int slot,int tick) {
    const Object* o=&g.objects[slot];
    return o->kind && o->frame && (!(o->sprite_attr&16) || ((slot^tick)&1));
}
void reference_target(int x,int y) {
    Object* o=&g.objects[16];
    o->hitbox_on=2; o->kind=0x22;
    o->x=x*256; o->y=y*256;
}
int reference_slow(void) { return g.time_slow_mode; }
int reference_hearts(void) { return g.hearts; }
void reference_projectile_step(int slot) {
    Object* o=&g.objects[slot];
    switch (o->kind) {
    case 0: break;
    case 2: player_kind2_frame(slot); break;
    case 3: player_kind3_frame(slot); break;
    case 16: player_kind16_frame(slot); break;
    case 6: player_kind6_frame(slot); break;
    case 8: player_kind8_frame(slot); break;
    case 7: player_kind7_frame(slot); break;
    case 5: player_kind5_frame(slot); break;
    case 4: player_kind4_frame(slot); break;
    case 18: player_kind18_frame(slot); break;
    case 19: player_kind19_frame(slot); break;
    case 20: player_kind20_frame(slot); break;
    case 14: player_kind14_frame(slot); break;
    case 15: player_kind15_frame(slot); break;
    case 17: player_kind17_frame(slot); break;
    case 11: player_kind11_frame(slot); break;
    case 13: player_kind13_frame(slot); break;
    case 12: player_kind12_frame(slot); break;
    case 10: player_kind10_frame(slot); break;
    case 9: player_kind9_frame(slot); break;
    default: abort();
    }
}
ProjectileResult reference_projectile_slot(int slot) {
    Object* o=&g.objects[slot];
    return (ProjectileResult){!!o->kind,o->x,o->y,o->vx,o->vy,o->animation,ANIMATION_AT(o),
        ANIMATION_TIMER(o),o->frame,o->hitbox_on};
}
GroundResult reference_ground(unsigned held) {
    sound_count=0;
    npce_input in={0};
    in.controller[0].on=1;
    if(held&1) in.controller[0].buttons|=NPCE_CTL_EAST;
    if(held&2) in.controller[0].buttons|=NPCE_CTL_SOUTH;
    if(held&4) in.controller[0].buttons|=NPCE_CTL_BACK;
    if(held&16) in.controller[0].buttons|=NPCE_CTL_UP;
    if(held&32) in.controller[0].buttons|=NPCE_CTL_RIGHT;
    if(held&64) in.controller[0].buttons|=NPCE_CTL_DOWN;
    if(held&128) in.controller[0].buttons|=NPCE_CTL_LEFT;
    pad_read(&in);
    Object* o=richter();
    if (!testing_potion) ++g.wave_counter;
    testing_use=1;
    player_frame();
    testing_use=0;
    player_camera_frame();
    if (g.objects[3].kind) player_whip_frame(3);
    int x=o->x;
    if (scroll_grid && terrain_at==scroll_grid) {
        g.scroll_x[0]+=g.step_x[0];
        g.x_hi_screen[0]=g.scroll_x[0]>>16;
        x+=g.scroll_x[0];
    }
    return (GroundResult){x/256,o->facing_left,o->state,SUBSTATE(o),o->frame,g.objects[3].frame,g.objects[3].hitbox_on,object_px_y(o)+22,x,o->y+22*256,o->vx,o->vy};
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
    player_camera_frame();
    return (HurtResult){o->x,o->y+22*256,o->vx,o->vy,o->state,SUBSTATE(o),o->frame};
}
HurtResult reference_hurt(int kind,int tick,int state,int phase,int left,int feet,unsigned char (*terrain)(int,int)) {
    sound_count=0;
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
    player_camera_frame();
    return (HurtResult){o->x,o->y+22*256,o->vx,o->vy,o->state,SUBSTATE(o),o->frame};
}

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
    sound_count=0;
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
    sound_count=0;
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
    sound_count=0;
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
bool script_slot_start_sole(uint8_t slot,uint8_t script) { if (slot!=3 || (script!=1 && script!=2)) abort(); return true; }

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

#include "object/stage2s.h"
#include "object/stage2s_boss_own.h"
void music_track_again(void) {}
void sound_fade_music(void) {}
#include "object/stage2s_kinds_own.h"
#include "player/player.h"
GrabResult reference_grab(int t,unsigned index,int left,int hit,int player) {
    unsigned slot=17+index;
    Object *o=&g.objects[slot], *boss=&g.objects[16], *p=richter();
    if (!t) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true;
        object_tables_select(OBJECT_TABLES_STAGE2S);
        o->kind=0x26;
        stage2s_kind_26(slot);
        p->x=player*256+44; p->y=177*256+19;
        p->vx=-91; p->vy=189;
    }
    boss->x=(t<10 ? 128 : t<19 ? 0 : 124)*256+17;
    boss->y=(130-t)*256+21;
    boss->vx=-504;
    boss->state=t<12 ? 4 : 3; boss->substate=left ? 2 : 3;
    boss->facing_left=left;
    o->hit_taken=t==1 ? hit : 0;
    player_own()->pad_force_frames=0;
    stage2s_kind_26(slot);
    Stage2sFollower* f=OBJECT_OWN(Stage2sFollower,o);
    return (GrabResult){p->x,p->y,p->vx,p->vy,o->x,o->y,f->aim_x,f->aim_y,
                        !!o->hitbox_on,f->aimed,player_own()->pad_force_frames};
}
BossResult reference_shot(int tick,int kind,int left,int player,uint32_t seed) {
    Object* o=&g.objects[19];
    if (!tick) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true;
        object_tables_select(OBJECT_TABLES_STAGE2S);
        g.random=seed; o->kind=kind; o->facing_left=left;
        o->x=128*256+17; o->y=64*256+97;
    }
    object_set_px_x(richter(),player);
    if (kind==0x25) stage2s_kind_25(19);
    if (kind==0x28) stage2s_kind_28(19);
    if (kind==0x29) stage2s_kind_29(19);
    int emitted=g.objects[48].kind!=0;
    object_clear(48);
    return (BossResult){o->x,o->y,o->vx,o->vy,o->state,o->substate,o->frame,
        o->anim_timer,o->anim_step,o->sprite_attr,o->facing_left,!!o->hitbox_on,
        !!o->touch_hit,!!o->kind,emitted,0,0,0,0,g.random};
}
BossResult reference_boss(int tick,int player,int locked,int kill,uint32_t seed) {
    Object* o=&g.objects[16];
    if (!tick) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true;
        object_tables_select(OBJECT_TABLES_STAGE2S);
        g.random=seed;
        o->kind=0x24;
        o->y=64*256;
    }
    object_set_px_x(richter(),player);
    g.x_hi_screen[0]=locked ? 2 : 0;
    if (kill) o->hit_status|=128;
    sound_count=0;
    stage2s_kind_24(16);
    const Stage2sBoss* b=OBJECT_OWN(Stage2sBoss,o);
    int action=o->kind==0x22 ? 4 : g.objects[32].kind==0x9e ? 3 :
        g.objects[19].kind ? 2 : g.objects[32].kind ? 1 : 0;
    object_clear(32);
    object_clear(19);
    return (BossResult){o->x,o->y,o->vx,o->vy,o->state,o->substate,o->frame,
        o->anim_timer,o->anim_step,o->sprite_attr,o->facing_left,!!o->hitbox_on,
        !!o->touch_hit,!!(g.stage_flags&4),action,b->count,b->attacks,b->frames,b->dissolve,g.random};
}

#include "object/secret_pickup.h"
#include "object/secret_pickup_own.h"
PrizeResult reference_prize(int t,int hit,unsigned char (*terrain)(int,int)) {
    sound_count=0;
    Object* o=&g.objects[16];
    testing_prize=1;
    if (!t) {
        g=(State){0}; terrain_at=terrain;
        g.stage.level=1; g.stage.secret=true;
        object_tables_select(OBJECT_TABLES_STAGE2S);
        o->kind=0x22;
    }
    g.wave_counter=t;
    o->hit_taken=hit;
    secret_pickup(16,OBJECT_TABLES_STAGE2S);
    PrizeResult r={0};
    for (int i=0;i<=8;++i) {
        unsigned slot=i ? 31+i : 16;
        Object* p=&g.objects[slot];
        if (i && p->kind) secret_piece(slot,OBJECT_TABLES_STAGE2S);
        r.obj[i]=(PrizeObject){p->x,p->y,p->vx,p->vy,p->state,p->frame,p->anim_timer,p->anim_step};
    }
    r.random=g.random; r.script=prize_script; r.done=g.sub_step==6;
    r.timer=OBJECT_OWN(SecretPickupOwn,o)->timer;
    r.count=OBJECT_OWN(SecretPickupOwn,o)->count;
    testing_prize=0;
    return r;
}

#include "object/stage3s.h"
LiftResult reference_lift(int t,int down,int arg,int x,int y,int vy) {
    Object *base=&g.objects[64],*piece=&g.objects[72];
    if (!t) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true; g.stage.route_second=true;
        object_tables_select(OBJECT_TABLES_STAGE3S);
        base->kind=down ? 0xa8 : 0xa7; piece->kind=down ? 0xaa : 0xa9;
        base->start_arg=arg; base->x=piece->x=(down ? 140 : 104)*256;
        base->y=piece->y=192*256;
    }
    object_set_px_x(richter(),x); object_set_px_y(richter(),y);
    richter()->vy=vy; g.wave_counter=t;
    g.player_push=0; g.push_floor_depth=0; g.push_y=0; g.player_push_depth=0;
    if (down) { stage3s_kind_28(64); stage3s_kind_2a(72); }
    else { stage3s_kind_27(64); stage3s_kind_29(72); }
    object_clear(48);
    return (LiftResult){base->y,piece->y,piece->state,piece->frame,piece->anim_step,piece->anim_timer,
                        g.player_push,g.push_floor_depth,g.push_y,g.player_push_depth};
}

#include "object/stage3s_chain_own.h"
static void bridge_dispatch(unsigned slot) {
    if (slot==16) stage3s_kind_24(slot);
    else if (slot<=38) stage3s_kind_25(slot);
}
BridgeResult reference_bridge(int tick,int player,int kill,uint32_t seed,int slow) {
    Object* o=&g.objects[16];
    if (!tick) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true; g.stage.route_second=true;
        object_tables_select(OBJECT_TABLES_STAGE3S);
        o->kind=0x24; o->x=132*256; o->y=220*256; o->event_id=1;
        g.random=seed;
    }
    richter()->x=player; richter()->y=106*256+137;
    if (kill) {
        o->hit_status|=128;
        o->pace=(o->pace&0x87)|4;
    }
    sound_count=0;
    const ObjectStage stage={OBJECT_TABLES_STAGE3S,bridge_dispatch};
    g.time_slow_mode=slow;
    g.wave_counter=tick;
    testing_loop=1;
    objects_run_with(&stage);
    testing_loop=0;
    Stage3sChainHead* h=OBJECT_OWN(Stage3sChainHead,o);
    BridgeResult r={0};
    r.state=o->state; r.phase=o->substate; r.mode=h->mode; r.count=h->count;
    r.mask=h->layer_mask; r.side=h->side; r.angle=h->angle; r.picks=h->picks;
    r.fade=h->dissolve; r.thrown=h->thrown;
    r.action=o->kind==0x22 ? 3 : g.objects[39].kind==0x26 ? 1 : g.objects[39].kind==0x2e ? 2 : 0;
    for (unsigned i=0;i<23;++i) {
        Object* p=&g.objects[16+i];
        r.parts[i]=(BridgePose){p->x,p->y,p->vx,p->vy,p->frame,p->anim_step,p->anim_timer,
            p->sprite_attr,p->facing_left,!!(p->sprite_flip&128),p->hitbox_on,p->hitbox_half_w,p->hitbox_half_h,!!p->kind};
    }
    for (unsigned i=39;i<88;++i) {
        if (g.objects[i].kind==0x26) r.action=1;
        if (g.objects[i].kind==0x2e) {
            r.action=2;
            stage3s_kind_2e(i);
            Object* p=&g.objects[i];
            r.spark=(BridgePose){p->x,p->y,p->vx,p->vy,p->frame,p->anim_step,p->anim_timer,
                p->sprite_attr,p->facing_left,!!(p->sprite_flip&128),p->hitbox_on,p->hitbox_half_w,p->hitbox_half_h,!!p->kind};
        }
        object_clear(i);
    }
    r.random=g.random;
    return r;
}

BridgePose reference_missile(int t,int index,int left) {
    Object* p=&g.objects[40];
    if (!t) {
        g=(State){0};
        g.stage.level=1; g.stage.secret=true; g.stage.route_second=true;
        object_tables_select(OBJECT_TABLES_STAGE3S);
        g.objects[16].facing_left=left;
        p->kind=0x26; p->x=128*256+98; p->y=36*256+209;
        p->facing_left=left;
        OBJECT_OWN(Stage3sChainPart,p)->index=index;
    }
    sound_count=0;
    stage3s_kind_26(40);
    return (BridgePose){p->x,p->y,p->vx,p->vy,p->frame,p->anim_step,p->anim_timer,
        p->sprite_attr,p->facing_left,!!(p->sprite_flip&128),p->hitbox_on,p->hitbox_half_w,p->hitbox_half_h,!!p->kind};
}
