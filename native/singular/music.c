#include "engine.h"
#include "audio/driver.h"

static npce_track town,battle;
static npce_sample voices[3];
static unsigned bank;

static bool load_bank(unsigned index,const char* name) {
    unsigned char bytes[65536];
    FILE* file=eng_asset_file(name);
    if (!file) return false;
    size_t count=fread(bytes,1,sizeof bytes,file);
    fclose(file);
    if (count!=sizeof bytes) return false;
    voices[index]=npce_sample_load(bytes,sizeof bytes,NPCE_SAMPLE_ADPCM);
    return voices[index].id!=0;
}

static void send(AudioMessage message) {
    npce_music_send(&message,sizeof message);
}

void score_bank(unsigned index) {
    bank=index;
    send((AudioMessage){.kind=MSG_VOICE_STOP});
    send((AudioMessage){.kind=MSG_SOUND_LOADED,.sample=voices[index].id});
}

void score_command(unsigned command) {
    send((AudioMessage){.kind=MSG_COMMAND,.command=command,.stage={1,bank==2,bank!=0,false}});
}

void score_town(void) {
    send((AudioMessage){.kind=MSG_RESET});
    send((AudioMessage){.kind=MSG_INIT});
    score_bank(0);
    npce_track_play(town,0,1,0);
    npce_track_volume(255);
}

void score_battle(void) {
    npce_track_play(battle,0,1,0);
    npce_track_volume(255);
}

void score_restore(void) {
    npce_track_volume(255);
    send((AudioMessage){.kind=MSG_VOICE_RESTORE});
}

void score_fade(void) {
    npce_track_fade(0,2500);
}

bool score_open(bool headless,const char* output) {
    npce_music music={.hz=60,.tick=music_tick,.queue_bytes=4096};
    eng_role=ENG_GAME;
    eng_music_init();
    eng_sound_start(&music,headless,output);
    town=npce_track_open("town.flac");
    battle=npce_track_open("battle.flac");
    return town.id && battle.id && load_bank(0,"town.adpcm") &&
           load_bank(1,"courtyard.adpcm") && load_bank(2,"bridge.adpcm");
}

void score_frame(unsigned long long frame) {
    eng_sound_advance(frame,60);
}

void score_close(void) {
    if (town.id) npce_track_close(town);
    if (battle.id) npce_track_close(battle);
    eng_sound_stop();
}
