#include "audio/audio.h"
#include "data/data.h"
#include "npce/npce.h"
#include "system/frame.h"
#include "system/start.h"
#include "system/state.h"
#include "video/video.h"
#include "system/mode.h"
#include "system/dev_record.h"
#include <stdio.h>
#include <stdlib.h>

static FILE *pads, *trace;
static unsigned frame, remaining, held;

// Collect the game's command stream through its development recorder hook.
// Menu glyphs and cutscene lists belong to the original video recorder.
static uint8_t commands[256];
static unsigned command_count;
void dev_record_event(uint8_t kind,uint8_t value) {
    if (kind!=DEV_RECORD_SOUND) return;
    if (command_count>=sizeof commands) exit(2);
    commands[command_count++]=value;
}
void dev_record_glyph_writer(DevRecordGlyph who) { (void)who; }
void dev_record_list_object(unsigned slot,bool holds,uint8_t kind) {
    (void)slot; (void)holds; (void)kind;
}

static void init(void) {
    data_load();
    video_init();
    audio_init();
    game_start();
}

static void update(const npce_input *input) {
    (void)input;
    npce_input pad={0};
    pad.controller[0].on=1;
    const int playing=g.game_mode==MODE_STAGE && g.game_sub_mode==1;
    if (playing) {
        if (!remaining) {
            int n=fscanf(pads,"%u %x",&remaining,&held);
            if (n==EOF) { npce_quit(); return; }
            if (n!=2 || !remaining || (held&~0xf7u)) exit(2);
        }
        --remaining;
        static const unsigned buttons[]={NPCE_CTL_EAST,NPCE_CTL_SOUTH,NPCE_CTL_BACK,0,
                                         NPCE_CTL_UP,NPCE_CTL_RIGHT,NPCE_CTL_DOWN,NPCE_CTL_LEFT};
        for (unsigned i=0;i<8;i++) if (held&(1u<<i)) pad.controller[0].buttons|=buttons[i];
    } else if (frame) {
        fprintf(stderr,"Left normal play after frame %u\n",frame);
        exit(2);
    }
    command_count=0;
    frame_update(&pad);
    if (!playing) return;
    const Object *p=&g.objects[0];
    fprintf(trace,"%u %u %u %u %u %u %u %u %u %u %u %d %d %u %u %u %u %u %u %u %u %u",
        ++frame,held,g.wave_counter,g.random,g.scroll_x[0],g.scroll_y[0],
        p->state,p->substate,p->frame,p->x,p->y,p->vx,p->vy,p->facing_left,
        g.objects[3].frame,g.objects[3].hitbox_on,g.player_health,g.hearts,
        g.item_in_hand,g.score,g.score_add,g.stock);
    fprintf(trace," %u %u %u",g.scroll_x[1],g.scroll_x[2],g.scroll_x[3]);
    for (unsigned i=16;i<OBJECT_SLOTS;++i) {
        const Object *o=&g.objects[i];
        if (!o->kind) continue;
        fprintf(trace," %u %u %u %u %u %u %d %d %u %u %u",i,o->kind,o->state,o->frame,
            o->x,o->y,o->vx,o->vy,o->anim_step,o->anim_timer,o->health);
    }
    fprintf(trace," 0 %u",command_count);
    for (unsigned i=0;i<command_count;++i) fprintf(trace," %u",commands[i]);
    fputc('\n',trace);
}

static void draw(float between) { (void)between; video_draw(); }

int main(int argc,char **argv) {
    static npce_game game;
    game.title="Original gameplay trace";
    game.id="rondo-trace";
    game.update_hz=60;
    game.init=init;
    game.update=update;
    game.draw=draw;
    game.music=audio_music();
    if (argc!=3 || !(pads=fopen(argv[1],"r")) || !(trace=fopen(argv[2],"w"))) return 2;
    char *options[]={argv[0],"--headless","--updates","10000",NULL};
    int status=npce_run(&game,4,options);
    int complete=frame && !remaining && feof(pads) && !ferror(pads);
    fclose(pads);
    if (fclose(trace) || !complete) return 2;
    return status;
}
