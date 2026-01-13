#include <SDL3/SDL.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_process.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_time.h>
#include <SDL3/SDL_video.h>
#include <SDL3_image/SDL_image.h>
#include <cstdlib>
#include <stdio.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
using namespace std;

const SDL_Time SECOND = 1'000'000'000;
const SDL_Time FRAMETIME = SECOND / 60;

const SDL_DialogFileFilter openFileFilters[] = {
    {"All Images", "png;jpg;jpeg;bmp;webp"}
};

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
Sint64 lastTick = 0;
Sint64 tickCnt = 0;
int editorFile = memfd_create("pptool2-editor", 0);
SDL_Process *editorProc = NULL;
char editorFilePath[100];
string filePath;
SDL_Texture *originalImage;

void SDLCALL fileOpenCallback(void *, const char *const *fileList, int) {

    if (!fileList) {
        puts(SDL_GetError());
        return;
    }

    if (!*fileList) {
        puts("No file selected\n");
        return;
    }

    filePath = *fileList;

    if (originalImage)
        SDL_DestroyTexture(originalImage);

    originalImage = IMG_LoadTexture(renderer, *fileList);
    if (!originalImage)
        puts(SDL_GetError());
}

int main(void) {

    int returnval = 0;

    const char *terminal = getenv("TERMINAL");
    if (!terminal)
        terminal = "ghostty";

    snprintf(editorFilePath, 100, "/proc/%d/fd/%d", getpid(), editorFile);
    const char *editorArgs[]
        = {terminal, "-e", getenv("EDITOR"), editorFilePath, NULL};

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        puts(SDL_GetError());
        return -1;
    }

    bool result
        = SDL_CreateWindowAndRenderer("pptool2",
                                      600,
                                      600,
                                      SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE,
                                      &window,
                                      &renderer);

    if (!result) {
        puts(SDL_GetError());
        returnval = -1;
        goto quit;
    }


    lastTick = SDL_GetTicksNS() - FRAMETIME;

    while (true) {

        // target 60fps
        Sint64 crrTick = SDL_GetTicksNS();
        Sint64 delta = crrTick - lastTick;
        if (FRAMETIME - delta > 0)
            SDL_DelayNS(FRAMETIME - delta);
        lastTick = SDL_GetTicksNS();


        // poll events
        SDL_Event event;
        bool ePressed = false;
        bool oPressed = false;
        bool sPressed = false;
        bool wPressed = false;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                goto quit;
            if (event.type == SDL_EVENT_KEY_DOWN) {
                switch (event.key.key) {
                case SDLK_E: ePressed = true; break;
                case SDLK_O: oPressed = true; break;
                case SDLK_S: sPressed = true; break;
                case SDLK_W: wPressed = true; break;
                }
            }
        }


        // process inputs
        if (SDL_GetModState() & SDL_KMOD_CTRL) {
            if (oPressed)
                SDL_ShowOpenFileDialog(fileOpenCallback,
                                       NULL,
                                       window,
                                       openFileFilters,
                                       1,
                                       NULL,
                                       false);
            if (wPressed) {
                editorProc = SDL_CreateProcess(editorArgs, true);
                if (!editorProc) {
                    puts("Failed to create process\n");
                    goto quit;
                }
            }
        }


        // render
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderDebugText(renderer,
                            10,
                            10,
                            "[CTRL-O] Open File   [CTRL-S] Save Project   "
                            "[CTRL-E] Export   [CTRL-W] Edit Spec");

        if (originalImage) {
            double iw = originalImage->w, ih = originalImage->h;
            double ratio = iw / ih;
            int w, h;
            SDL_GetWindowSize(window, &w, &h);
            float rw, rh;
            if (w <= h) {
                rw = w - 100;
                rh = 1. / ratio * rw;
            } else {
                rh = h - 100;
                rw = ratio * rh;
            }
            const SDL_FRect rect = {50, 50, rw, rh};
            SDL_RenderTexture(renderer, originalImage, NULL, &rect);
        }

        SDL_RenderPresent(renderer);

        tickCnt++;
    }


quit:
    if (editorProc)
        SDL_KillProcess(editorProc, false);
    if (originalImage)
        SDL_DestroyTexture(originalImage);
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
