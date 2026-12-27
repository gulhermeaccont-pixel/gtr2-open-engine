/* SPDX-License-Identifier: MPL-2.0 */
/* Open-GTR2 on Android, first step: SDL3 on Vulkan, and the textures of a file the player picks from their own GTR2
   (a .dds, or a .mas archive), read with the engine's own code (game/mas.c, game/image.c). */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"
#include "mas.h"

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static MasLibrary *lib;
static const MasFile **items;
static int item_count, item_at, tex_w, tex_h;
static char status[256] = "Toque ABRIR e escolha um .dds ou .mas";
static void *picked; /* the URI chosen, handed from the dialog's thread */

static void SDLCALL on_pick(void *user, const char *const *files, int filter) {
    (void)user, (void)filter;
    if (files && files[0]) {
        char *old = SDL_SetAtomicPointer(&picked, SDL_strdup(files[0]));
        SDL_free(old);
    }
}

static void set_texture(const char *name, const uint8_t *data, size_t size) {
    Image img;
    memset(&img, 0, sizeof(img));
    if (tex) SDL_DestroyTexture(tex);
    tex = 0;
    int ok = size > 128 && !memcmp(data, "DDS ", 4) ? image_dds_decode(data, size, 0, &img) : image_decode(name, data, size, &img);
    if (!ok) {
        SDL_snprintf(status, sizeof(status), "Nao decodificou: %.40s", name);
        return;
    }
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, img.width, img.height);
    if (tex) SDL_UpdateTexture(tex, 0, img.rgba, img.width * 4);
    tex_w = img.width, tex_h = img.height;
    SDL_snprintf(status, sizeof(status), tex ? "%.40s %dx%d" : "Sem memoria: %.40s %dx%d", name, img.width, img.height);
    free(img.rgba);
}

static void show_item(void) {
    const MasFile *f = mas_find(lib, items[item_at]->name);
    if (!f) {
        SDL_snprintf(status, sizeof(status), "Nao extraiu: %.40s", items[item_at]->name);
        if (tex) SDL_DestroyTexture(tex);
        tex = 0;
        return;
    }
    set_texture(f->name, f->data, f->size);
    mas_release(f);
}

static int is_picture(const char *n) {
    size_t l = strlen(n);
    if (l < 4) return 0;
    n += l - 4;
    return !SDL_strcasecmp(n, ".dds") || !SDL_strcasecmp(n, ".bmp") || !SDL_strcasecmp(n, ".tga");
}

static void open_file(const char *uri) {
    size_t size = 0;
    void *loaded = SDL_LoadFile(uri, &size);
    if (!loaded) {
        SDL_snprintf(status, sizeof(status), "Nao abriu: %.80s", SDL_GetError());
        return;
    }
    if (lib) mas_free(lib);
    else lib = malloc(sizeof(*lib));
    memset(lib, 0, sizeof(*lib));
    free(items);
    items = 0;
    item_count = item_at = 0;
    if (size >= 4 && !memcmp(loaded, "DDS ", 4)) {
        set_texture("arquivo.dds", loaded, size);
        SDL_free(loaded);
        return;
    }
    uint8_t *own = malloc(size ? size : 1);
    if (own) memcpy(own, loaded, size);
    SDL_free(loaded);
    if (!own || !mas_load(lib, own, size)) {
        free(own);
        SDL_snprintf(status, sizeof(status), "Nao e um .dds nem um .mas que eu leia");
        return;
    }
    items = malloc(sizeof(*items) * (size_t)(lib->count + 1));
    for (int i = 0; items && i < 1024; i++)
        for (const MasFile *f = lib->buckets[i]; f; f = f->next)
            if (is_picture(f->name)) items[item_count++] = f;
    if (item_count) show_item();
    else {
        if (tex) SDL_DestroyTexture(tex);
        tex = 0;
        SDL_snprintf(status, sizeof(status), "%d arquivos, nenhuma textura", lib->count);
    }
}

static void draw(void) {
    int w, h;
    SDL_GetRenderOutputSize(ren, &w, &h);
    SDL_SetRenderDrawColor(ren, 20, 24, 32, 255);
    SDL_RenderClear(ren);
    float bar = h * 0.14f;
    SDL_FRect button = {0, h - bar, (float)w, bar};
    SDL_SetRenderDrawColor(ren, 30, 110, 60, 255);
    SDL_RenderFillRect(ren, &button);
    if (tex) {
        float area = h - 2 * bar, s = SDL_min((float)w / tex_w, area / tex_h);
        SDL_FRect to = {(w - tex_w * s) / 2, bar + (area - tex_h * s) / 2, tex_w * s, tex_h * s};
        SDL_RenderTexture(ren, tex, 0, &to);
    }
    float k = SDL_max(2.0f, SDL_min(w, h) / 360.0f);
    SDL_SetRenderScale(ren, k, k);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_RenderDebugTextFormat(ren, 8, 24, "Open-GTR2 v2 (%s)", SDL_GetRendererName(ren));
    SDL_RenderDebugText(ren, 8, 36, status);
    if (item_count) SDL_RenderDebugTextFormat(ren, 8, 48, "%d/%d  toque nos lados", item_at + 1, item_count);
    SDL_RenderDebugText(ren, (w / k - 40) / 2, (h - bar / 2) / k - 4, "ABRIR");
    SDL_SetRenderScale(ren, 1, 1);
    SDL_RenderPresent(ren);
}

int main(int argc, char **argv) {
    (void)argc, (void)argv;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    win = SDL_CreateWindow("Open-GTR2", 1280, 720, SDL_WINDOW_FULLSCREEN);
    if (!win) return 1;
    /* OpenGL ES for this viewer: on the player's phone the Vulkan 2D renderer left a black screen. */
    ren = SDL_CreateRenderer(win, "opengles2");
    if (!ren) ren = SDL_CreateRenderer(win, 0);
    if (!ren) return 1;
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) return 0;
            if (e.type == SDL_EVENT_FINGER_UP) {
                float x = e.tfinger.x, y = e.tfinger.y;
                if (y > 0.86f) SDL_ShowOpenFileDialog(on_pick, 0, win, 0, 0, 0, false);
                else if (item_count) {
                    item_at = (item_at + (x < 0.5f ? item_count - 1 : 1)) % item_count;
                    show_item();
                }
            }
        }
        char *uri = SDL_SetAtomicPointer(&picked, 0);
        if (uri) {
            SDL_snprintf(status, sizeof(status), "Carregando...");
            draw();
            open_file(uri), SDL_free(uri);
        }
        draw();
        SDL_Delay(16);
    }
}
