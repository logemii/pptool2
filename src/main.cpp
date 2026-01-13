#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_process.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_time.h>
#include <SDL3/SDL_video.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

const SDL_Time SECOND = 1'000'000'000;
const SDL_Time FRAMETIME = SECOND / 60;

int main(void) {
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    Sint64 lastTick = 0;
    Sint64 tickCnt = 0;
    int editorFile = memfd_create("pptool2-editor", 0);
    SDL_Process *editorProc = NULL;
    char editorFilePath[100];
    snprintf(editorFilePath, 100, "/proc/%d/fd/%d", getpid(), editorFile);
    const char *args[] = {"ghostty", "-e", "nvim", editorFilePath, NULL};

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        puts(SDL_GetError());
        return 0;
    }

    if (!SDL_SetAppMetadata("pptool2", "0.1", "logemi.pptool2")) {
        puts(SDL_GetError());
        goto quit;
    }

    window = SDL_CreateWindow("pptool2",
                              600,
                              600,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window) {
        puts(SDL_GetError());
        goto quit;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        puts(SDL_GetError());
        goto destroyWindow;
    }

    editorProc = SDL_CreateProcess(args, true);
    if (!editorProc) {
        puts("Failed to create process\n");
        goto destroyRenderer;
    }

    lastTick = SDL_GetTicksNS() - FRAMETIME;

    while (true) {
        Sint64 crrTick = SDL_GetTicksNS();
        Sint64 delta = crrTick - lastTick;
        if (FRAMETIME - delta > 0)
            SDL_DelayNS(FRAMETIME - delta);
        lastTick = SDL_GetTicksNS();

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                goto endloop;
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);

        SDL_FRect rect = {30, 30, 50, 50};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderFillRect(renderer, &rect);

        char buf[100];
        snprintf(buf, 100, "frame time: %ldms", delta);
        SDL_RenderDebugText(renderer, 100, 100, buf);
        snprintf(buf, 100, "framerate: %.2f", 1000. * tickCnt / SDL_GetTicks());
        SDL_RenderDebugText(renderer, 100, 200, buf);

        SDL_RenderPresent(renderer);

        tickCnt++;
    }
endloop:

    SDL_KillProcess(editorProc, false);
destroyRenderer:
    SDL_DestroyRenderer(renderer);
destroyWindow:
    SDL_DestroyWindow(window);
quit:
    SDL_Quit();
    return 0;
}
