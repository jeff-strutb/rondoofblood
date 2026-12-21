#include "hud.hpp"
#include "music.hpp"
#include "play.hpp"
#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace singular;
namespace {
void require(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
}
int main(int argc, char** argv) try {
    const bool smoke = argc==2 && std::string_view(argv[1])=="--smoke";
    require(SDL_Init(SDL_INIT_VIDEO));
    const auto path=std::filesystem::path(SDL_GetBasePath());
    std::ifstream source(path/"stage1.world",std::ios::binary);
    World world=World::read(source);
    std::ifstream sprites(path/"player.atlas",std::ios::binary);
    Atlas atlas(sprites);
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    require(SDL_CreateWindowAndRenderer("Singular",1200,672,smoke ? SDL_WINDOW_HIDDEN : 0,&window,&renderer));
    auto texture=[&](int w,int h){
        auto t=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB24,SDL_TEXTUREACCESS_STREAMING,w,h);
        require(t && SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST));
        return t;
    };
    auto play_texture=texture(400,224);
    auto overview_texture=texture(1200,672);
    std::optional<Play> session(std::in_place,world,Stats::new_run(),Play::StageOpening{});
    Hud hud(atlas,world);
    std::optional<Music> music(std::in_place,smoke);
    bool zoom=false,quit=false;
    std::uint64_t tick=session->elapsed(), last=SDL_GetTicksNS(), accumulated=0;
    bool jump=false,attack=false,crash=false;
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type==SDL_EVENT_QUIT) quit=true;
            if (e.type!=SDL_EVENT_KEY_DOWN || e.key.repeat) continue;
            switch (e.key.key) {
                case SDLK_ESCAPE: quit=true; break;
                case SDLK_TAB: zoom=!zoom; break;
                case SDLK_C: crash=true; break;
                case SDLK_X: attack=true; break;
                case SDLK_SPACE: jump=true; break;
                case SDLK_R:
                    music->restart();
                    session.emplace(world,Stats::new_run(),Play::StageOpening{});
                    hud=Hud(atlas,world);
                    tick=session->elapsed();
                    break;
            }
        }
        auto& play=*session;
        const auto now=SDL_GetTicksNS();
        accumulated+=std::min<std::uint64_t>(now-last,250000000)*60;
        last=now;
        if (accumulated<1000000000) { SDL_Delay(1); continue; }
        const auto* keys=SDL_GetKeyboardState(nullptr);
        while (accumulated>=1000000000) {
            accumulated-=1000000000;
            play.step({keys[SDL_SCANCODE_RIGHT]-keys[SDL_SCANCODE_LEFT],
                       keys[SDL_SCANCODE_DOWN]-keys[SDL_SCANCODE_UP],
                       jump || keys[SDL_SCANCODE_SPACE],attack || keys[SDL_SCANCODE_X],
                       crash || keys[SDL_SCANCODE_C]});
            crash=false;
            attack=false;
            jump=false;
            music->step(play);
            world.animate(++tick,play.wave(),play.shaft_phase());
            hud.step(atlas,play.stats(),tick,!play.dying());
            if (play.restart_due()) {
                const auto next=play.next_life();
                music->restart();
                session.emplace(world,next);
                hud=Hud(atlas,world);
                break;
            }
        }

        auto view=session->camera(400,224,zoom);
        const int w=zoom ? 1200 : 400, h=zoom ? 672 : 224;
        auto actors=session->actors(atlas);
        if (!zoom) hud.append(actors,atlas,session->stats(),view,session->active_arena());
        auto pixels=render(world,view,w,h,actors);
        auto current=zoom ? overview_texture : play_texture;
        require(SDL_UpdateTexture(current,nullptr,pixels.data(),w*3));
        require(SDL_RenderTexture(renderer,current,nullptr,nullptr));
        require(SDL_RenderPresent(renderer));
        if (smoke) { if (zoom) quit=true; zoom=true; }
    }
    music.reset();
    SDL_DestroyTexture(overview_texture);
    SDL_DestroyTexture(play_texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    SDL_Quit();
    return 1;
}
