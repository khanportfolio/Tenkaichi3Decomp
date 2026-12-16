// The settings window of the PC build: Dear ImGui over the finished picture. F1 opens and closes it, or START + SELECT
// of a controller, or the key and button of its Controls list (gs_input.c: PortInput_Hotkey).
// Everything it shows lives elsewhere (ui.h): the renderer's settings in gs_gpu.c, the bindings in gs_input.c.
// It runs on the render thread, which owns the window and its events.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdint.h>
#include "imgui.h"
#include "imgui_internal.h" // ImGuiTabBar: the settings window as wide as its tabs
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlgpu3.h"
#include "imgui_impl_opengl3.h"
#include "ui.h"
#include "namefont.h"
#include "../port_release.h"
#include "menu_text.h"
#include "menu_translation.h"
#include "../quit_dialog.h"
#include "net_chat.h"
#include "net_voice.h"
#include "net_friends.h"
#include "net_lobby.h"
#include "net_update.h"
#include "mods.h" // (the graphics presets switch the Modern look mod's rim light)

/* The Normal graphics preset (video_tab): what holds 60 at 4x on the user's GTX 1650 / i5-9300H laptop */
#define PRESET_NORMAL_SMOOTH 1  /* smooth models off */
#define PRESET_NORMAL_RIM 0     /* rim light off (it draws each fighter's shading layer twice) */
#define PRESET_NORMAL_TEXPACK 1 /* HD textures on */

extern "C" int PortCharas_StandardMake(void);  // plat_charas.c: the characters folder as it is now becomes the standard
extern "C" int PortCharas_StandardFixed(void); // ... how many files this start put back or moved aside

static int sMeter = -1; // the meter (frame rate, connection): -1 not read yet
static int sMeterSmall = -1; // its X folded it into a small button (meter_draw): -1 not read yet
static bool meter_on(void);
static int sGL; // 1: the OpenGL back end draws the window (ImGui's OpenGL3 backend, no SDL GPU device)
static char sGpuName[256];

extern "C" {
extern volatile int gPortNetMenuRequest;
void Port_NetOptions(int rollback, int delay); // gs/net.c
void Port_NetRulesSet(int type, int dp, int time); // gs/net.c: the host's battle type, DP limit row, time limit
void Port_NetSpeedSet(int percent);                // ... and the match's speed, 100..200 (set before the rules)
int Port_NetSpeedStandard(void);                   // what a quick match runs at
void Port_NetNameSet(const char *name);         // gs/net.c: this player's name for the match
int Port_IsWide(void);                         // plat_stub.c: the picture is wider than 4:3
int Port_AspectMilli(void);
extern "C" int gPortLobbyPageShown;                // src/menu/port_tbo.c: set while the lobby page is drawn (18 Nov 2026)
extern "C" int gPortTboTyping;                     // gs_input.c: a keypad of Tenkaichi Budokai Online takes text
extern "C" int PortInput_ExploreLive(void);        // gs_input.c: the Explore camera ran in the last fifth of a second
extern "C" int PortInput_TboEvent(const SDL_Event *ev);
extern "C" void PortInput_TboClipboard(void);      // ... and its "Copy Code": onto the clipboard, from this thread
int Port_GameMode(void);                       // a11y_game.c: the game's progress mode (4 the main menu, 80 the port's screens)
const char *Port_OnlineBlocked(void);          // gs/net.c: an update is under way, no new online session (the line), or NULL
int Lobby_Active(void);                        // gs/net_lobby.c: this copy is in a lobby
int Port_Menus43(void);                       // plat_stub.c: the menus are shown at 4:3 in a wider picture
int Port_LateInput(void);                     // plat_stub.c: "Low input lag", the blanks are waited for before the pad read
void Port_LateInputSet(int on);
void Port_Menus43Set(int on);
int Port_MenusWide(void);                     // plat_stub.c: the menu layout "Widescreen" (beta)
void Port_MenusWideSet(int on);
int Port_HudLayout(void);                      // gs_draw.c: 2 = the HUD is about the middle of the screen
int GsDraw_HudShown(void);                     // ... and 1 while the game is drawing the HUD's side panels
const char *Port_NetName(int player);          // the name of the player of side 0 or 1 ("" outside a match)
int Port_HudSwap(void);                        // the two sides of the HUD are in each other's places on this copy
int Port_NetActive(void);
int Port_NetMe(void);                          // gs/net.c: this copy's side, 0 or 1
void *BtlChar_FindByObjId(int objId);          // the game: the fighter of a side, NULL outside a fight
int Port_NetStats(int *out);                   // gs/net.c: the meter's numbers of an online match
int Port_LobbyOther(void);
extern unsigned gPortLiveBlanks;               // plat_stub.c: vertical blanks the game has gone through
int Port_RollCan(void);                        // gs/state.c
const char *Port_FileRoot(void);               // plat_file.c: the game's data folder
unsigned GsGl_StripTexture(const void *rgba, int w, int h); // gs_gl.c
void GsGl_StripTextureFree(unsigned id);
const char *PortStages_Dir(void);                          // plat_stages.c
const char *PortStages_Name(int index);
int PortStages_Count(void);
const char *PortSongs_Dir(void);                           // plat_songs.c
const char *PortSongs_Name(int index);
int PortSongs_Count(void);
int Port_Setting(const char *name, int def);   // plat_settings.c
void Port_SettingSave(const char *name, int value);
void Port_SettingText(const char *name, const char *def, char *out, int size);
void Port_SettingTextSave(const char *name, const char *value);
void Port_SettingsWrite(void);
int Port_ClashSquare(void);                    // gs_input.c: Square counts as a direction in clashes
void Port_ClashSquareSet(int on);
int Port_ClashSquareX(void);                   // what a press is worth, in quarters of a point (4, 6, 7, 8)
void Port_ClashSquareXSet(int quarters);
extern int gsInterp;                           // gs_draw.c: in-between pictures on (1) / off (0); -1 before the first frame
void Port_SettingsWrite(void);
int Port_LobbyStartCode(int host, const char *code);         // gs/net.c: a code of the matchmaking service (a lobby's)
int Port_LobbyStartQuick(int queue);                         // a quick match: 0 single, 1 team, 2..4 DP battle of 10 / 15 / 20
void Port_LobbyQueuesAsk(void);                              // asks the service how many wait in each queue
void Port_LobbyHelloAsk(void);                               // asks it whether this release is new enough
int Port_LobbyRelease(int *min, int *latest);                // this release's number; the oldest let in and the newest (0: not known)
int Port_LobbyQueueWaiting(int queue);                       // ... as last heard, -1 if not known
const char *Port_LobbyCode(void);                            // the host's room code, "" until it is known
const char *Port_LobbyError(void);                           // why the matchmaking failed (state -3)
int Port_LobbyRelayed(void);                                 // the other player was reached through the relay
int Port_LobbyPoll(void);
int Port_LobbyCheckingData(void);                           // a start waits for this game's gameplay fingerprint
const char *Port_LobbyQuickRefusal(void);                   // why no quick match: NULL none, "" data being checked
void Port_LobbyCancel(void);
void Port_LobbyLaunch(void);
int Port_NetSpectating(void);                                // this copy watches a match
void Port_NetSpecLeave(void);                                // ... stop watching (at the game's next blank)
void Port_NetSpecViewSet(int view);                          // ... 0 player 1's view, 1 player 2's, 2 both (split)
int Port_NetSpecView(void);
int Port_NetSpecStatus(int *out);                            // ... catching up (%), waiting, desync blank
int Port_NetWatchers(void);                                  // how many watch this match (the players)
const char *Port_NetWatcher(int i);                          // ... their names
}
static bool sReady, sOpen;
static MenuTranslationOption sLanguages[256];
static int sLanguageCount, sLanguageChoice;
static bool sLanguageRestartPending;
static bool sNet;                              // the open window is the online screen (Dragon Net Battle), not the settings
// A spectator's own pause menu is the game's (src/menu/port_tbo.c, PortTbo_SpecDraw): Esc, or the test's moment, asks
// for it here; the controller's START and the key bound to it reach it through the pad.
extern "C" volatile int gPortSpecMenuAsk;
volatile int gPortSpecMenuAsk;
extern "C" void Port_UiNotice(const char *text);
static void spec_view_next(void);               // watching a match: the next view (player 1, player 2, both)
void ModsUi_Tab(void);                          // gs/mods_ui.cpp: the settings window's Mods tab
void ModsUi_Draw(void);                         // ... the script mods' shapes over the picture
extern "C" int Mods_HudActive(void);            // gs/mods.c: they drew something at the last blank
static const char *spec_view_name(int view);
static int sForceTab = -1;                     // BT3_UI_OPEN=<tab>: open at start on that tab (testing)
static int sCapKind, sCapPlayer, sCapAction;   // waiting for a key (1) or a controller button (2) to bind
static Uint64 sCapUntil;                       // ... until then: a controller has no button that is not a binding, so the wait ends by itself
static bool sQuit;                             // the question before the game closes is up
static bool sQuitNo;                           // ... and Esc answered it: no
static bool sPadHold;                          // the controller does not work the window: a binding is waited for, or its button is still down
static int sTab;                               // the settings tab that is open (the shoulder buttons go to its neighbours)
static bool sPadTab;                           // the shoulder buttons changed the tab this frame
static SDL_GPUDevice *sDevice;
// The online chat (net_chat.c): its key opens a line to type, Enter sends it, Esc puts it away.
static bool sChat;                             // a line is being typed
static bool sChatFocus;                        // ... and its field takes the keyboard next frame
static bool sChatKeyHeld;                      // ... and the key that opened it is still down (its letter is not typed)
static bool sChatSoon;                         // the last Enter came within a second of the line before: not sent
static char sChatBuf[CHAT_TEXT + 1];
static void chat_close(void);

/* Name strips (gamedata/stages/names.rgba and gamedata/songs/names.rgba): the names of the stages and tracks added
   from outside the disc, drawn by the port over the menu in the game's own lettering. Raw RGBA, a 12-byte header
   (w, h, count) and then `count` images of w x h stacked. */
static SDL_GPUTexture *sNameTex, *sSongTex;
static uint32_t sNameW, sNameH, sNameCount, sSongW, sSongH, sSongCount;

static uint8_t *read_strip(const char *path, size_t *bytes, uint32_t *w, uint32_t *h, uint32_t *count) {
    FILE *fp = fopen(path, "rb");
    uint32_t hdr[3];
    uint8_t *pix;

    if (fp == NULL) {
        return NULL;
    }
    if (fread(hdr, sizeof(hdr), 1, fp) != 1 || hdr[0] == 0 || hdr[1] == 0 || hdr[2] == 0) {
        fclose(fp);
        return NULL;
    }
    *w = hdr[0];
    *h = hdr[1];
    *count = hdr[2];
    *bytes = (size_t)hdr[0] * hdr[1] * hdr[2] * 4;
    pix = (uint8_t *)malloc(*bytes);
    if (pix == NULL || fread(pix, 1, *bytes, fp) != *bytes) {
        free(pix);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    return pix;
}

static SDL_GPUTexture *make_strip(uint8_t *pix, size_t bytes, uint32_t w, uint32_t h, uint32_t count) {
    SDL_GPUTextureCreateInfo ci;
    SDL_GPUTransferBufferCreateInfo tbi;
    SDL_GPUTransferBuffer *tb;
    SDL_GPUCommandBuffer *cmd;
    SDL_GPUCopyPass *cp;
    SDL_GPUTextureTransferInfo src;
    SDL_GPUTextureRegion dst;
    SDL_GPUTexture *tex;
    void *map;

    if (sGL) { // the OpenGL back end: a GL texture, its name carried in the pointer (ImGui's OpenGL3 backend takes it so)
        unsigned id = GsGl_StripTexture(pix, (int)w, (int)(h * count));
        free(pix);
        return (SDL_GPUTexture *)(intptr_t)id;
    }
    SDL_zero(ci);
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ci.width = w;
    ci.height = h * count;
    ci.layer_count_or_depth = 1;
    ci.num_levels = 1;
    ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    tex = SDL_CreateGPUTexture(sDevice, &ci);
    if (tex == NULL) {
        free(pix);
        return NULL;
    }
    SDL_zero(tbi);
    tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tbi.size = (Uint32)bytes;
    tb = SDL_CreateGPUTransferBuffer(sDevice, &tbi);
    map = SDL_MapGPUTransferBuffer(sDevice, tb, false);
    memcpy(map, pix, bytes);
    SDL_UnmapGPUTransferBuffer(sDevice, tb);
    free(pix);
    cmd = SDL_AcquireGPUCommandBuffer(sDevice);
    cp = SDL_BeginGPUCopyPass(cmd);
    SDL_zero(src);
    src.transfer_buffer = tb;
    src.pixels_per_row = w;
    src.rows_per_layer = h * count;
    SDL_zero(dst);
    dst.texture = tex;
    dst.w = w;
    dst.h = h * count;
    dst.d = 1;
    SDL_UploadToGPUTexture(cp, &src, &dst, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(sDevice, tb);
    return tex;
}

static SDL_GPUTexture *load_strip(const char *env, const char *rel, uint32_t *w, uint32_t *h, uint32_t *count,
                                  const char *what) {
    const char *paths[3];
    uint8_t *pix = NULL;
    size_t bytes = 0;
    SDL_GPUTexture *tex;
    uint32_t i;

    char inData[600];
    // in the stages / songs folder (plat_extras.c); the environment variable names another file
    snprintf(inData, sizeof(inData), "%s", rel);
    paths[0] = getenv(env);
    paths[1] = inData;
    paths[2] = NULL;
    for (i = 0; i < 3 && pix == NULL; i++) {
        if (paths[i] != NULL) {
            pix = read_strip(paths[i], &bytes, w, h, count);
        }
    }
    if (pix == NULL) {
        return NULL;
    }
    tex = make_strip(pix, bytes, *w, *h, *count);
    if (tex != NULL) {
        fprintf(stderr, "bt3: %s overlay: %u names, %ux%u each\n", what, *count, *w, *h);
    }
    return tex;
}

// ---- the side bars ----
// Where the picture is narrower than the window (a 4:3 picture, or "Menus in 4:3", in a wide window) the sides are
// black, or with "Side bars: Border" a panel with a border along the picture. Two pictures: the border (trim.png),
// kept in proportion at the picture's edge and as high as the picture, and the plain panel (fill.png), stretched
// over the rest, so a bar of any width looks right. Both are drawn as they are on the left and mirrored on the right.
// The program carries a gold set (port/assets/bars, art by the project's owner: 34 x 720 and 126 x 720). A player
// replaces it by putting a trim.png and / or a fill.png of any size into a folder "bars" next to the game.
#include "bars_png.h"
static SDL_GPUTexture *sBarTrim, *sBarFill;
static int sBars = -1; // 0 black, 1 the border, 2 the border with the fight panels; -1 not read yet
static int sBarsTried;
static int sChatSize = -1; // 0 = compact, 1 = normal, 2 = large; -1 = not read yet

static float sBarTrimShape = 34.0f / 720.0f; // the border's width over its height

static SDL_GPUTexture *bar_texture(const char *file, const unsigned char *png, size_t size, float *shape) {
    SDL_Surface *s = SDL_LoadPNG(file), *rgba; // the player's own picture, if there is one
    if (s != NULL) {
        fprintf(stderr, "bt3: side bars: %s, %d x %d\n", file, s->w, s->h);
    } else {
        s = SDL_LoadPNG_IO(SDL_IOFromConstMem(png, size), true);
    }
    uint8_t *pix;
    size_t bytes;
    if (s == NULL) {
        return NULL;
    }
    rgba = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(s);
    if (rgba == NULL) {
        return NULL;
    }
    if (shape != NULL && rgba->h > 0) {
        *shape = (float)rgba->w / (float)rgba->h;
    }
    bytes = (size_t)rgba->w * rgba->h * 4;
    pix = (uint8_t *)malloc(bytes);
    for (int y = 0; pix != NULL && y < rgba->h; y++) {
        memcpy(pix + (size_t)y * rgba->w * 4, (const uint8_t *)rgba->pixels + (size_t)y * rgba->pitch, (size_t)rgba->w * 4);
    }
    SDL_GPUTexture *tex = pix != NULL ? make_strip(pix, bytes, (uint32_t)rgba->w, (uint32_t)rgba->h, 1) : NULL;
    SDL_DestroySurface(rgba);
    return tex;
}

// The online room's lobby (16 Nov 2026, the user's picture of Capsule Corp, tbo/ui/lobby_bg.png): behind the room
// window while a room waits, this player standing on the left, the other's place on the right dark with "Waiting for
// your friend..." until they join; then both stand lit for a moment ("joined") before the match starts.
static SDL_GPUTexture *sLobbyBg, *sLobbyP[2];
static float sLobbyBgShape = 16.0f / 9.0f, sLobbyPShape[2] = {0.6f, 0.6f};
static bool sLobbyTried;

// News cards (15 Dec 2026, the user's 300 cards, tbo/ui/cards/001.png ...): one card over the screen for 4.5 s
// whenever the loading page before a fight shows (Duel, online and the rest; not when the game starts). A shuffled order kept in tbo/ui/cards/order.txt (seed, place),
// so a player sees every card once before any comes again, and each copy of the game has its own order.
extern "C" volatile Uint64 gsLoadingSeenMs;
static SDL_GPUTexture *sCardTex;
static float sCardShape = 16.0f / 9.0f;
static Uint64 sCardUntil, sCardLast;
static int sCardCount = -1;

static void card_free(void) {
    if (sCardTex != NULL) {
        if (sGL) {
            GsGl_StripTextureFree((unsigned)(intptr_t)sCardTex);
        } else {
            SDL_ReleaseGPUTexture(sDevice, sCardTex);
        }
        sCardTex = NULL;
    }
}

static void card_next(void) {
    char path[64];
    if (sCardCount < 0) {
        sCardCount = 0;
        while (sCardCount < 999) {
            SDL_snprintf(path, sizeof(path), "tbo/ui/cards/%03d.png", sCardCount + 1);
            if (!SDL_GetPathInfo(path, NULL)) {
                break;
            }
            sCardCount++;
        }
        fprintf(stderr, "bt3: news cards: %d\n", sCardCount);
    }
    if (sCardCount == 0) {
        return;
    }
    unsigned long long seed = 0;
    int place = 0;
    FILE *f = fopen("tbo/ui/cards/order.txt", "r");
    if (f != NULL) {
        if (fscanf(f, "%llu %d", &seed, &place) != 2) {
            seed = 0;
        }
        fclose(f);
    }
    if (seed == 0 || place >= sCardCount || place < 0) { // (a new round: a new order)
        seed = (unsigned long long)SDL_GetPerformanceCounter() ^ ((unsigned long long)time(NULL) << 20) | 1ull;
        place = 0;
    }
    int *order = (int *)malloc(sizeof(int) * (size_t)sCardCount);
    if (order == NULL) {
        return;
    }
    unsigned long long r = seed;
    for (int i = 0; i < sCardCount; i++) {
        order[i] = i;
    }
    for (int i = sCardCount - 1; i > 0; i--) {
        r = r * 6364136223846793005ull + 1442695040888963407ull;
        int j = (int)((r >> 33) % (unsigned long long)(i + 1));
        int t = order[i]; order[i] = order[j]; order[j] = t;
    }
    int pick = order[place];
    free(order);
    f = fopen("tbo/ui/cards/order.txt", "w");
    if (f != NULL) {
        fprintf(f, "%llu %d\n", seed, place + 1);
        fclose(f);
    }
    card_free();
    SDL_snprintf(path, sizeof(path), "tbo/ui/cards/%03d.png", pick + 1);
    sCardTex = bar_texture(path, NULL, 0, &sCardShape);
}

static void cards_draw(void) {
    Uint64 now = SDL_GetTicks();
    bool loading = gsLoadingSeenMs != 0 && now - gsLoadingSeenMs < 300;
    if (loading && now > sCardUntil && now - sCardLast > 8000) { // (only before a fight, 15 Dec: not at start)
        card_next();
        sCardUntil = now + 4500;
        sCardLast = now;
    }
    if (sCardTex == NULL) {
        return;
    }
    if (now > sCardUntil) {
        card_free();
        return;
    }
    ImGuiIO &io = ImGui::GetIO();
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float W = io.DisplaySize.x, H = io.DisplaySize.y;
    float bw = W, bh = W / sCardShape; // (the whole card shows, black around it)
    if (bh > H) {
        bh = H;
        bw = H * sCardShape;
    }
    Uint64 left = sCardUntil - now, in = now - (sCardUntil - 4500);
    float a = left < 400 ? (float)left / 400.0f : in < 300 ? (float)in / 300.0f : 1.0f;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(0, 0, 0, (int)(255 * a)));
    dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)sCardTex), ImVec2((W - bw) * 0.5f, (H - bh) * 0.5f),
                 ImVec2((W + bw) * 0.5f, (H + bh) * 0.5f), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, (int)(255 * a)));
}

/* The tribute to Akira Toriyama after the console's start-up clip (menu_i_c.c FirstRun_Tribute sets the alpha,
   0..255): drawn over the whole window, the picture covering it with no black edges. */
extern "C" volatile int gUiTributeAlpha;
volatile int gUiTributeAlpha;
static SDL_GPUTexture *sTributeTex;
static float sTributeShape = 16.0f / 9.0f;

static void tribute_draw(void) {
    int a = gUiTributeAlpha;
    if (a <= 0) {
        if (sTributeTex != NULL) {
            if (sGL) {
                GsGl_StripTextureFree((unsigned)(intptr_t)sTributeTex);
            } else {
                SDL_ReleaseGPUTexture(sDevice, sTributeTex);
            }
            sTributeTex = NULL;
        }
        return;
    }
    if (sTributeTex == NULL) {
        sTributeTex = bar_texture("tbo/ui/sc_tribute.png", NULL, 0, &sTributeShape);
        if (sTributeTex == NULL) {
            return;
        }
    }
    ImGuiIO &io = ImGui::GetIO();
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float W = io.DisplaySize.x, H = io.DisplaySize.y;
    float bw = W, bh = W / sTributeShape; // (covers the window: the picture's edges cut, never black edges)
    if (bh < H) {
        bh = H;
        bw = H * sTributeShape;
    }
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(0, 0, 0, 255));
    dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)sTributeTex), ImVec2((W - bw) * 0.5f, (H - bh) * 0.5f),
                 ImVec2((W + bw) * 0.5f, (H + bh) * 0.5f), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, a > 255 ? 255 : a));
}

static void lobby_draw(bool joined) {
    if (!sLobbyTried) {
        sLobbyTried = true;
        sLobbyBg = bar_texture("tbo/ui/lobby_bg.png", NULL, 0, &sLobbyBgShape);
        sLobbyP[0] = bar_texture("tbo/ui/lobby_p1.png", NULL, 0, &sLobbyPShape[0]);
        sLobbyP[1] = bar_texture("tbo/ui/lobby_p2.png", NULL, 0, &sLobbyPShape[1]);
    }
    if (sLobbyBg == NULL) {
        return;
    }
    ImGuiIO &io = ImGui::GetIO();
    ImDrawList *dl = ImGui::GetBackgroundDrawList();
    float W = io.DisplaySize.x, H = io.DisplaySize.y;
    float bw = W, bh = W / sLobbyBgShape; // (covers the screen, cut at the edges if its shape differs)
    if (bh < H) {
        bh = H;
        bw = H * sLobbyBgShape;
    }
    dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)sLobbyBg), ImVec2((W - bw) * 0.5f, (H - bh) * 0.5f),
                 ImVec2((W + bw) * 0.5f, (H + bh) * 0.5f));
    for (int k = 0; k < 2; k++) {
        float ph = H * 0.42f, pw = ph * sLobbyPShape[k], cx = W * (k == 0 ? 0.26f : 0.74f), floor = H * 0.86f;
        bool lit = k == 0 || joined;
        if (sLobbyP[k] != NULL) {
            ImU32 tint = lit ? IM_COL32(255, 255, 255, 255) : IM_COL32(20, 25, 40, 200);
            dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)sLobbyP[k]), ImVec2(cx - pw * 0.5f, floor - ph), ImVec2(cx + pw * 0.5f, floor),
                         ImVec2(0, 0), ImVec2(1, 1), tint);
        }
        const char *label = k == 0 ? "YOU" : joined ? "FRIEND  -  JOINED!" : "Waiting for your friend...";
        ImVec2 ts = ImGui::CalcTextSize(label);
        float sc = 1.6f, tx = cx - ts.x * sc * 0.5f, ty = floor + H * 0.02f;
        dl->AddRectFilled(ImVec2(tx - 14, ty - 6), ImVec2(tx + ts.x * sc + 14, ty + ts.y * sc + 6), IM_COL32(10, 20, 50, 190), 10.0f);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * sc, ImVec2(tx, ty), lit ? IM_COL32(255, 220, 80, 255) : IM_COL32(200, 210, 230, 255), label);
    }
}

static bool bars_on(void) {
    if (sBars < 0) {
        sBars = Port_Setting("side_bars", 0);
        sBars = sBars < 0 ? 0 : sBars > 2 ? 2 : sBars;
    }
    return sBars != 0 && gUiPresentX > 0 && gUiPresentW > 0 && gUiPresentH > 0;
}

// For the fight panels (fight_panels_ui.cpp): textures of their own and the display faces.
static ImFont *sFontBold;
SDL_GPUTexture *Ui_Texture(uint8_t *pix, uint32_t w, uint32_t h) {
    return make_strip(pix, (size_t)w * h * 4, w, h, 1);
}
void Ui_TextureFree(SDL_GPUTexture *tex) {
    if (tex == NULL) {
        return;
    }
    if (sGL) {
        GsGl_StripTextureFree((unsigned)(intptr_t)tex);
    } else {
        SDL_ReleaseGPUTexture(sDevice, tex);
    }
}
ImFont *Ui_FontBold(void) { return sFontBold; }
bool FightPanels_Draw(ImDrawList *dl, float lx, float rx, float y0, float y1, float bar, float trim);

// The fight panels' two faces ("Name font", "Form font" in the settings): fonts of the game's own list (fonts.tsv,
// as the Menu font and the Dialogue / UI font), checked as those are (menu_text.c) and saved by their id; "Default"
// is the first of the list that can be used. A choice is loaded into the font atlas between two frames (fonts_apply).
struct PanelFont {
    const char *setting;
    ImFont *font;
    int choice;  // in use (0: Default)
    int pending; // chosen, loaded before the next frame (-1: nothing)
};
static PanelFont sPanelFont[2] = {{"panel_name_font_id", NULL, 0, -1}, {"panel_form_font_id", NULL, 0, -1}};
ImFont *Ui_FontName(void) { return sPanelFont[0].font; }
ImFont *Ui_FontForm(void) { return sPanelFont[1].font; }

// A choice of the list as an ImGui font (NULL: none can be used).
static ImFont *panel_font_load(int choice) {
    char path[1400];
    ImGuiIO &io = ImGui::GetIO();
    for (int i = choice > 0 ? choice : 1; i < MenuText_FontCount(); i++) {
        if (MenuText_FontFile(i, path, sizeof(path))) {
            return io.Fonts->AddFontFromFileTTF(path, 48.0f);
        }
        if (choice > 0) {
            break;
        }
    }
    return NULL;
}

static void fonts_apply(void) {
    for (PanelFont &pf : sPanelFont) {
        if (pf.pending < 0) {
            continue;
        }
        ImFont *f = panel_font_load(pf.pending);
        if (f != NULL) {
            if (pf.font != NULL) {
                ImGui::GetIO().Fonts->RemoveFont(pf.font);
            }
            pf.font = f;
            pf.choice = pf.pending;
            Port_SettingSave(pf.setting, MenuText_FontId(pf.choice));
            Port_SettingsWrite();
        }
        pf.pending = -1;
    }
}

// A combo of the game's fonts; the choice is loaded before the next frame.
static void font_picker(const char *label, PanelFont &pf, const char *tip) {
    if (ImGui::BeginCombo(label, pf.choice > 0 ? MenuText_FontName(pf.choice) : "Default")) {
        if (ImGui::Selectable("Default", pf.choice == 0)) {
            pf.pending = 0;
        }
        for (int i = 1; i < MenuText_FontCount(); i++) {
            ImGui::PushID(i);
            if (ImGui::Selectable(MenuText_FontName(i), pf.choice == i)) {
                pf.pending = i;
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("%s", tip);
}

// (9 Dec 2026, the user: "sometimes the name comes very big") The picture's rectangle (gUiPresent*, gs_gpu.c) is in
// the window's pixels, and these windows draw in its points: the same on Windows, but a Mac's Retina screen has two
// pixels to a point since the window has the screen's real pixels (82b70ea), and the names over the health bars,
// the stage and song names, the side bars and the save icon came out twice as large and in the wrong place.
static inline float pres_k(int i) {
    float k = i == 0 ? ImGui::GetIO().DisplayFramebufferScale.x : ImGui::GetIO().DisplayFramebufferScale.y;
    return k > 0.0f ? k : 1.0f;
}
static inline float pres_x(void) { return (float)gUiPresentX / pres_k(0); }
static inline float pres_y(void) { return (float)gUiPresentY / pres_k(1); }
static inline float pres_w(void) { return (float)gUiPresentW / pres_k(0); }
static inline float pres_h(void) { return (float)gUiPresentH / pres_k(1); }

static void bars_draw(void) {
    if (!sBarsTried) {
        sBarsTried = 1;
        sBarTrim = bar_texture("bars/trim.png", kBarsTrimPng, sizeof(kBarsTrimPng), &sBarTrimShape);
        sBarFill = bar_texture("bars/fill.png", kBarsFillPng, sizeof(kBarsFillPng), NULL);
    }
    if (sBarTrim == NULL || sBarFill == NULL) {
        return;
    }
    ImDrawList *dl = ImGui::GetBackgroundDrawList();
    float y0 = pres_y(), y1 = y0 + pres_h();
    float bar = pres_x(); // the width of each side
    float trim = pres_h() * sBarTrimShape;
    float u0 = 0.0f;
    if (trim > bar) { // a bar narrower than the border: the border's inner part
        u0 = 1.0f - bar / trim;
        trim = bar;
    }
    float lx = pres_x(), rx = lx + pres_w(); // the picture's two edges
    ImTextureRef tt((ImTextureID)(intptr_t)sBarTrim), ft((ImTextureID)(intptr_t)sBarFill);
    if (bar > trim) {
        dl->AddImage(ft, ImVec2(lx - bar, y0), ImVec2(lx - trim, y1), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f));
        dl->AddImage(ft, ImVec2(rx + trim, y0), ImVec2(rx + bar, y1), ImVec2(1.0f, 0.0f), ImVec2(0.0f, 1.0f));
        // In a fight: each side's fighter over the plain panel, with the border along the picture at half its size
        // (in proportion, twice down the height) so the fighter has more room (asked for).
        const int tiles = 2;
        float thin = trim / tiles;
        if (sBars == 2 && FightPanels_Draw(dl, lx, rx, y0, y1, bar, thin)) {
            float th = (y1 - y0) / tiles;
            for (int i = 0; i < tiles; i++) {
                float a = y0 + th * i, b = a + th;
                dl->AddImage(tt, ImVec2(lx - thin, a), ImVec2(lx, b), ImVec2(u0, 0.0f), ImVec2(1.0f, 1.0f));
                dl->AddImage(tt, ImVec2(rx, a), ImVec2(rx + thin, b), ImVec2(1.0f, 0.0f), ImVec2(u0, 1.0f));
            }
            return;
        }
    }
    dl->AddImage(tt, ImVec2(lx - trim, y0), ImVec2(lx, y1), ImVec2(u0, 0.0f), ImVec2(1.0f, 1.0f));
    dl->AddImage(tt, ImVec2(rx, y0), ImVec2(rx + trim, y1), ImVec2(1.0f, 0.0f), ImVec2(u0, 1.0f));
}

static void load_strips(void) {
    char path[600];
    // The names of added stages and songs are drawn by this overlay, over the menu: from a strip of pre-rendered
    // names if the install script made one (names.rgba in the folder), else as text (frame_build). Either way the
    // game leaves the name to the overlay, so the flags are set whenever the overlay exists.
    snprintf(path, sizeof(path), "%s/names.rgba", PortStages_Dir());
    sNameTex = PortStages_Dir()[0] != '\0' ? load_strip("BT3_STAGE_NAMES", path, &sNameW, &sNameH, &sNameCount, "stage-name") : NULL;
    snprintf(path, sizeof(path), "%s/names.rgba", PortSongs_Dir());
    sSongTex = PortSongs_Dir()[0] != '\0' ? load_strip("BT3_SONG_NAMES", path, &sSongW, &sSongH, &sSongCount, "song-name") : NULL;
    if (sNameTex == NULL) { sNameCount = 0; }
    if (sSongTex == NULL) { sSongCount = 0; }
    gUiNameReady = 1;
    gUiSongReady = 1;
}

// The size of the windows drawn here: the style below and every width written in this file are for a picture 1080
// pixels high, and a taller one makes them that much larger (2880 x 1800: 1.67), times the player's "Menu size"
// (setting ui_scale, in percent, 100 by default). U() is a width or height of this file at that size.
static float sUiScale = 1.0f;
static int sUiScalePct = -1;  // (the setting, read once)
static ImGuiStyle sBaseStyle; // (as style() makes it)
static inline float U(float v) { return v * sUiScale; }

static void ui_scale_apply(void) {
    ImGuiIO &io = ImGui::GetIO();
    float s = io.DisplaySize.y > 1080.0f ? io.DisplaySize.y / 1080.0f : 1.0f;
    if (sUiScalePct < 0) {
        sUiScalePct = Port_Setting("ui_scale", 100);
    }
    s *= (float)sUiScalePct / 100.0f;
    s = s < 0.5f ? 0.5f : s > 4.0f ? 4.0f : s;
    if (s != sUiScale) {
        ImGuiStyle &st = ImGui::GetStyle();
        float base = st.FontSizeBase;
        sUiScale = s;
        st = sBaseStyle;
        st.FontSizeBase = base;
        st.ScaleAllSizes(s);
        st.FontScaleMain = s;
    }
}

static void style() {
    ImGuiStyle &st = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    st.WindowRounding = 10.0f;
    st.FrameRounding = 6.0f;
    st.GrabRounding = 6.0f;
    st.TabRounding = 6.0f;
    st.PopupRounding = 6.0f;
    st.WindowPadding = ImVec2(18.0f, 16.0f);
    st.FramePadding = ImVec2(10.0f, 6.0f);
    st.ItemSpacing = ImVec2(10.0f, 9.0f);
    st.WindowBorderSize = 0.0f;
    st.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    ImVec4 *c = st.Colors;
    const ImVec4 accent(0.96f, 0.55f, 0.13f, 1.0f), accentDim(0.96f, 0.55f, 0.13f, 0.55f);
    c[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.08f, 0.11f, 0.96f);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = ImVec4(0.10f, 0.12f, 0.17f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.17f, 0.23f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.21f, 0.24f, 0.32f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.26f, 0.29f, 0.38f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.17f, 0.20f, 0.27f, 1.0f);
    c[ImGuiCol_ButtonHovered] = accentDim;
    c[ImGuiCol_ButtonActive] = accent;
    c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrab] = c[ImGuiCol_SliderGrabActive] = accent;
    c[ImGuiCol_Header] = ImVec4(0.96f, 0.55f, 0.13f, 0.30f);
    c[ImGuiCol_HeaderHovered] = accentDim;
    c[ImGuiCol_HeaderActive] = accent;
    c[ImGuiCol_Tab] = ImVec4(0.13f, 0.15f, 0.20f, 1.0f);
    c[ImGuiCol_TabHovered] = accentDim;
    c[ImGuiCol_TabSelected] = ImVec4(0.96f, 0.55f, 0.13f, 0.80f);
    c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.10f, 0.14f, 0.98f);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.03f);
    sBaseStyle = st;
    sUiScale = 1.0f;
}

static void language_init() {
    const char *override = getenv("BT3_MENU_LANG");
    char saved[16];
    Port_SettingText("menu_lang", "", saved, sizeof(saved));
    sLanguageCount = MenuTranslation_Available(sLanguages, (int)(sizeof(sLanguages) / sizeof(sLanguages[0])));
    sLanguageChoice = 0;
    const char *preferred = override != NULL && override[0] != '\0' ? override : saved[0] != '\0' ? saved : "en";
    for (int i = 0; i < sLanguageCount; i++) if (strcmp(sLanguages[i].locale, preferred) == 0) sLanguageChoice = i;
}

extern "C" void Ui_LanguageChosen(const char *locale) {
    if (locale == NULL) return;
    for (int i = 0; i < sLanguageCount; i++) {
        if (strcmp(sLanguages[i].locale, locale) == 0) {
            sLanguageChoice = i;
            sLanguageRestartPending = false;
            break;
        }
    }
}

static void language_choose(int choice) {
    if (choice < 0 || choice >= sLanguageCount) return;
    MenuTranslation_SaveChoice(sLanguages[choice].locale);
    sLanguageChoice = choice;
    sLanguageRestartPending = true;
}

int Ui_Init(SDL_Window *window, SDL_GPUDevice *device, void *gl_context, const char *gpu_name) {
    static const char *fonts[] = { // a proportional system font if there is one; else the library's built-in font
        "/usr/share/fonts/TTF/DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf", "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf", "C:\\Windows\\Fonts\\segoeui.ttf",
    };
    ImGui_ImplSDLGPU3_InitInfo info;

    snprintf(sGpuName, sizeof(sGpuName), "%s", gpu_name && gpu_name[0] ? gpu_name : "Unavailable");

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = NULL; // no window-layout file next to the game
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad; // (a controller opens it too: START + SELECT)
    style();
    Update_Cleanup(); // (the files the last update replaced, kept until this start: gs/net_update.c)
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        FILE *fp = fopen(fonts[i], "rb");
        if (fp != NULL) {
            fclose(fp);
            io.Fonts->AddFontFromFileTTF(fonts[i], 18.0f);
            break;
        }
    }
    { // the fight panels' faces: the two chosen ones (sPanelFont), and the list's first where one cannot be had
        if (io.Fonts->Fonts.Size == 0) {
            io.Fonts->AddFontDefault(); // (the window's font stays the first)
        }
        sFontBold = panel_font_load(0);
        for (PanelFont &pf : sPanelFont) {
            pf.choice = MenuText_FontChoice(Port_Setting(pf.setting, 0));
            pf.font = panel_font_load(pf.choice);
        }
    }
    if (device == NULL) { // the OpenGL back end (gs_gl.c), with its context current
        sGL = 1;
        if (!ImGui_ImplSDL3_InitForOpenGL(window, (SDL_GLContext)gl_context) || !ImGui_ImplOpenGL3_Init("#version 330 core")) {
            return 0;
        }
    } else {
        if (!ImGui_ImplSDL3_InitForSDLGPU(window)) {
            return 0;
        }
        info.Device = device;
        info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(device, window);
        info.MSAASamples = SDL_GPU_SAMPLECOUNT_1;
        if (!ImGui_ImplSDLGPU3_Init(&info)) {
            return 0;
        }
    }
    ImGui_ImplSDL3_SetGamepadMode(ImGui_ImplSDL3_GamepadMode_AutoAll, NULL, 0); // any connected controller works the window
    sDevice = device;
    sReady = true;
    language_init();
    load_strips(); /* the stage- and song-name overlays; the ready flags stay 0 if there is no strip */
    if (getenv("BT3_UI_OPEN") != NULL && !MenuTranslation_BootPending()) {
        sForceTab = atoi(getenv("BT3_UI_OPEN"));
        if (sForceTab == 9) { // testing: the online screen
            sForceTab = -1;
            gPortNetMenuRequest = 1;
        }
        if (sForceTab == 10) { // testing: the Tech tab (8 is the exit question's)
            sForceTab = 9;
        } else if (sForceTab == 11) { // testing: the Mods tab
            sForceTab = 8;
        } else if (sForceTab == 8) { // testing: the exit question
            sForceTab = -1;
            sQuit = true;
            PortQuit_Request();
        }
        sOpen = !sQuit;
        gPortOverlayOpen = 1;
    }
    return 1;
}

// The game gets nothing from keyboard or controller while the window or the exit question is up; and the button
// that closed either is not the game's.
static void input_owner(void) {
    int up = sOpen || sQuit;
    if (gPortOverlayOpen && !up) {
        PortInput_Swallow();
    }
    gPortOverlayOpen = up;
}

static void set_open(bool open) {
    if (open && sChat) {
        chat_close();
    }
    sOpen = open;
    sNet = false;
    sCapKind = 0;
    gPortInputCapture = 0;
    input_owner();
}

// The game's Options screen (src/menu/menu_x_c.c): "Screen" opens this window on Video, "Controller" on Controls
// (15 Nov 2026, the user: the graphics and the keyboard controls inside the game's own settings). The window is
// over the game's page; closing it goes back to that page.
extern "C" void Port_UiOpenTab(int tabIndex) {
    sForceTab = tabIndex;
    set_open(true);
}

static void capture(int kind, int player, int action) {
    sCapKind = kind; sCapPlayer = player; sCapAction = action; gPortInputCapture = 1;
    sCapUntil = SDL_GetTicks() + 5000;
    sPadHold = true;
}

// A controller button pressed in the window (not while it waits for a binding, a list is open or a field is edited).
static bool pad_pressed(ImGuiKey key) {
    return sCapKind == 0 && !sPadHold && !sQuit && !ImGui::IsAnyItemActive() &&
           !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) && ImGui::IsKeyPressed(key, false);
}

extern "C" void PortA11y_Say(const char *text, int flags);
extern "C" const char *PortA11y_Label(const char *label);
static void say_quit_button(int which, int flags);

int Ui_QuitAsk(void) {
    if (!sReady) {
        return 0;
    }
    if (sQuit) { return 1; }
    if (sOpen) { set_open(false); }
    sQuit = true;
    PortQuit_Request();
    input_owner();
    const char *translated = MenuTranslation_PortText(PORT_TEXT_QUIT_CONFIRM);
    PortA11y_Say(translated ? translated : PortA11y_Label("Close the game? Progress that was not saved is lost."), 1);
    say_quit_button(1, 0);
    PortA11y_Say(PortA11y_Label("Left and right choose, Enter confirms, Escape goes back to the game"), 0);
    return 1;
}

// The screen reader (a11y.c): it cannot see this window's question, which is drawn and not one of the game's screens,
// so the question, the button under the keyboard's focus and the keys are said here. Nothing while it is off.
static void say_quit_button(int which, int flags) {
    char text[128], pos[32];
    snprintf(pos, sizeof(pos), PortA11y_Label(", %d of %d"), which + 1, 2);
    snprintf(text, sizeof(text), "%s%s", PortA11y_Label(which == 0 ? "Exit" : "Cancel"), pos);
    PortA11y_Say(text, flags);
}

static void build_quit(void) {
    static int said = -1; // the button last said: 0 Exit, 1 Cancel
    ImGuiIO &io = ImGui::GetIO();
    bool stay = sQuitNo;
    int focus = -1;

    sQuitNo = false;
    if (!ImGui::IsPopupOpen("Exit game")) {
        ImGui::OpenPopup("Exit game");
    }
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Exit game", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings)) {
        const char *translated = MenuTranslation_PortText(PORT_TEXT_QUIT_CONFIRM);
        const char *kAsk = translated ? translated : "Close the game?\nUnsaved progress will be lost.";
        // the two buttons under the middle of the question (the window is as wide as its text)
        float line = ImGui::CalcTextSize(kAsk).x, pair = U(140.0f) * 2.0f + ImGui::GetStyle().ItemSpacing.x;
        ImGui::TextUnformatted(kAsk);
        ImGui::Spacing();
        if (line > pair) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (line - pair) * 0.5f);
        }
        if (ImGui::Button("Exit", ImVec2(U(140.0f), 0.0f))) {
            exit(0);
        }
        focus = ImGui::IsItemFocused() ? 0 : focus;
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(U(140.0f), 0.0f)) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false)) {
            stay = true;
        }
        focus = ImGui::IsItemFocused() ? 1 : focus;
        if (ImGui::IsWindowAppearing()) {
            ImGui::SetItemDefaultFocus(); // (on Cancel: a second press of the same button does not close the game)
            PortA11y_Say(translated ? translated : PortA11y_Label("Close the game? Progress that was not saved is lost."), 1);
            say_quit_button(1, 0);
            PortA11y_Say(PortA11y_Label("Left and right choose, Enter confirms, Escape goes back to the game"), 0);
            said = 1;
        } else if (focus >= 0 && focus != said) {
            say_quit_button(focus, 1);
            said = focus;
        }
        if (stay) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (stay) {
        sQuit = false;
        PortQuit_Dismiss();
        input_owner();
        PortA11y_Say(PortA11y_Label("Back to the game"), 1);
    }
}

// Dragon Net Battle: the first online window of the port, behind the main menu's item 4. Tenkaichi Budokai Online's
// screens (src/menu/port_tbo.c) do everything it does; it is opened from F1 > Online > Advanced, and listed in the
// main menu only when the player asks for it there (setting net_dnb_menu). Since 0.1.39 a match with a friend is a
// lobby's (gs/net_lobby.c), as on the screens: the Host tab opens a lobby (with a code, or on a port) with its rules,
// the Join tab joins one (its code, or its owner's address); the lobby itself is the screens' page, which the main
// menu opens as soon as this game is in one. There is no room of two and no "Watch" any more: a spectator is a
// lobby's member in a spectator's place. Quick match is as it was.
extern "C" {
extern volatile int gPortNetMenuRequest;
extern volatile int gPortNetWindowClose; // gs/state.c
}

static void net_open(void) {
    set_open(true);
    sNet = true;
    Port_LobbyHelloAsk(); // (once per opening: is there a newer release, and is this one still let in)
    gPortInputCapture = 1; // the game takes no input at all while this is open (it sits on the main menu behind it)
}

// Quick match (the third tab of the online screen): what stands under the queues.
static bool sNetBusy;   // the lobby is waiting or connecting
static int sQueue = -1; // the queue chosen: 0 single, 1 team, 2..4 DP battle of 10 / 15 / 20 DP

static void quick_status(int state, int &lastState, const char *name) {
    // A search ends by itself after three minutes: a window left open does not go on asking the service for hours,
    // and the player is told that nobody was there instead of being left to wonder. One press searches again.
    static const Uint64 kSearchMs = 180000;
    static Uint64 since;
    if (state == 3 && since != 0 && SDL_GetTicks() - since > kSearchMs) {
        Port_LobbyCancel();
        lastState = -5;
        state = 0;
    }
    if (state == 3 || state == 1) {
        ImGui::TextUnformatted(Port_LobbyCheckingData() ? "Checking your game data... The search begins when it is done."
                               : state == 1 ? "Found a player. Connecting..." : "Searching for a player in this queue...");
        if (state == 3 && since != 0 && !Port_LobbyCheckingData()) {
            Uint64 left = kSearchMs - (SDL_GetTicks() - since);
            ImGui::TextDisabled("Searching for %d:%02d more. Leave the window open.", (int)(left / 60000), (int)(left / 1000 % 60));
        }
        if (ImGui::Button("Cancel", ImVec2(U(120.0f), 0.0f))) {
            Port_LobbyCancel();
            lastState = 0;
        }
        return;
    }
    if (lastState == -3) {
        ImGui::TextWrapped("%s", Port_LobbyError());
    } else if (lastState == -4) {
        ImGui::TextWrapped("The two games could not reach each other, directly or through the relay. Search again for another player.");
    } else if (lastState == -2) {
        ImGui::TextWrapped("The other player's game is a different version. Search again.");
    } else if (lastState == -5) {
        ImGui::TextWrapped("Nobody was searching this queue in the last three minutes. Search again, or try another queue.");
    }
    // Quick match is with strangers: the original disc's data only (gs/net.c refuses the search otherwise; said here
    // before it is asked for). With friends, by code or address, the same data on both sides is enough.
    const char *refused = Port_LobbyQuickRefusal();
    if (refused != NULL && refused[0] != '\0' && lastState != -3) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.55f, 0.35f, 1.0f));
        ImGui::TextWrapped("%s", refused);
        ImGui::PopStyleColor();
    } else if (refused != NULL) {
        ImGui::TextDisabled("Checking your game data...");
    }
    ImGui::BeginDisabled(refused != NULL && refused[0] != '\0');
    bool search = ImGui::Button(lastState == -5 ? "Search again" : "Search for a match", ImVec2(U(200.0f), 0.0f));
    ImGui::EndDisabled();
    if (search) {
        since = SDL_GetTicks() + 1;
        // The same for everyone in a quick match, whoever turns out to be the host: rollback of up to 8 frames and
        // the input delay measured from the connection. (The Host tab's own choices are for matches with someone
        // you can agree them with; a stranger's saved ones were not to be inherited unseen.)
        Port_NetOptions(Port_RollCan() ? 8 : 0, -2);
        Port_NetSpeedSet(Port_NetSpeedStandard()); // (every quick match: the competitive standard)
        Port_NetRulesSet(sQueue == 0 ? 0 : sQueue == 1 ? 1 : 2, sQueue >= 2 ? sQueue - 2 : 0, 4);
        Port_NetNameSet(name);
        Port_SettingTextSave("net_name", name);
        Port_SettingSave("net_queue", sQueue);
        Port_SettingsWrite();
        lastState = 0;
        Port_LobbyStartQuick(sQueue);
    }
}

static void build_net(void) {
    static char name[17] = "Player", address[64] = "", port[8] = "7000";
    static const int kRollFrames[] = {0, 2, 4, 6, 8, 12, 16}; // (the Host tab's rollback choices, in frames)
    static int tab, roll = -1, delay = 1, battle = -1, timeLimit = 3, speed = -1;
    static bool useCode = true;       // a lobby with a code (no port forwarding) or on a port
    static char roomCode[8] = "";     // the code to join with
    static int lastState = 0;         // what the search said last (for its messages after a failure)
    ImGuiIO &io = ImGui::GetIO();
    bool open = true;

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(U(560.0f), 0.0f), ImGuiCond_Appearing);
    if (pad_pressed(ImGuiKey_GamepadFaceRight)) { // Circle / B: out of the window, as its close button
        open = false;
    }
    if (ImGui::Begin("Dragon Net Battle", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
        {
            int min = 0, latest = 0, mine = Port_LobbyRelease(&min, &latest);
            if (min > mine) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.55f, 0.35f, 1.0f));
                ImGui::TextWrapped("Update available. Online servers are unreachable until you update.");
                ImGui::PopStyleColor();
                ImGui::TextDisabled("You have 0.%d.%d; 0.%d.%d or newer is needed. github.com/z3xox/Tenkaichi3Decomp/releases", mine / 100, mine % 100, min / 100, min % 100);
                ImGui::Separator();
            } else if (latest > mine) {
                ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "Update available: release 0.%d.%d.", latest / 100, latest % 100);
                ImGui::TextDisabled("F1 to update, or github.com/z3xox/Tenkaichi3Decomp/releases");
                ImGui::Separator();
            }
            if (Port_OnlineBlocked() != NULL) { // an update is under way (gs/net_update.c): no new session starts
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.55f, 0.35f, 1.0f));
                ImGui::TextWrapped("%s", Port_OnlineBlocked());
                ImGui::PopStyleColor();
                ImGui::Separator();
            }
        }
        ImGui::TextWrapped("Fight players on other computers. One of you opens a lobby, the others join it with its code or "
                           "the owner's address; its page (Tenkaichi Budokai Online) has the places, the rules and the matches.");
        ImGui::Spacing();
        ImGui::SetNextItemWidth(U(260.0f));
        {
            static bool read;
            if (!read) { // the name used last time
                read = true;
                Port_SettingText("net_name", "Player", name, sizeof(name));
            }
        }
        ImGui::InputText("Player name", name, sizeof(name));
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            Port_SettingTextSave("net_name", name);
            Port_SettingsWrite();
        }
        ImGui::Spacing();
        if (ImGui::BeginTabBar("net")) {
            // BT3_UI_NET_TAB=host|quick|join (testing, with BT3_UI_OPEN=9): the online screen opens on that tab
            static const char *firstTab = getenv("BT3_UI_NET_TAB");
            static int firstFrames = 10; // (not on the tab bar's first frame alone: it has no tabs yet then)
            auto tabFlags = [](const char *which) {
                ImGuiTabItemFlags f = firstTab != NULL && strcmp(firstTab, which) == 0 ? ImGuiTabItemFlags_SetSelected : 0;
                return f;
            };
            if (ImGui::BeginTabItem("Host", NULL, tabFlags("host"))) {
                static const char *const kRoll[] = {"Off (wait for each other)", "Up to 2 frames", "Up to 4 frames", "Up to 6 frames", "Up to 8 frames",
                                                    "Up to 12 frames (long or unsteady line)", "Up to 16 frames (long or unsteady line)"};
                tab = 0;
                ImGui::Checkbox("Use a code (no port forwarding needed)", &useCode);
                ImGui::SetItemTooltip("Your lobby gets a short code to tell the others, and the games find each other through a\n"
                                      "small matchmaking service. Works with most home routers. Without it the lobby is on a port,\n"
                                      "which must be reachable from the others (port forwarding or a virtual network).");
                ImGui::BeginDisabled(useCode);
                ImGui::SetNextItemWidth(U(120.0f));
                ImGui::InputText("Port", port, sizeof(port), ImGuiInputTextFlags_CharsDecimal);
                ImGui::EndDisabled();
                if (roll < 0) { // the choices of last time (new names: the first ones' defaults were 4 frames and delay 1)
                    int saved = Port_RollCan() ? Port_Setting("net_rollback2", 8) : 0;
                    roll = saved > 8 ? (saved > 12 ? 6 : 5) : saved / 2;
                    delay = Port_Setting("net_delay2", -1) + 1; // 0 = automatic, else the delay + 1
                    if (roll < 0 || roll > 6) { roll = 4; }
                    if (delay < 0 || delay > 7) { delay = 0; }
                }
                ImGui::BeginDisabled(!Port_RollCan());
                ImGui::SetNextItemWidth(U(260.0f));
                ImGui::Combo("Rollback", &roll, kRoll, 7);
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                    ImGui::SetTooltip("With rollback your own moves come out at once and the game corrects itself when the\n"
                                      "other player's buttons arrive. More frames cope with a slower connection and cost\n"
                                      "more processor time. 12 or 16: the picture keeps going through the other player's lag spikes\n"
                                      "(a connection that drops out now and then), with a small jump when the game corrects itself.\n"
                                      "Off: both games wait for each other every frame.");
                }
                ImGui::SetNextItemWidth(U(260.0f));
                {
                    static const char *const kDelay[] = {"Automatic (from the connection)", "0 frames", "1 frame", "2 frames", "3 frames",
                                                         "4 frames", "5 frames", "6 frames"};
                    ImGui::Combo("Input delay", &delay, kDelay, 8);
                }
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("How long after a press your own move comes out. A slow connection needs more, or the game\n"
                                      "has to guess too far ahead and stutters. Automatic measures the connection when the match\n"
                                      "starts: 1 frame on a good one, more on a slow one.");
                }
                {
                    // The match's rules: the game's own versus menu is not shown online, so they are chosen here.
                    static const char *const kBattle[] = {"Single battle", "Team battle", "DP battle (10 DP)", "DP battle (15 DP)", "DP battle (20 DP)"};
                    static const char *const kTime[] = {"60 seconds", "90 seconds", "180 seconds", "240 seconds", "No limit"};
                    if (battle < 0) {
                        battle = Port_Setting("net_battle", 0);
                        timeLimit = Port_Setting("net_time", 3);
                        if (battle < 0 || battle > 4) { battle = 0; }
                        if (timeLimit < 0 || timeLimit > 4) { timeLimit = 3; }
                    }
                    ImGui::Spacing();
                    ImGui::SetNextItemWidth(U(260.0f));
                    ImGui::Combo("Battle", &battle, kBattle, 5);
                    ImGui::SetNextItemWidth(U(260.0f));
                    ImGui::Combo("Time limit", &timeLimit, kTime, 5);
                    {
                        if (speed < 0) {
                            speed = Port_Setting("net_speed_host", Port_NetSpeedStandard()) /* (a new name with 0.1.31: the standard went from 120 to 114) */;
                        }
                        ImGui::SetNextItemWidth(U(260.0f));
                        ImGui::SliderInt("Game speed", &speed, 100, 150, "%d%%", ImGuiSliderFlags_AlwaysClamp);
                        ImGui::SetItemTooltip("How fast the match runs, for both players; the sound keeps its pitch.\n"
                                              "100%% is the game's own speed. %d%% is the competitive standard, and what\n"
                                              "quick matches run at.\n"
                                              "With a player on 0.1.29 only 100%% and 120%% are possible, with an older\n"
                                              "release only 100%%.", Port_NetSpeedStandard());
                    }
                }
                ImGui::TextDisabled("The lobby's first rules; its owner changes them on its page. Everyone needs the same game data.");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Quick match", NULL, tabFlags("quick"))) {
                static const char *const kQueue[] = {"Single battle", "Team battle", "DP battle (10 DP)", "DP battle (15 DP)", "DP battle (20 DP)"};
                static Uint64 asked;
                bool busy = sNetBusy; // (a search is under way: the queue is not changed under it)
                tab = 2;
                if (sQueue < 0) {
                    sQueue = Port_Setting("net_queue", 0);
                    if (sQueue < 0 || sQueue > 4) { sQueue = 0; }
                }
                {
                    // How many wait: asked when the tab is opened and then every thirty seconds, but only while the
                    // player is doing something here (a window left open all day asks nothing after two minutes),
                    // and not during a search (the search hears from the service anyway).
                    static Uint64 active;
                    bool moved = io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f || ImGui::IsAnyItemActive();
                    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END && !moved; k++) {
                        moved = ImGui::IsKeyDown((ImGuiKey)k);
                    }
                    if (moved || active == 0) {
                        active = SDL_GetTicks() + 1;
                    }
                    if (!sNetBusy && (asked == 0 || (SDL_GetTicks() - asked > 30000 && SDL_GetTicks() - active < 120000))) {
                        asked = SDL_GetTicks() + 1;
                        Port_LobbyQueuesAsk();
                    }
                }
                ImGui::TextWrapped("Be matched with whoever is searching the same queue. All quick matches have no time limit and run at %d%% speed, "
                                   "between games with the original disc's data.", Port_NetSpeedStandard());
                ImGui::BeginDisabled(busy);
                for (int i = 0; i < 5; i++) {
                    char label[80];
                    int n = Port_LobbyQueueWaiting(i);
                    if (n < 0) {
                        snprintf(label, sizeof(label), "%s", kQueue[i]);
                    } else {
                        snprintf(label, sizeof(label), "%s   (%d searching)###q%d", kQueue[i], n, i);
                    }
                    ImGui::RadioButton(label, &sQueue, i);
                    UiA11y_Radio(sQueue == i);
                }
                ImGui::EndDisabled();
                ImGui::TextDisabled("The two games connect to each other directly when they can, as in most online fighting");
                ImGui::TextDisabled("games: a player who inspects their own network traffic can see the other's address.");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Join", NULL, tabFlags("join"))) {
                tab = 1;
                ImGui::SetNextItemWidth(U(120.0f));
                ImGui::InputText("Room code", roomCode, sizeof(roomCode), ImGuiInputTextFlags_CharsUppercase | ImGuiInputTextFlags_CharsNoBlank);
                ImGui::SameLine();
                if (ImGui::Button("Paste")) { // the letters and digits of what was copied, as capitals
                    char *clip = SDL_GetClipboardText();
                    size_t n = 0;
                    for (const char *c = clip; c != NULL && *c != '\0' && n + 1 < sizeof(roomCode); c++) {
                        if ((*c >= '0' && *c <= '9') || (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z')) {
                            roomCode[n++] = (char)(*c >= 'a' ? *c - 32 : *c);
                        }
                    }
                    roomCode[n] = '\0';
                    SDL_free(clip);
                }
                ImGui::TextDisabled("or, without a code, the host's address and port:");
                ImGui::BeginDisabled(roomCode[0] != '\0');
                ImGui::SetNextItemWidth(U(260.0f));
                ImGui::InputText("Host's address", address, sizeof(address));
                ImGui::SetNextItemWidth(U(120.0f));
                ImGui::InputText("Port", port, sizeof(port), ImGuiInputTextFlags_CharsDecimal);
                ImGui::EndDisabled();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
            if (firstTab != NULL && --firstFrames <= 0) {
                firstTab = NULL;
            }
        }
        ImGui::Spacing();
        {
            int state = Port_LobbyPoll();
            sNetBusy = state == 1 || state == 3;
            if (state == 5) { // the code or address was a lobby's: this game is its member; its screen is the game's
                Port_LobbyCancel(); // (the lobby has the socket now)
                const char *said = MenuTranslation_PortText(PORT_TEXT_LOBBY_JOINED);
                Port_UiNotice(said != NULL ? said : "You are in the lobby. Its screen opens from the main menu (Tenkaichi Budokai Online).");
                set_open(false);
                ImGui::End();
                return;
            }
            static Uint64 joinedAt; // (the user's lobby picture: both stand in it for a moment, then the match starts)
            if (state == 2 && joinedAt == 0) {
                joinedAt = SDL_GetTicks();
            }
            if (state == 1 || state == 3 || joinedAt != 0) {
                lobby_draw(joinedAt != 0);
            }
            if (state == 2 && SDL_GetTicks() - joinedAt >= 2500) {
                joinedAt = 0;
                Port_LobbyLaunch(); // the other player is there: the game turns into the session at its next blank
                set_open(false);
                sNet = false;
            } else if (state != 2) {
                joinedAt = 0;
            }
            bool byCode = tab == 0 ? useCode : roomCode[0] != '\0';
            if (state != 0) {
                lastState = state;
            }
            if (tab == 2) {
                quick_status(state, lastState, name);
            } else if (state == 3 || state == 1) { // joining a code: asking the service, then reaching the lobby's owner
                ImGui::TextUnformatted(Port_LobbyCheckingData() ? "Checking your game data... Connecting begins when it is done."
                                       : state == 1 ? "Found the lobby. Connecting to its owner..." : "Looking for the lobby...");
                if (ImGui::Button("Cancel", ImVec2(U(120.0f), 0.0f))) {
                    Port_LobbyCancel();
                    lastState = 0;
                }
            } else {
                if (lastState == -3) {
                    ImGui::TextWrapped("%s", Port_LobbyError());
                } else if (lastState == -4) {
                    ImGui::TextWrapped("The two games could not reach each other, directly or through the relay. "
                                       "Hosting on a port (with port forwarding or a virtual network such as Tailscale) still works.");
                }
                bool can = Port_OnlineBlocked() == NULL && (byCode ? (tab == 0 || strlen(roomCode) == 6) : atoi(port) > 0 && atoi(port) < 65536 && (tab == 0 || address[0] != '\0'));
                bool lobby = false; // a lobby was opened or joined: its page is the screens' (the main menu opens it)
                ImGui::BeginDisabled(!can);
                if (ImGui::Button(tab == 0 ? "Open a lobby" : "Join the lobby", ImVec2(U(200.0f), 0.0f))) {
                    Port_NetNameSet(name);
                    Port_SettingTextSave("net_name", name);
                    lastState = 0;
                    if (tab == 0) {
                        if (roll < 0) {
                            roll = Port_RollCan() ? 4 : 0;
                        }
                        if (battle < 0) {
                            battle = 0;
                        }
                        if (speed < 0) {
                            speed = Port_NetSpeedStandard();
                        }
                        Port_SettingSave("net_speed_host", speed);
                        Port_SettingSave("net_battle", battle);
                        Port_SettingSave("net_time", timeLimit);
                        Port_SettingSave("net_rollback2", kRollFrames[roll]);
                        Port_SettingSave("net_delay2", delay - 1);
                        Port_LobbyCancel();
                        Port_LobbyCreate(useCode ? 1 : 0, useCode ? 0 : atoi(port), battle, timeLimit, speed, kRollFrames[roll], delay); // (the lobby's delay: 0 automatic, else frames + 1, as here)
                        lobby = true;
                    } else if (byCode) {
                        Port_NetOptions(-1, -1);
                        Port_LobbyStartCode(0, roomCode); // (a lobby's code: Port_LobbyPoll says 5, below, and this game is its member)
                    } else {
                        Port_LobbyCancel();
                        Port_LobbyJoin(address, atoi(port));
                        lobby = true;
                    }
                    Port_SettingsWrite();
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (ImGui::Button("Back", ImVec2(U(120.0f), 0.0f))) {
                    open = false;
                }
                if (lobby) {
                    const char *said = MenuTranslation_PortText(PORT_TEXT_LOBBY_JOINED);
                    Port_UiNotice(said != NULL ? said : "You are in the lobby. Its screen opens from the main menu (Tenkaichi Budokai Online).");
                    set_open(false);
                    ImGui::End();
                    return;
                }
                if (state == -2) {
                    ImGui::TextWrapped("The other game is a different version. Everyone needs the same release.");
                } else if (state < 0) {
                    ImGui::TextWrapped("The search could not be started.");
                }
            }
        }
        ImGui::Spacing();
        ImGui::TextDisabled("In a match both players get the same roster, with everything unlocked, and your own save is");
        ImGui::TextDisabled("left alone. When the match ends everyone is back on the lobby's page.");
    }
    ImGui::End();
    if (!open) {
        Port_LobbyCancel();
        set_open(false);
    }
}

void Ui_Toggle(void) {
    if (sReady && !sQuit) {
        set_open(!sOpen);
    }
}

static void bind(int value) {
    if (sCapAction == PORT_ACTIONS) { // the row "Open this window"
        if (sCapKind == 1) {
            *PortInput_OverlayKey() = value > 0 ? value : SDL_SCANCODE_F1; // (cleared = F1 again: a keyboard always has a way in)
        } else if (value < PORT_PAD_LT) { // (a button, not a trigger)
            *PortInput_OverlayPad() = value;
        }
    } else if (sCapAction == PORT_ACTIONS + 1) { // the row "Open online chat"
        if (sCapKind == 1) {
            *PortInput_ChatKey() = value > 0 ? value : SDL_SCANCODE_TAB;
        }
    } else if (sCapKind == 1) {
        PortInput_Keys(sCapPlayer)[sCapAction] = value;
    } else {
        PortInput_PadButtons(sCapPlayer)[sCapAction] = value;
    }
    PortInput_Save();
}

static bool chat_can_open(void) {
    return sReady && !sOpen && !sQuit && PortChat_Enabled() && Port_NetActive() && !Port_NetSpectating();
}

static void chat_open(void) {
    sChat = true;
    sChatFocus = true;
    sChatKeyHeld = true;
    sChatSoon = false;
    gPortChatTyping = 1;
    ImGui::GetIO().ClearInputKeys(); // (it saw none of the keys while the line was put away: no key is down for it)
}

static void chat_close(void) {
    sChat = false;
    gPortChatTyping = 0;
    PortInput_SwallowKeys(); // (Enter, which sent the line, is START: not the game's until it is let go)
}

// The chat while a line is typed: the keyboard is the line's; Esc puts it away. 1 = the event was used.
static int chat_event(const SDL_Event *ev) {
    int key = *PortInput_ChatKey();
    if (ev->type == SDL_EVENT_KEY_DOWN && ev->key.scancode == SDL_SCANCODE_ESCAPE) {
        chat_close();
        return 1;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN && !sChatKeyHeld && !ev->key.repeat && key > 0 && (int)ev->key.scancode == key) {
        chat_close();
        return 1;
    }
    if (ev->type == SDL_EVENT_KEY_UP && (int)ev->key.scancode == key) {
        sChatKeyHeld = false;
    }
    if (ev->type == SDL_EVENT_TEXT_INPUT && sChatKeyHeld) { // the letter of the key that opened the line
        return 1;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP || ev->type == SDL_EVENT_TEXT_INPUT || ev->type == SDL_EVENT_TEXT_EDITING ||
        ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_BUTTON_UP || ev->type == SDL_EVENT_MOUSE_WHEEL ||
        ev->type == SDL_EVENT_MOUSE_MOTION) {
        ImGui_ImplSDL3_ProcessEvent(ev);
    }
    return ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP || ev->type == SDL_EVENT_TEXT_INPUT ||
           ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_BUTTON_UP || ev->type == SDL_EVENT_MOUSE_WHEEL;
}

// 18 Nov 2026 (the user: "when I use my mouse I want to see the pointer, so I can click anything"): when the mouse
// was last moved or clicked; a key or a controller button puts it out of use (0) and the pointer goes again
static Uint64 sMouseSeen;

// (7 Dec 2026, the user: MIC OFF / SPEAKER OFF of an online match could not be clicked, and the meter wants an X to
// put it away) Over the game, without the settings window, the corner windows with buttons (the meter, its small
// button, the mic badge) get the mouse: its moves, and a click that lands on one of them, which then is not the game's
// (a fight's left click is Triangle: gs_input.c leaves the buttons of Ui_MouseTaken out). Anywhere else a click is the
// game's as before.
static bool sCornerMouse;         // this frame drew one of them
static SDL_AtomicInt sMouseTaken; // SDL_BUTTON_MASK bits: pressed on one of them, not let go yet

extern "C" int Ui_MouseTaken(void) {
    return SDL_GetAtomicInt(&sMouseTaken);
}

static int corner_mouse_event(const SDL_Event *ev) {
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        int bit = (int)SDL_BUTTON_MASK(ev->button.button), taken = SDL_GetAtomicInt(&sMouseTaken);
        ImGui_ImplSDL3_ProcessEvent(ev); // (always: a press the windows saw is let go there even when they have gone)
        SDL_SetAtomicInt(&sMouseTaken, taken & ~bit);
        return (taken & bit) != 0;
    }
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN) { // (a press whose letting go went elsewhere, the settings window: forgotten)
        SDL_SetAtomicInt(&sMouseTaken, SDL_GetAtomicInt(&sMouseTaken) & ~(int)SDL_BUTTON_MASK(ev->button.button));
    }
    if (!sCornerMouse) {
        return 0;
    }
    if (ev->type == SDL_EVENT_MOUSE_MOTION) {
        ImGui_ImplSDL3_ProcessEvent(ev);
        return 0;
    }
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        bool over = ImGui::GetIO().WantCaptureMouse; // (the last frame's: the pointer over one of them)
        if (over) {
            ImGui_ImplSDL3_ProcessEvent(ev);
            SDL_SetAtomicInt(&sMouseTaken, SDL_GetAtomicInt(&sMouseTaken) | (int)SDL_BUTTON_MASK(ev->button.button));
            return 1;
        }
    }
    return 0;
}

// 9 Dec 2026 (the user: "some buttons in the online lobby do not work"): the game's own menus (the lobby page) read
// the mouse once a frame from SDL_GetMouseState, so a press that went down and up between two frames (a trackpad tap,
// a quick click) was never seen. Every press is counted here as it happens, and Port_MenuPointerPoll takes the count.
static SDL_AtomicInt sPtrPressL, sPtrPressR;
static int quit_plate(float wx, float wy); // (below: the Yes / No plate of the question before closing at a window point)

int Ui_Event(const SDL_Event *ev) {
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        SDL_AddAtomicInt(ev->button.button == SDL_BUTTON_RIGHT ? &sPtrPressR : &sPtrPressL, ev->button.button == SDL_BUTTON_LEFT || ev->button.button == SDL_BUTTON_RIGHT ? 1 : 0);
    }
    if (ev->type == SDL_EVENT_MOUSE_MOTION || ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_WHEEL) {
        sMouseSeen = SDL_GetTicks();
    } else if (ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        sMouseSeen = 0;
    }
    if (!sReady) {
        return 0;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_ADDED || ev->type == SDL_EVENT_GAMEPAD_REMOVED) { // (also while it is closed: its list of controllers)
        ImGui_ImplSDL3_ProcessEvent(ev);
        return 0;
    }
    // 18 Nov 2026 (the user: "Esc not working, and the x in the right corner not working"): the Friends window (the
    // lobby's +INVITE, ONLINE FRIENDS, RANKING) opens without the settings window, which alone was given the mouse and
    // the keys: nothing in it could be clicked or typed. While it is open it gets them first; Esc or the
    // controller's Circle / B closes it; what it does not use goes on to the game.
    if (!sOpen && !sQuit && !sChat && PortFriends_IsShown()) {
        ImGuiIO &io = ImGui::GetIO();
        if ((ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && ev->key.scancode == SDL_SCANCODE_ESCAPE) ||
            (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && ev->gbutton.button == SDL_GAMEPAD_BUTTON_EAST)) {
            PortFriends_Hide();
            return 1;
        }
        if (ev->type == SDL_EVENT_MOUSE_MOTION) {
            ImGui_ImplSDL3_ProcessEvent(ev);
            return 0;
        }
        if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_BUTTON_UP || ev->type == SDL_EVENT_MOUSE_WHEEL) {
            ImGui_ImplSDL3_ProcessEvent(ev);
            return io.WantCaptureMouse ? 1 : 0;
        }
        if (ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP || ev->type == SDL_EVENT_TEXT_INPUT ||
            ev->type == SDL_EVENT_TEXT_EDITING) {
            ImGui_ImplSDL3_ProcessEvent(ev);
            if (io.WantTextInput) { // (a friend code being typed: the letters are the box's, not the lobby's)
                return 1;
            }
        }
    }
    if (!sOpen && !sQuit && !sChat && corner_mouse_event(ev)) { // the meter's X, MIC / SPEAKER (above)
        return 1;
    }
    if (!sOpen && !sQuit && !sChat && PortInput_TboEvent(ev)) { // typed on a keypad of Tenkaichi Budokai Online
        return 1;
    }
    if (sQuit && PortQuit_Active()) { // game dialog: keyboard and controller operate its native Yes / No plates
        // 9 Dec 2026 (the user: buttons that did not work; a click on No did nothing and went on to the page behind):
        // the mouse too. Pointing at a plate moves the cursor there, a click on it presses it; a right click is No.
        if ((ev->type == SDL_EVENT_MOUSE_MOTION || ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN) && PortQuit_Ready()) {
            int plate = ev->type == SDL_EVENT_MOUSE_MOTION ? quit_plate(ev->motion.x, ev->motion.y) : quit_plate(ev->button.x, ev->button.y);
            if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev->button.button == SDL_BUTTON_RIGHT) {
                PortQuit_Action(PORT_QUIT_CANCEL);
            } else if (plate >= 0 && plate != PortQuit_Cursor()) {
                say_quit_button(plate, 1);
                PortQuit_Action(PORT_QUIT_MOVE);
            } else if (plate >= 0 && ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev->button.button == SDL_BUTTON_LEFT) {
                PortQuit_Action(PORT_QUIT_CONFIRM);
            }
            return 1;
        }
        if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat) {
            SDL_Scancode key = ev->key.scancode;
            if (key == SDL_SCANCODE_ESCAPE) { PortQuit_Action(PORT_QUIT_CANCEL); }
            else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER || key == SDL_SCANCODE_SPACE) {
                PortQuit_Action(PORT_QUIT_CONFIRM);
            } else if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_RIGHT ||
                       key == SDL_SCANCODE_UP || key == SDL_SCANCODE_DOWN) {
                if (PortQuit_Ready()) { say_quit_button(1 - PortQuit_Cursor(), 1); }
                PortQuit_Action(PORT_QUIT_MOVE);
            }
        } else if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            SDL_GamepadButton button = (SDL_GamepadButton)ev->gbutton.button;
            if (button == SDL_GAMEPAD_BUTTON_SOUTH) { PortQuit_Action(PORT_QUIT_CONFIRM); }
            else if (button == SDL_GAMEPAD_BUTTON_EAST) { PortQuit_Action(PORT_QUIT_CANCEL); }
            else if (button == SDL_GAMEPAD_BUTTON_DPAD_LEFT || button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT ||
                     button == SDL_GAMEPAD_BUTTON_DPAD_UP || button == SDL_GAMEPAD_BUTTON_DPAD_DOWN) {
                if (PortQuit_Ready()) { say_quit_button(1 - PortQuit_Cursor(), 1); }
                PortQuit_Action(PORT_QUIT_MOVE);
            }
        }
        return 1;
    }
    if (sChat && !sOpen && !sQuit) {
        return chat_event(ev);
    }
    if (!sOpen && !sQuit && Port_NetSpectating() && ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && ev->key.scancode == SDL_SCANCODE_ESCAPE) {
        gPortSpecMenuAsk = 1; // a spectator's own pause menu (the game's, over the match: only on this screen)
        return 1;
    }
    if (!sOpen && !sQuit && Port_NetSpectating() &&
        ((ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && ev->key.scancode == SDL_SCANCODE_V) ||
         (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && ev->gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))) {
        spec_view_next(); // (a spectator's keys and controller play nobody: the view is all they change)
        return 1;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && *PortInput_ChatKey() > 0 && (int)ev->key.scancode == *PortInput_ChatKey() &&
        chat_can_open()) {
        chat_open();
        return 1;
    }
    if (sQuit) { // fallback when the native dialog resource cannot be loaded
        if (ev->type == SDL_EVENT_KEY_DOWN && ev->key.scancode == SDL_SCANCODE_ESCAPE) {
            sQuitNo = sQuitNo || !ev->key.repeat; // (taken away where it is drawn)
            return 1;
        }
        ImGui_ImplSDL3_ProcessEvent(ev);
        return ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP || ev->type == SDL_EVENT_TEXT_INPUT ||
               ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_BUTTON_UP || ev->type == SDL_EVENT_MOUSE_WHEEL;
    }
    if (!sOpen) {
        return 0;
    }
    if (sCapKind != 0) { // the next key or button is the binding; Esc leaves it as it was, Delete clears it
        bool done = false;
        if (ev->type == SDL_EVENT_KEY_DOWN) {
            if (ev->key.scancode == SDL_SCANCODE_DELETE || ev->key.scancode == SDL_SCANCODE_BACKSPACE) {
                bind(sCapKind == 1 ? 0 : -1);
            } else if (ev->key.scancode != SDL_SCANCODE_ESCAPE && sCapKind == 1) {
                bind((int)ev->key.scancode);
            }
            done = ev->key.scancode == SDL_SCANCODE_ESCAPE || ev->key.scancode == SDL_SCANCODE_DELETE ||
                   ev->key.scancode == SDL_SCANCODE_BACKSPACE || sCapKind == 1;
        } else if (sCapKind == 2 && ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            bind((int)ev->gbutton.button);
            done = true;
        } else if (sCapKind == 2 && ev->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && ev->gaxis.value > 20000 &&
                   (ev->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || ev->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) {
            bind(ev->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? PORT_PAD_LT : PORT_PAD_RT);
            done = true;
        }
        if (done) {
            sCapKind = 0;
            gPortInputCapture = 0;
        }
        if (ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP) {
            return 1;
        }
    } else if (ev->type == SDL_EVENT_KEY_DOWN && ev->key.scancode == SDL_SCANCODE_ESCAPE) {
        set_open(false);
        return 1;
    }
    ImGui_ImplSDL3_ProcessEvent(ev);
    return ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP || ev->type == SDL_EVENT_TEXT_INPUT ||
           ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_BUTTON_UP || ev->type == SDL_EVENT_MOUSE_WHEEL;
}

static const char *pad_source_name(int src) {
    static const char *names[] = {"A / Cross", "B / Circle", "X / Square", "Y / Triangle", "Back / Select", "Guide", "Start",
                                  "Left stick click", "Right stick click", "Left shoulder", "Right shoulder", "D-pad up",
                                  "D-pad down", "D-pad left", "D-pad right", "Misc 1", "Right paddle 1", "Left paddle 1",
                                  "Right paddle 2", "Left paddle 2", "Touchpad"};
    static char other[24];
    if (src == PORT_PAD_LT) { return "Left trigger"; }
    if (src == PORT_PAD_RT) { return "Right trigger"; }
    if (src < 0) { return "-"; }
    if (src < (int)(sizeof(names) / sizeof(names[0]))) { return names[src]; }
    snprintf(other, sizeof(other), "Button %d", src);
    return other;
}

static bool tab(const char *label, int index) {
    ImGuiTabItemFlags flags = sForceTab == index ? ImGuiTabItemFlags_SetSelected : 0;
    bool on = ImGui::BeginTabItem(label, NULL, flags);
    if (on && sForceTab < 0) {
        sTab = index;
    }
    return on;
}

extern "C" int GsDraw_AutoQuality(void);       // gs_draw.c: automatic quality (18 Nov 2026)
extern "C" int GsDraw_SmoothLevel(void);       // gs_draw.c: smooth models (28 Nov 2026)
extern "C" void GsDraw_SmoothSet(int lv);
extern "C" void GsDraw_AutoQualitySet(int on);
/* (29 Nov 2026, the user: "the normal with 60 fps as a starting preset, and the very good graphics as a separate option
   for when we want it") Graphics presets. Normal: 4x held at 60 pictures a second on a GTX 1650 / i5-9300H laptop
   (measured with tools\fps_bench.ps1: what costs the processor time is the smooth models' extra triangles, the rim
   light's second drawing of the fighters and the texture packs' look-ups; the graphics chip is idle either way).
   Advanced: everything the PC adds (the look of 28 Nov), for a faster PC. Setting "gfx_preset": 0 custom (a value
   changed by hand), 1 Normal, 2 Advanced. */
static void mod_look_set(int on, int rim) {
    Mods_Lock();
    for (int i = 0; i < Mods_Count(); i++) {
        ModsInfo *m = Mods_Info(i);
        if (strcmp(m->folder, "modern_look") != 0) {
            continue;
        }
        m->enabled = on;
        for (int k = 0; k < m->settings; k++) {
            if (strcmp(m->set[k].id, "rim") == 0) {
                m->set[k].value = rim;
            }
        }
    }
    Mods_Unlock();
    Mods_SettingChanged();
}
static void preset_apply(PortVideo &v, int p) {
    const bool adv = p == 2;
    v.scale = 4;
    v.texPack = adv ? 1 : PRESET_NORMAL_TEXPACK;
    GsDraw_AutoQualitySet(0);
    gsInterp = 1; /* 60 pictures a second: the display's own rate (120 only costs time on a 60 Hz screen) */
    Port_SettingSave("interp", 1);
    Port_SettingSave("render_thread", 1); /* (from the next start) */
    GsDraw_SmoothSet(adv ? 4 : PRESET_NORMAL_SMOOTH);
    mod_look_set(1, adv ? 100 : PRESET_NORMAL_RIM);
    Port_SettingSave("gfx_preset", p);
    Port_SettingsWrite();
}

static void video_tab(PortVideo &v) {
    static const struct { const char *name; int milli; } aspects[] = {{"4:3 (original)", 1333}, {"16:10", 1600}, {"16:9", 1778}, {"21:9", 2389}, {"32:9", 3556}};
    char label[64];
    int best = 0, count = 0;

    {
        static const char *kPreset[] = {"Custom", "Normal: smooth 60 at 4x", "Advanced graphics (a faster PC)"};
        int p = Port_Setting("gfx_preset", 0);
        p = p < 0 || p > 2 ? 0 : p;
        ImGui::SetNextItemWidth(U(416.0f));
        if (ImGui::Combo("Graphics preset", &p, kPreset, 3) && p != 0) {
            preset_apply(v, p);
        }
        ImGui::SetItemTooltip("Normal: 4x resolution held at 60 pictures a second on a laptop like a GTX 1650 with an\n"
                              "i5 processor (smooth models off, a lighter rim light). Advanced: everything this PC version\n"
                              "adds (smooth round models, the full rim light, all HD textures) for a faster PC; it can\n"
                              "drop below 60 on a slower one. The second processor core takes effect after a restart.");
        ImGui::Spacing();
    }

    {
        bool autoQ = GsDraw_AutoQuality() != 0;
        if (ImGui::Checkbox("Automatic quality (best for this PC)", &autoQ)) {
            GsDraw_AutoQualitySet(autoQ ? 1 : 0);
        }
        ImGui::SetItemTooltip("On: the game picks the resolution and Smooth motion for this PC itself (its screen and\n"
                              "graphics chip), from the next start. Choosing either below by hand switches this off.");
    }
    snprintf(label, sizeof(label), "%dx  (%d x %d)", v.scale, 512 * v.scale, 448 * v.scale);
    if (ImGui::BeginCombo("Internal resolution", label)) {
        for (int n = 1; n <= 8; n++) {
            snprintf(label, sizeof(label), "%dx  (%d x %d)", n, 512 * n, 448 * n);
            if (ImGui::Selectable(label, n == v.scale)) { v.scale = n; GsDraw_AutoQualitySet(0); Port_SettingSave("gfx_preset", 0); }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("How finely the game is drawn. 1x is the PlayStation 2's own resolution.\nHigher is sharper and uses more video memory.");
    for (int i = 1; i < (int)(sizeof(aspects) / sizeof(aspects[0])); i++) {
        if (abs(aspects[i].milli - v.aspectMilli) < abs(aspects[best].milli - v.aspectMilli)) { best = i; }
    }
    if (ImGui::BeginCombo("Aspect ratio", aspects[best].name)) {
        for (int i = 0; i < (int)(sizeof(aspects) / sizeof(aspects[0])); i++) {
            if (ImGui::Selectable(aspects[i].name, i == best)) { v.aspectMilli = aspects[i].milli; }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Wider than 4:3 shows more of the fight to the sides. Menus are stretched.");
    if (ImGui::BeginCombo("2D filtering", v.smooth2d ? "Smooth" : "Sharp (console)")) {
        if (ImGui::Selectable("Sharp (console)", !v.smooth2d)) { v.smooth2d = 0; }
        if (ImGui::Selectable("Smooth", v.smooth2d != 0)) { v.smooth2d = 1; }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("How the display of a fight, the menus and text are drawn above 1x internal resolution.\n"
                          "Sharp: each of the PlayStation 2's pixels is a block. Smooth: as an emulator shows them.\n"
                          "No difference at 1x.");
    bool full = v.fullscreen != 0;
    if (ImGui::Checkbox("Full screen", &full)) { v.fullscreen = full; }
    ImGui::SameLine();
    ImGui::TextDisabled("(F11)");
    {
        bool vs = v.vsync != 0, fs = v.frameSkip != 0;
        if (ImGui::Checkbox("V-sync", &vs)) { v.vsync = vs; }
        ImGui::SetItemTooltip("Each picture waits for the display's refresh. Turn it on if the picture tears.\n"
                              "Off is the default: it adds a little delay.");
        if (ImGui::Checkbox("Skip pictures instead of slowing down", &fs)) { v.frameSkip = fs; }
        ImGui::SetItemTooltip("When this machine cannot show a picture in time, the game normally runs slower.\n"
                              "With this on it stays at full speed and leaves pictures out instead (choppier,\n"
                              "not slower). It helps where the graphics chip is the slow part. On by default.");
        {
            bool late = Port_LateInput() != 0;
            if (ImGui::Checkbox("Low input lag (experimental)", &late)) { Port_LateInputSet(late); }
            ImGui::SetItemTooltip("The game reads the controller, computes, and then waits before the picture is shown:\n"
                                  "about 33 ms in a fight. With this on the wait comes first, so the picture follows\n"
                                  "your press by the few milliseconds the machine needs. The game itself is unchanged.\n"
                                  "With Smooth motion as well: its in-between picture then follows your press at once and\n"
                                  "the full one a refresh later. Not used online. Off by default: on a machine that\n"
                                  "cannot keep up it may stutter where the original order would not.");
        }
        {
            extern int Port_Setting(const char *name, int def);
            extern void Port_SettingSave(const char *name, int value);
            bool thr = Port_Setting("render_thread", 0) != 0;
            if (ImGui::Checkbox("Render on a second processor core (experimental, after a restart)", &thr)) {
                Port_SettingSave("render_thread", thr ? 1 : 0);
                Port_SettingsWrite(); /* (kept outside the window's own values: written here, or it was lost at the end) */
            }
            ImGui::SetItemTooltip("The picture is prepared and shown on a core of its own while the game computes the next\n"
                                  "moment: faster where the processor is the slow part (older or low-power machines).\n"
                                  "The same picture and the same game. Takes effect when the game is started again.\n"
                                  "Not with the OpenGL renderer, and not on machines with two cores or fewer.");
        }
    }
    SDL_DisplayID *displays = SDL_GetDisplays(&count);
    if (v.display > count) { v.display = 0; }
    snprintf(label, sizeof(label), "%s", v.display == 0 ? "Chosen by the desktop" : SDL_GetDisplayName(displays[v.display - 1]));
    if (ImGui::BeginCombo("Display", label)) {
        if (ImGui::Selectable("Chosen by the desktop", v.display == 0)) { v.display = 0; }
        for (int i = 0; i < count; i++) {
            snprintf(label, sizeof(label), "%d: %s", i + 1, SDL_GetDisplayName(displays[i]));
            if (ImGui::Selectable(label, v.display == i + 1)) { v.display = i + 1; }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Takes effect the next time the game starts.");
    SDL_free(displays);
    {   // which renderer draws the game: Vulkan (the default) or OpenGL 3.3, for machines without a working Vulkan
        static const char *const kApi[] = {"Vulkan", "OpenGL"};
        static int api = -1;
        if (api < 0) {
            api = Port_Setting("gpu_api", 0) == 1 ? 1 : 0;
        }
        if (ImGui::Combo("Renderer", &api, kApi, 2)) {
            Port_SettingSave("gpu_api", api);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("Takes effect the next time the game starts. Both draw the same picture; Vulkan is faster.\n"
                              "If the chosen one cannot start, the game tries the other.");
        if (api != (sGL ? 1 : 0)) {
            ImGui::TextDisabled("Running now: %s. %s from the next start.", kApi[sGL ? 1 : 0], kApi[api]);
        }
        ImGui::TextWrapped("Active GPU: %s", sGpuName);
    }
    {
        // In-between pictures (gs_draw.c): the fight is computed 30 times a second, as on the console; with this
        // on one more picture is drawn between each two. The game itself, its replays and online play are the same.
        static const char *kSmooth[] = { "Off (30, as the console)", "60 pictures a second", "120 pictures a second", "240 pictures a second" };
        int smooth = gsInterp < 0 ? 0 : gsInterp > 3 ? 3 : gsInterp;
        ImGui::SetNextItemWidth(U(416.0f));
        if (ImGui::Combo("Smooth motion", &smooth, kSmooth, 4)) {
            GsDraw_AutoQualitySet(0); // (chosen by hand)
            Port_SettingSave("gfx_preset", 0);
            gsInterp = smooth;
            Port_SettingSave("interp", gsInterp);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("Experimental. The game computes a fight 30 times a second. With this, more pictures are\n"
                              "drawn between each two. The fight itself does not change, and neither does online play.\n"
                              "The newest picture reaches the screen later: 17 ms at 60, 25 ms at 120, 29 ms at 240.\n"
                              "Choose what your screen can show. F9 switches it off and on.");
    }
    {
        // The size of these windows, the chat and the notices: larger with a taller picture by itself (sUiScale)
        static int steps = 20; // (in fives of a percent; while it is dragged)
        char shown[16];
        snprintf(shown, sizeof(shown), "%d%%%%", steps * 5);
        ImGui::SetNextItemWidth(U(416.0f));
        ImGui::SliderInt("Menu size", &steps, 10, 40, shown, ImGuiSliderFlags_AlwaysClamp);
        int pct = steps * 5;
        if (ImGui::IsItemDeactivatedAfterEdit()) { // (applied on letting go: the slider would move under the pointer)
            sUiScalePct = pct;
            Port_SettingSave("ui_scale", pct);
            Port_SettingsWrite();
        } else if (!ImGui::IsItemActive()) {
            steps = (sUiScalePct < 0 ? 100 : sUiScalePct) / 5;
        }
        ImGui::SetItemTooltip("The size of this window, the online windows, the chat and the notices. They already grow\n"
                              "with a picture taller than 1080 pixels; this makes them larger or smaller than that.");
    }
    {
        bool on = meter_on();
        if (ImGui::Checkbox("Show frame rate, and the connection in an online match", &on)) {
            sMeter = on;
            Port_SettingSave("meter", sMeter);
            if (on) { // (shown in full again, not as the small button its X left: meter_draw)
                sMeterSmall = 0;
                Port_SettingSave("meter_small", 0);
            }
            Port_SettingsWrite();
        }
    }
    ImGui::Spacing();
    if (v.texPackCount > 0) {
        bool on = v.texPack != 0;
        snprintf(label, sizeof(label), "Texture pack (%d textures)", v.texPackCount);
        if (ImGui::Checkbox(label, &on)) { v.texPack = on; }
        ImGui::SetItemTooltip("Replacement textures from the folder \"textures\" next to the game.");
    } else {
        ImGui::BeginDisabled();
        bool off = false;
        ImGui::Checkbox("Texture pack (none found)", &off);
        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Put a pack's files (PCSX2 naming, .dds or .png) into a folder \"textures\" next to the game.");
    }
}

static void effects_tab(PortVideo &v) {
    static const struct { const char *name, *tip; } fx[7] = {
        {"Outline", "The black line around the fighters."},
        {"See-through tint", "The tint that shows a fighter behind scenery."},
        {"Depth tint", "The haze that colours distant things."},
        {"Glare and glow", "The bloom around bright things and the sky's glare."},
        {"Distance blur", "The soft focus on distant scenery."},
        {"Movement blur", "The blur of the scenery while the view turns or moves fast."},
        {"Weather", "The haze of dust or mist that drifts over some stages (Desert and Rocky Area at noon, Rocky Area\n"
                    "in the evening, Kami's Lookout; Glacier, Muscle Tower and the Time Chamber have a little of it too).\n"
                    "A faint tint, made of big soft sprites over the whole picture: off, those stages run as fast as the\n"
                    "others (a fifth faster at 3x)."},
    };
    for (int i = 0; i < 7; i++) {
        bool on = !((v.fxOff >> i) & 1);
        if (ImGui::Checkbox(fx[i].name, &on)) { v.fxOff = (v.fxOff & ~(1 << i)) | (on ? 0 : 1 << i); }
        ImGui::SetItemTooltip("%s", fx[i].tip);
        if (i == 6 && on) { /* Weather on: how much of it (fx_off bit 128: half the sprites) */
            static const char *const amount[2] = {"Full", "Light"};
            int light = (v.fxOff >> 7) & 1;
            ImGui::Indent();
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
            if (ImGui::Combo("Weather amount", &light, amount, 2)) { v.fxOff = (v.fxOff & ~128) | (light ? 128 : 0); }
            ImGui::SetItemTooltip("Light: half of the haze's sprites, a thinner haze; about half of what switching it off gains.");
            ImGui::Unindent();
        }
    }
    ImGui::Spacing();
    ImGui::SliderInt("Glow strength", &v.glow, 0, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("The glow around characters and things (a Super Saiyan's hair, auras).\n"
                          "100%% is what the PlayStation 2 draws; the default here is 60%%.");
    ImGui::SliderInt("Glare strength", &v.glare, 0, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("The glare of the sky and the stage's light.\n"
                          "100%% is what the PlayStation 2 draws; the default here is 60%%.");
    bool sharp = v.sharpBlur != 0;
    if (ImGui::Checkbox("Sharp stage blur", &sharp)) { v.sharpBlur = sharp; }
    ImGui::SetItemTooltip("On: the stage's blur keeps the detail of the internal resolution (crisper, as other\n"
                          "emulators show it upscaled). Off: as soft as the PlayStation 2 draws it. No difference at 1x.");
    {   /* 28 Nov 2026: what this PC adds over the PlayStation 2 */
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextDisabled("Modern graphics");
        int lv = GsDraw_SmoothLevel();
        if (ImGui::SliderInt("Smooth models", &lv, 1, 5, lv <= 1 ? "Off" : "Level %d", ImGuiSliderFlags_AlwaysClamp)) {
            GsDraw_SmoothSet(lv);
            Port_SettingSave("gfx_preset", 0); /* (changed by hand: the preset shows Custom) */
        }
        ImGui::SetItemTooltip("The fighters with many more triangles: round heads, arms, hair and clothes instead of\n"
                              "flat facets. Level 4 (the default) makes 16 triangles of each; 5 makes 25 and can stutter\n"
                              "on a slower PC. Off: the PlayStation 2's own models.");
        bool aa = Port_Setting("post_aa", 1) != 0;
        if (ImGui::Checkbox("Anti-aliasing", &aa)) { Port_SettingSave("post_aa", aa ? 1 : 0); Port_SettingsWrite(); }
        ImGui::SetItemTooltip("Smooths the stair steps along edges (needs Picture finishing on).");
        int bloom = Port_Setting("bloom", 0);
        if (ImGui::SliderInt("Cinematic glow", &bloom, 0, 200, bloom == 0 ? "Off" : "%d%%", ImGuiSliderFlags_AlwaysClamp)) {
            Port_SettingSave("bloom", bloom);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("A wide soft glow of light around beams, blasts, auras and a Super Saiyan's hair, as in a\n"
                              "film. The open sky glows much less, so a bright day stays clear.");
        bool rays = Port_Setting("sun_rays", 0) != 0;
        if (ImGui::Checkbox("Sun rays", &rays)) { Port_SettingSave("sun_rays", rays ? 1 : 0); Port_SettingsWrite(); }
        ImGui::SetItemTooltip("Shafts of light from the sky past the fighters and the scenery, in each stage's own light\n"
                              "(the Modern look mod's stage looks; none at night or indoors).");
    }
}

// ---- the automatic update (gs/net_update.c) ----
// (Based on PR #107 by JosephLlacchua: the in-game download, its progress bar, the restart into the new version.)
// A few seconds after start the newest published release is asked of GitHub, unless "Check for updates" is off. If it
// is newer than this build (its full number: 0.1.38.9; a local "dev" build is offered nothing): a line over the main
// menu and the online screens, and at the top of this window Update now / Later / What's new. Update now downloads
// and checks it in the background; Restart now (never during an online session) installs it over the folder and
// starts the new version. Later: no line over the menus until the next start.
// Not when nobody is looking (the offscreen and dummy video drivers); BT3_UPDATE_CHECK=1 / 0 says otherwise.
// BT3_UPDATE_AUTO=1 (testing) presses Update now and Restart now by itself.
static int sUpdCheck = -1;   // the setting; -1 not read yet
static bool sUpdAsked;       // the check was started (or decided against)
static Uint64 sUpdSince;     // when the game was first ready (the check waits a few seconds after it)
static bool sUpdLater;       // "Later": no line over the menus for the rest of this run
static bool sUpdNotes;       // "What's new" is open
static bool sUpdTold;        // the result of the last start's update was put over the picture
static char sUpdWhy[256];    // Restart now could not be done: why
static void set_notice(const char *text, Uint64 ms);

// {version} and {percent} of a port catalog line put in (the English when the language has none)
static void upd_fill(char *out, size_t size, const char *id, const char *english, const char *version, int percent) {
    const char *line = MenuTranslation_PortText(id);
    char num[16];
    size_t n = 0;

    if (line == NULL || line[0] == '\0') {
        line = english;
    }
    SDL_snprintf(num, sizeof(num), "%d", percent);
    for (size_t i = 0; line[i] != '\0' && n + 1 < size; i++) {
        const char *put = SDL_strncmp(line + i, "{version}", 9) == 0 ? version : SDL_strncmp(line + i, "{percent}", 9) == 0 ? num : NULL;
        if (put != NULL) {
            for (size_t k = 0; put[k] != '\0' && n + 1 < size; k++) {
                out[n++] = put[k];
            }
            i += 8;
        } else {
            out[n++] = line[i];
        }
    }
    out[n] = '\0';
}

static int upd_percent(const UpdateStatus &u) {
    return u.total > 0 ? (int)(u.got * 100 / u.total) : 0;
}

static bool upd_online(void) { // an online session or a lobby is on: it is never interrupted
    return Port_NetActive() || Lobby_Active() || Port_NetSpectating();
}

static void upd_restart(void) {
    sUpdWhy[0] = '\0';
    if (upd_online()) {
        SDL_strlcpy(sUpdWhy, "Finish the online session first.", sizeof(sUpdWhy));
        return;
    }
    Update_Install(); // (in a thread: update_tick starts the new version when it is done)
}

static void update_tick(void) {
    if (sUpdCheck < 0) {
        sUpdCheck = Port_Setting("update_check", 0) != 0; /* (off in this modded copy: an update from the original project would replace its program) */
    }
    if (!sReady) {
        return;
    }
    {
        UpdateStatus u;
        Update_Status(&u);
        if (u.state == UPD_INSTALLED) { // the files are swapped: the new version starts, this one closes
            static bool gone;
            if (!gone) {
                gone = true;
                Port_SettingsWrite();
                if (Update_Relaunch()) {
                    exit(0); // (as closing the window does)
                }
                SDL_strlcpy(sUpdWhy, "The update is installed, but the new version could not be started: close the game and start it again.",
                            sizeof(sUpdWhy));
            }
        }
    }
    if (!sUpdTold) { // the update installed before this start
        const char *ver;
        char line[256];
        sUpdTold = true;
        if (Update_LastResult(&ver) > 0) {
            upd_fill(line, sizeof(line), PORT_TEXT_UPDATE_DONE, "Updated to {version}.", ver, 0);
            set_notice(line, 10000);
        }
    }
    if (!sUpdAsked) {
        if (sUpdSince == 0) {
            sUpdSince = SDL_GetTicks();
        } else if (SDL_GetTicks() - sUpdSince >= 4000) {
            const char *drv = SDL_GetCurrentVideoDriver(), *env = SDL_getenv("BT3_UPDATE_CHECK");
            bool seen = drv == NULL || (SDL_strcmp(drv, "offscreen") != 0 && SDL_strcmp(drv, "dummy") != 0);
            sUpdAsked = true;
            if (env != NULL ? SDL_atoi(env) != 0 : (sUpdCheck != 0 && seen)) {
                Update_Check();
            }
        }
    }
    if (SDL_getenv("BT3_UPDATE_AUTO") != NULL && SDL_atoi(SDL_getenv("BT3_UPDATE_AUTO")) != 0) { // (testing)
        UpdateStatus u;
        Update_Status(&u);
        if (u.state == UPD_AVAILABLE && u.canInstall) {
            Update_Download();
        } else if (u.state == UPD_READY && !upd_online()) {
            upd_restart();
        }
    }
}

// The line over the main menu and the online screens (empty: none now).
static void update_line(char *out, size_t size) {
    UpdateStatus u;
    int mode = Port_GameMode();

    out[0] = '\0';
    if (!sReady || sOpen || (mode != 4 && mode != 80)) {
        return;
    }
    Update_Status(&u);
    if (u.state == UPD_AVAILABLE && !sUpdLater) {
        upd_fill(out, size, PORT_TEXT_UPDATE_AVAILABLE, "Update {version} available. F1 to update.", u.latest, 0);
    } else if (u.state == UPD_DOWNLOADING || u.state == UPD_VERIFYING) {
        upd_fill(out, size, PORT_TEXT_UPDATE_DOWNLOADING, "Downloading update {version}: {percent}%", u.latest, upd_percent(u));
    } else if (u.state == UPD_READY) {
        upd_fill(out, size, PORT_TEXT_UPDATE_READY, "Update {version} is ready. F1 > Restart now.", u.latest, 0);
    }
}

// The top of the settings window: what there is to update, and the buttons.
static void update_panel(void) {
    UpdateStatus u;
    const char *ver;
    int last = Update_LastResult(&ver);
    const ImVec4 gold(1.0f, 0.85f, 0.3f, 1.0f), red(1.0f, 0.55f, 0.35f, 1.0f), green(0.45f, 0.85f, 0.5f, 1.0f);

    Update_Status(&u);
    if (last > 0 && u.state < UPD_AVAILABLE) {
        ImGui::TextColored(green, "Updated to %s.", ver);
        ImGui::Separator();
    }
    if (u.state < UPD_AVAILABLE) {
        return;
    }
    // the line that says where it stands
    if (u.state == UPD_AVAILABLE) {
        ImGui::TextColored(gold, "Update %s available (this is %s).", u.latest, u.current);
    } else if (u.state == UPD_DOWNLOADING) {
        ImGui::TextColored(gold, "Downloading %s: %d%% (%.1f of %.1f MB). You can go on playing.", u.latest, upd_percent(u), (double)u.got / 1e6,
                           (double)u.total / 1e6);
        ImGui::ProgressBar((float)upd_percent(u) / 100.0f, ImVec2(-1.0f, 0.0f), "");
    } else if (u.state == UPD_VERIFYING) {
        ImGui::TextColored(gold, "Checking the download of %s (its signature)...", u.latest);
        ImGui::ProgressBar(1.0f, ImVec2(-1.0f, 0.0f), "");
    } else if (u.state == UPD_READY) {
        ImGui::TextColored(green, "Update %s is downloaded and verified.", u.latest);
    } else if (u.state == UPD_INSTALLING || u.state == UPD_INSTALLED) {
        ImGui::TextColored(gold, "Installing %s...", u.latest);
    } else if (u.state == UPD_FAILED) {
        ImGui::PushStyleColor(ImGuiCol_Text, red);
        ImGui::TextWrapped("The update to %s was not installed: %s", u.latest, u.why);
        ImGui::PopStyleColor();
    }
    // the buttons
    if (u.state == UPD_AVAILABLE && u.canInstall) {
        if (ImGui::Button("Update now")) {
            Update_Download();
        }
        ImGui::SetItemTooltip("Downloads the new version in the background and checks its signature; you go on playing\n"
                              "meanwhile (online play waits until it is installed). Then Restart now installs it.\n"
                              "Your saves, settings, game data, mods and texture packs are not touched.");
        ImGui::SameLine();
        if (!sUpdLater) {
            if (ImGui::Button("Later")) {
                sUpdLater = true;
            }
            ImGui::SetItemTooltip("No reminder over the menus until the next start.");
            ImGui::SameLine();
        }
    } else if (u.state == UPD_READY) {
        bool busy = upd_online();
        if (busy) {
            ImGui::BeginDisabled();
        }
        if (ImGui::Button("Restart now")) {
            upd_restart();
        }
        if (busy) {
            ImGui::EndDisabled();
        }
        ImGui::SetItemTooltip(busy ? "Not during an online session: finish it first."
                                   : "Installs the update over the game's folder and starts the new version (if anything\n"
                                     "goes wrong, every file is put back). Your saves and settings are not touched.");
        ImGui::SameLine();
    } else if (u.state == UPD_FAILED && u.canInstall) {
        if (ImGui::Button("Try again")) {
            Update_Download();
        }
        ImGui::SameLine();
    }
    if (ImGui::Button(sUpdNotes ? "Hide what's new" : "What's new")) {
        sUpdNotes = !sUpdNotes;
    }
    ImGui::SameLine();
    if (ImGui::Button("Release page")) {
        SDL_OpenURL(u.page);
    }
    ImGui::SetItemTooltip("Opens the release page in your browser. To update by hand, copy the new files over the old ones.");
    if (!u.canInstall && u.cannot[0] != '\0') {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", u.cannot);
        ImGui::PopStyleColor();
    }
    if (Port_OnlineBlocked() != NULL && u.state != UPD_INSTALLED) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", Port_OnlineBlocked());
        ImGui::PopStyleColor();
    }
    if (sUpdWhy[0] != '\0') {
        ImGui::PushStyleColor(ImGuiCol_Text, red);
        ImGui::TextWrapped("%s", sUpdWhy);
        ImGui::PopStyleColor();
    }
    if (sUpdNotes) {
        const char *notes = Update_Notes();
        ImGui::BeginChild("notes", ImVec2(0.0f, U(180.0f)), ImGuiChildFlags_Borders);
        ImGui::TextWrapped("%s", notes[0] != '\0' ? notes : "(The release has no notes.)");
        ImGui::EndChild();
    }
    ImGui::Separator();
}

static void misc_tab(void) {
    {
        bool chk = sUpdCheck != 0;
        if (ImGui::Checkbox("Check for updates", &chk)) {
            sUpdCheck = chk;
            Port_SettingSave("update_check", sUpdCheck);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("Once per start, ask GitHub for the newest release and say so if it is newer than this one.\n"
                              "Nothing is downloaded until you press Update now (at the top of this window).");
        ImGui::SameLine();
        ImGui::TextDisabled("(installed: %s)", Update_Version()); // (PR #107: the version that is running)
        ImGui::SetItemTooltip("The version of Tenkaichi3Decomp currently running (\"dev\": built locally, never offered updates).");
    }
    // the start of the game (PR #50): read by FirstRun_Main, so they count from the next start
    static int sSkipLogos = -1, sSkipIntro = -1, sSkipCopy = -1;
    if (sSkipLogos < 0) {
        sSkipLogos = Port_Setting("skip_logos", 0) != 0;
        sSkipIntro = Port_Setting("skip_intro", 0) != 0;
        sSkipCopy = Port_Setting("skip_copyright", 0) != 0;
    }
    bool logos = sSkipLogos != 0, intro = sSkipIntro != 0, copy = sSkipCopy != 0;
    ImGui::Spacing();
    if (ImGui::Checkbox("Skip logos", &logos)) {
        sSkipLogos = logos;
        Port_SettingSave("skip_logos", sSkipLogos);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("Start without the publisher and developer logos. From the next start of the game.");
    if (ImGui::Checkbox("Skip intro video", &intro)) {
        sSkipIntro = intro;
        Port_SettingSave("skip_intro", sSkipIntro);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("Start without the opening movie. From the next start of the game.");
    if (ImGui::Checkbox("Skip copyright page", &copy)) {
        sSkipCopy = copy;
        Port_SettingSave("skip_copyright", sSkipCopy);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("The page of legal text shown for five seconds before the title screen, every time.");
    bool hidePointer = Port_Setting("hide_pointer", 1) != 0;
    if (ImGui::Checkbox("Hide the mouse pointer during play", &hidePointer)) {
        Port_SettingSave("hide_pointer", hidePointer);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("The pointer is hidden over the game and shown in this window, the online windows, the\n"
                          "question before the game closes and while a chat line is typed.");
    bool explore = Port_Setting("explore", 0) != 0;
    if (ImGui::Checkbox("Explore mode (no lock-on: walk anywhere, turn the camera)", &explore)) {
        Port_SettingSave("explore", explore);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("Your fighter does not lock on to the opponent: the stick (W A S D) walks towards where the\n"
                          "camera looks, and the right stick, Q / E or the mouse turn the camera. The computer player\n"
                          "still fights. Offline only: an online match always plays with lock-on.");
    bool quickSave = Port_Setting("save_quick", 1) != 0;
    if (ImGui::Checkbox("Quick saving", &quickSave)) {
        Port_SettingSave("save_quick", quickSave);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("Save and load without the memory card pages: no question, no waiting, a small card in the\n"
                          "corner while it saves, and the save loaded at start without a page. Load in the options\n"
                          "still asks first, then loads at once. A missing card, a full card or a failed save is\n"
                          "still shown. Online the game's own pages always run. Off: the game's own pages.");
}

// F1 > Online: the settings of online play (Tenkaichi Budokai Online's screens are the way in: the game's main menu), and
// under Advanced the old Dragon Net Battle window, which the screens have replaced (it is kept for testing and for
// whoever still wants it: the same connections, in a plain window).
// (Since 0.1.39 spectators are a lobby's members in its spectators' places, whom its owner lets in or removes: the
// row "Let others watch your matches", for the rooms of two, went with them.)
static void online_tab(void) {
    bool desyncEnds = Port_Setting("net_desync_end", 0) != 0;
    if (ImGui::Checkbox("End an online match on a desync", &desyncEnds)) {
        Port_SettingSave("net_desync_end", desyncEnds);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("The two games compare what they compute. Off: when they no longer agree you are told, and the match\n"
                          "goes on (the two screens may then show different fights). On: the match ends there.");
    int micMode = PortVoice_Mode();
    if (ImGui::Combo("Mic", &micMode, "Off\0On\0Push to talk (hold V)\0")) {
        PortVoice_ModeSet(micMode);
    }
    ImGui::SetItemTooltip("Your microphone, heard by the other player of an online match and by everyone in a lobby.\n"
                          "Ctrl+M or the MIC button at the top right turns it on and off. Push to talk: only while V is held.");
    bool speaker = PortVoice_SpeakerOn() != 0;
    if (ImGui::Checkbox("Speaker on (hear the others)", &speaker)) {
        PortVoice_SpeakerSet(speaker);
    }
    bool withMods = Port_Setting("net_mods", 1) != 0;
    if (ImGui::Checkbox("Online with my mods (Super characters)", &withMods)) {
        Port_SettingSave("net_mods", withMods);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("Off: every online match is the original game, so you can play anyone.\n"
                          "On: when the other player has exactly the same mod pack (same characters folder, same game\n"
                          "version) and this on too, the match has all the added characters. Anyone else: the original game.");
    bool keepStd = Port_Setting("chara_standard", 1) != 0;
    if (ImGui::Checkbox("Undo character changes at every start (keeps Super characters online)", &keepStd)) {
        Port_SettingSave("chara_standard", keepStd);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("On: each time the game starts, the characters folder is put back to the standard: what the Mod\n"
                          "Manager or a hand changed (order, on/off, names, numbers, removed packages) is undone, so it is the\n"
                          "same as your friends' and the Super characters stay on online. What was changed is kept in\n"
                          "characters_reset. Off: your changes stay (and online may turn the Super characters off).");
    {
        static int made = -1; // the last press: how many files the new standard has (0: failed)
        int fixed = PortCharas_StandardFixed();
        if (fixed > 0) {
            ImGui::TextDisabled("This start put back %d changed file%s.", fixed, fixed == 1 ? "" : "s");
        }
        if (ImGui::Button("Make the characters as they are now the standard")) {
            made = PortCharas_StandardMake();
        }
        ImGui::SetItemTooltip("Only when the new characters are the same on every machine you play with (for example after\n"
                              "everyone installed the same new mod pack). The standard before is kept as characters_standard.before-...");
        if (made >= 0) {
            ImGui::SameLine();
            ImGui::TextDisabled(made > 0 ? "done: %d files" : "could not be made", made);
        }
    }
    bool chat = PortChat_Enabled() != 0;
    if (ImGui::Checkbox("Online chat", &chat)) {
        PortChat_EnabledSet(chat);
    }
    ImGui::SetItemTooltip("Text with the other player of an online match. Tab opens a line (setting key_chat), Enter sends it,\n"
                          "Esc puts it away; while it is typed the keyboard does not play, a controller does. Off: no lines\n"
                          "are shown or sent. A player without it sees nothing.");
    if (chat) {
        if (sChatSize < 0) {
            sChatSize = Port_Setting("chat_size", 1);
            if (sChatSize < 0 || sChatSize > 2) sChatSize = 1;
        }
        static const char *const kChatSizes[] = {"Compact", "Normal", "Large"};
        int size = sChatSize;
        if (ImGui::Combo("Chat size", &size, kChatSizes, 3)) {
            sChatSize = size;
            Port_SettingSave("chat_size", sChatSize);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("How wide the online chat is and how many lines it shows (while typing / otherwise).\n"
                              "Compact: 4 / 2, narrower.\n"
                              "Normal: 6 / 4.\n"
                              "Large: 8 / 6, wider, for large screens.");
    }
    ImGui::Spacing();
    if (getenv("BT3_UI_ADVANCED") != NULL) { // (testing, with BT3_UI_OPEN=7: the section opened, for a picture of it)
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    }
    if (ImGui::CollapsingHeader("Advanced")) {
        ImGui::TextWrapped("Dragon Net Battle is the first online window of this port. Tenkaichi Budokai Online (the main "
                           "menu) does everything it does: lobbies by code or by address, and quick matches.");
        ImGui::BeginDisabled(Port_NetActive() != 0);
        if (ImGui::Button("Open Dragon Net Battle")) {
            gPortNetMenuRequest = 1; // (opened in place of this window at the next frame: frame_build)
            set_open(false);
        }
        ImGui::EndDisabled();
        bool listed = Port_Setting("net_dnb_menu", 0) != 0;
        if (ImGui::Checkbox("List Dragon Net Battle in the main menu", &listed)) {
            Port_SettingSave("net_dnb_menu", listed ? 1 : 0);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("Shows the entry beside Tenkaichi Budokai Online the next time the main menu is opened.");
    }
}

static void ui_tab(PortVideo &v) {
    if (sLanguageCount > 0) {
        bool overridden = getenv("BT3_MENU_LANG") != NULL && getenv("BT3_MENU_LANG")[0] != '\0';
        ImGui::BeginDisabled(overridden || Port_NetActive());
        if (ImGui::BeginCombo("Language", sLanguages[sLanguageChoice].name)) {
            for (int i = 0; i < sLanguageCount; i++) {
                if (ImGui::Selectable(sLanguages[i].name, i == sLanguageChoice) && i != sLanguageChoice) language_choose(i);
                if (i == sLanguageChoice) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Game language based on available translations.");
        bool alwaysPrompt = Port_Setting("language_prompt_always", 0) != 0;
        if (ImGui::Checkbox("Show language selector at startup", &alwaysPrompt)) {
            Port_SettingSave("language_prompt_always", alwaysPrompt);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("Show the language list at every normal startup when more than one language is available.");
        if (sLanguageRestartPending) {
            ImGui::TextColored(ImVec4(1.0f, 0.86f, 0.35f, 1.0f), "Language saved. It will apply on the next launch.");
        }
        ImGui::Separator();
    }
    if (ImGui::BeginCombo("Menu font", MenuText_FontName(v.menuFont))) {
        for (int i = 0; i < MenuText_FontCount(); i++) {
            if (!MenuText_FontAvailable(i, MENU_TEXT_MENU)) { continue; }
            ImGui::PushID(i);
            if (ImGui::Selectable(MenuText_FontName(i), v.menuFont == i)) { v.menuFont = i; }
            if (v.menuFont == i) { ImGui::SetItemDefaultFocus(); }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Original uses the game's sprites. Other fonts replace matching menu labels immediately.\nBattle announcements have their own setting below.");
    if (ImGui::BeginCombo("Battle font", MenuText_FontName(v.battleFont))) {
        for (int i = 0; i < MenuText_FontCount(); i++) {
            if (!MenuText_FontAvailable(i, MENU_TEXT_BATTLE)) { continue; }
            ImGui::PushID(i);
            if (ImGui::Selectable(MenuText_FontName(i), v.battleFont == i)) { v.battleFont = i; }
            if (v.battleFont == i) { ImGui::SetItemDefaultFocus(); }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Choose original battle announcements and HUD text, or any battle font listed in fonts.tsv.");
    if (ImGui::BeginCombo("Dialogue / UI font", MenuText_FontName(v.textFont))) {
        for (int i = 0; i < MenuText_FontCount(); i++) {
            if (!MenuText_FontAvailable(i, MENU_TEXT_DIALOGUE)) { continue; }
            ImGui::PushID(i);
            if (ImGui::Selectable(MenuText_FontName(i), v.textFont == i)) { v.textFont = i; }
            if (v.textFont == i) { ImGui::SetItemDefaultFocus(); }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Replace the shared font used by dialogue, subtitles and ordinary UI text.\n"
                          "Original keeps the game's glyphs. Text placement, colors, shadows and icons are preserved.");
    static const char *const kHud[] = {"At the screen's edges", "At the edges, long health bars", "In the middle, as in 4:3"};
    ImGui::Combo("HUD Style", &v.hudLayout, kHud, 3);
    ImGui::SetItemTooltip("Where a fight's health bars and gauges sit in a picture wider than 4:3.\n"
                          "Long health bars: the bars reach from the edges to the timer.\n"
                          "In the middle: the original 4:3 arrangement, next to the timer.");
    {
        static const char *const kMenus[] = {"Stretched", "4:3", "Widescreen (beta)"};
        int m = Port_Menus43() ? 1 : Port_MenusWide() ? 2 : 0;
        if (ImGui::Combo("Menus", &m, kMenus, 3)) {
            Port_Menus43Set(m == 1);
            Port_MenusWideSet(m == 2);
            Port_SettingSave("menus_43", m == 1);
            Port_SettingSave("menus_wide", m == 2);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("How the menus fill a picture wider than 4:3 (fights keep the wide picture):\n"
                              "Stretched: the 4:3 menus stretched to the width.\n"
                              "4:3: at their own shape, with the side bars at the sides.\n"
                              "Widescreen (beta): at their own shape across the whole width, the backdrops filling it,\n"
                              "each menu's parts against the side they belong to.");
    }
    {
        static const char *const kBars[] = {"Black", "Border", "Fighter panels"};
        int b = sBars < 0 ? 0 : sBars;
        if (ImGui::Combo("Side bars", &b, kBars, 3)) {
            sBars = b;
            Port_SettingSave("side_bars", sBars);
            Port_SettingsWrite();
        }
        ImGui::SetItemTooltip("What fills the sides where the picture is narrower than the window:\n"
                              "a 4:3 picture, or the menus with \"Menus: 4:3\", in a wide window.\n"
                              "Fighter panels: the border, and in a fight each side's fighter with its name and form.\n"
                              "Your own: a folder \"bars\" next to the game with trim.png (the strip along the\n"
                              "picture, kept in proportion) and fill.png (stretched over the rest). Read at start.");
    }
    if (sBars == 2) { // the fighter panels' faces
        font_picker("Name font", sPanelFont[0], "The fighter's name down the panel. The game's fonts, as for the Menu font\n"
                                                "(a font of your own: add it to fonts/fonts.tsv). Default: the first of the list.");
        font_picker("Form font", sPanelFont[1], "The form under the portrait. The game's fonts, as for the Menu font.\n"
                                                "Default: the first of the list.");
    }
}

extern "C" int gPortMusicFollows; // snd_adx.c: 1 = looping music is sped up or slowed down with the game

static void audio_tab(PortVideo &v) {
    ImGui::SliderInt("Music", &v.music, 0, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderInt("Sound effects", &v.effects, 0, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Hits, blasts, menu sounds. Takes effect with the next sound that starts.");
    ImGui::SliderInt("Voices", &v.voices, 0, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("The fighters' voices in a fight and the spoken lines outside one.");
    ImGui::SliderInt("Stage sounds", &v.stage, 0, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("A stage's background sound (wind, water) and its own effects.");
    {
        bool follows = gPortMusicFollows > 0;
        ImGui::Spacing();
        if (ImGui::Checkbox("Music follows game speed", &follows)) {
            gPortMusicFollows = follows;
            Port_SettingSave("music_follows_speed", follows);
            Port_SettingsWrite(); // (in the file at once: it was lost at the end unless another setting was written after it)
        }
        ImGui::SetItemTooltip("When the game runs at another speed than 100%% (an online match, the Cheats tab):\n"
                              "off, the music plays as it is; on, it is sped up or slowed down with the game,\n"
                              "at its own pitch, as an emulator does. Spoken lines always follow the game.");
    }
}

// Cheats. "Unlock everything" is the game's own leftover debug function (Save_UnlockAll, which nothing in the game
// calls): the request is set here and carried out on the game's side at the next vertical blank (headless.c).
extern "C" {
extern volatile int gPortUnlockAll, gPortUnlockDone;
}

extern "C" {
#include "../../include/plat_charas.h"
int Port_NetSession(void);
}

// Character packages (the `characters` folder next to the game; docs/port/character_packages.md): what is
// installed, what each folder does, and what was found wrong with it.
static void mods_tab(void) {
    int count = Port_CharaPkgCount(), added = 0, replaced = 0, off = 0;
    for (int i = 0; i < count; i++) {
        const PortCharaPkg *p = Port_CharaPkg(i);
        added += p->kind == PORT_PKG_ADDS;
        replaced += p->kind == PORT_PKG_REPLACES;
        off += p->kind == PORT_PKG_OFF || p->kind == PORT_PKG_DISABLED;
    }
    if (Port_NetSession()) {
        ImGui::TextWrapped("Character packages are not part of online play: an online match has the game's own characters only, "
                           "and nothing of the \"characters\" folder is loaded.");
        ImGui::Spacing();
    } else if (count == 0) {
        ImGui::TextWrapped("No character packages. A package is a folder in \"characters\" next to the game: it adds a character, "
                           "or replaces one of the game's.");
        return;
    }
    ImGui::Text("Character packages: %d added, %d replacing", added, replaced);
    if (off > 0) {
        ImGui::SameLine();
        ImGui::Text("(%d not used)", off);
    }
    ImGui::Spacing();
    if (!Port_NetSession()) {
        bool pool = Port_CharaPool() != 0;
        if (ImGui::Checkbox("Added characters in random picks", &pool)) {
            Port_CharaPoolSet(pool);
        }
        ImGui::SetItemTooltip("Off: the \"random\" cell of the character select and the computer's entrants of a tournament are\n"
                              "drawn from the game's own characters, as in the original. On: the added characters are in the draw too.\n"
                              "The computer then plays them with the behaviour of the character each is based on.");
        ImGui::Spacing();
    }
    {
        for (int i = 0; i < count; i++) {
            ImGui::Separator();
            const PortCharaPkg *p = Port_CharaPkg(i);
            ImGui::PushID(i);
            ImGui::TextUnformatted(p->name[0] != '\0' ? p->name : p->folder);
            ImGui::SameLine();
            if (p->kind == PORT_PKG_ADDS) {
                ImGui::TextDisabled("adds a character (id %d)", p->id);
            } else if (p->kind == PORT_PKG_REPLACES) {
                ImGui::TextDisabled("replaces character %d", p->id);
            } else if (p->kind == PORT_PKG_DISABLED) {
                ImGui::TextDisabled("switched off (Mod Manager)");
            } else {
                ImGui::TextDisabled("not used");
            }
            if (p->author[0] != '\0' || p->version[0] != '\0') {
                ImGui::SameLine();
                ImGui::TextDisabled("- %s%s%s", p->author, p->author[0] != '\0' && p->version[0] != '\0' ? ", " : "", p->version);
            }
            ImGui::Indent();
            ImGui::TextDisabled("folder: %s", p->folder);
            if (p->about[0] != '\0') {
                ImGui::TextWrapped("%s", p->about);
            }
            if (p->problem[0] != '\0') {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.35f, 1.0f));
                ImGui::TextWrapped("%s", p->problem);
                ImGui::PopStyleColor();
            }
            ImGui::Unindent();
            ImGui::PopID();
        }
    }
}

extern "C" int Port_GameSpeed(void);          // plat_stub.c: the player's own game speed, percent; never used online
extern "C" void Port_GameSpeedSet(int percent);
extern "C" void Port_AudioRefresh(void);

// The community's fixes of the game's fighting mechanics (port/src/bt3_zcounter2.c, bt3_bombardment.c): each one on or
// off, read when a fight starts (src/battle/btl_char_mgr.c). Off, the game's own code runs, unchanged. Never online
// (both players would have to agree on them) and never in a replay (it was recorded with the game's own rules).
static void tech_tab(void) {
    ImGui::TextWrapped("Fixes for the original game's fighting mechanics, made by the community. Each one changes how fights "
                       "play, so they are off by default. They apply from the next fight, offline only: online matches and "
                       "replays always use the game's original rules.");
    ImGui::Spacing();
    bool z = Port_Setting("tech_zcounter2", 0) != 0;
    if (ImGui::Checkbox("Z Counter fix", &z)) {
        Port_SettingSave("tech_zcounter2", z);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("Keeps a valid Z Counter (Up + attack, timed) that the original game loses when your movement\n"
                          "changes your hitbox in the same frame the attack arrives. The input timing, cooldown and\n"
                          "requirements stay the original ones; it only checks the counter against your pose at the\n"
                          "moment you pressed it.");
    bool b = Port_Setting("tech_bombardment", 0) != 0;
    if (ImGui::Checkbox("Bombardment fix", &b)) {
        Port_SettingSave("tech_bombardment", b);
        Port_SettingsWrite();
    }
    ImGui::SetItemTooltip("In a chain of smash Ki blasts with dashes between them, body contact with the opponent could\n"
                          "stop the dash one frame before the next smash blast is ready, breaking the chain. With this,\n"
                          "that one stop waits one frame, only when the next smash blast is exactly one frame away.\n"
                          "Ki costs, timing (six frames) and priorities stay the original ones.");
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("From the community's \"BT3 PS2 Port Gameplay Source\" v0.3.1 (Z Counter 2 v0.9.0, Bombardment v2.2).");
    ImGui::PopStyleColor();
}

static void cheats_tab(void) {
    {
        int speed = Port_GameSpeed();
        if (ImGui::SliderInt("Game speed", &speed, 50, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp)) {
            Port_GameSpeedSet(speed);
            Port_AudioRefresh();
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            Port_SettingsWrite(); // (when the slider is let go: the speed was lost at the end unless another setting was written)
        }
        ImGui::SetItemTooltip("How fast the game runs outside online play (the sound keeps its pitch). 100%% is the game's own;\n"
                              "114%% is what competitive play uses. An online match never uses this value:\n"
                              "its speed is the host's or the queue's.");
        ImGui::SameLine();
        if (ImGui::Button("Reset")) {
            Port_GameSpeedSet(100);
            Port_AudioRefresh();
            Port_SettingsWrite();
        }
        ImGui::Separator();
        ImGui::Spacing();
    }
    ImGui::TextWrapped("Unlock everything: all characters, stages, music and items, and the largest amount of Zenni. "
                       "This is a debug function the game's developers left in.");
    ImGui::Spacing();
    ImGui::TextWrapped("It also empties your records list, and it becomes permanent the next time the game saves. "
                       "Use it after your save has been loaded (from the main menu on).");
    ImGui::Spacing();
    if (ImGui::Button("Unlock everything...")) {
        ImGui::OpenPopup("Unlock everything?");
    }
    if (gPortUnlockDone) {
        ImGui::SameLine();
        ImGui::TextUnformatted("Done.");
    }
    if (ImGui::BeginPopupModal("Unlock everything?", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Your records list will be emptied. This cannot be undone once the game saves.");
        ImGui::Spacing();
        if (ImGui::Button("Unlock", ImVec2(U(140.0f), 0.0f))) {
            gPortUnlockAll = 1;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(U(140.0f), 0.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// The Controls tab's part for the sticks: each stick of the player's controller as it is now (the dot), its deadzone
// (the shaded middle: a circle, or the game's own square), what the game is given for it (the ring, and in numbers),
// the triggers, and the settings for these and for vibration. For seeing a stick that drifts and choosing a deadzone
// that covers it.
static void sticks_panel(int player) {
    static const char *const kStick[2] = {"Left stick", "Right stick"}, *const kTrigger[2] = {"Left trigger", "Right trigger"};
    static const char *const kDir[5] = {"", "up", "down", "left", "right"};
    const float R = U(42.0f), box = 2.0f * R + U(8.0f);
    const ImU32 colZone = ImGui::GetColorU32(ImGuiCol_Text, 0.22f);
    const ImU32 colRaw = ImGui::GetColorU32(ImGuiCol_Text), colGame = ImGui::GetColorU32(ImVec4(1.0f, 0.75f, 0.2f, 1.0f));
    int *dead = PortInput_Deadzone(player), *vib = PortInput_Vibration(player);
    PortStickView view;
    char label[64];

    PortInput_StickView(player, &view);
    if (!ImGui::BeginTable("sticks", 2)) {
        return;
    }
    float top = 0.0f;
    for (int s = 0; s < 2; s++) {
        ImGui::TableNextColumn();
        if (s == 0) {
            top = ImGui::GetCursorScreenPos().y;
        } else { // (the second cell would start lower by the text offset of the first one's last line)
            ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, top));
        }
        ImDrawList *dl = ImGui::GetWindowDrawList();
        ImVec2 at = ImGui::GetCursorScreenPos(), c(at.x + box * 0.5f, at.y + box * 0.5f);
        ImGui::Dummy(ImVec2(box, box));
        dl->AddCircleFilled(c, R, ImGui::GetColorU32(ImGuiCol_FrameBg), 48);
        if (dead[s] < 0) { // the game's own: each axis by itself, 50 of 127.5
            float h = R * 50.0f / 127.5f;
            dl->AddRectFilled(ImVec2(c.x - h, c.y - h), ImVec2(c.x + h, c.y + h), colZone);
        } else if (dead[s] > 0) {
            dl->AddCircleFilled(c, R * (float)dead[s] / 100.0f, colZone, 48);
        }
        dl->AddLine(ImVec2(c.x - R, c.y), ImVec2(c.x + R, c.y), ImGui::GetColorU32(ImGuiCol_Border));
        dl->AddLine(ImVec2(c.x, c.y - R), ImVec2(c.x, c.y + R), ImGui::GetColorU32(ImGuiCol_Border));
        dl->AddCircle(c, R, ImGui::GetColorU32(ImGuiCol_Border), 48);
        if (view.connected) {
            dl->AddCircle(ImVec2(c.x + view.game[s][0] * R, c.y + view.game[s][1] * R), 5.5f, colGame, 16, 1.5f);
            dl->AddCircleFilled(ImVec2(c.x + view.raw[s][0] * R, c.y + view.raw[s][1] * R), 3.0f, colRaw, 12);
        }
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, top));
        ImGui::BeginGroup();
        ImGui::AlignTextToFramePadding(); // (in both cells: the second one's lines start that much lower anyway)
        if (view.connected) {
            ImGui::Text(view.dir[s] != 0 ? "%s: %s" : "%s", kStick[s], kDir[view.dir[s]]);
            ImGui::Text("stick  %+.2f %+.2f", view.raw[s][0], view.raw[s][1]);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(colGame), "game   %+.2f %+.2f", view.game[s][0], view.game[s][1]);
        } else {
            ImGui::TextUnformatted(kStick[s]);
            ImGui::TextDisabled("no controller");
            ImGui::TextDisabled(" ");
        }
        ImGui::SetNextItemWidth(U(100.0f));
        snprintf(label, sizeof(label), "Deadzone##%d", s);
        ImGui::SliderInt(label, &dead[s], -1, PORT_DEADZONE_MAX, dead[s] < 0 ? "Original" : "%d%%", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            PortInput_Save();
        }
        ImGui::SetItemTooltip("How far the stick has to be moved before the game is told anything (the shaded middle).\n"
                              "Original: the game's own, 39%% for left / right and for up / down separately, a square.\n"
                              "0%% to 90%%: a round one of that size instead; from its edge the value grows evenly\n"
                              "to full at full tilt, and the stick counts as a direction half way between the two.\n"
                              "The white dot is the stick, the ring what the game is given; after the stick's name,\n"
                              "the direction the game takes it for. Choose a size that covers where the dot rests\n"
                              "when the stick is let go.");
        ImGui::EndGroup();
    }
    for (int s = 0; s < 2; s++) {
        ImGui::TableNextColumn();
        snprintf(label, sizeof(label), "%d%%%s", (int)(view.trigger[s] * 100.0f + 0.5f), view.triggerHeld[s] ? " pressed" : "");
        ImGui::ProgressBar(view.trigger[s], ImVec2(U(144.0f), 0.0f), label);
        ImGui::SetItemTooltip("A trigger counts as pressed from %d%% on. The game is told pressed or not, nothing between.",
                              (PORT_TRIGGER_AT * 100 + 16383) / 32767);
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::TextUnformatted(kTrigger[s]);
    }
    ImGui::EndTable();
    bool on = vib[0] != 0;
    if (ImGui::Checkbox("Vibration", &on)) {
        vib[0] = on;
        PortInput_Save();
    }
    ImGui::SetItemTooltip("The game's own vibration (hits, clashes, charging), on this player's controller.\n"
                          "The game's Options > Controller > Vibration has to be on as well: it is, unless you turned it off.\n"
                          "The game gives none in a replay or for a side the computer plays.");
    ImGui::BeginDisabled(!on);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(U(160.0f));
    ImGui::SliderInt("Strength", &vib[1], 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        PortInput_Save();
    }
    ImGui::SameLine();
    if (ImGui::Button("Test")) {
        PortInput_VibrationTest(player);
    }
    ImGui::SetItemTooltip("Half a second of both motors at this strength.");
    ImGui::EndDisabled();
    if (view.connected && !view.canVibrate) {
        ImGui::SameLine();
        ImGui::TextDisabled("(this controller has none)");
    }
}

static void controls_tab(void) {
    static int player;
    char label[96];
    int count = 0;

    ImGui::RadioButton("Player 1", &player, 0);
    UiA11y_Radio(player == 0);
    ImGui::SameLine();
    ImGui::RadioButton("Player 2", &player, 1);
    UiA11y_Radio(player == 1);
    int *slot = PortInput_PadSlot(player), *keys = PortInput_Keys(player), *pads = PortInput_PadButtons(player);
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    if (*slot < 0) {
        snprintf(label, sizeof(label), "None");
    } else if (*slot < count) {
        snprintf(label, sizeof(label), "%d: %s", *slot + 1, SDL_GetGamepadNameForID(ids[*slot]));
    } else {
        snprintf(label, sizeof(label), "Controller %d (not connected)", *slot + 1);
    }
    ImGui::SetNextItemWidth(U(300.0f));
    if (ImGui::BeginCombo("Controller", label)) {
        if (ImGui::Selectable("None", *slot < 0)) { *slot = -1; PortInput_Save(); }
        for (int i = 0; i < (count > 4 ? count : 4); i++) {
            if (i < count) {
                snprintf(label, sizeof(label), "%d: %s", i + 1, SDL_GetGamepadNameForID(ids[i]));
            } else {
                snprintf(label, sizeof(label), "Controller %d (not connected)", i + 1);
            }
            if (ImGui::Selectable(label, *slot == i)) { *slot = i; PortInput_Save(); }
        }
        ImGui::EndCombo();
    }
    SDL_free(ids);
    ImGui::SameLine();
    if (ImGui::Button("Reset to defaults")) {
        PortInput_ResetDefaults(player);
        PortInput_Save();
    }
    if (ImGui::CollapsingHeader("Sticks, triggers and vibration", ImGuiTreeNodeFlags_DefaultOpen)) {
        sticks_panel(player);
    }
    ImGui::TextDisabled("Choose a binding, then press the new key or button. Esc keeps it, Delete clears it;");
    ImGui::TextDisabled("with a controller, press nothing for five seconds to keep it.");
    // (never lower than a few rows: in a small window the tab scrolls as a whole instead)
    if (ImGui::BeginTable("bindings", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV,
                          ImVec2(0.0f, ImGui::GetContentRegionAvail().y > U(140.0f) ? ImGui::GetContentRegionAvail().y : U(140.0f)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Action");
        ImGui::TableSetupColumn("Keyboard");
        ImGui::TableSetupColumn("Controller");
        ImGui::TableHeadersRow();
        {   // what opens and closes this window (not a player's: one for the program)
            const int a = PORT_ACTIONS;
            bool waitKey = sCapKind == 1 && sCapAction == a, waitPad = sCapKind == 2 && sCapAction == a;
            int key = *PortInput_OverlayKey(), pad = *PortInput_OverlayPad();
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Open this window");
            ImGui::TableNextColumn();
            snprintf(label, sizeof(label), "%s##k%d", waitKey ? "press a key..." : key > 0 ? SDL_GetScancodeName((SDL_Scancode)key) : "-", a);
            if (ImGui::Button(label, ImVec2(-FLT_MIN, 0.0f))) {
                capture(1, player, a);
            }
            ImGui::TableNextColumn();
            snprintf(label, sizeof(label), "%s##p%d", waitPad ? "press a button..." : pad >= 0 ? pad_source_name(pad) : "START + SELECT", a);
            if (ImGui::Button(label, ImVec2(-FLT_MIN, 0.0f))) {
                capture(2, player, a);
            }
        }
        {   // what opens the online chat (not a player's: one for the program)
            const int a = PORT_ACTIONS + 1;
            bool waitKey = sCapKind == 1 && sCapAction == a;
            int key = *PortInput_ChatKey();
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Open online chat");
            ImGui::TableNextColumn();
            snprintf(label, sizeof(label), "%s##k%d", waitKey ? "press a key..." : key > 0 ? SDL_GetScancodeName((SDL_Scancode)key) : "Tab", a);
            if (ImGui::Button(label, ImVec2(-FLT_MIN, 0.0f))) {
                capture(1, player, a);
            }
            ImGui::TableNextColumn();
            ImGui::TextDisabled("-");
        }
        for (int a = 0; a < PORT_ACTIONS; a++) {
            bool waitKey = sCapKind == 1 && sCapPlayer == player && sCapAction == a;
            bool waitPad = sCapKind == 2 && sCapPlayer == player && sCapAction == a;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(PortInput_ActionLabel(a));
            ImGui::TableNextColumn();
            snprintf(label, sizeof(label), "%s##k%d", waitKey ? "press a key..." : keys[a] > 0 ? SDL_GetScancodeName((SDL_Scancode)keys[a]) : "-", a);
            if (ImGui::Button(label, ImVec2(-FLT_MIN, 0.0f))) {
                capture(1, player, a);
            }
            ImGui::TableNextColumn();
            if (a < PORT_PAD_BUTTONS) {
                snprintf(label, sizeof(label), "%s##p%d", waitPad ? "press a button..." : pad_source_name(pads[a]), a);
                if (ImGui::Button(label, ImVec2(-FLT_MIN, 0.0f))) {
                    capture(2, player, a);
                }
            } else {
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled(a < 20 ? "Left stick" : "Right stick");
            }
        }
        ImGui::EndTable();
    }
}

static void build(void) {
    PortVideo v, was;
    ImGuiIO &io = ImGui::GetIO();
    bool open = true;

    GsGpu_GetSettings(&v);
    was = v;
    if (sCapKind == 2 && SDL_GetTicks() > sCapUntil) { // nothing was pressed: the binding stays
        sCapKind = 0;
        gPortInputCapture = 0;
    }
    if (pad_pressed(ImGuiKey_GamepadFaceRight)) { // Circle / B: out of the window
        open = false;
    }
    if (sForceTab < 0 && (pad_pressed(ImGuiKey_GamepadL1) || pad_pressed(ImGuiKey_GamepadR1))) {
        sForceTab = (sTab + (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) ? 10 : 1)) % 11;
        sPadTab = true;
    }
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    // (760 high where the picture has the room: the Controls tab's sticks and its list of bindings together)
    { // (a large "Menu size" in a small window: no larger than the window)
        float sw = U(640.0f), sh = io.DisplaySize.y >= U(800.0f) ? U(760.0f) : U(600.0f);
        ImGui::SetNextWindowSize(ImVec2(sw < io.DisplaySize.x * 0.96f ? sw : io.DisplaySize.x * 0.96f,
                                        sh < io.DisplaySize.y * 0.94f ? sh : io.DisplaySize.y * 0.94f), ImGuiCond_Appearing);
    }
    if (ImGui::Begin("Settings", &open, ImGuiWindowFlags_NoCollapse)) {
        PortLobbyView lv;
        bool inLobby = Port_LobbyView(&lv) && lv.inMatch;
        if (inLobby) { // a lobby's match: the ways back (the owner: for everyone) and out
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "Lobby%s%s", lv.code[0] != '\0' ? " " : "", lv.code);
            if (lv.owner) {
                ImGui::SameLine();
                if (ImGui::Button("Back to the lobby")) {
                    Port_LobbyDo(LOBBY_BACK, 0, 0);
                    open = false;
                }
                ImGui::SetItemTooltip("Ends the match for everyone: all go back to the lobby window, where the rules can be changed.");
            }
            ImGui::SameLine();
            if (ImGui::Button(lv.owner ? "Close the lobby" : "Leave the lobby")) {
                Port_LobbyDo(LOBBY_LEAVE, 0, 0);
                open = false;
            }
            ImGui::SetItemTooltip(lv.owner ? "Ends the match and the lobby for everyone." : "Back to the main menu. A player leaving ends the match; a spectator leaving changes nothing for the others.");
            ImGui::Separator();
        }
        if (Port_NetSpectating()) { // watching a match: whose view, and the way out
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "Spectating %s vs %s", Port_NetName(0), Port_NetName(1));
            ImGui::SameLine();
            if (ImGui::Button("Change view")) {
                spec_view_next();
            }
            ImGui::SetItemTooltip("Player 1's view, player 2's, or both (split screen). Also V or R1 while watching.");
            if (!inLobby) { // (in a lobby: "Leave the lobby", above)
                ImGui::SameLine();
                if (ImGui::Button("Stop watching")) {
                    Port_NetSpecLeave();
                    open = false;
                }
            }
            ImGui::TextDisabled("View: %s", spec_view_name(Port_NetSpecView()));
            ImGui::Separator();
        }
        update_panel();
        // the tabs in a region of their own, above a last line that is always there
        ImGui::BeginChild("body", ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing() - ImGui::GetStyle().ItemSpacing.y), ImGuiChildFlags_NavFlattened);
        if (ImGui::BeginTabBar("tabs")) {
            if (tab("Video", 0)) { video_tab(v); ImGui::EndTabItem(); }
            if (tab("Effects", 1)) { effects_tab(v); ImGui::EndTabItem(); }
            if (tab("Audio", 2)) { audio_tab(v); ImGui::EndTabItem(); }
            if (tab("UI", 3)) { ui_tab(v); ImGui::EndTabItem(); }
            if (tab("Controls", 4)) {
                bool cs = Port_ClashSquare() != 0;
                if (ImGui::Checkbox("Clashes: Square counts as a direction", &cs)) {
                    Port_ClashSquareSet(cs);
                }
                ImGui::SetItemTooltip("In a clash of two beams or two rushes the game counts newly pressed directions:\n"
                                      "turning the stick, or tapping the d-pad. With this on, each press of Square\n"
                                      "counts as one of them while the clash lasts, as a tap of the d-pad does.\n"
                                      "It only changes your own pad, so it can be used in online play.");
                if (cs) {
                    static const int kQuarters[] = {4, 6, 7, 8, 9};
                    static const char *const kWorth[] = {"1", "1.5", "1.75", "2", "2.25"};
                    int at = 4;
                    for (int i = 0; i < 5; i++) {
                        if (kQuarters[i] == Port_ClashSquareX()) {
                            at = i;
                        }
                    }
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(U(80.0f));
                    if (ImGui::Combo("per press", &at, kWorth, 5)) {
                        Port_ClashSquareXSet(kQuarters[at]);
                    }
                    ImGui::SetItemTooltip("What one press of Square is worth. The d-pad has four buttons to tap in turn and the\n"
                                          "stick four directions a turn; Square is one button. 1 is a single d-pad tap.\n"
                                          "Never more than one a frame, which is the most the game counts from any pad.");
                }
                ImGui::Separator();
                controls_tab();
                ImGui::EndTabItem();
            }
            if (tab("Cheats", 5)) { cheats_tab(); ImGui::EndTabItem(); }
            if (tab("Misc", 6)) { misc_tab(); ImGui::EndTabItem(); }
            if (tab("Online", 7)) { online_tab(); ImGui::EndTabItem(); }
            if (tab("Mods", 8)) { ModsUi_Tab(); ImGui::EndTabItem(); }
            if (tab("Tech", 9)) { tech_tab(); ImGui::EndTabItem(); }
            if (tab("Super Mods", 10)) { mods_tab(); ImGui::EndTabItem(); } // (this modded copy's own packages tab)
            { // the window as wide as its row of tabs needs, at the menu's size (all in sight, none squeezed)
                ImGuiTabBar *bar = ImGui::GetCurrentContext()->CurrentTabBar;
                ImGuiWindow *win = ImGui::FindWindowByName("Settings"); // (the tabs' content is a child: the window itself)
                float need = bar != NULL && bar->WidthAllTabsIdeal > 0.0f ? bar->WidthAllTabsIdeal - bar->BarRect.GetWidth() : 0.0f;
                if (win != NULL && need > 0.5f) {
                    float w = win->Size.x + need + U(2.0f), most = io.DisplaySize.x * 0.96f;
                    ImGui::SetWindowSize("Settings", ImVec2(w < most ? w : most, win->Size.y));
                }
            }
            ImGui::EndTabBar();
        }
        ImGui::EndChild();
        if (sPadTab) { // (a tab chosen with the shoulder buttons)
            sPadTab = false;
            sTab = sForceTab;
            sForceTab = -1;
        } else if (ImGui::GetFrameCount() > 3) {
            sForceTab = -1;
        }
        ImGui::Separator();
        if (ImGui::Button("Exit game")) {
            Ui_QuitAsk();
        }
        if ((io.BackendFlags & ImGuiBackendFlags_HasGamepad) != 0) {
            ImGui::SameLine();
            ImGui::TextDisabled("D-pad: move   Cross / A: choose   Circle / B: back   L1 / R1: tab");
        }
    }
    ImGui::End();
    if (memcmp(&v, &was, sizeof(v)) != 0) {
        GsGpu_SetSettings(&v);
    }
    if (!open) {
        set_open(false);
    }
}

static bool sBuilt; // this frame has something to draw: the window, or the line over the picture

// A movie larger than the game's 512 x 448 (plat_movie.c): shown here, on this layer, at its own size.
extern "C" const uint8_t *Port_MovieBig(int *w, int *h, unsigned *seq);
extern "C" void Port_MovieBigDone(void);
static SDL_GPUTexture *sMovieTex;
static SDL_GPUTransferBuffer *sMovieTb;
static int sMovieW, sMovieH;
static unsigned sMovieSeq;
static bool sMovieHave, sMovieShow;

static void movie_upload(SDL_GPUCommandBuffer *cmd) {
    int w = 0, h = 0;
    unsigned seq = 0;
    const uint8_t *px = Port_MovieBig(&w, &h, &seq);

    sMovieShow = false;
    if (px == NULL) {
        return;
    }
    Uint32 bytes = (Uint32)w * (Uint32)h * 4;
    if (sMovieTex == NULL || w != sMovieW || h != sMovieH) {
        SDL_GPUTextureCreateInfo ci;
        SDL_GPUTransferBufferCreateInfo tbi;

        if (sMovieTex != NULL) {
            SDL_ReleaseGPUTexture(sDevice, sMovieTex);
        }
        if (sMovieTb != NULL) {
            SDL_ReleaseGPUTransferBuffer(sDevice, sMovieTb);
        }
        SDL_zero(ci);
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ci.width = (Uint32)w;
        ci.height = (Uint32)h;
        ci.layer_count_or_depth = 1;
        ci.num_levels = 1;
        ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        sMovieTex = SDL_CreateGPUTexture(sDevice, &ci);
        SDL_zero(tbi);
        tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tbi.size = bytes;
        sMovieTb = SDL_CreateGPUTransferBuffer(sDevice, &tbi);
        sMovieW = w;
        sMovieH = h;
        sMovieHave = false;
    }
    if (sMovieTex == NULL || sMovieTb == NULL) {
        Port_MovieBigDone();
        return;
    }
    if (!sMovieHave || seq != sMovieSeq) {
        void *map = SDL_MapGPUTransferBuffer(sDevice, sMovieTb, true);
        if (map != NULL) {
            SDL_GPUTextureTransferInfo src;
            SDL_GPUTextureRegion dst;

            memcpy(map, px, bytes);
            SDL_UnmapGPUTransferBuffer(sDevice, sMovieTb);
            SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(cmd);
            SDL_zero(src);
            src.transfer_buffer = sMovieTb;
            src.pixels_per_row = (Uint32)w;
            src.rows_per_layer = (Uint32)h;
            SDL_zero(dst);
            dst.texture = sMovieTex;
            dst.w = (Uint32)w;
            dst.h = (Uint32)h;
            dst.d = 1;
            SDL_UploadToGPUTexture(cp, &src, &dst, true);
            SDL_EndGPUCopyPass(cp);
            sMovieSeq = seq;
            sMovieHave = true;
        }
    }
    Port_MovieBigDone();
    sMovieShow = sMovieHave;
}

// A story line at the start of a fight (story_talk.txt, plat_movie.c): low in the picture, on a dark band.
extern "C" int Port_StoryText(char *out, int size);
static char sStoryLine[280];

static void story_draw(void) {
    ImGuiIO &io = ImGui::GetIO();
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    ImFont *font = ImGui::GetFont();
    float size = io.DisplaySize.y / 26.0f;
    float wrap = io.DisplaySize.x * 0.8f;
    if (!(size >= 1.0f) || font == NULL) { // (a window with no size: minimised or hidden. A font size of 0 is an
        return;                            // assertion in Dear ImGui, which ended the Mac's program: 5 Dec 2026)
    }
    ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, wrap, sStoryLine);
    float x = (io.DisplaySize.x - extent.x) * 0.5f, y = io.DisplaySize.y * 0.82f;
    float pad = size * 0.5f;

    dl->AddRectFilled(ImVec2(x - pad, y - pad), ImVec2(x + extent.x + pad, y + extent.y + pad), IM_COL32(0, 0, 0, 170), pad * 0.5f);
    dl->AddText(font, size, ImVec2(x, y), IM_COL32(255, 255, 255, 255), sStoryLine, NULL, wrap);
}

// The whole window black, the picture in its own shape in the middle of it.
static void movie_draw(void) {
    ImGuiIO &io = ImGui::GetIO();
    ImDrawList *dl = ImGui::GetBackgroundDrawList();
    float sw = io.DisplaySize.x, sh = io.DisplaySize.y;
    float dh = sh, dw = dh * (float)sMovieW / (float)sMovieH;

    if (dw > sw) {
        dw = sw;
        dh = dw * (float)sMovieH / (float)sMovieW;
    }
    dl->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(sw, sh), IM_COL32(0, 0, 0, 255));
    dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)sMovieTex), ImVec2((sw - dw) * 0.5f, (sh - dh) * 0.5f),
                 ImVec2((sw + dw) * 0.5f, (sh + dh) * 0.5f));
}

void Ui_DrawAgain(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *target) {
    ImDrawData *dd = sReady && sBuilt ? ImGui::GetDrawData() : NULL; // (sBuilt: Ui_Draw made a picture this frame)
    SDL_GPUColorTargetInfo ti;
    SDL_GPURenderPass *pass;

    if (dd == NULL || dd->CmdListsCount == 0 || dd->DisplaySize.x <= 0.0f || dd->DisplaySize.y <= 0.0f) {
        return;
    }
    ImGui_ImplSDLGPU3_PrepareDrawData(dd, cmd);
    SDL_zero(ti);
    ti.texture = target;
    ti.load_op = SDL_GPU_LOADOP_LOAD;
    ti.store_op = SDL_GPU_STOREOP_STORE;
    pass = SDL_BeginGPURenderPass(cmd, &ti, 1, NULL);
    ImGui_ImplSDLGPU3_RenderDrawData(dd, cmd, pass);
    SDL_EndGPURenderPass(pass);
}

static char sNotice[256];
static Uint64 sNoticeUntil;
static volatile int sNoticeNew;

static void set_notice(const char *text, Uint64 ms) { // (from this thread: shown at once, for `ms`)
    SDL_strlcpy(sNotice, text, sizeof(sNotice));
    sNoticeUntil = SDL_GetTicks() + ms;
}

extern "C" void Port_UiNotice(const char *text) {
    SDL_strlcpy(sNotice, text != NULL ? text : "", sizeof(sNotice));
    sNoticeNew = 1;
}

// A line in the middle of the screen, the picture behind it dimmed, while the game's thread waits inside a blank
// (the start of an online match, gs/net.c): drawn by the frames it shows meanwhile (Gs_HoldFrame). `ms` > 0: the
// wait is over; the line stays that long more, over the game's own pictures and without the dimming. NULL: gone.
static char sBanner[256];
static Uint64 sBannerUntil; // 0: while the game waits
extern "C" void Port_UiBanner(const char *text, int ms) {
    if (text != NULL) {
        SDL_strlcpy(sBanner, text, sizeof(sBanner));
    }
    if (text == NULL && ms <= 0) {
        sBanner[0] = '\0';
    }
    sBannerUntil = ms > 0 ? SDL_GetTicks() + (Uint64)ms : 0;
}

// The save icon (quick saving, src/sys/mcflow_a.c): a small memory card in the bottom right corner of the picture
// while the game saves, at least a second, then it fades. Set from the game's thread: 1 saving, 0 saved, -1 the
// game's own window took over (an error: the icon goes at once).
static volatile int sSaving;
static Uint64 sSaveFrom, sSaveEnd; // (0: not shown; the end, 0 while it saves)
extern "C" void Port_UiSaving(int state) {
    sSaving = state;
}

static bool save_icon_on(Uint64 now) {
    int state = sSaving;
    if (state > 0 && (sSaveFrom == 0 || sSaveEnd != 0)) {
        sSaveFrom = now;
        sSaveEnd = 0;
    }
    if (sSaveFrom != 0 && sSaveEnd == 0 && (state <= 0 || now - sSaveFrom > 15000)) { // (or a flow left half-way)
        sSaveEnd = state < 0 || now > sSaveFrom + 1000 ? now : sSaveFrom + 1000;
        if (state == 0) {
            PortA11y_Say(PortA11y_Label("Saved"), 0);
        }
    }
    if (sSaveEnd != 0 && now >= sSaveEnd + 400) {
        sSaveFrom = 0;
    }
    return sSaveFrom != 0;
}

static void save_icon_draw(Uint64 now) {
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float h = pres_h() * 0.055f, w = h * 0.78f;
    float x1 = (pres_x() + pres_w()) - h * 0.6f, y1 = (pres_y() + pres_h()) - h * 0.6f;
    float x0 = x1 - w, y0 = y1 - h;
    float a = sSaveEnd != 0 && now > sSaveEnd ? 1.0f - (float)(now - sSaveEnd) / 400.0f // fading
                                               : 0.7f + 0.3f * cosf((float)(now - sSaveFrom) * 0.006f); // saving: it pulses
    a = a < 0.0f ? 0.0f : a;
    auto col = [a](int r, int g, int b, int alpha) { return IM_COL32(r, g, b, (int)((float)alpha * a)); };
    ImVec2 card[5] = {ImVec2(x0, y0), ImVec2(x1 - w * 0.28f, y0), ImVec2(x1, y0 + w * 0.28f), ImVec2(x1, y1), ImVec2(x0, y1)};
    dl->AddConvexPolyFilled(card, 5, col(20, 24, 40, 210));
    dl->AddPolyline(card, 5, col(255, 255, 255, 235), ImDrawFlags_Closed, h * 0.06f > 1.5f ? h * 0.06f : 1.5f);
    for (int i = 0; i < 3; i++) { // the contacts
        float cx = x0 + w * (0.17f + 0.19f * (float)i);
        dl->AddRectFilled(ImVec2(cx, y0 + h * 0.1f), ImVec2(cx + w * 0.1f, y0 + h * 0.3f), col(255, 255, 255, 220));
    }
    dl->AddRectFilled(ImVec2(x0 + w * 0.18f, y0 + h * 0.48f), ImVec2(x1 - w * 0.18f, y1 - h * 0.14f), col(245, 140, 35, 235), h * 0.05f);
}

// Watching a match (gs/net.c, a spectator): a line at the top, whose match and whose view, and how to change it.
static const char *spec_view_name(int view) {
    static char text[48];
    if (view == 2) {
        return "both (split screen)";
    }
    SDL_snprintf(text, sizeof(text), "%s", Port_NetName(view)[0] != '\0' ? Port_NetName(view) : view == 0 ? "player 1" : "player 2");
    return text;
}

static void spec_view_next(void) {
    Port_NetSpecViewSet((Port_NetSpecView() + 1) % 3);
}

// For the players: who watches their match (small, in the top right corner).
static void watchers_line(void) {
    ImGuiIO &io = ImGui::GetIO();
    char text[200];
    int n = Port_NetWatchers();
    size_t at = (size_t)SDL_snprintf(text, sizeof(text), "%d watching: ", n);
    for (int i = 0; i < n && at < sizeof(text); i++) {
        at += (size_t)SDL_snprintf(text + at, sizeof(text) - at, "%s%s", i > 0 ? ", " : "", Port_NetWatcher(i));
    }
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - U(6.0f), U(6.0f)), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.35f);
    if (ImGui::Begin("##watchers", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                                             ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::SetWindowFontScale(0.85f);
        ImGui::TextDisabled("%s", text);
        ImGui::SetWindowFontScale(1.0f);
    }
    ImGui::End();
}

// The meter: frames shown and the game's speed, and in an online match the connection. A setting (Video tab).
static bool meter_on(void) {
    if (sMeter < 0) {
        sMeter = getenv("BT3_METER") != NULL ? atoi(getenv("BT3_METER")) != 0 : Port_Setting("meter", 0) != 0;
    }
    return sMeter != 0;
}
static float sFps, sSpeed; // frames shown per second; the game's vertical blanks per second as a share of 60

static void meter_count(void) { // once per frame shown
    static Uint64 t0;
    static unsigned frames, blanks0;
    Uint64 now = SDL_GetTicks();
    frames++;
    if (t0 == 0) {
        t0 = now;
        blanks0 = gPortLiveBlanks;
    } else if (now - t0 >= 500) {
        sFps = (float)frames * 1000.0f / (float)(now - t0);
        sSpeed = (float)(gPortLiveBlanks - blanks0) * 1000.0f / (float)(now - t0) / 60.0f * 100.0f;
        if (getenv("BT3_FPS_LOG") != NULL) { // testing: the meter's numbers in the log, every half second
            fprintf(stderr, "bt3: meter: %.1f fps, speed %.1f%%\n", sFps, sSpeed);
        }
        frames = 0;
        blanks0 = gPortLiveBlanks;
        t0 = now;
    }
}

/* (7 Dec 2026, the user: the meter covers the fighters) An X at its top right folds it into a small button in the same
   corner (three bars, coloured by the connection), which unfolds it again. Kept in the settings (meter_small). */
static bool meter_small(void) {
    if (sMeterSmall < 0) {
        sMeterSmall = Port_Setting("meter_small", 0) != 0;
    }
    return sMeterSmall != 0;
}
static void meter_small_set(bool on) {
    sMeterSmall = on ? 1 : 0;
    Port_SettingSave("meter_small", sMeterSmall);
    Port_SettingsWrite();
}

static const ImGuiWindowFlags kMeterFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove |
                                            ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

// The folded meter: one small button. Its bars are green, yellow or red by the connection in an online match (the ping,
// and whether this copy waited for the other's input in the last second), grey without one.
static void meter_small_draw(bool net, const int *n) {
    ImGui::SetNextWindowPos(ImVec2(U(8.0f), U(8.0f)), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(U(4.0f), U(4.0f)));
    if (ImGui::Begin("##meter_small", NULL, kMeterFlags)) {
        float s = ImGui::GetFontSize() * 1.25f;
        bool click = ImGui::InvisibleButton("##meter_show", ImVec2(s, s));
        ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        ImDrawList *dl = ImGui::GetWindowDrawList();
        if (ImGui::IsItemHovered()) {
            dl->AddRectFilled(a, b, ImGui::GetColorU32(ImGuiCol_ButtonHovered), s * 0.15f);
        }
        ImU32 col = IM_COL32(200, 200, 200, 255);
        if (net && n[0] >= 0) {
            col = n[3] > 0 || n[0] > 150 ? IM_COL32(235, 80, 70, 255) : n[0] > 80 ? IM_COL32(240, 200, 60, 255) : IM_COL32(90, 210, 110, 255);
        }
        float bw = s * 0.17f, gap = s * 0.09f, x0 = a.x + (s - 3.0f * bw - 2.0f * gap) * 0.5f, base = b.y - s * 0.15f;
        for (int i = 0; i < 3; i++) {
            float x = x0 + (float)i * (bw + gap), h = s * (0.3f + 0.2f * (float)i);
            dl->AddRectFilled(ImVec2(x, base - h), ImVec2(x + bw, base), col, bw * 0.25f);
        }
        ImGui::SetItemTooltip("Show the meter (frame rate, ping, rollbacks)");
        if (click) {
            meter_small_set(false);
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

static void meter_draw(void) {
    int n[10] = {0};
    bool net = Port_NetStats(n) != 0;
    if (meter_small()) {
        meter_small_draw(net, n);
        return;
    }
    ImGui::SetNextWindowPos(ImVec2(U(8.0f), U(8.0f)), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    if (ImGui::Begin("##meter", NULL, kMeterFlags)) {
        float left = ImGui::GetWindowPos().x, right = 0.0f; // (the widest line's end, from the window's left edge)
        auto line_end = [&]() { right = ImMax(right, ImGui::GetItemRectMax().x - left); };
        ImVec2 top = ImGui::GetCursorPos();
        // a fight shows 30 frames a second and the menus 60, as on the console; the speed is what should stay at 100%
        ImGui::Text("%.0f fps   speed %.0f%%", sFps, sSpeed);
        float first = ImGui::GetItemRectMax().x - left;
        if (net) {
            if (n[0] >= 0) {
                ImGui::Text("ping %d ms%s", n[0], Port_LobbyRelayed() ? " (relay)" : "");
            } else {
                ImGui::TextUnformatted("ping ...");
            }
            line_end();
            if (n[5] > 0) {
                ImGui::Text("rollbacks %d/s, %.1f frames", n[1], (float)n[2] / 10.0f);
            } else {
                ImGui::TextUnformatted("rollback off");
            }
            line_end();
            ImGui::Text("waited %d ms/s (%d times)", n[4], n[3]);
            line_end();
            if (n[8] == 1) { // gs/net.c wait_end: input packets came, without the frame this copy needed
                ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "  the other player's game is behind");
                line_end();
            } else if (n[8] == 2) { // nothing came for most of the wait
                ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "  nothing arrived from the other player");
                line_end();
            }
            ImGui::Text("delay %d%s, rollback up to %d", n[6], n[7] ? " (auto)" : "", n[5]);
            line_end();
            if (n[9] != 0) { // the desync check found the two games apart (the match goes on)
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "desync since frame %d", n[9]);
                line_end();
            }
        }
        // the X: on the first line, at the right edge of the widest one (or just after the first when it is the widest)
        float s = ImGui::GetFontSize();
        float x = ImMax(right, first + ImGui::GetStyle().ItemSpacing.x * 2.0f + s) - s;
        ImGui::SetCursorPos(ImVec2(x, top.y));
        bool click = ImGui::InvisibleButton("##meter_hide", ImVec2(s, s));
        ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        ImDrawList *dl = ImGui::GetWindowDrawList();
        bool hover = ImGui::IsItemHovered();
        if (hover) {
            dl->AddRectFilled(a, b, IM_COL32(190, 50, 50, 230), s * 0.2f);
        }
        float m = s * 0.27f, t = ImMax(1.0f, s * 0.11f);
        ImU32 col = hover ? IM_COL32(255, 255, 255, 255) : IM_COL32(220, 220, 220, 210);
        dl->AddLine(ImVec2(a.x + m, a.y + m), ImVec2(b.x - m, b.y - m), col, t);
        dl->AddLine(ImVec2(b.x - m, a.y + m), ImVec2(a.x + m, b.y - m), col, t);
        ImGui::SetItemTooltip("Hide the meter (a small button stays in this corner to bring it back)");
        if (click) {
            meter_small_set(true);
        }
    }
    ImGui::End();
}

// The name of an added stage or song as text, in the rectangle the menu gives (the strip images' place): cream
// letters with a dark outline, as tall as the rectangle allows, centred for a stage and from the left for a song.
static void name_text(ImDrawList *dl, const char *text, float x, float y, float w, float h, bool centre) {
    ImFont *font = ImGui::GetFont();
    float size = h * (centre ? 0.42f : 0.72f);
    ImVec2 ext = font->CalcTextSizeA(size, 10000.0f, 0.0f, text);
    if (ext.x > w * 0.96f && ext.x > 0.0f) { // a long name: smaller, to fit
        size *= w * 0.96f / ext.x;
        ext = font->CalcTextSizeA(size, 10000.0f, 0.0f, text);
    }
    float tx = centre ? x + (w - ext.x) * 0.5f : x + h * 0.15f, ty = y + (h - ext.y) * 0.5f, o = size * 0.07f + 1.0f;
    for (int k = 0; k < 8; k++) {
        static const float dx[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, dy[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
        dl->AddText(font, size, ImVec2(tx + dx[k] * o, ty + dy[k] * o), IM_COL32(40, 20, 0, 255), text);
    }
    dl->AddText(font, size, ImVec2(tx, ty), IM_COL32(255, 236, 170, 255), text);
}

/* Names in the game's own lettering (namefont.c): a name with no picture in a strip is put together from the letters
   of the disc's name pictures, once, and kept as a texture while it is the one shown (a few are kept, for going up
   and down a list). */
struct FontName {
    SDL_GPUTexture *tex; // NULL: this name cannot be drawn that way (a character the disc's names do not have)
    int style, w, h, choice, resolution;
    char text[64];
    bool used;
};
static FontName sFontNames[12];
static unsigned sFontNext;

static const FontName *font_name(int style, const char *text) {
    int choice = MenuText_GetFont();
    if (choice == 0) {
        for (int i = 1; i < MenuText_FontCount(); i++) {
            if (MenuText_FontAvailable(i, MENU_TEXT_MENU)) { choice = i; break; }
        }
    }
    int resolution = choice ? 4 : 1; // (a font's strip: 4 times the disc's, for a window larger than the game's picture)
    if (text == NULL || text[0] == '\0' || (choice == 0 && !NameFont_Ready())) { // (not ready: asked again next frame)
        return NULL;
    }
    for (FontName &n : sFontNames) {
        if (n.used && n.style == style && n.choice == choice && n.resolution == resolution && strncmp(n.text, text, sizeof(n.text) - 1) == 0) {
            return n.tex != NULL ? &n : NULL;
        }
    }
    FontName &n = sFontNames[sFontNext++ % (sizeof(sFontNames) / sizeof(sFontNames[0]))];
    if (n.used && n.tex != NULL) {
        if (sGL) {
            GsGl_StripTextureFree((unsigned)(intptr_t)n.tex);
        } else {
            SDL_ReleaseGPUTexture(sDevice, n.tex);
        }
    }
    n.tex = NULL;
    n.w = n.h = 0;
    n.used = true;
    n.style = style;
    n.choice = choice; n.resolution = resolution;
    SDL_strlcpy(n.text, text, sizeof(n.text));
    unsigned char *pix;
    if (choice) {
        pix = style == NF_STAGE ? MenuText_RenderStage(n.text, resolution, &n.w, &n.h) :
                                  MenuText_RenderSong(n.text, style == NF_SONG_LIT, resolution, &n.w, &n.h);
    } else {
        pix = NameFont_Compose(style, n.text, &n.w, &n.h);
    }
    if (pix != NULL) {
        n.tex = make_strip(pix, (size_t)n.w * n.h * 4, (uint32_t)n.w, (uint32_t)n.h, 1); // (frees pix)
    }
    if (choice) { n.w /= resolution; n.h /= resolution; }
    return n.tex != NULL ? &n : NULL;
}

/* Draws such a name over the place of the disc's name picture: (x, y) is the corner of that picture's row in the
   window, kx and ky are window pixels per pixel of the row (512 wide). A name longer than the row is made smaller
   to fit, about the row's middle line; a stage name stays in the middle, a song name keeps its left edge. */
static void font_draw(ImDrawList *dl, const FontName *n, float x, float y, float kx, float ky, bool centre) {
    float k = n->w > 512 ? 512.0f / (float)n->w : 1.0f;
    float w = (float)n->w * kx * k, h = (float)n->h * ky * k;
    float x0 = centre ? x + (512.0f * kx - w) * 0.5f : x;
    float y0 = y + ((float)n->h * ky - h) * 0.5f;
    dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)n->tex), ImVec2(x0, y0), ImVec2(x0 + w, y0 + h));
}

// The online chat, in the lower left corner. Put away, it shows the newest lines for a few seconds each in a dark
// rounded card, fading out, and takes no input. While a line is typed it shows the last ones, input field and
// allows selecting/copying text with mouse.
enum { CHAT_SHOWN_MS = 8000, CHAT_FADE_MS = 2000 };

static bool chat_recent(void) {
    PortChatLine l;
    unsigned n = PortChat_Count();
    return n > 0 && PortChat_Line(n - 1, &l) && SDL_GetTicks() - l.atMs < CHAT_SHOWN_MS;
}

// (this modded copy, 17 Nov 2026) Kame House Arena: the Friends window (the Online menu's Friends and Leaderboard
// open it) and an invitation's pop-up, from anywhere. net_friends.c talks to the service.
extern "C" const char *Port_FighterNameEn(int chara); // fight_panels_ui.cpp

static const char *rank_tier(int rating) {
    return rating >= 1850 ? "Ultra Instinct" : rating >= 1700 ? "Super Saiyan Blue" : rating >= 1550 ? "Super Saiyan God"
         : rating >= 1400 ? "Super Saiyan 3" : rating >= 1250 ? "Super Saiyan 2" : rating >= 1100 ? "Super Saiyan"
         : rating >= 900 ? "Saiyan" : "Saibaman";
}

static const char *fighter_name(int idPlus1) {
    const char *n = idPlus1 > 0 ? Port_FighterNameEn(idPlus1 - 1) : NULL;
    return n != NULL ? n : "";
}

static void friends_draw(void) {
    static PortFriendsView v;
    static char addCode[16], dismissed[24], note[96], joining[8];
    static unsigned noteSeen;
    static uint64_t noteUntil;
    static int boardAsked = -1;
    ImGuiIO &io = ImGui::GetIO();
    int tab = -1;
    PortFriends_Tick();
    bool show = PortFriends_Shown(&tab) != 0;
    PortFriends_View(&v);
    if (v.noteSeq != noteSeen) {
        noteSeen = v.noteSeq;
        SDL_strlcpy(note, v.note, sizeof(note));
        noteUntil = SDL_GetTicks() + 5000;
    }
    // an invitation: a pop-up at the top, from anywhere
    if (v.inviteCount > 0 && v.invites[0].ago < 170) {
        char key[24];
        snprintf(key, sizeof(key), "%s%s", v.invites[0].code, v.invites[0].lobby);
        if (strcmp(key, dismissed) != 0) {
            ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 10), ImGuiCond_Always, ImVec2(0.5f, 0));
            ImGui::SetNextWindowBgAlpha(0.9f);
            if (ImGui::Begin("##invite", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                                   ImGuiWindowFlags_NoFocusOnAppearing)) {
                ImGui::TextColored(ImVec4(1, 0.8f, 0.2f, 1), "%s invites you to a lobby", v.invites[0].name);
                if (ImGui::Button("Join")) {
                    PortFriends_JoinSet(v.invites[0].lobby);
                    SDL_strlcpy(joining, v.invites[0].lobby, sizeof(joining));
                    SDL_strlcpy(dismissed, key, sizeof(dismissed));
                }
                ImGui::SameLine();
                if (ImGui::Button("Not now")) {
                    SDL_strlcpy(dismissed, key, sizeof(dismissed));
                }
            }
            ImGui::End();
        }
    }
    if (joining[0] != '\0') { // (until the Online menu takes the code: port_tbo.c)
        char left[8];
        if (PortFriends_JoinTake(left)) {
            PortFriends_JoinSet(left); // (put back: still waiting)
            ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 10), ImGuiCond_Always, ImVec2(0.5f, 0));
            ImGui::SetNextWindowBgAlpha(0.8f);
            if (ImGui::Begin("##joining", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                                    ImGuiWindowFlags_NoFocusOnAppearing)) {
                ImGui::Text("Open Online (Dragon Net Battle) to join lobby %s.", joining);
                ImGui::SameLine();
                if (ImGui::SmallButton("Cancel")) {
                    joining[0] = '\0';
                    PortFriends_JoinTake(left);
                }
            }
            ImGui::End();
        } else {
            joining[0] = '\0';
        }
    }
    if (!show && SDL_GetTicks() < noteUntil && strncmp(note, "Ranked", 6) == 0) { // (a ranked result, from anywhere)
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 44), ImGuiCond_Always, ImVec2(0.5f, 0));
        ImGui::SetNextWindowBgAlpha(0.8f);
        if (ImGui::Begin("##ranked", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                               ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoInputs)) {
            ImGui::TextColored(ImVec4(1, 0.8f, 0.2f, 1), "%s", note);
        }
        ImGui::End();
    }
    static bool wasShown;
    if (!show) {
        wasShown = false;
        return;
    }
    if (!wasShown) { // (19 Nov 2026: just opened: the controller works in it from the first press)
        ImGui::SetNextWindowFocus();
    }
    ImGui::SetNextWindowSize(ImVec2(520, 440), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    bool open = true;
    if (ImGui::Begin("Kame House: Friends###kh_friends", &open, ImGuiWindowFlags_NoCollapse)) {
        // 19 Nov 2026 (the user: "with a controller there is no way to close it"): a Close button first (the
        // controller's cursor starts on it, Cross presses it), and Circle or Triangle close the window too
        if (ImGui::Button("Close   (O / Triangle / Esc)", ImVec2(-1, 0))) {
            open = false;
        }
        if (!wasShown) {
            ImGui::SetItemDefaultFocus();
        }
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
            (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false))) {
            open = false;
        }
        ImGui::Separator();
        if (!v.known) {
            ImGui::TextDisabled("Asking the service...");
        } else {
            ImGui::Text("Your friend code:");
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1, 0.8f, 0.2f, 1), "%s", v.myCode);
            ImGui::SameLine();
            if (ImGui::SmallButton("Copy")) {
                SDL_SetClipboardText(v.myCode);
            }
            ImGui::SameLine();
            if (v.wins + v.losses > 0) {
                ImGui::TextDisabled("  %s  %d  (%dW %dL, #%d)", rank_tier(v.rating), v.rating, v.wins, v.losses, v.place);
            } else {
                ImGui::TextDisabled("  Ranked: not played yet");
            }
        }
        ImGui::SetNextItemWidth(140);
        ImGui::InputTextWithHint("##addcode", "DBZ-XXXX", addCode, sizeof(addCode), ImGuiInputTextFlags_CharsUppercase);
        ImGui::SameLine();
        if (ImGui::Button("Add friend") && addCode[0] != '\0') {
            PortFriends_Add(addCode);
            addCode[0] = '\0';
        }
        ImGui::SameLine();
        if (ImGui::Button("Refresh")) {
            PortFriends_Refresh();
        }
        if (SDL_GetTicks() < noteUntil) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.5f, 1, 0.6f, 1), "%s", note);
        }
        PortLobbyView lv;
        bool inLobby = Port_LobbyView(&lv) && lv.state == 2 && lv.code[0] != '\0';
        int online = 0;
        for (int i = 0; i < v.friendCount; i++) {
            online += v.friends[i].online;
        }
        char label[64];
        if (ImGui::BeginTabBar("##kh_tabs")) {
            snprintf(label, sizeof(label), "Friends (%d online)###t0", online);
            if (ImGui::BeginTabItem(label, NULL, tab == 0 ? ImGuiTabItemFlags_SetSelected : 0)) {
                if (v.friendCount == 0) {
                    ImGui::TextWrapped("No friends yet. Give your friend code to a friend, or add theirs above. Players you met in a lobby are under Recent.");
                }
                for (int i = 0; i < v.friendCount; i++) {
                    PortFriend *f = &v.friends[i];
                    ImGui::PushID(i);
                    ImGui::TextColored(f->online ? ImVec4(0.3f, 1, 0.4f, 1) : ImVec4(0.5f, 0.5f, 0.5f, 1), "%s", f->online ? "ONLINE " : "offline");
                    ImGui::SameLine();
                    ImGui::Text("%s", f->name);
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s  %s", f->code, fighter_name(f->fighter));
                    if (f->online && f->lobby[0] != '\0') {
                        ImGui::SameLine();
                        ImGui::TextColored(ImVec4(1, 0.8f, 0.2f, 1), "in lobby %s", f->lobby);
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Join")) {
                            PortFriends_JoinSet(f->lobby);
                            SDL_strlcpy(joining, f->lobby, sizeof(joining));
                        }
                    }
                    if (f->online && inLobby && strcmp(f->lobby, lv.code) != 0) {
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Invite")) {
                            PortFriends_Invite(f->code);
                        }
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Remove")) {
                        PortFriends_Remove(f->code);
                    }
                    ImGui::PopID();
                }
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Recent players###t1", NULL, tab == 1 ? ImGuiTabItemFlags_SetSelected : 0)) {
                if (v.recentCount == 0) {
                    ImGui::TextWrapped("The players you meet in lobbies are listed here.");
                }
                for (int i = 0; i < v.recentCount; i++) {
                    PortFriend *f = &v.recent[i];
                    ImGui::PushID(100 + i);
                    ImGui::TextColored(f->online ? ImVec4(0.3f, 1, 0.4f, 1) : ImVec4(0.5f, 0.5f, 0.5f, 1), "%s", f->online ? "ONLINE " : "offline");
                    ImGui::SameLine();
                    ImGui::Text("%s", f->name);
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s  %s  %d min ago", f->code, fighter_name(f->fighter), f->ago / 60);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Add friend")) {
                        PortFriends_Add(f->code);
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Block")) {
                        PortFriends_Block(f->code, 1);
                    }
                    ImGui::PopID();
                }
                ImGui::EndTabItem();
            }
            snprintf(label, sizeof(label), "Requests (%d)###t2", v.askCount);
            if (ImGui::BeginTabItem(label, NULL, tab == 2 ? ImGuiTabItemFlags_SetSelected : 0)) {
                if (v.askCount + v.sentCount + v.blockCount == 0) {
                    ImGui::TextDisabled("No requests.");
                }
                for (int i = 0; i < v.askCount; i++) {
                    PortFriend *f = &v.asks[i];
                    ImGui::PushID(200 + i);
                    ImGui::Text("%s (%s) wants to be friends", f->name, f->code);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Accept")) {
                        PortFriends_Answer(f->code, 1);
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Decline")) {
                        PortFriends_Answer(f->code, 0);
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Block")) {
                        PortFriends_Block(f->code, 1);
                    }
                    ImGui::PopID();
                }
                for (int i = 0; i < v.sentCount; i++) {
                    ImGui::TextDisabled("Sent to %s (%s): waiting for an answer", v.sent[i].name, v.sent[i].code);
                }
                if (v.blockCount > 0) {
                    ImGui::Separator();
                    ImGui::TextDisabled("Blocked");
                }
                for (int i = 0; i < v.blockCount; i++) {
                    ImGui::PushID(300 + i);
                    ImGui::Text("%s (%s)", v.blocked[i].name, v.blocked[i].code);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Unblock")) {
                        PortFriends_Block(v.blocked[i].code, 0);
                    }
                    ImGui::PopID();
                }
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Leaderboard###t3", NULL, tab == 3 ? ImGuiTabItemFlags_SetSelected : 0)) {
                bool friendsOnly = v.boardFriends != 0;
                if (boardAsked < 0) {
                    PortFriends_Board(0);
                    boardAsked = 0;
                }
                if (ImGui::RadioButton("Top 100", !friendsOnly)) {
                    PortFriends_Board(0);
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("Friends", friendsOnly)) {
                    PortFriends_Board(1);
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Refresh##board")) {
                    PortFriends_Board(friendsOnly);
                }
                ImGui::TextDisabled("Ranked Match wins and losses move your rating (start 1000).");
                if (ImGui::BeginTable("##board", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit)) {
                    ImGui::TableSetupColumn("#");
                    ImGui::TableSetupColumn("Player", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Rank");
                    ImGui::TableSetupColumn("Rating");
                    ImGui::TableSetupColumn("W");
                    ImGui::TableSetupColumn("L");
                    ImGui::TableHeadersRow();
                    for (int i = 0; i < v.boardCount; i++) {
                        PortFriend *f = &v.board[i];
                        bool mine = strcmp(f->code, v.myCode) == 0;
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        ImGui::Text("%d", f->place);
                        ImGui::TableNextColumn();
                        if (mine) {
                            ImGui::TextColored(ImVec4(1, 0.8f, 0.2f, 1), "%s (you)", f->name);
                        } else {
                            ImGui::Text("%s", f->name);
                        }
                        ImGui::TableNextColumn();
                        ImGui::Text("%s", rank_tier(f->rating));
                        ImGui::TableNextColumn();
                        ImGui::Text("%d", f->rating);
                        ImGui::TableNextColumn();
                        ImGui::Text("%d", f->wins);
                        ImGui::TableNextColumn();
                        ImGui::Text("%d", f->losses);
                    }
                    ImGui::EndTable();
                }
                ImGui::EndTabItem();
            } else {
                boardAsked = -1;
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
    wasShown = true;
    if (!open) {
        PortFriends_Hide();
        PortInput_Swallow(); // (the button that closed it does not also press the lobby's)
    }
}

static void chat_draw(void) {
    ImGuiIO &io = ImGui::GetIO();
    if (sChatSize < 0) {
        sChatSize = Port_Setting("chat_size", 1);
        if (sChatSize < 0 || sChatSize > 2) sChatSize = 1;
    }
    int rowsTyping = 6, rowsPassive = 4; // Normal: as the chat always was
    float wFactor = 0.42f, minW = 320.0f, maxW = 100000.0f;
    if (sChatSize == 0) { // Compact
        rowsTyping = 4;
        rowsPassive = 2;
        wFactor = 0.28f;
        minW = 240.0f;
        maxW = 380.0f;
    } else if (sChatSize == 2) { // Large
        rowsTyping = 8;
        rowsPassive = 6;
        wFactor = 0.52f;
        minW = 400.0f;
    }
    float w = io.DisplaySize.x * wFactor;
    if (w < U(minW)) w = U(minW);
    if (w > U(maxW)) w = U(maxW);
    unsigned n = PortChat_Count(), rows = sChat ? rowsTyping : rowsPassive, first = n > rows ? n - rows : 0;
    Uint64 now = SDL_GetTicks();
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;
    if (!sChat) {
        flags |= ImGuiWindowFlags_NoInputs;
    }

    // In the lower left corner (growing upwards) until it is dragged; then where it was left (off the screen: back).
    static ImVec2 sChatPos;
    static bool sChatMoved;
    if (sChatMoved && (sChatPos.x < 0.0f || sChatPos.y < 0.0f || sChatPos.x > io.DisplaySize.x - 50.0f ||
                       sChatPos.y > io.DisplaySize.y - 50.0f)) {
        sChatMoved = false;
    }
    if (!sChatMoved) {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.02f, io.DisplaySize.y * 0.86f), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    } else if (!sChat) {
        ImGui::SetNextWindowPos(sChatPos, ImGuiCond_Always);
    }

    float bgAlpha = 0.85f;
    if (!sChat) {
        float newestAlpha = 1.0f;
        PortChatLine lastLine;
        if (n > 0 && PortChat_Line(n - 1, &lastLine)) {
            Uint64 age = now - lastLine.atMs;
            if (age >= CHAT_SHOWN_MS) {
                return;
            }
            if (age > CHAT_SHOWN_MS - CHAT_FADE_MS) {
                newestAlpha = (float)(CHAT_SHOWN_MS - age) / (float)CHAT_FADE_MS;
            }
        }
        bgAlpha = 0.65f * newestAlpha;
    }
    ImGui::SetNextWindowBgAlpha(bgAlpha);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, U(8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(U(8.0f), U(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, sChat ? 1.0f : 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(U(4.0f), U(2.0f)));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 0.75f, 0.2f, 0.5f));

    if (sChat && sChatFocus) {
        ImGui::SetNextWindowFocus();
    }
    if (ImGui::Begin("##chat", NULL, flags)) {
        if (sChat && ImGui::IsWindowHovered() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            sChatMoved = true;
        }
        if (sChat && sChatMoved) {
            sChatPos = ImGui::GetWindowPos();
        }
        const char *names[2] = {Port_NetName(Port_NetMe()), Port_NetName(!Port_NetMe())};
        if (sChat) {
            ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.28f, 1.0f), "Chat (Tab)");
            ImGui::SameLine();
            ImGui::TextDisabled("::");
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Drag anywhere to move the chat window. Click a line to copy it.");
            }
            ImGui::SameLine(w - 70.0f);
            bool mute = PortChat_Muted() != 0;
            if (ImGui::Checkbox("Mute", &mute)) {
                PortChat_MutedSet(mute);
                sChatFocus = true;
            }
            ImGui::Separator();
        }

        for (unsigned i = first; i < n; i++) {
            PortChatLine l;
            float alpha = 1.0f;
            if (!PortChat_Line(i, &l)) {
                continue;
            }
            if (!sChat) {
                Uint64 age = now - l.atMs;
                if (age >= CHAT_SHOWN_MS) {
                    continue;
                }
                if (age > CHAT_SHOWN_MS - CHAT_FADE_MS) {
                    alpha = (float)(CHAT_SHOWN_MS - age) / (float)CHAT_FADE_MS;
                }
            }
            const char *sender = l.sender[0] != '\0' ? l.sender : (names[l.mine ? 0 : 1][0] != '\0' ? names[l.mine ? 0 : 1] : (l.mine ? "You" : "Rival"));
            ImGui::PushID((int)i);
            ImVec4 nameCol = l.mine ? ImVec4(0.35f, 0.85f, 1.0f, alpha) : ImVec4(1.0f, 0.82f, 0.28f, alpha);
            ImGui::TextColored(nameCol, "%s:", sender);
            ImGui::SameLine(0.0f, U(4.0f));

            ImVec2 at = ImGui::GetCursorScreenPos();
            if (!sChat) {
                ImGui::GetWindowDrawList()->AddText(NULL, 0.0f, ImVec2(at.x + 1.0f, at.y + 1.0f), IM_COL32(0, 0, 0, (int)(230.0f * alpha)), l.text, NULL, w - (at.x - ImGui::GetWindowPos().x));
            }
            ImGui::PushTextWrapPos(w);
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, alpha), "%s", l.text);
            ImGui::PopTextWrapPos();
            if (sChat) { // a click copies the line (a room code or an address is passed on this way); a drag does not
                static unsigned sCopiedIdx;
                static Uint64 sCopiedMs;
                bool copied = sCopiedIdx == i + 1 && now - sCopiedMs < 1500;
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip(copied ? "Copied" : "Click to copy");
                    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && io.MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] < 16.0f) {
                        SDL_SetClipboardText(l.text);
                        sCopiedIdx = i + 1;
                        sCopiedMs = now;
                        sChatFocus = true;
                    }
                }
            }
            ImGui::PopID();
        }

        if (sChat) {
            if (sChatFocus) {
                ImGui::SetKeyboardFocusHere();
                sChatFocus = false;
            }
            ImGui::SetNextItemWidth(w);
            if (ImGui::InputText("##chatline", sChatBuf, sizeof(sChatBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                const char *p = sChatBuf;
                while (*p == ' ') {
                    p++;
                }
                if (*p == '\0') {
                    chat_close();
                } else if (PortChat_Say(sChatBuf)) {
                    sChatBuf[0] = '\0';
                    chat_close();
                } else { // (said within a second of the line before: kept, to be sent again)
                    sChatSoon = true;
                    sChatFocus = true;
                }
            }
            ImGui::TextDisabled(sChatSoon ? "1 line/s: Enter to send" : "Enter: send   Esc/Tab: close   Ctrl+V: paste");
        }
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(4);
}

// Builds this frame's picture of the overlay (the settings or the online window, the line over the picture).
// false: there is nothing to draw. The same for both back ends; each then draws ImGui's data its own way.
static bool frame_build(void) {
    PortInput_TboClipboard();
    { // a keypad of Tenkaichi Budokai Online takes text: the system's text input is on for it (letters as typed)
        static SDL_Window *on = NULL;
        SDL_Window *want = gPortTboTyping && !sOpen && !sQuit && !sChat ? SDL_GetKeyboardFocus() : NULL;
        if (want != on) {
            if (on != NULL) { SDL_StopTextInput(on); }
            if (want != NULL) { SDL_StartTextInput(want); }
            on = want;
        }
    }
    if (sQuit && !PortQuit_Active() && !PortQuit_Failed()) {
        sQuit = false;
        input_owner();
        PortA11y_Say(PortA11y_Label("Back to the game"), 1);
    }
    if (sReady && gPortNetWindowClose) { // back from an online session: the window it was started from closes
        gPortNetWindowClose = 0;
        gPortNetMenuRequest = 0;
        set_open(false);
    } else if (sReady && gPortNetMenuRequest) { // Dragon Net Battle was chosen in the game's main menu
        gPortNetMenuRequest = 0;
        net_open();
    }
    { // BT3_SPEC_PAUSE_AT=<seconds>: testing, a spectator's own pause menu (the game's) opens that long into its match
        static Uint64 since;
        static bool done;
        if (!done && getenv("BT3_SPEC_PAUSE_AT") != NULL && sReady && Port_NetSpectating() && !sOpen) {
            if (since == 0) {
                since = SDL_GetTicks();
            } else if (SDL_GetTicks() - since > (Uint64)atoi(getenv("BT3_SPEC_PAUSE_AT")) * 1000) {
                done = true;
                gPortSpecMenuAsk = 1;
            }
        }
    }
    update_tick();
    char updLine[256];
    update_line(updLine, sizeof(updLine)); // (the update's line over the main menu and the online screens)
    bool notice = sNotice[0] != '\0' && SDL_GetTicks() < sNoticeUntil;
    if (sNoticeNew) { // (set from the game's side: the time starts when it is first drawn)
        sNoticeNew = 0;
        sNoticeUntil = SDL_GetTicks() + 6000;
        notice = sNotice[0] != '\0';
    }
    // the name of a stage added from outside the disc, over the stage select (a strip of pre-rendered names)
    bool nameOn = gUiNameReady != 0 && gUiNameIdx >= 0 && gUiNameIdx < PortStages_Count();
    bool songOn = gUiSongReady != 0 && gUiSongIdx >= 0 && gUiSongIdx < PortSongs_Count(); // (the same for an added song)
    bool overlay = nameOn || songOn;
    bool meter = sReady && meter_on();
    // the players' names under the gauges of an online fight
    bool names = sReady && Port_NetActive() && BtlChar_FindByObjId(0) != NULL && (Port_NetName(0)[0] != '\0' || Port_NetName(1)[0] != '\0');
    bool bars = sReady && bars_on();
    bool online = sReady && Port_NetActive() && PortChat_Enabled() && !Port_NetSpectating(); // (a spectator has no one to talk to)
    if (sChat && !online) { // (the match ended while a line was typed)
        chat_close();
    }
    bool chat = online && (sChat || chat_recent());
    if (sBanner[0] != '\0' && sBannerUntil != 0 && SDL_GetTicks() >= sBannerUntil) {
        sBanner[0] = '\0';
    }
    bool banner = sReady && sBanner[0] != '\0';
    Uint64 now = SDL_GetTicks();
    bool saving = save_icon_on(now) && sReady && gUiPresentW > 0 && gUiPresentH > 0;
    bool watched = sReady && Port_NetWatchers() > 0 && !sOpen;  // a player's: who watches the match
    bool mods = sReady && Mods_HudActive();                      // the script mods drew over the picture (gs/mods.c)
    meter_count();
    sBuilt = false;
    bool story = sReady && Port_StoryText(sStoryLine, (int)sizeof(sStoryLine));
    bool upd = updLine[0] != '\0';
    UiA11y_Frame(sReady && sOpen && !sQuit, !sQuit); // (the screen reader in the windows: ui_a11y.cpp)
    if (!sReady || (!sOpen && !sQuit && !notice && !overlay && !meter && !names && !bars && !chat && !banner && !saving && !watched && !upd && !mods && !sMovieShow && !story)) {
        sCornerMouse = false;
        return false;
    }
    if (sPadHold && sCapKind != 2) { // a binding was taken: the controller works the window again once nothing is held
        int count = 0;
        SDL_JoystickID *ids = SDL_GetGamepads(&count);
        bool held = false;
        for (int i = 0; i < count; i++) {
            SDL_Gamepad *g = SDL_GetGamepadFromID(ids[i]);
            for (int b = 0; g != NULL && b < SDL_GAMEPAD_BUTTON_COUNT; b++) {
                held = held || SDL_GetGamepadButton(g, (SDL_GamepadButton)b);
            }
        }
        SDL_free(ids);
        sPadHold = held;
    }
    // (the button that becomes the binding would also press the row it is bound in; while a chat line is typed the
    // controller is the game's)
    if (sPadHold || (sChat && !sOpen)) {
        ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
    } else {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    }
    sBuilt = true;
    if (sGL) {
        ImGui_ImplOpenGL3_NewFrame();
    } else {
        ImGui_ImplSDLGPU3_NewFrame();
    }
    ImGui_ImplSDL3_NewFrame();
    ui_scale_apply(); // (the window's size is known from here)
    fonts_apply(); // (a face chosen for the fight panels, between two frames)
    ImGui::NewFrame();
    // The mouse pointer is hidden over the game's picture and shown with a window of this file that takes the mouse:
    // the settings, the online windows, the question before the game closes, a chat line being typed (setting
    // hide_pointer, on unless 0). The SDL back end hides it for this cursor at the next frame.
    // (18 Nov 2026) It shows over the game too while the mouse is in use: moved or clicked in the last 3 seconds and
    // no key or controller button since.
    {   // Explore mode (16 Dec 2026): while its camera runs and no window of this file is up, the mouse is held in the
        // game's window (relative mode, no pointer) so it turns the camera all the way round; let go at once otherwise
        static bool held = false;
        SDL_Window *w = GsDraw_Window();
        bool want = w != NULL && PortInput_ExploreLive() && !sOpen && !sQuit && !sChat && !gPortTboTyping &&
                    (SDL_GetWindowFlags(w) & SDL_WINDOW_INPUT_FOCUS) != 0;
        if (want != held && w != NULL) {
            SDL_SetWindowRelativeMouseMode(w, want);
            held = want;
        }
    }
    if (!sOpen && !sQuit && !sChat && Port_Setting("hide_pointer", 1) != 0 && (sMouseSeen == 0 || SDL_GetTicks() - sMouseSeen > 3000)) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    }
    if (sMovieShow) {
        movie_draw();
    }
    if (story) {
        story_draw();
    }
    if (bars) {
        bars_draw();
    }
    cards_draw();
    tribute_draw();
    ModsUi_Draw(); // (the script mods' shapes over the picture: gs/mods_ui.cpp)
    if (sOpen) {
        if (sNet) {
            build_net();
        } else {
            build();
        }
    }
    UiA11y_End(); // (what the window's focus is on, said; the windows after this one are not read)
    if (sQuit && PortQuit_Failed()) {
        build_quit();
    }
    if (meter) {
        meter_draw();
    }
    if (chat) {
        chat_draw();
    }
    friends_draw();
    // (18 Nov 2026) not over the lobby's page, which has its own MIC and SPEAKER at the top right now
    bool lobbyPage = gPortLobbyPageShown > 0;
    if (lobbyPage) {
        gPortLobbyPageShown--;
    }
    // the mouse goes to the corner windows with buttons when one is drawn (corner_mouse_event)
    sCornerMouse = meter || (PortVoice_Shown() && !lobbyPage);
    if (PortVoice_Shown() && !lobbyPage) { // the mic badge, top right, in an online match; Ctrl+M turns the mic on and off
        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_M, false)) {
            PortVoice_MicSet(PortVoice_Mode() == VOICE_OFF);
        }
        ImGuiIO &vio = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(vio.DisplaySize.x - 8, 8), ImGuiCond_Always, ImVec2(1, 0));
        ImGui::SetNextWindowBgAlpha(0.55f);
        if (ImGui::Begin("##mic", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav)) {
            int mode = PortVoice_Mode();
            bool live = PortVoice_Talking(0) != 0;
            ImGui::PushStyleColor(ImGuiCol_Button, live ? ImVec4(0.15f, 0.75f, 0.3f, 1)
                                                   : mode == VOICE_ON ? ImVec4(0.1f, 0.55f, 0.2f, 1)
                                                   : mode == VOICE_PTT ? ImVec4(0.55f, 0.45f, 0.1f, 1)
                                                                       : ImVec4(0.55f, 0.12f, 0.12f, 1));
            // (7 Dec 2026, the user: the two toggle with a click) a click: on / off (push to talk goes off); a right
            // click: push to talk
            if (ImGui::Button(mode == VOICE_ON ? "MIC ON" : mode == VOICE_PTT ? "MIC: HOLD V" : "MIC OFF")) {
                PortVoice_MicSet(mode == VOICE_OFF);
            } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                PortVoice_ModeSet(mode == VOICE_PTT ? VOICE_OFF : VOICE_PTT);
            }
            ImGui::PopStyleColor();
            ImGui::SetItemTooltip("Your microphone: a click turns it on or off; a right click: push to talk (hold V). Ctrl+M: on / off.");
            bool spk = PortVoice_SpeakerOn() != 0;
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, spk ? ImVec4(0.1f, 0.4f, 0.6f, 1) : ImVec4(0.55f, 0.12f, 0.12f, 1));
            if (ImGui::Button(spk ? "SPEAKER ON" : "SPEAKER OFF")) {
                PortVoice_SpeakerSet(!spk);
            }
            ImGui::PopStyleColor();
            ImGui::SetItemTooltip("The others' voices: on or off.");
            if (PortVoice_TheyTalk()) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.4f, 1, 0.5f, 1), "%s is talking", Port_NetName(!Port_NetMe()));
            }
        }
        ImGui::End();
    }
    if (names && GsDraw_HudShown() && gUiPresentW > 0 && gUiPresentH > 0) { // (with the HUD: not over an intro)
        // Under each side's health bar (the game's 512 x 448 page: the bars end at about y 50). The left place is
        // side 0's, or this player's own side when the HUD's sides are swapped.
        ImDrawList *dl = ImGui::GetBackgroundDrawList();
        float sx = pres_w() / 512.0f, sy = pres_h() / 448.0f;
        float size = 15.0f * sy;
        ImFont *font = ImGui::GetFont();
        for (int place = 0; place < 2; place++) {
            const char *text = Port_NetName(place ^ Port_HudSwap());
            if (text[0] == '\0') {
                continue;
            }
            ImVec2 ts = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
            // 106 of the HUD's own pixels in from its outer edge: clear of the panel of a team's waiting fighters,
            // which reaches to about 100 (the name sat on it at 62: reported). The HUD is narrowed in a wide
            // picture and sits at the edges or about the middle (gs_draw.c), and the name goes with it.
            float narrow = Port_IsWide() ? 1333.333f / (float)Port_AspectMilli() : 1.0f;
            float in = Port_HudLayout() == 2 ? 256.0f + (106.0f - 256.0f) * narrow : 106.0f * narrow;
            float x = place == 0 ? pres_x() + in * sx : pres_x() + (512.0f - in) * sx - ts.x;
            float y = pres_y() + 56.0f * sy;
            for (int ox = -1; ox <= 1; ox++) {
                for (int oy = -1; oy <= 1; oy++) {
                    if (ox != 0 || oy != 0) {
                        dl->AddText(font, size, ImVec2(x + (float)ox * 1.5f, y + (float)oy * 1.5f), IM_COL32(0, 0, 0, 220), text);
                    }
                }
            }
            dl->AddText(font, size, ImVec2(x, y), IM_COL32(255, 255, 255, 255), text);
        }
    }
    if (banner && (!(ImGui::GetFontSize() >= 1.0f) || !(ImGui::GetIO().DisplaySize.y >= 1.0f) || ImGui::GetFont() == NULL)) {
        banner = false; // (a window with no size: see story_draw)
    }
    if (banner) { // the start of an online match (Port_UiBanner): in the middle, large, outlined
        ImGuiIO &io = ImGui::GetIO();
        ImDrawList *dl = ImGui::GetForegroundDrawList();
        ImFont *font = ImGui::GetFont();
        float size = ImGui::GetFontSize() * (io.DisplaySize.y >= 900.0f ? 2.0f : 1.6f);
        float wrap = io.DisplaySize.x * 0.8f;
        ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, wrap, sBanner);
        float x = (io.DisplaySize.x - extent.x) * 0.5f, y = (io.DisplaySize.y - extent.y) * 0.5f;
        if (sBannerUntil == 0) { // still waiting: the picture dimmed
            dl->AddRectFilled(ImVec2(0.0f, 0.0f), io.DisplaySize, IM_COL32(0, 0, 0, 150));
        }
        dl->AddRectFilled(ImVec2(x - size, y - size * 0.6f), ImVec2(x + extent.x + size, y + extent.y + size * 0.6f), IM_COL32(10, 14, 40, 210),
                          size * 0.4f);
        for (int ox = -1; ox <= 1; ox++) {
            for (int oy = -1; oy <= 1; oy++) {
                if (ox != 0 || oy != 0) {
                    dl->AddText(font, size, ImVec2(x + (float)ox * 2.0f, y + (float)oy * 2.0f), IM_COL32(0, 0, 0, 230), sBanner, NULL, wrap);
                }
            }
        }
        dl->AddText(font, size, ImVec2(x, y), IM_COL32(255, 236, 120, 255), sBanner, NULL, wrap);
    }
    if (saving) {
        save_icon_draw(now);
    }
    if (watched) {
        watchers_line();
    }
    if (upd) { // the update's line (update_line): at the top, over the main menu and the online screens
        ImGuiIO &io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.035f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowBgAlpha(0.80f);
        if (ImGui::Begin("##update", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                                               ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings)) {
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "%s", updLine);
        }
        ImGui::End();
    }
    if (notice) { // a line over the picture for a few seconds (the end of an online match)
        ImGuiIO &io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.12f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowBgAlpha(0.85f);
        if (ImGui::Begin("##notice", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                                               ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings)) {
            ImGui::TextUnformatted(sNotice);
        }
        ImGui::End();
    }
    if (overlay && gUiPresentW > 0 && gUiPresentH > 0) {
        /* Each name's rectangle is in the game's 512x448 pixels: map it through the picture's rectangle in the
           window (the letterbox gs_gpu.c just blitted into). */
        float sx = pres_w() / 512.0f;
        float sy = pres_h() / 448.0f;
        // Stage/song names belong to the game picture, behind settings and other windows,
        // including added names rendered while Menu font is Original.
        ImDrawList *dl = ImGui::GetBackgroundDrawList();

        if (nameOn) {
            const FontName *fn = font_name(NF_STAGE, PortStages_Name(gUiNameIdx));
            float x = pres_x() + (float)gUiNameX * sx, y = pres_y() + (float)gUiNameY * sy;
            if (fn != NULL) {
                float kx = (float)gUiNameW * sx / 384.0f, ky = (float)gUiNameH * sy / 48.0f;
                font_draw(dl, fn, x - 64.0f * kx, y + (1.5f - 14.0f) * ky, kx, ky, true);
            } else {
                name_text(dl, PortStages_Name(gUiNameIdx), x, y, (float)gUiNameW * sx, (float)gUiNameH * sy, true);
            }
        }
        if (songOn) {
            const FontName *fn = font_name(gUiSongLit ? NF_SONG_LIT : NF_SONG, PortSongs_Name(gUiSongIdx));
            float x = pres_x() + (float)gUiSongX * sx, y = pres_y() + (float)gUiSongY * sy;
            if (fn != NULL) {
                font_draw(dl, fn, x, y, (float)gUiSongW * sx / 512.0f, (float)gUiSongH * sy / 32.0f, false);
            } else {
                name_text(dl, PortSongs_Name(gUiSongIdx), x, y, (float)gUiSongW * sx, (float)gUiSongH * sy, false);
            }
        }
    }
    ImGui::Render();
    return true;
}

void Ui_Draw(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *target) {
    if (!sGL) {
        movie_upload(cmd);
    }
    if (!sGL && frame_build()) {
        Ui_DrawAgain(cmd, target);
    }
}

// The OpenGL back end's turn: over the presented picture, just before the buffers are swapped.
void Ui_DrawGL(void) {
    if (sGL && frame_build()) {
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
}

/* (18 Nov 2026) The mouse for the game's own menus (the lobby, src/menu/port_tbo.c): where the pointer is over the
   game's picture, in its 512 x 448 pixels (-1 off it), and what it did since the last poll: bit 0 it moved, bit 1 the
   left button went down on the picture, bit 2 the right button. Not while one of these windows has the mouse. */
static int sPtrX = -1, sPtrY = -1;
extern "C" int Port_MenuPointerPoll(void) {
    static float lastX = -1.0f, lastY = -1.0f;
    static bool wasLeft, wasRight;
    SDL_Window *w = GsDraw_Window();
    float mx = 0.0f, my = 0.0f, dens;
    SDL_MouseButtonFlags b;
    bool left, right, mine;
    int ev = 0;

    if (w == NULL || gUiPresentW <= 0 || gUiPresentH <= 0) {
        sPtrX = sPtrY = -1;
        return 0;
    }
    b = SDL_GetMouseState(&mx, &my);
    dens = SDL_GetWindowPixelDensity(w);
    if (dens <= 0.0f) {
        dens = 1.0f;
    }
    sPtrX = (int)(((mx * dens) - (float)gUiPresentX) * 512.0f / (float)gUiPresentW);
    sPtrY = (int)(((my * dens) - (float)gUiPresentY) * 448.0f / (float)gUiPresentH);
    if (sPtrX < 0 || sPtrX >= 512 || sPtrY < 0 || sPtrY >= 448 || !(SDL_GetWindowFlags(w) & SDL_WINDOW_MOUSE_FOCUS)) {
        sPtrX = sPtrY = -1;
    }
    mine = ImGui::GetCurrentContext() != NULL && ImGui::GetIO().WantCaptureMouse; /* (a window of the overlay) */
    if (mx != lastX || my != lastY) {
        ev |= 1;
    }
    lastX = mx;
    lastY = my;
    left = (b & SDL_BUTTON_LMASK) != 0;
    right = (b & SDL_BUTTON_RMASK) != 0;
    // a press: one counted since the last poll (Ui_Event), or the button found down. Presses counted while no menu
    // asked (a fight, another screen: more than a few frames since the last poll) are old and dropped.
    {
        static Uint64 lastPoll;
        Uint64 now = SDL_GetTicks();
        if (now - lastPoll > 150) {
            SDL_SetAtomicInt(&sPtrPressL, 0);
            SDL_SetAtomicInt(&sPtrPressR, 0);
        }
        lastPoll = now;
    }
    if ((SDL_SetAtomicInt(&sPtrPressL, 0) > 0 || (left && !wasLeft)) && sPtrX >= 0) {
        ev |= 2;
    }
    if ((SDL_SetAtomicInt(&sPtrPressR, 0) > 0 || (right && !wasRight)) && sPtrX >= 0) {
        ev |= 4;
    }
    wasLeft = left;
    wasRight = right;
    if (mine || sPtrX < 0 || sQuit) { // (the question before closing is the mouse's: nothing behind it is pressed)
        ev &= ~7;
    }
    return ev;
}

// The plate of the question before the game closes at a window point: 0 Yes, 1 No, -1 neither. The question is the
// game's own (quit_dialog.c), drawn in its 512 x 448 picture: Yes about x 140..230, No 285..375, both y 296..346
// (measured on the Mac, 9 Dec 2026), with a margin.
static int quit_plate(float wx, float wy) {
    SDL_Window *w = GsDraw_Window();
    float dens;
    float gx;
    float gy;

    if (w == NULL || gUiPresentW <= 0 || gUiPresentH <= 0) {
        return -1;
    }
    dens = SDL_GetWindowPixelDensity(w);
    if (dens <= 0.0f) {
        dens = 1.0f;
    }
    gx = (wx * dens - (float)gUiPresentX) * 512.0f / (float)gUiPresentW;
    gy = (wy * dens - (float)gUiPresentY) * 448.0f / (float)gUiPresentH;
    if (gy < 288.0f || gy > 354.0f) {
        return -1;
    }
    return gx >= 128.0f && gx <= 242.0f ? 0 : gx >= 272.0f && gx <= 388.0f ? 1 : -1;
}
extern "C" int Port_MenuPointerX(void) { return sPtrX; }
extern "C" int Port_MenuPointerY(void) { return sPtrY; }
