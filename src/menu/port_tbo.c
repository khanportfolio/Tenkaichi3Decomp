#include "common.h"
#include "menu/menu_e.h"
#include "sys/pad.h"
#include "sys/save.h"

#ifdef PORT
/*
 * PC only: "Tenkaichi Budokai Online", the main menu's item 11 (menu_a.c). The port's screen mode (port_screen.c)
 * runs this screen. Its own look for online play, after the mockups of online_design: every picture, piece,
 * letter and button is its own (tbo/ui/*.png, drawn by the renderer at full resolution; see "the pictures" below).
 *
 * The hub lists nine modes. What runs today is what the netcode of port/src/gs/net.c and net_lobby.c can do (the same
 * as the Dragon Net Battle window, without the window):
 *   Quick Match   a stranger from the matchmaking service's queue; the search shows a Dragon Radar; square: "Train
 *                 While Waiting" leaves for the Ultimate Training menu with the search still on (net.c polls it each
 *                 blank and starts the match from wherever the game is when the rival comes);
 *   Lobby         a lobby of up to eight (net_lobby.c): Open Lobby gets a code for the others, Host by Address opens
 *                 it on this PC's port (setting net_port) instead. Playing a friend is a lobby of two: its page has
 *                 the rules, rematches, spectators' places and tournaments (0.1.39: lobbies replaced the rooms of two);
 *   Join          a pad keypad (the PC keyboard types too) for a lobby's code; its second row, By Address, joins a
 *                 lobby by its owner's address and port (Join by Address, without the matchmaking service). A
 *                 spectator is a lobby's member in a spectator's place: there is no Watch of its own;
 *   Profile       the name the others see.
 * Everything the Dragon Net Battle window does is here; the window itself is only in F1 > Online > Advanced.
 * Ranked Match, Friends, Tournament, Replays and Leaderboard need the matchmaking service to do more (player ids,
 * ratings): they are listed, marked SOON, and say what they will be.
 * Once both players are there the session is the game's own versus mode (character select, the fight, results).
 */

/* The PC keyboard (port/src/gs/gs_input.c): on a keypad it types (a character at a time: 8 backspace, 13 enter,
   27 escape (back), 0 none) and the arrow keys and the controller move on it. On the other screens it is the pad,
   and Esc asks to close the game, as everywhere. */
extern void PortTbo_TextMode(int on);
extern int PortTbo_TextRead(void);
extern void PortTbo_Copy(const char *text); /* onto the clipboard ("Copy Code") */
extern void PortTbo_Paste(void);            /* the clipboard's code, typed (Join's PASTE) */
extern void PortTbo_PasteText(void);        /* the clipboard's plain characters, typed (Join by Address's PASTE) */

/* The game's windows of every menu (battle/view_a_b.c, view_a_c.c), made from the Duel menu's data as
   DuelMenu_Init makes them: the heading's window (IconWin: the cloud swirls in the corners and the line under the
   heading) and the message window (MsgWin: the teal box with the meander corners). */
extern void MsgWin_SetText(void *text); /* (the rest: menu/menu_a.h) */
extern void IconWin_PortHideWords(void);
extern void MsgWin_PortDrawString(u16 *str); /* (battle/view_a_b.c) the box with a line of ours, in the game's font */
extern s32 MsgWin_PortLineRoom(s32 right);
extern void MsgWin_PortSameTop(void);
extern s32 Font_GetWidth(u16 *str); /* (battle/col_c.c) a line's width in the game's font */
#define Port_TextMode PortTbo_TextMode
#define Port_TextRead PortTbo_TextRead
static void Port_EscQuit(s32 on) {
    (void)on;
}
static s32 Port_EscTake(void) {
    return 0;
}

/* The fighters' names (Train While Waiting's choice), by character id. */
static const char *const sTbNames[];
/* (also the skill list's transformation page that port/src/plat_charas.c makes for a package's fighter) */
const char *Port_DiscCharaName(s32 chara) {
    return chara >= 0 && chara < 161 ? sTbNames[chara] : "";
}
static const char *const sTbNames[] = {
    "Goku (Early)",
    "Goku (Med)",
    "Goku (Med) Super Saiyan",
    "Goku (End)",
    "Goku (End) Super Saiyan",
    "Goku (End) Super Saiyan 2",
    "Goku (End) Super Saiyan 3",
    "Goku (GT)",
    "Goku (GT) Super Saiyan",
    "Goku (GT) Super Saiyan 3",
    "Goku (GT) Super Saiyan 4",
    "Kid Goku",
    "Great Ape",
    "Kid Gohan",
    "Teen Gohan",
    "Teen Gohan Super Saiyan",
    "Teen Gohan Super Saiyan 2",
    "Gohan",
    "Gohan Super Saiyan",
    "Gohan Super Saiyan 2",
    "Great Saiyaman",
    "Ultimate Gohan",
    "Piccolo (Early)",
    "Piccolo (End)",
    "Nail",
    "Krillin",
    "Yamcha",
    "Tien",
    "Chiaotzu",
    "Vegeta (Scouter)",
    "Vegeta (Scouter) Great Ape",
    "Vegeta",
    "Vegeta Super Saiyan",
    "Super Vegeta",
    "Vegeta (2nd Form)",
    "Vegeta (2nd Form) Super Saiyan",
    "Vegeta (2nd Form) Super Saiyan 2",
    "Majin Vegeta",
    "Vegeta (2nd Form) Super Saiyan 4",
    "Trunks (Sword)",
    "Trunks (Sword) Super Saiyan",
    "Trunks",
    "Trunks Super Saiyan",
    "Super Trunks",
    "Kid Trunks",
    "Kid Trunks Super Saiyan",
    "Goten",
    "Goten Super Saiyan",
    "Gotenks",
    "Gotenks Super Saiyan",
    "Gotenks Super Saiyan 3",
    "Vegito",
    "Super Vegito",
    "Super Gogeta",
    "Gogeta Super Saiyan 4",
    "Mr Satan",
    "Videl",
    "Great Saiyaman 2",
    "Supreme Kai",
    "Kibito Kai",
    "Yajirobe",
    "Paikuhan",
    "Tapion",
    "Pan",
    "Uub",
    "Majuub",
    "Master Roshi",
    "Master Roshi Full Power",
    "Grandpa Gohan",
    "Namu",
    "Hatchan",
    "King Vegeta",
    "King Vegeta Great Ape",
    "Bardock",
    "Bardock Great Ape",
    "Celipa",
    "Celipa Great Ape",
    "Raditz",
    "Raditz Great Ape",
    "Saibamen",
    "Nappa",
    "Nappa Great Ape",
    "Zarbon",
    "Zarbon Transformed",
    "Dodoria",
    "Cui",
    "Ginyu",
    "Recoome",
    "Burter",
    "Jeice",
    "Guldo",
    "Frieza 1st Form",
    "Frieza 2nd Form",
    "Frieza 3rd Form",
    "Frieza Final Form",
    "Frieza 100% Power",
    "Mecha Frieza",
    "King Cold",
    "Appule",
    "Frieza Soldier",
    "Android 16",
    "Android 17",
    "Android 18",
    "Android 19",
    "Android 2",
    "Cell 1st Form",
    "Cell 2nd Form",
    "Perfect Cell",
    "Super Perfect Cell",
    "Cell Jr",
    "Babidi",
    "Dabura",
    "Majin Buu",
    "Evil Buu",
    "Super Buu",
    "Super Buu Gotenks Absorbed",
    "Super Buu Gohan Absorbed",
    "Kid Buu",
    "Garlic Jr",
    "Super Garlic Jr",
    "Wheelo",
    "Turles",
    "Turles Great Ape",
    "Slug",
    "Slug Giant",
    "Sauza",
    "Cooler",
    "Cooler Final Form",
    "Metal Cooler",
    "Android 13",
    "Android 13 Fusion",
    "Broly",
    "Broly Super Saiyan",
    "Broly Legendary Super Saiyan",
    "Zangya",
    "Bojack",
    "Bojack 100% Power",
    "Janemba",
    "Super Janemba",
    "Hildegarn",
    "Baby Vegeta",
    "Super Baby 1",
    "Super Baby 2",
    "Super Baby Great Ape",
    "Super 17",
    "Nuova Shenron",
    "Shin Shenron",
    "Omega Shenron",
    "Taopaipai",
    "Cyborg Tao",
    "General Blue",
    "Akuman",
    "Pilaf Machine",
    "Pilaf Machine Fusion",
    "Tambourine",
    "Demon King Piccolo",
    "Arale",
    "Chichi",
    "Spopovich",
    "Future Gohan",
    "Future Gohan Super Saiyan",
};
#include "menu/tbo_art.h"
#include "menu/tbo_sizes.h"
#include "menu/port_screen.h"

extern void Job_Run(void);
extern void Gfx_BeginFrame(void);
extern void Gfx_EndFrame(s32 arg);
extern void Port_MenuPage(int screen); /* port/src/gs_marker.c: widescreen menus */
extern void Dma_Flush(void);
extern void Dma_ResetBuffers(void);
extern void File_Stub264D90(void);
extern void ColorFade_StartIn(s32 r, s32 g, s32 b, s32 frames);
extern void ColorFade_StartOut(s32 r, s32 g, s32 b, s32 frames);
extern void ColorFade_Update(void);
extern void ColorFade_Draw(void);
extern s32 ColorFade_IsInDone(void);
extern s32 ColorFade_IsOutDone(void);
extern s32 sceGsSyncPath(s32 mode, u16 timeout);

/* port/src/gs/net.c, state.c, plat_settings.c */
extern void Port_NetOptions(int rollback, int delay);
extern void Port_NetRulesSet(int type, int dp, int time);
extern const char *Port_NetNameGet(void);
extern void Port_NetNameSave(const char *name);
extern int Port_LobbyStartCode(int host, const char *code);
extern const char *Port_NetLanAddress(void);                        /* this PC's address on its own network, "" not known */
extern void Port_SettingText(const char *name, const char *def, char *out, int size);
extern void Port_SettingTextSave(const char *name, const char *value);
extern int Port_LobbyPoll(void);
extern void Port_LobbyCancel(void);
extern void Port_LobbyLaunch(void);
extern int Port_NetSessionsEnded(void); /* gs/net.c */
extern const char *Port_LobbyCode(void);
extern const char *Port_LobbyError(void);
extern const char *Port_OnlineBlocked(void); /* (gs/net.c) the line that says why, while an update is under way; NULL: online is on */
extern int Port_LobbyOther(void);
extern void Port_LobbyBackground(int on);
extern int Port_LobbyInBackground(void);
extern int Port_RollCan(void);
extern void Port_LobbyHelloAsk(void);              /* asks the matchmaking service whether this release is new enough */
extern int Port_LobbyRelease(int *min, int *latest); /* this release's number; the oldest let in (0: not known) */
extern int Port_LobbyStartQuick(int queue);   /* a quick match: 0 one on one, 1 teams (the service's queues S, T) */
extern void Port_LobbyQueuesAsk(void);        /* asks how many wait in each queue */
extern void Port_LobbyQuickArea(const char *area); /* what the next quick match looks for: "auto", "any" or a region */
extern int Port_LobbyWiden(void);             /* a quick match that waits (Auto): seconds after which it looks everywhere, 0 not said */
extern const char *Port_LobbyRivalRegion(void); /* the rival's region's name, "" not known */
extern int Port_LobbyQueueWaiting(int queue); /* ... as last heard, -1 if not known */
extern void Port_NetSpeedSet(int percent);
extern int Port_NetSpeedStandard(void);
extern void Port_NetNameSet(const char *name);
extern void Battle_ClearWork(void);
extern void BattleSetup_SetRule(s32 screenMode, s32 mode, s32 bgm, s32 timeLimit, s32 announcer, s32 stage, s32 unk10);
extern void BattleSetup_SetSide(s32 sideNo, s32 control, s32 pad, s32 memberCount, s32 unk1FC, s32 unk200, s32 lead, void *unk);
extern void BattleSetup_SetMember(s32 sideNo, s32 idx, s32 chara, s32 costume, s32 variant, s32 cpuLevel, f32 health, void *items);
extern void BattleSetup_Finish(void);
extern int Port_DataFingerprint(unsigned long long *out); /* plat_fprint.c: 1 known, 0 being worked out, -1 not done */
extern int Port_DataFingerprintNeed(void);               /* the same, and started if this run had not */
extern int Port_DataFingerprintOriginal(void);           /* 1 the data the game computes with is the original disc's */
extern const char *Port_DataFingerprintText(void);
extern int Port_Setting(const char *name, int def);
extern void Port_SettingSave(const char *name, int value);
extern void Port_SettingsWrite(void);
#include "../../port/src/gs/net_lobby.h" /* the lobby (Port_LobbyView, Port_LobbyDo ...): plain C, its view has no pointers */

/* the screens */
#define TB_HUB 0
#define TB_CREATE 1 /* New Lobby: Open Lobby (with a code) or Host by Address (on this PC's port) */
#define TB_JOIN 2
#define TB_WAIT 3
#define TB_PROFILE 4
#define TB_NAME 5
#define TB_QUICK 6
#define TB_SPAR 7 /* Train While Waiting: the fighters of the sparring fight */
#define TB_BLOCK 8 /* "No Quick Match": this game's data is not the disc's (quick match only) */
#define TB_LOBBY 9 /* a lobby of up to eight (port/src/gs/net_lobby.c): its places, its rules, its talk */
#define TB_BRACKET 10 /* a lobby's tournament: its bracket */
#define TB_ADDR 11 /* Join by Address: a lobby owner's address and port, typed on a keypad, then Join */
#define TB_FIGHTERS 161
#define TB_TOURNAMENT_STAGE 4 /* the World Tournament Stage, at noon */

/* the hub's modes, in the order of the list */
#define HUB_QUICK 0
#define HUB_RANKED 1
#define HUB_LOBBY 2
#define HUB_JOIN 3
#define HUB_FRIENDS 4
#define HUB_TOURNAMENT 5
#define HUB_REPLAYS 6
#define HUB_LEADERBOARD 7
#define HUB_PROFILE 8
#define HUB_COUNT 9

/* New Lobby's rows (the rules are the lobby page's: its owner sets them there) */
#define CR_OPEN 0 /* Open Lobby: a code from the matchmaking service, for Join */
#define CR_ADDR 1 /* Host by Address: the lobby on this PC's port (setting net_port), for Join by Address */
#define CR_COUNT 2
#define CR_Y 110.0f  /* the first row's top */
#define CR_STEP 34.0f /* from row to row */

/* Profile's rows */
/* (the input delay and the rollback are the lobby's: its owner sets them; a quick match has its own) */
#define PR_NAME 0
#define PR_COUNT 1

#define TB_CHAT_MAX 60 /* a line of the lobby's chat */
#define KEY_COLS 9
#define KEY_ROWS 4
#define CODE_LEN 6
#define ADDR_LEN 47 /* an address and its port as typed ("192.168.1.20:7000", a host name) */
#define ADDR_ROWS 5
#define ADDR_PORT 7000 /* the port when none is typed (Dragon Net Battle's, and Host by Address's to begin with) */

typedef struct TboScreen {
    s32 frames;
    s32 mode;
    s32 modeT;
    s32 leaving;
    s32 train;          /* it is left for the Ultimate Training, the search still on */
    s32 note;
    char noteLine[96];
    s32 say;            /* frames left of a longer line in the hosts' box (why a search failed: Tb_Say) */
    s32 oldTold;        /* the hosts said that this release is below the service's minimum */
    char sayLine[256];
    s32 hubCur;
    f32 hubY;           /* where the hub's cursor plate is drawn: it glides */
    /* the rules a new lobby begins with: the last ones its owner set on a lobby's page (kept in the settings) */
    s32 battle;         /* 0 one on one, 1 teams of up to five, 2..4 DP battle of 10 / 15 / 20 DP (the lobby's order) */
    s32 speed;          /* the game's speed in percent (setting net_speed_host, as the lobby's) */
    s32 port;           /* Host by Address's port (setting net_port) */
    s32 time;           /* 0..4: 60, 90, 180, 240 seconds, no limit */
    s32 delay;          /* -1 automatic, else frames */
    s32 roll;           /* 0 off, else frames (2..8) */
    s32 crCur;
    s32 prCur;
    /* the keypad */
    char code[CODE_LEN + 1];
    s32 codeLen;
    s32 keyCol;
    s32 keyRow;         /* KEY_ROWS and on: the rows of buttons (DELETE / JOIN ...) */
    /* Join by Address */
    char addr[ADDR_LEN + 1];
    s32 addrLen;
    /* the search */
    s32 host;           /* this side joins a lobby's code (0), a quick match (2) */
    s32 waitFrom;       /* frames when the search began */
    s32 found;          /* the other player is there: the match is starting */
    s32 launchIn;       /* ... in this many frames (the page says so first: the session holds the last picture shown) */
    s32 ended;          /* Port_NetSessionsEnded when it started: a change says the match has been played */
    s32 waitBack;       /* the screen a cancelled search goes back to */
    /* Quick Match */
    s32 queue;          /* 0 one on one, 1 teams */
    s32 region;         /* where to look: 0 Auto (the nearest first), 1..7 only that region, 8 Anywhere (QK_REGIONS) */
    s32 qkCur;
    s32 asked;          /* frames when the queues were last asked about */
    /* Train While Waiting */
    s32 spMe;           /* your fighter */
    s32 spFoe;          /* your sparring partner */
    s32 spCur;
    s32 blockBack;      /* the screen "No Quick Match" goes back to */
    s32 typing;         /* the PC keyboard types (circle on a keypad); else its keys are the pad's, as everywhere */
    s32 lower;          /* the name pad shows small letters */
    /* typing the name */
    char typed[20];
    s32 typedLen;
    /* the lobby (TB_LOBBY) */
    s32 lbCol;          /* 0 the places, 1 the right side (the rules, the buttons) */
    s32 lbPlace;        /* the place under the cursor */
    s32 lbRight;        /* the right side's item under the cursor: a rule 0..4, a button 5..8 */
    s32 lbPicked;       /* the owner: the place whose member is being moved (Move), -1 none */
    s32 lbPop;          /* a window over the page: 0 none, LB_POP_ */
    s32 lbPopCur;
    s32 lbPopPlace;     /* (the place the owner's window is about) */
    s32 lbChat;         /* the keypad for a line of chat is up */
    s32 lbFocus;        /* (this modded copy) the page's button under the cursor (LBI_), -1 not yet */
    s32 lbRules;        /* (this modded copy) the rules window (the old right side) is over the page */
    s32 lbPick;         /* (this modded copy) a picker over the page: 0 none, 1 the fighters, 2 the maps */
    s32 lbPickCur;
    s32 lbPickTop;      /* (its first row shown) */
    s32 lbQuick;        /* (this modded copy) the quick chat list is open */
    s32 lbQuickCur;
    s32 lbCount;        /* (this modded copy) the leader's START countdown: frames left, 0 none */
    s32 lbPopT;         /* frames since the window over the page opened */
    s32 lbPopClose;     /* frames left of its going (it slides out, then is gone) */
    s32 lbHostPose;     /* the hosts of the page the lobby's came from, who leave as it comes in (-1 none) */
    f32 lbHostX;
    f32 lbHostH;
    s32 lbHostT;        /* frames since they began to go */
    s32 lbSeenState;    /* the lobby's state last frame (reached: the page's windows come in then) */
    u32 lbTourSeen;     /* the lobby's tournaments so far, as this page last saw (a new one: its bracket is shown) */
    s32 brCur;          /* the bracket page's button under the cursor */
    char chat[TB_CHAT_MAX + 1];
    s32 chatLen;
} TboScreen;

static TboScreen *sTb;
static PortLobbyView sTbLv; /* (the lobby's page: what it shows this frame) */
static s32 sTbBgKind;  /* what the search left open for "Train While Waiting" is: 0 joining a code, 2 a quick match */
static s32 sTbBgQueue;
static s32 sTbBgFrames; /* how long it had been searching when the sparring fight began; the sign counts on from it */
s32 gPortTboSpar;       /* the battle that runs is Train While Waiting's sparring fight (its sign, its pause menu) */
static char sTbBgCode[CODE_LEN + 1];
static f32 Tb_Beat(s32 period);
/* A format with a number in it ("%d FRAME") in the chosen language, for sprintf (the translation file's line keeps
   its %d slots, or it is not used: port/src/gs/menu_translation.c). */
static char *Tb_Fmt(char *format) {
    static char buf[4][160];
    static s32 k;
    extern int Port_TrLine(const char *original, char *out, int size);

    k = (k + 1) & 3;
    return Port_TrLine(format, buf[k], 160) ? buf[k] : format;
}

static char *sTbHubName[HUB_COUNT] = {"Quick Match", "Ranked Match", "Lobby", "Join", "Friends", "Tournament", "Replays", "Leaderboard", "Profile"};
static const s32 sTbHubReady[HUB_COUNT] = {1, 1, 1, 1, 1, 1, 1, 1, 1}; /* (this modded copy: every item) */ /* (this modded copy: Friends, Tournament, Leaderboard) */
static char *sTbHubSay[HUB_COUNT] = {
    "Fight whoever is searching right now! No time limit, and you can train while you wait.",
    "Fights that move your rank, season by season. That one is coming soon!",
    "A lobby for your friends: up to eight, your rules, rematches, spectators and tournaments!",
    "Got a lobby's code? Type it in to join, to play or to watch! By Address joins by the owner's address.",
    "Your rivals, who is online, and invites. That one is coming soon!",
    "The Tenkaichi Budokai itself: brackets of 4 to 16 players. That one is coming soon!",
    "Your last matches, saved to watch again. That one is coming soon!",
    "The strongest in the world, among your friends, and with each fighter. Coming soon!",
    "The name your rivals see.",
};
static void Tb_LobbyOpen(void);
static void Tb_LobbyCreate(s32 byCode);
/* Quick Match's Region: what the player chooses, and what the matchmaking service is told (port/matchmaking/worker.js:
   Auto takes the nearest first and everyone after 25 seconds; a region players placed in it first and everyone
   after 40; Anywhere whoever waits longest). */
#define QK_REGIONS 9
#define QK_REGION_WIDEN 40 /* a region's search takes everyone after this many seconds (the service's REGION_WIDEN_SECONDS) */
static char *sTbRegionName[QK_REGIONS] = {"AUTO", "NORTH AMERICA", "SOUTH AMERICA", "EUROPE", "MIDDLE EAST", "AFRICA", "ASIA", "OCEANIA", "ANYWHERE"};
static char *sTbRegionArea[QK_REGIONS] = {"auto", "NA", "SA", "EU", "ME", "AF", "AS", "OC", "any"};
static char *sTbTime[5] = {"60 SECONDS", "90 SECONDS", "180 SECONDS", "240 SECONDS", "NO LIMIT"};
static char sTbKeys[KEY_ROWS][KEY_COLS + 1] = {"ABCDEFGHI", "JKLMNOPQR", "STUVWXYZ0", "123456789"};

/* ---------------------------------------------------------------------------------------------- small things */
static f32 Tb_Beat(s32 period) {
    s32 k = sTb->frames % period;

    return (f32)(k * 2 < period ? k * 2 : (period - k) * 2) / (f32)period;
}

static f32 Tb_In(s32 delay) {
    f32 t = (f32)(sTb->modeT - delay) / 16.0f;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    t = 1.0f - t;
    return 1.0f - t * t * t;
}

static void Tb_Note(char *line) {
    Ps_Copy(sTb->noteLine, line, 96);
    sTb->note = 150;
}

/* A line too long for a note (the network's reasons, gs/net.c): the hosts say it in their box for ten seconds. */
static void Tb_Say(const char *line) {
    Ps_Copy(sTb->sayLine, line, 256);
    sTb->say = line[0] != 0 ? 600 : 0;
}

static void Tb_SetMode(s32 mode) {
    sTb->typing = mode == TB_JOIN || mode == TB_NAME || mode == TB_ADDR; /* the keyboard types on a keypad (elsewhere I is triangle ...) */
    Port_TextMode(sTb->typing);
    if (sTb->mode != mode) { /* (the page that is up again, as when the rival comes on the search: it does not come in anew) */
        sTb->modeT = 0;
    }
    sTb->mode = mode;
}

static void Tb_SaveChoices(void) {
    Port_SettingSave("tbo_battle", sTb->battle);
    Port_SettingSave("tbo_time", sTb->time);
    Port_SettingSave("net_speed_host", sTb->speed);
    Port_SettingSave("net_port", sTb->port);
    Port_SettingSave("net_delay2", sTb->delay);
    Port_SettingSave("net_rollback2", sTb->roll);
    Port_SettingsWrite();
}

static void Tb_LoadChoices(void) {
    sTb->battle = Port_Setting("tbo_battle", 0);
    sTb->time = Port_Setting("tbo_time", 3);
    sTb->delay = Port_Setting("net_delay2", -1);
    sTb->roll = Port_RollCan() ? Port_Setting("net_rollback2", 8) : 0;
    sTb->speed = Port_Setting("net_speed_host", Port_NetSpeedStandard());
    sTb->port = Port_Setting("net_port", ADDR_PORT);
    if (sTb->battle < 0 || sTb->battle > 4) {
        sTb->battle = 0;
    }
    if (sTb->speed < 100 || sTb->speed > 150) {
        sTb->speed = Port_NetSpeedStandard();
    }
    if (sTb->port < 1024 || sTb->port > 65535) {
        sTb->port = ADDR_PORT;
    }
    Port_SettingText("net_join_addr", "", sTb->addr, ADDR_LEN + 1);
    sTb->addrLen = Ps_Len(sTb->addr);
    if (sTb->time < 0 || sTb->time > 4) {
        sTb->time = 3;
    }
    if (sTb->delay < -1 || sTb->delay > 6) {
        sTb->delay = -1;
    }
    if (sTb->roll < 0 || sTb->roll > 16) {
        sTb->roll = 8;
    }
    sTb->roll &= ~1;
    sTb->queue = Port_Setting("tbo_queue", 0) == 1;
    sTb->region = Port_Setting("tbo_region", 0);
    if (sTb->region < 0 || sTb->region >= QK_REGIONS) {
        sTb->region = 0;
    }
    sTb->spMe = Port_Setting("tbo_spar_me", 0);
    sTb->spFoe = Port_Setting("tbo_spar_foe", 31);
    if (sTb->spMe < 0 || sTb->spMe >= TB_FIGHTERS) {
        sTb->spMe = 0;
    }
    if (sTb->spFoe < 0 || sTb->spFoe >= TB_FIGHTERS) {
        sTb->spFoe = 31;
    }
}

static void Tb_DelayText(char *out, s32 delay) {
    if (delay < 0) {
        sprintf(out, "AUTOMATIC");
    } else {
        sprintf(out, delay == 1 ? Tb_Fmt("%d FRAME") : Tb_Fmt("%d FRAMES"), (int)delay); /* (two lines to translate: not every language adds an S) */
    }
}

/* ---------------------------------------------------------------------------------------------- the rule */
/* Whose data may meet online (gs/net.c, which enforces it for every way in; docs/port/README.md, "Online: whose data
   may meet"): a quick match is with strangers and needs the original disc's data; with friends (a lobby, by its
   code or its owner's address) both games need the same data, modified or not, which the two compare when they connect. Fighter
   mods are switched off by themselves while a session runs (plat_mods.c); what is checked is the rest of the data the
   game computes with (the gameplay fingerprint, plat_fprint.c: files added under gamedata/mods count). No game goes
   online before its own fingerprint is known, nor while an update is under way (port/src/gs/net_update.c). Returns 1
   when the search may start; else the note or the "No Quick Match" window says why. */
static s32 Tb_Vanilla(s32 quick) {
    s32 state = Port_DataFingerprintNeed();
    const char *off = Port_OnlineBlocked(); /* an update is under way (port/src/gs/net_update.c): no new session */

    if (off != NULL) {
        Snd_PlaySe(1, 2);
        Tb_Note((char *)off);
        return 0;
    }
    if (state != 1) {
        Tb_Note("CHECKING YOUR GAME DATA AGAINST THE DISC... TRY AGAIN IN A MOMENT");
        return 0;
    }
    if (!quick || Port_DataFingerprintOriginal() == 1) {
        return 1;
    }
    sTb->blockBack = sTb->mode;
    Snd_PlaySe(1, 2);
    Tb_SetMode(TB_BLOCK);
    return 0;
}

static void Tb_BlockUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(0, "Back");
    if (live && (pad->gamePressed & (PADG_CROSS | PADG_CIRCLE | PADG_TRIANGLE))) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(sTb->blockBack);
    }
}

/* ---------------------------------------------------------------------------------------------- the search */
/* The waiting page, for whatever was begun. */
static void Tb_Searching(s32 host) {
    sTb->host = host;
    sTb->waitFrom = sTb->frames;
    sTb->found = 0;
    sTb->say = 0;
    sTb->waitBack = sTb->mode;
    Tb_SetMode(TB_WAIT);
}

/* Join: the code typed is looked up at the matchmaking service. A lobby's (every code since 0.1.39) makes this game
   its member (Port_LobbyPoll's 5: the lobby's page); a code of a game of two from a release before is refused by
   the service as another version. */
static void Tb_BeginSearch(void) {
    s32 state;

    if (!Tb_Vanilla(0)) {
        return;
    }
    Port_NetOptions(-1, -1); /* (a match of two would take the host's choices from its answer) */
    Port_NetNameGet(); /* (the saved name is the one sent) */
    state = Port_LobbyStartCode(0, sTb->code);
    if (state < 0) {
        Tb_Note("THE NETWORK COULD NOT BE OPENED ON THIS PC");
        return;
    }
    Tb_Searching(0);
}

/* Join by Address's text: the address, and the port after its last colon (ADDR_PORT when none is typed). 0, with a
   note, when it cannot be used. */
static s32 Tb_AddrSplit(char *where, s32 *port) {
    s32 colon = -1;
    s32 k;

    for (k = 0; k < sTb->addrLen; k++) {
        if (sTb->addr[k] == ':') {
            colon = k;
        }
    }
    Ps_Copy(where, sTb->addr, ADDR_LEN + 1);
    *port = ADDR_PORT;
    if (colon >= 0) {
        s32 n = 0;

        where[colon] = 0;
        for (k = colon + 1; k < sTb->addrLen; k++) {
            if (sTb->addr[k] < '0' || sTb->addr[k] > '9' || n > 65535) {
                n = 0;
                break;
            }
            n = n * 10 + (sTb->addr[k] - '0');
        }
        if (n < 1 || n > 65535) {
            Snd_PlaySe(1, 2);
            Tb_Note("THE PORT AFTER THE COLON IS A NUMBER FROM 1 TO 65535");
            return 0;
        }
        *port = n;
    }
    if (where[0] == 0) {
        Snd_PlaySe(1, 2);
        Tb_Note("TYPE THE OWNER'S ADDRESS FIRST, AS 192.168.1.20 OR 192.168.1.20:7000");
        return 0;
    }
    Port_SettingTextSave("net_join_addr", sTb->addr); /* (offered again next time) */
    Port_SettingsWrite();
    return 1;
}

/* Join by Address: the lobby whose owner hosts on that address and port (New Lobby's Host by Address there), without
   the matchmaking service (Port_LobbyJoin). Its page opens at once: "Joining the Lobby" until the owner answers. A
   game of another release says so (net_lobby.c: the owner's refusal; a 0.1.38 game of two answers a spectator's
   question, which says it). */
static void Tb_AddrJoin(void) {
    static char where[ADDR_LEN + 1]; /* (static: handed to the network's side) */
    s32 port;

    if (!Tb_Vanilla(0) || !Tb_AddrSplit(where, &port)) {
        return;
    }
    Snd_PlaySe(1, 1);
    Port_LobbyCancel();
    Port_NetNameSet(Port_NetNameGet());
    Port_LobbyJoin(where, port);
    Port_LobbyView(&sTbLv);
    Tb_LobbyOpen();
}

/* What the search says (each frame on the screens that wait): the rival came (the match starts), or it failed.
   Returns 1 when the screen that called has nothing more to do this frame. */
static s32 Tb_SearchNews(void) {
    s32 state;

    /* The session is over: the game is back as it was when it was asked for (the rival had just come), so these
       screens are again where they were then. The match has been played: back to the first page. */
    if (sTb->found && Port_NetSessionsEnded() != sTb->ended) {
        sTb->found = 0;
        Tb_SetMode(TB_HUB);
        return 1;
    }
    if (sTb->found && sTb->launchIn > 0) {
        /* The session begins at the game's next blank, from the game's first moment, and holds the picture that
           was shown last while it starts: a few frames of "YOUR RIVAL IS HERE!" first, so that is the picture
           (launched at once, it was the search's, "SEARCHING..."). */
        if (--sTb->launchIn == 0) {
            Port_LobbyLaunch();
        }
        return 1;
    }
    state = sTb->found ? 2 : Port_LobbyPoll();
    if (state == 2 && !sTb->found) {
        sTb->found = 1;
        sTb->launchIn = 4;
        sTb->ended = Port_NetSessionsEnded();
        Snd_PlaySe(1, 1);
        Tb_SetMode(TB_WAIT);
        return 1;
    }
    if (state == 5 && !sTb->found) { /* the code was a lobby's: this game is its member now (gs/net_lobby.c) */
        Snd_PlaySe(1, 1);
        Tb_LobbyOpen();
        return 1;
    }
    if (state <= 0 && !sTb->found) {
        if (state == -3) {
            Tb_Say(Port_LobbyError()); /* (in the box: the network's reasons are long; whole lines of the catalog, sTbNetLines) */
            Tb_Note("THE CONNECTION WAS REFUSED");
        } else if (state == -4) {
            Tb_Note("THE TWO GAMES COULD NOT REACH EACH OTHER, EVEN THROUGH THE RELAY");
        } else if (state == -2) {
            Tb_Note("THE OTHER GAME IS ANOTHER VERSION: BOTH NEED THE SAME RELEASE");
        } else if (state < 0) {
            Tb_Note("THE SEARCH COULD NOT BE STARTED");
        }
        Port_LobbyCancel();
        Tb_SetMode(sTb->waitBack == TB_WAIT || sTb->waitBack == TB_SPAR ? TB_HUB : sTb->waitBack);
        return 1;
    }
    return sTb->found;
}

/* Host by Address: what the others type (this PC's address on its network and the lobby's port), "" while not
   known. */
static char *Tb_HostAddr(s32 port) {
    static char text[64];
    const char *lan = Port_NetLanAddress();

    char num[16];

    text[0] = 0;
    if (lan[0] != 0) { /* (no %s of the network's text through sprintf: the 32-bit pointers) */
        sprintf(num, ":%d", (int)port);
        Ps_Copy(text, lan, 48);
        Ps_Cat(text, num, 64);
    }
    return text;
}

static void Tb_WaitUpdate(s32 live) {
    Pad *pad = &gPad[0];

    if (!sTb->found) {
        Ps_Prompt(1, "Train While Waiting");
        Ps_Prompt(4, "Cancel");
    }
    if (Tb_SearchNews()) {
        return;
    }
    if (!live || sTb->found) {
        return;
    }
    if (pad->gamePressed & PADG_SQUARE) { /* the fighters of the sparring fight first; the search goes on */
        Snd_PlaySe(1, 1);
        sTb->spCur = 2;
        Tb_SetMode(TB_SPAR);
    } else if (pad->gamePressed & (PADG_CIRCLE | PADG_TRIANGLE)) {
        Snd_PlaySe(1, 2);
        Port_LobbyCancel();
        sTb->say = 0;
        Tb_SetMode(sTb->waitBack == TB_WAIT ? TB_HUB : sTb->waitBack);
    }
}

/* ---------------------------------------------------------------------------------------------- Train While Waiting */
static char *Tb_Fighter(s32 chara) {
    static char name[TB_FIGHTERS][48];
    static u8 got[TB_FIGHTERS];

    if (chara < 0 || chara >= TB_FIGHTERS) {
        return "-";
    }
    if (!got[chara]) {
        /* (not `?:` between the table's entry and a literal: the 32-bit pointer build read the entry as 8 bytes) */
        if (chara < (s32)(sizeof(sTbNames) / sizeof(sTbNames[0]))) {
            Ps_Copy(name[chara], sTbNames[chara], 48);
        } else {
            Ps_Copy(name[chara], "?", 48);
        }
        got[chara] = 1;
    }
    return name[chara];
}

/* A disc character's name for the PC's screens (the Mod Manager's lists: port/src/plat_modmgr.c); "?" past the list. */
char *PortTbo_FighterName(s32 chara) {
    return Tb_Fighter(chara);
}

static void Tb_SparUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 *who;

    Ps_Prompt(3, "Change");
    Ps_Prompt(0, sTb->spCur == 2 ? "Start Training" : "Next");
    Ps_Prompt(2, "Back");
    if (Tb_SearchNews()) {
        return;
    }
    if (!live) {
        return;
    }
    Ps_Move(&sTb->spCur, 3);
    who = sTb->spCur == 0 ? &sTb->spMe : sTb->spCur == 1 ? &sTb->spFoe : NULL;
    if (who != NULL) {
        s32 step = Ps_Side();

        if (pad->gameRepeat & PADG_R1) {
            step = 10;
        } else if (pad->gameRepeat & PADG_L1) {
            step = -10;
        }
        if (step != 0) {
            *who = (*who + step + TB_FIGHTERS * 4) % TB_FIGHTERS;
            Snd_PlaySe(1, 0);
        }
    }
    if (pad->gamePressed & (PADG_CROSS | PADG_START)) {
        if (sTb->spCur == 2 || (pad->gamePressed & PADG_START)) { /* the search stays open: net.c polls it from here on */
            Snd_PlaySe(1, 1);
            Port_SettingSave("tbo_spar_me", sTb->spMe);
            Port_SettingSave("tbo_spar_foe", sTb->spFoe);
            Port_SettingsWrite();
            Port_LobbyBackground(1);
            sTbBgKind = sTb->host;
            sTbBgQueue = sTb->queue;
            sTbBgFrames = sTb->frames - sTb->waitFrom;
            Ps_Copy(sTbBgCode, sTb->code, CODE_LEN + 1);
            sTb->train = 1;
            sTb->leaving = 1;
            ColorFade_StartOut(0, 0, 0, 0x14);
        } else {
            Snd_PlaySe(1, 0);
            sTb->spCur++;
        }
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_WAIT);
    }
}

/* (this modded copy, 17 Nov 2026) Ranked Match: a quick match, one on one, in the service's queue R (the last);
   both games report the first battle's result and the friends service moves the two ratings. */
static void Tb_RankedStart(void) {
    extern int PortFriends_Known(void);
    s32 state;

    if (!Tb_Vanilla(1)) {
        return;
    }
    if (!PortFriends_Known()) {
        Tb_Note("RANKED NEEDS YOUR FRIEND CODE FROM THE SERVICE: TRY AGAIN IN A MOMENT");
        return;
    }
    Port_NetSpeedSet(Port_NetSpeedStandard());
    Port_NetRulesSet(0, 0, 4); /* (a single battle, no time limit, the standard speed) */
    Port_NetOptions(Port_RollCan() ? 8 : 0, -2);
    Port_NetNameSet(Port_NetNameGet());
    Port_LobbyQuickArea("auto");
    state = Port_LobbyStartQuick(5); /* (the queue R: net_match.c, kMatchQueues) */
    if (state < 0) {
        Tb_Note("THE NETWORK COULD NOT BE OPENED ON THIS PC");
        return;
    }
    sTb->queue = 0;
    sTb->host = 2;
    sTb->waitFrom = sTb->frames;
    sTb->found = 0;
    sTb->waitBack = TB_HUB;
    Tb_SetMode(TB_WAIT);
    Tb_Note("RANKED MATCH: A RIVAL IS BEING SEARCHED FOR");
}

/* ---------------------------------------------------------------------------------------------- Quick Match */
static void Tb_QuickStart(void) {
    s32 state;

    if (!Tb_Vanilla(1)) {
        return;
    }
    Port_NetSpeedSet(Port_NetSpeedStandard());
    Port_NetRulesSet(sTb->queue, 0, 4); /* (a queue's rules: its battle type, no time limit, the standard speed) */
    Port_NetOptions(Port_RollCan() ? 8 : 0, -2);
    Port_NetNameSet(Port_NetNameGet());
    Port_SettingSave("tbo_queue", sTb->queue);
    Port_SettingSave("tbo_region", sTb->region);
    Port_SettingsWrite();
    Port_LobbyQuickArea(sTbRegionArea[sTb->region]);
    state = Port_LobbyStartQuick(sTb->queue);
    if (state < 0) {
        Tb_Note("THE NETWORK COULD NOT BE OPENED ON THIS PC");
        return;
    }
    sTb->host = 2;
    sTb->waitFrom = sTb->frames;
    sTb->found = 0;
    sTb->waitBack = TB_QUICK;
    Tb_SetMode(TB_WAIT);
}

static void Tb_QuickUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(3, "Change");
    Ps_Prompt(0, sTb->qkCur == 2 ? "Search" : "Next");
    Ps_Prompt(2, "Back");
    if (sTb->frames - sTb->asked > 1800) { /* how many wait in each queue, asked again every half minute */
        sTb->asked = sTb->frames;
        Port_LobbyQueuesAsk();
    }
    if (!live) {
        return;
    }
    Ps_Move(&sTb->qkCur, 3);
    if (sTb->qkCur == 0 && Ps_Side() != 0) {
        sTb->queue = !sTb->queue;
        Snd_PlaySe(1, 0);
    } else if (sTb->qkCur == 1 && Ps_Side() != 0) {
        sTb->region = (sTb->region + Ps_Side() + QK_REGIONS) % QK_REGIONS;
        Snd_PlaySe(1, 0);
    }
    if (pad->gamePressed & (PADG_CROSS | PADG_START)) {
        if (sTb->qkCur == 2 || (pad->gamePressed & PADG_START)) {
            Snd_PlaySe(1, 1);
            Tb_QuickStart();
        } else {
            Snd_PlaySe(1, 0);
            sTb->qkCur++;
        }
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_HUB);
    }
}

/* ---------------------------------------------------------------------------------------------- the hub */
static void Tb_HubUpdate(s32 live) {
    Pad *pad = &gPad[0];
    int min = 0;
    int latest = 0;

    if (!sTb->oldTold && Port_LobbyRelease(&min, &latest) < min) { /* (the service's answer to hello: PortTbo_Run) */
        sTb->oldTold = 1;
        Tb_Say("Update available. Online servers are unreachable until you update.");
    }

    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    { /* (this modded copy) a friend's lobby or an invitation's, chosen in the Friends window: joined from here */
        extern int PortFriends_JoinTake(char *out);
        static char join[8];
        if (PortFriends_JoinTake(join) && join[0] != 0) {
            Ps_Copy(sTb->code, join, CODE_LEN + 1);
            for (sTb->codeLen = 0; sTb->codeLen < CODE_LEN && sTb->code[sTb->codeLen] != 0; sTb->codeLen++) {
            }
            Snd_PlaySe(1, 1);
            Tb_BeginSearch();
            return;
        }
    }
    Ps_Move(&sTb->hubCur, HUB_COUNT);
    if (pad->gamePressed & PADG_CROSS) {
        switch (sTb->hubCur) {
        case HUB_QUICK:
            Snd_PlaySe(1, 1);
            sTb->qkCur = 2;
            sTb->asked = sTb->frames - 100000;
            Tb_SetMode(TB_QUICK);
            break;
        case HUB_LOBBY:
            Snd_PlaySe(1, 1);
            sTb->crCur = CR_OPEN;
            Tb_SetMode(TB_CREATE);
            break;
        case HUB_JOIN:
            Snd_PlaySe(1, 1);
            sTb->code[0] = 0;
            sTb->codeLen = 0;
            sTb->keyCol = 0;
            sTb->keyRow = 0;
            Tb_SetMode(TB_JOIN);
            break;
        case HUB_PROFILE:
            Snd_PlaySe(1, 1);
            sTb->prCur = 0;
            Tb_SetMode(TB_PROFILE);
            break;
        case HUB_FRIENDS: /* (this modded copy) the Friends window (port/src/gs/ui.cpp, the mouse) */
        case HUB_LEADERBOARD: {
            extern void PortFriends_Show(int tab);
            Snd_PlaySe(1, 1);
            PortFriends_Show(sTb->hubCur == HUB_FRIENDS ? 0 : 3);
            Tb_Note(sTb->hubCur == HUB_FRIENDS ? "FRIENDS: THE WINDOW IS OPEN (USE THE MOUSE)" : "LEADERBOARD: THE WINDOW IS OPEN (USE THE MOUSE)");
            break;
        }
        case HUB_REPLAYS: /* (this modded copy) the game's own replays: saved after a battle, watched in the Data Center */
            Snd_PlaySe(1, 1);
            Tb_Note("REPLAYS: AFTER A BATTLE CHOOSE SAVE REPLAY, THEN WATCH IT IN DATA CENTER, REPLAY");
            break;
        case HUB_RANKED: /* (this modded copy) */
            Snd_PlaySe(1, 1);
            Tb_RankedStart();
            break;
        case HUB_TOURNAMENT: /* (this modded copy) a lobby, then its Mode rule: Tournament */
            Snd_PlaySe(1, 1);
            sTb->crCur = CR_OPEN;
            Tb_SetMode(TB_CREATE);
            Tb_Note("OPEN A LOBBY, THEN SET ITS MODE TO TOURNAMENT");
            break;
        default:
            Snd_PlaySe(1, 2);
            Tb_Note("NOT OPEN YET: IT NEEDS MORE FROM THE MATCHMAKING SERVICE");
            break;
        }
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        sTb->leaving = 1;
        ColorFade_StartOut(0, 0, 0, 0x14);
    }
}

/* ---------------------------------------------------------------------------------------------- New Lobby */
/* Two ways to open a lobby: Open Lobby (a code from the matchmaking service, for the others' Join) and Host by
   Address (on this PC's port, for their Join by Address). Its rules are set on its page; it begins with the last
   ones its owner set there. */
static void Tb_CreateUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 side;

    Ps_Prompt(3, "Change");
    Ps_Prompt(0, sTb->crCur == CR_OPEN ? "Open Lobby" : "Host by Address");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    Ps_Move(&sTb->crCur, CR_COUNT);
    side = Ps_Side();
    if (sTb->crCur == CR_ADDR && (pad->gameRepeat & (PADG_R1 | PADG_L1))) { /* the port in hundreds */
        side = (pad->gameRepeat & PADG_R1) ? 100 : -100;
    }
    if (side != 0 && sTb->crCur == CR_ADDR) {
        sTb->port = Ps_Wrap(sTb->port + side, 1024, 65535);
        Snd_PlaySe(1, 0);
    }
    if (pad->gamePressed & (PADG_CROSS | PADG_START)) {
        Tb_LobbyCreate(sTb->crCur == CR_OPEN);
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SaveChoices();
        Tb_SetMode(TB_HUB);
    }
}

/* ---------------------------------------------------------------------------------------------- the keypads */
/* A pad keypad: rows of nine keys and, under them, a row or two of wide buttons, each over a run of the columns. Up /
   down / left / right move, cross presses; circle switches the PC keyboard to typing and back. A blank key (' ') is
   not there: drawn as nothing, and the cursor does not stop on it. */
typedef struct TbKeyBtn {
    char *label;
    s32 c0;
    s32 c1;
    s32 act; /* TB_KEY_ */
    s32 row; /* 0 the first row of buttons, 1 the second */
} TbKeyBtn;
#define TB_KEY_DELETE 1
#define TB_KEY_OK 2
#define TB_KEY_CASE 3
#define TB_KEY_SPACE 4
#define TB_KEY_PASTE 5
#define TB_KEY_ADDR 7

#define JOIN_BTN_OK 2 /* (sTbJoinBtn's JOIN: where the cursor goes once the code is full) */
static const TbKeyBtn sTbJoinBtn[4] = {{"DELETE", 0, 2, TB_KEY_DELETE, 0}, {"PASTE", 3, 5, TB_KEY_PASTE, 0}, {"JOIN", 6, 8, TB_KEY_OK, 0},
                                       {"BY ADDRESS", 0, 8, TB_KEY_ADDR, 1}};
static const TbKeyBtn sTbNameBtn[4] = {{"Aa", 0, 1, TB_KEY_CASE}, {"SPACE", 2, 4, TB_KEY_SPACE}, {"DELETE", 5, 6, TB_KEY_DELETE}, {"DONE", 7, 8, TB_KEY_OK}};
#define ADDR_BTN_OK 2
static const TbKeyBtn sTbAddrBtn[3] = {{"DELETE", 0, 2, TB_KEY_DELETE}, {"PASTE", 3, 5, TB_KEY_PASTE}, {"JOIN", 6, 8, TB_KEY_OK}};
#define NAME_ROWS 5
static char sTbNameKeys[2][NAME_ROWS][KEY_COLS + 1] = {{"ABCDEFGHI", "JKLMNOPQR", "STUVWXYZ0", "123456789", "-_.!?#&*+"},
                                                     {"abcdefghi", "jklmnopqr", "stuvwxyz0", "123456789", "-_.!?#&*+"}};
/* Join by Address: the digits, the dot and the colon first (an address and its port, "192.168.1.20:7000"), then the
   letters of a host name. */
static char sTbAddrKeys[ADDR_ROWS][KEY_COLS + 1] = {"123456789", "0.:-abcde", "fghijklmn", "opqrstuvw", "xyz      "};

/* The rows of buttons a keypad has. */
static s32 Tb_BtnRows(const TbKeyBtn *b, s32 nb) {
    s32 rows = 1;
    s32 k;

    for (k = 0; k < nb; k++) {
        if (b[k].row + 1 > rows) {
            rows = b[k].row + 1;
        }
    }
    return rows;
}

/* The button of row `row` over column `col` (the row's first if none is). */
static s32 Tb_BtnAt(const TbKeyBtn *b, s32 nb, s32 row, s32 col) {
    s32 first = -1;
    s32 k;

    for (k = 0; k < nb; k++) {
        if (b[k].row != row) {
            continue;
        }
        if (first < 0) {
            first = k;
        }
        if (col >= b[k].c0 && col <= b[k].c1) {
            return k;
        }
    }
    return first < 0 ? 0 : first;
}

/* The next (dir 1) or the one before (-1) button of the same row. */
static s32 Tb_BtnStep(const TbKeyBtn *b, s32 nb, s32 k, s32 dir) {
    s32 j = k;

    do {
        j = (j + dir + nb) % nb;
    } while (b[j].row != b[k].row);
    return j;
}

/* The cursor's moves. Returns 0, a key's letter, or -(TB_KEY_) for a button, when cross is pressed. */
static s32 Tb_PadUpdate(s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb) {
    Pad *pad = &gPad[0];
    s32 all = rows + Tb_BtnRows(b, nb);
    s32 dir = 0;

    if (sTb->keyRow >= rows) { /* a row of buttons: a step goes to the next button */
        s32 k = Tb_BtnAt(b, nb, sTb->keyRow - rows, sTb->keyCol);

        if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
            sTb->keyCol = b[Tb_BtnStep(b, nb, k, 1)].c0;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
            sTb->keyCol = b[Tb_BtnStep(b, nb, k, -1)].c0;
            Snd_PlaySe(1, 0);
        }
    } else if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
        sTb->keyCol = (sTb->keyCol + 1) % KEY_COLS;
        dir = 1;
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
        sTb->keyCol = (sTb->keyCol + KEY_COLS - 1) % KEY_COLS;
        dir = -1;
        Snd_PlaySe(1, 0);
    }
    if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
        sTb->keyRow = (sTb->keyRow + 1) % all;
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
        sTb->keyRow = (sTb->keyRow + all - 1) % all;
        Snd_PlaySe(1, 0);
    }
    if (sTb->keyRow >= rows) {
        sTb->keyCol = b[Tb_BtnAt(b, nb, sTb->keyRow - rows, sTb->keyCol)].c0;
    } else {
        s32 n;

        for (n = 0; n < KEY_COLS && keys[sTb->keyRow][sTb->keyCol] == ' '; n++) { /* (off a blank key: on along a step, else back) */
            sTb->keyCol = dir > 0 ? (sTb->keyCol + 1) % KEY_COLS : sTb->keyCol > 0 ? sTb->keyCol - 1 : KEY_COLS - 1;
        }
    }
    if (pad->gamePressed & PADG_CROSS) {
        return sTb->keyRow < rows ? (u8)keys[sTb->keyRow][sTb->keyCol] : -b[Tb_BtnAt(b, nb, sTb->keyRow - rows, sTb->keyCol)].act;
    }
    return 0;
}

/* Draws a keypad at (x, y), `step` from row to row: its keys, the cursor and the buttons' rows. */
static void Tb_Keypad(f32 x, f32 y, s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb, f32 step) {
    char one[2] = {0, 0};
    s32 r;
    s32 c;
    s32 k;
    f32 by = y + step * (f32)rows + 4.0f;

    for (r = 0; r < rows; r++) {
        for (c = 0; c < KEY_COLS; c++) {
            f32 kx = x + 36.0f * (f32)c;
            f32 ky = y + step * (f32)r;
            s32 on = r == sTb->keyRow && c == sTb->keyCol;

            if (keys[r][c] == ' ') {
                continue;
            }
            if (on) {
                Ps_Pill(TBO_KIT_SEL, kx - 2.0f, ky - 2.0f, kx + 34.0f, ky + 30.0f, 0x80);
            } else {
                Ps_Pill(TBO_KIT_BAR, kx, ky, kx + 32.0f, ky + 28.0f, 0x80);
            }
            one[0] = keys[r][c];
            Ps_Align(1);
            Ps_Text(kx + 16.0f, Ps_TextTop(ky + 14.0f, 0.72f), one, 0.72f, 0.0f, on ? 1 : 0);
            Ps_Align(0);
        }
    }
    for (k = 0; k < nb; k++) {
        f32 x0 = x + 36.0f * (f32)b[k].c0;
        f32 x1 = x + 36.0f * (f32)b[k].c1 + 32.0f;
        f32 y0 = by + step * (f32)b[k].row;
        s32 on = sTb->keyRow == rows + b[k].row && sTb->keyCol >= b[k].c0 && sTb->keyCol <= b[k].c1;

        /* (JOIN and DONE as the others: gold is the one the cursor is on) */
        Ps_Pill(on ? TBO_KIT_SEL : TBO_KIT_BAR, x0, y0, x1, y0 + 28.0f, 0x80);
        Ps_Align(1);
        Ps_Text((x0 + x1) * 0.5f, Ps_TextTop(y0 + 14.0f, 0.6f), b[k].label, 0.6f, x1 - x0 - 12.0f, on ? 1 : 0);
        Ps_Align(0);
    }
}

/* ---------------------------------------------------------------------------------------------- Join */
static void Tb_CodeAdd(s32 c) {
    if (c >= 'a' && c <= 'z') {
        c -= 'a' - 'A';
    }
    if (((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) && sTb->codeLen < CODE_LEN) {
        sTb->code[sTb->codeLen++] = (char)c;
        sTb->code[sTb->codeLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_CodeBack(void) {
    if (sTb->codeLen > 0) {
        sTb->code[--sTb->codeLen] = 0;
        Snd_PlaySe(1, 2);
    }
}

static void Tb_JoinTry(void) {
    if (sTb->codeLen == CODE_LEN) {
        Snd_PlaySe(1, 1);
        Tb_BeginSearch();
    } else {
        Snd_PlaySe(1, 2);
        Tb_Note("A LOBBY'S CODE HAS SIX LETTERS AND NUMBERS");
    }
}

static void Tb_AddrOpen(void) {
    Snd_PlaySe(1, 1);
    sTb->keyRow = 0;
    sTb->keyCol = 0;
    if (sTb->addrLen > 0) { /* (the address of last time is there: the cursor on JOIN) */
        sTb->keyRow = ADDR_ROWS;
        sTb->keyCol = sTbAddrBtn[ADDR_BTN_OK].c0;
    }
    Tb_SetMode(TB_ADDR);
}

static void Tb_JoinUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 c;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    while (sTb->typing && (c = Port_TextRead()) != 0) { /* the PC keyboard: letters, backspace, enter, escape */
        if (c == 13) {
            Tb_JoinTry();
            return;
        } else if (c == 27) { /* Esc: back, as triangle */
            Snd_PlaySe(1, 2);
            Tb_SetMode(TB_HUB);
            return;
        } else if (c == 8) {
            Tb_CodeBack();
        } else {
            Tb_CodeAdd(c);
            if (sTb->codeLen == CODE_LEN) { /* full (typed or pasted): the cursor goes to JOIN */
                sTb->keyRow = KEY_ROWS;
                sTb->keyCol = sTbJoinBtn[JOIN_BTN_OK].c0;
            }
        }
    }
    c = Tb_PadUpdate(KEY_ROWS, sTbKeys, sTbJoinBtn, 4);
    if (c > 0) {
        Tb_CodeAdd(c);
        if (sTb->codeLen == CODE_LEN) { /* full: the cursor goes to JOIN */
            sTb->keyRow = KEY_ROWS;
            sTb->keyCol = sTbJoinBtn[JOIN_BTN_OK].c0;
        }
    } else if (c == -TB_KEY_PASTE) { /* the copied code in place of what is typed (it comes with the next frames) */
        sTb->codeLen = 0;
        sTb->code[0] = 0;
        Snd_PlaySe(1, 1);
        PortTbo_Paste();
    } else if (c == -TB_KEY_DELETE) {
        Tb_CodeBack();
    } else if (c == -TB_KEY_ADDR) {
        Tb_AddrOpen();
    } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
        Tb_JoinTry();
    } else if (pad->gamePressed & PADG_SQUARE) {
        Tb_CodeBack();
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_HUB);
    }
}

/* ---------------------------------------------------------------------------------------------- Join by Address */
/* The lobby owner's address and port, as Dragon Net Battle's Join tab took them: typed on the keypad (or the PC
   keyboard, or pasted), then JOIN (Tb_AddrJoin). The owner opens it with New Lobby's Host by Address. */
static void Tb_AddrAdd(s32 c) {
    if (c >= 'A' && c <= 'Z') {
        c += 'a' - 'A';
    }
    if (((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == ':' || c == '-') && sTb->addrLen < ADDR_LEN) {
        sTb->addr[sTb->addrLen++] = (char)c;
        sTb->addr[sTb->addrLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_AddrBack(void) {
    if (sTb->addrLen > 0) {
        sTb->addr[--sTb->addrLen] = 0;
        Snd_PlaySe(1, 2);
    }
}

static void Tb_AddrUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 c;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    while (sTb->typing && (c = Port_TextRead()) != 0) { /* the PC keyboard: an address, backspace, enter, escape */
        if (c == 13) {
            Tb_AddrJoin();
            return;
        } else if (c == 27) {
            Snd_PlaySe(1, 2);
            Tb_SetMode(TB_JOIN);
            return;
        } else if (c == 8) {
            Tb_AddrBack();
        } else {
            Tb_AddrAdd(c);
        }
    }
    c = Tb_PadUpdate(ADDR_ROWS, sTbAddrKeys, sTbAddrBtn, 3);
    if (c > 0) {
        Tb_AddrAdd(c);
    } else if (c == -TB_KEY_PASTE) { /* the copied address in place of what is typed (it comes with the next frames) */
        sTb->addrLen = 0;
        sTb->addr[0] = 0;
        Snd_PlaySe(1, 1);
        PortTbo_PasteText();
    } else if (c == -TB_KEY_DELETE) {
        Tb_AddrBack();
    } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
        Tb_AddrJoin();
    } else if (pad->gamePressed & PADG_SQUARE) {
        Tb_AddrBack();
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_JOIN);
    }
}

/* ---------------------------------------------------------------------------------------------- Profile */
static void Tb_ProfileUpdate(s32 live) {
    Pad *pad = &gPad[0];

    Ps_Prompt(0, "Type Name");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    Ps_Move(&sTb->prCur, PR_COUNT);
    if ((pad->gamePressed & PADG_CROSS) && sTb->prCur == PR_NAME) {
        Snd_PlaySe(1, 1);
        Ps_Copy(sTb->typed, Port_NetNameGet(), 20);
        sTb->typedLen = Ps_Len(sTb->typed);
        Tb_SetMode(TB_NAME);
        sTb->keyRow = 0;
        sTb->keyCol = 0;
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        Snd_PlaySe(1, 2);
        Tb_SaveChoices();
        Tb_SetMode(TB_HUB);
    }
}

/* Whether a character is one of the name keypad's (or a space): what the keyboard types into a name too, so a name
   has only letters the game's font has, and the two ways of typing give the same names. */
static s32 Tb_NameKey(s32 c) {
    s32 r;
    s32 k;

    if (c == ' ') {
        return 1;
    }
    for (r = 0; r < NAME_ROWS; r++) {
        for (k = 0; k < KEY_COLS; k++) {
            if (sTbNameKeys[0][r][k] == c || sTbNameKeys[1][r][k] == c) {
                return 1;
            }
        }
    }
    return 0;
}

static void Tb_NameAdd(s32 c) {
    if (Tb_NameKey(c) && sTb->typedLen < 16) {
        sTb->typed[sTb->typedLen++] = (char)c;
        sTb->typed[sTb->typedLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_NameBack(void) {
    if (sTb->typedLen > 0) {
        sTb->typed[--sTb->typedLen] = 0;
        Snd_PlaySe(1, 2);
    }
}

static void Tb_NameUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 c;
    s32 done = 0;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(2, "Cancel");
    if (!live) {
        return;
    }
    while (sTb->typing && (c = Port_TextRead()) != 0) {
        if (c == 13) {
            done = 1;
        } else if (c == 27) { /* Esc: cancel, as triangle */
            done = -1;
            break;
        } else if (c == 8) {
            Tb_NameBack();
        } else {
            Tb_NameAdd(c);
        }
    }
    if (!done) {
        c = Tb_PadUpdate(NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        if (c > 0) {
            Tb_NameAdd(c);
        } else if (c == -TB_KEY_SPACE) {
            Tb_NameAdd(' ');
        } else if (c == -TB_KEY_CASE) {
            sTb->lower = !sTb->lower;
            Snd_PlaySe(1, 0);
        } else if (c == -TB_KEY_DELETE || (pad->gamePressed & PADG_SQUARE)) {
            Tb_NameBack();
        } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
            done = 1;
        } else if (pad->gamePressed & PADG_TRIANGLE) {
            done = -1;
        }
    }
    if (done == 1) {
        while (sTb->typedLen > 0 && sTb->typed[sTb->typedLen - 1] == ' ') {
            sTb->typed[--sTb->typedLen] = 0;
        }
        if (sTb->typedLen > 0) {
            Port_NetNameSave(sTb->typed);
            Tb_Note("SAVED: YOUR RIVALS WILL SEE THIS NAME");
        }
        Snd_PlaySe(1, 1);
        Tb_SetMode(TB_PROFILE);
    } else if (done == -1) {
        Snd_PlaySe(1, 2);
        Tb_SetMode(TB_PROFILE);
    }
}

/* ---------------------------------------------------------------------------------------------- what is drawn */
/* ---------------------------------------------------------------------------------------------- the pictures */
/* (how a screen draws: menu/port_screen.c) */
#define TB_BAR_LEFT -30.0f /* the hub's bars start here (off the page: on a 4:3 screen, off its edge) */


/* The left of the crest and the title: in line with the bars, but on the screen. */
static f32 Tb_TitleLeft(void) {
    f32 l = Ps_Left() + 6.0f;

    return l > TB_BAR_LEFT ? l : TB_BAR_LEFT;
}

/* The tournament grounds over the whole window: the middle of the 16:9 picture, as wide as the window is. */
static void Tb_Backdrop(void) {
    f32 aspect = (f32)Port_PageAspectMilli() / 1000.0f;
    f32 pic = Ps_PicW(TBO_BG) / Ps_PicH(TBO_BG);
    f32 u = aspect < pic ? aspect / pic : 1.0f;
    f32 v = aspect < pic ? 1.0f : pic / aspect;

    /* (this modded copy: the lobby's page over the user's Capsule Corp picture, tbo/ui/lobby_bg.png, 16:9) */
    Ps_SpriteScreen(sTb->mode == TB_LOBBY ? TBO_LOBBY_BG : TBO_BG, 0.0f, 0.0f, 512.0f, 448.0f, 0.5f - u * 0.5f, 0.5f - v * 0.5f, 0.5f + u * 0.5f, 0.5f + v * 0.5f, PS_PLAIN, 0x80);
}

/* The host in a pose (TBO_HOSTS_*), standing on `feet` around `cx`, `height` units tall; they breathe. The ones that
   stand on the message box's line are drawn half behind it (the box is drawn over them, and is see-through): their
   pictures run down to the foot of the screen. */
#define TB_HOSTS_BOX_TOP 326.0f /* the top edge of the message box (the game's, MsgWin) */
#define TB_HOSTS_SCALE 1.2f     /* those half behind the box, larger than the pages ask */
static void Tb_Hosts(s32 pose, f32 cx, f32 feet, f32 height) {
    if (feet >= 300.0f) { /* (on the box's line) half the picture behind the box: its middle on the box's top edge */
        height *= TB_HOSTS_SCALE;
        feet = TB_HOSTS_BOX_TOP + height * 0.5f;
    }
    Ps_Stand(pose, cx, feet + 2.0f * Tb_Beat(90) - 1.0f, height, 0x80);
}

/* The Dragon Radar of the search: an animated picture (tbo/ui/radar.png: 118 frames of 220 x 248, 11 a row, every second
   frame of the original at 25 a second, so 12.5 a second here), its glass centred on (cx, cy), r its radius. The glass
   is 466 pixels across in the 549 x 618 original, centred at (274, 345) (its knob above). */
#define TB_RADAR_FRAMES 118
#define TB_RADAR_COLS 11
static void Tb_Radar(f32 cx, f32 cy, f32 r) {
    s32 f = (sTb->frames * 5 / 24) % TB_RADAR_FRAMES; /* (60 menu frames a second, 12.5 radar frames) */
    f32 h = r * 2.0f * 618.0f / 466.0f;               /* the picture's height, the glass 2r across */
    f32 w = h * 549.0f / 618.0f * 0.857f;             /* (x units are narrower than y units: Tb_Radar's old rx) */
    f32 x0 = cx - w * 274.0f / 549.0f;
    f32 y0 = cy - h * 345.0f / 618.0f;
    f32 u = 1.0f / (f32)TB_RADAR_COLS;
    f32 v = 248.0f / 2728.0f;
    f32 cu = (f32)(f % TB_RADAR_COLS) * u;
    f32 cv = (f32)(f / TB_RADAR_COLS) * v;

    Ps_Sprite(TBO_RADAR, x0, y0, x0 + w, y0 + h, cu, cv, cu + u, cv + v, PS_PLAIN, 0x80);
}

static f32 Tb_HubRowY(s32 i) {
    return 63.0f + 26.0f * (f32)i; /* the last bar (under the cursor: to +27) ends above the box (y 326) */
}

static f32 Tb_HubRowEnd(s32 i) {
    return 270.0f - 6.5f * (f32)i; /* the bars cascade: each a little shorter than the one above */
}

static void Tb_DrawHub(void) {
    s32 i;
    f32 slide = (1.0f - Tb_In(0)) * -160.0f;
    f32 target = Tb_HubRowY(sTb->hubCur);

    Tb_Hosts(TBO_HOSTS_MIC_WAVE, 396.0f - slide * 0.6f, 350.0f, 262.0f);
    sTb->hubY += (target - sTb->hubY) * 0.35f;
    for (i = 0; i < HUB_COUNT; i++) {
        f32 y = Tb_HubRowY(i);
        f32 x1 = Tb_HubRowEnd(i) + slide;

        if (i != sTb->hubCur) {
            Ps_Pill(TBO_KIT_BAR, TB_BAR_LEFT + slide, y, x1, y + 24.0f, sTbHubReady[i] ? 0x80 : 0x60);
        }
    }
    Ps_Pill(TBO_KIT_SEL, TB_BAR_LEFT + slide, sTb->hubY - 3.0f, Tb_HubRowEnd(sTb->hubCur) + 22.0f + slide, sTb->hubY + 27.0f, 0x80);
    for (i = 0; i < HUB_COUNT; i++) {
        if (!sTbHubReady[i]) {
            Ps_Pill(TBO_KIT_STEEL, Tb_HubRowEnd(i) - 46.0f + slide + (i == sTb->hubCur ? 18.0f : 0.0f), Tb_HubRowY(i) + 5.0f,
                    Tb_HubRowEnd(i) - 6.0f + slide + (i == sTb->hubCur ? 18.0f : 0.0f), Tb_HubRowY(i) + 19.0f, 0x80);
        }
    }
}

static void Tb_DrawHubText(void) {
    s32 i;
    f32 slide = (1.0f - Tb_In(0)) * -160.0f;

    for (i = 0; i < HUB_COUNT; i++) {
        f32 y = Tb_HubRowY(i);

        /* each label's capitals in the middle of its bar (the bar under the cursor: hubY - 3 to hubY + 27) */
        if (i == sTb->hubCur) {
            Ps_Text(36.0f + slide, Ps_TextTop(sTb->hubY + 12.0f, 0.84f), sTbHubName[i], 0.84f, 0.0f, 1);
        } else {
            Ps_Text(36.0f + slide, Ps_TextTop(y + 12.0f, 0.7f), sTbHubName[i], 0.7f, 0.0f, sTbHubReady[i] ? 0 : 4);
        }
        if (!sTbHubReady[i]) {
            Ps_Align(1);
            Ps_Text(Tb_HubRowEnd(i) - 26.0f + slide + (i == sTb->hubCur ? 18.0f : 0.0f), Ps_TextTop(Tb_HubRowY(i) + 12.0f, 0.42f), "SOON", 0.42f,
                    0.0f, 4);
            Ps_Align(0);
        }
    }
}

/* rows of label / value, as New Lobby and Profile have them, `step` apart */
static void Tb_DrawRowsAt(s32 count, s32 cur, f32 y0, f32 step) {
    s32 i;

    Ps_Panel(TBO_KIT_WINDOW, 14.0f, y0 - 14.0f, 300.0f, y0 + step * (f32)count + 6.0f, 0x80);
    for (i = 0; i < count; i++) {
        f32 y = y0 + step * (f32)i;

        if (i == cur) {
            Ps_Pill(TBO_KIT_SEL, 20.0f, y - 2.0f, 294.0f, y + 28.0f, 0x80);
            Ps_Button(3, 278.0f, y + 13.0f, 20.0f);
        } else {
            Ps_Pill(TBO_KIT_BAR, 24.0f, y, 290.0f, y + 26.0f, 0x80);
        }
    }
}

static void Tb_DrawRows(s32 count, s32 cur, f32 y0) {
    Tb_DrawRowsAt(count, cur, y0, 34.0f);
}

static void Tb_DrawCreate(void) {
    Tb_Hosts(TBO_HOSTS_ARMS_CROSSED, 408.0f, 350.0f, 250.0f);
    Tb_DrawRowsAt(CR_COUNT, sTb->crCur, CR_Y, CR_STEP);
}

static char *sTbCreateLabel[CR_COUNT] = {"Open Lobby", "Host by Address"};

/* The value of New Lobby's row i ("" none). */
static void Tb_CreateValue(char *out, s32 i) {
    out[0] = 0;
    if (i == CR_ADDR) {
        sprintf(out, Tb_Fmt("PORT %d"), (int)sTb->port);
    } else {
        Ps_Copy(out, "WITH A CODE", 32);
    }
}

static void Tb_DrawCreateText(void) {
    static char value[CR_COUNT][32];
    char **label = sTbCreateLabel;
    s32 i;

    for (i = 0; i < CR_COUNT; i++) {
        Tb_CreateValue(value[i], i);
    }
    Ps_Align(1);
    Ps_Text(157.0f, Ps_TextTop(CR_Y - 20.0f, 0.56f), "A NEW LOBBY", 0.56f, 0.0f, 2);
    Ps_Align(0);
    for (i = 0; i < CR_COUNT; i++) {
        f32 y = CR_Y + CR_STEP * (f32)i;

        Ps_Text(36.0f, Ps_TextTop(y + 13.0f, 0.66f), label[i], 0.66f, 130.0f, i == sTb->crCur ? 1 : 0);
        Ps_Align(2);
        Ps_Text(266.0f, Ps_TextTop(y + 13.0f, 0.54f), value[i], 0.54f, 110.0f, 3);
        Ps_Align(0);
    }
}

static void Tb_DrawJoin(void) {
    s32 c;

    Tb_Hosts(TBO_HOSTS_PUZZLED, 432.0f, 350.0f, 200.0f);
    for (c = 0; c < CODE_LEN; c++) { /* the code's six boxes */
        f32 x = 34.0f + 50.0f * (f32)c;

        Ps_Pill(c == sTb->codeLen ? TBO_KIT_SEL : TBO_KIT_BAR, x, 68.0f, x + 44.0f, 104.0f, 0x80);
    }
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 112.0f, 352.0f, 324.0f, 0x80);
}

static void Tb_DrawJoinText(void) {
    char one[2] = {0, 0};
    s32 c;

    Ps_Align(1);
    for (c = 0; c < CODE_LEN; c++) {
        f32 x = 56.0f + 50.0f * (f32)c;

        one[0] = c < sTb->codeLen ? sTb->code[c] : (c == sTb->codeLen && (sTb->frames / 16) & 1 ? '_' : ' ');
        Ps_Text(x, Ps_TextTop(86.0f, 1.0f), one, 1.0f, 0.0f, c < sTb->codeLen ? 3 : 0); /* (what is typed: a value) */
    }
    Ps_Align(0);
    Tb_Keypad(24.0f, 122.0f, KEY_ROWS, sTbKeys, sTbJoinBtn, 4, 32.0f);
}

/* Join by Address: the line typed, the hint under it, the keypad. */
static void Tb_DrawAddr(void) {
    Tb_Hosts(TBO_HOSTS_PUZZLED, 432.0f, 350.0f, 200.0f);
    Ps_Pill(TBO_KIT_BAR, 24.0f, 66.0f, 342.0f, 98.0f, 0x80);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 110.0f, 352.0f, 324.0f, 0x80);
}

static void Tb_DrawAddrText(void) {
    static char line[ADDR_LEN + 2];

    Ps_Copy(line, sTb->addr, ADDR_LEN + 2);
    Ps_Cat(line, (sTb->frames / 16) & 1 ? "_" : " ", ADDR_LEN + 2);
    if (sTb->addrLen == 0 && (sTb->frames / 16) & 1) {
        Ps_Text(38.0f, Ps_TextTop(82.0f, 0.5f), "THE OWNER'S ADDRESS:PORT", 0.5f, 290.0f, 4);
    } else {
        Ps_Text(38.0f, Ps_TextTop(82.0f, 0.78f), line, 0.78f, 290.0f, 3);
    }
    Ps_Text(26.0f, Ps_TextTop(104.0f, 0.4f), "NO :PORT TYPED: PORT 7000", 0.4f, 300.0f, 0);
    Tb_Keypad(24.0f, 122.0f, ADDR_ROWS, sTbAddrKeys, sTbAddrBtn, 3, 31.0f);
}

static void Tb_DrawWait(void) {
    if (sTb->found) {
        Tb_Hosts(TBO_HOSTS_CHEER, 426.0f, 350.0f, 180.0f);
    } else {
        Tb_Hosts(TBO_HOSTS_BINOCULARS, 434.0f, 350.0f, 210.0f);
    }
    Tb_Radar(264.0f, 188.0f, 80.0f);
    Ps_Panel(TBO_KIT_WINDOW, 10.0f, 84.0f, 180.0f, 246.0f, 0x80);
    Ps_Panel(TBO_KIT_WINDOW, 176.0f, 292.0f, 348.0f, 328.0f, 0x80); /* the search's clock (a window, not a bar to choose) */
}

/* A name in capitals, as these pages write theirs (the letters A to Z only: a translation's others stay). */
static void Tb_Upper(char *out, const char *text, s32 size) {
    s32 i;

    for (i = 0; text[i] != 0 && i < size - 1; i++) {
        out[i] = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 'a' + 'A') : text[i];
    }
    out[i] = 0;
}

static void Tb_DrawWaitText(void) {
    static char line[96], region[64];
    s32 secs = (sTb->frames - sTb->waitFrom) / 60;
    if (sTb->host == 2) {
        s32 n = Port_LobbyQueueWaiting(sTb->queue);

        Ps_Text(22.0f, 94.0f, "QUICK MATCH", 0.56f, 0.0f, 0);
        Ps_Align(1);
        Ps_Text(95.0f, 124.0f, sTb->queue ? "TEAMS" : "ONE ON ONE", 0.86f, 156.0f, 1);
        Ps_Align(0);
        s32 widen = Port_LobbyWiden(), y = 214;
        const char *from = Port_LobbyRivalRegion();

        if (sTb->found && from[0] != 0) { /* where the matchmaking service placed the rival */
            Tb_Upper(region, from, sizeof(region));
            Ps_Text(22.0f, 172.0f, "YOUR RIVAL IS FROM", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, region, 0.46f, 150.0f, 5);
        } else if (sTb->region > 0 && sTb->region < QK_REGIONS - 1 && widen > 0 && secs >= widen) {
            Ps_Text(22.0f, 172.0f, "NO ONE THERE:", 0.46f, 150.0f, 0); /* (a region's search takes everyone now) */
            Ps_Text(22.0f, 190.0f, "SEARCHING EVERYWHERE", 0.46f, 150.0f, 0);
        } else if (sTb->region > 0 && sTb->region < QK_REGIONS - 1) {
            Ps_Text(22.0f, 172.0f, "PLAYERS IN", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, sTbRegionName[sTb->region], 0.46f, 150.0f, 5);
            sprintf(line, Tb_Fmt("FIRST, EVERYONE AFTER %d S"), (int)(widen > 0 ? widen : QK_REGION_WIDEN));
            Ps_Text(22.0f, 210.0f, line, 0.4f, 150.0f, 3);
            y = 230;
        } else if (sTb->region == 0 && widen > 0 && secs >= widen) {
            Ps_Text(22.0f, 172.0f, "NO ONE NEARBY:", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, "SEARCHING EVERYWHERE", 0.46f, 150.0f, 0);
        } else if (sTb->region == 0 && widen > 0) {
            Ps_Text(22.0f, 172.0f, "LOOKING FOR A RIVAL", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, "NEAR YOU FIRST", 0.46f, 150.0f, 0);
        } else {
            Ps_Text(22.0f, 172.0f, "THE SERVICE PAIRS YOU", 0.46f, 150.0f, 0);
            Ps_Text(22.0f, 190.0f, "WITH THE NEXT RIVAL", 0.46f, 150.0f, 0);
        }
        if (n > 0) {
            sprintf(line, Tb_Fmt("%d IN THIS QUEUE"), (int)n);
            Ps_Text(22.0f, (f32)y, line, 0.42f, 150.0f, 5);
        }
    } else {
        Ps_Text(22.0f, 94.0f, "JOINING LOBBY", 0.56f, 0.0f, 0);
        Ps_Align(1);
        Ps_Text(95.0f, 120.0f, sTb->code, 1.2f, 156.0f, 0);
        Ps_Align(0);
        Ps_Text(22.0f, 172.0f, "LOOKING FOR", 0.46f, 150.0f, 0);
        Ps_Text(22.0f, 190.0f, "THE LOBBY...", 0.46f, 150.0f, 0);
    }
    Ps_Align(1);
    if (sTb->found) {
        Ps_Text(262.0f, 302.0f, "YOUR RIVAL IS HERE!", 0.56f, 164.0f, 5);
    } else {
        sprintf(line, Tb_Fmt("SEARCHING...  %d:%02d"), (int)(secs / 60), (int)(secs % 60));
        Ps_Text(262.0f, 302.0f, line, 0.52f, 164.0f, 0);
    }
    Ps_Align(0);
}

static void Tb_DrawBlock(void) {
    Ps_Panel(TBO_KIT_WINDOW, 60.0f, 96.0f, 452.0f, 316.0f, 0x80);
    Tb_Hosts(TBO_HOSTS_PUZZLED, 404.0f, 120.0f, 92.0f);
    Ps_Pill(TBO_KIT_GOLD, 206.0f, 282.0f, 306.0f, 306.0f, 0x80);
}

static void Tb_DrawBlockText(void) {
    static char parts[96];
    const char *t = Port_DataFingerprintText();
    const char *m = t;
    s32 n;

    Ps_Heading(80.0f, 108.0f, "No Quick Match", 0.9f, 250.0f, 0x80);
    Ps_Msg(80.0f, 146.0f, "Quick match needs the original disc's data.", 1.0f, 0x80);
    Ps_Msg(80.0f, 166.0f, "In a lobby with friends, both need the same data.", 1.0f, 0x80);
    while (*m != 0 && strncmp(m, "modified:", 9) != 0) {
        m++;
    }
    if (*m != 0) { /* which parts differ, as the data check says it */
        Ps_Copy(parts, "Changed: ", 96);
        Ps_Cat(parts, m + 10, 9 + 81);
    } else if (Port_DataFingerprint(NULL) == 1) {
        sprintf(parts, "Your game data is not the disc's.");
    } else {
        sprintf(parts, "Your game data could not be checked.");
    }
    for (n = 0; parts[n] != 0; n++) {
        if (parts[n] == ',') {
            parts[n] = ' ';
        }
    }
    Ps_Msg(80.0f, 196.0f, parts, 1.0f, 0x80);
    Ps_Msg(80.0f, 226.0f, "Take out what you added in gamedata/mods.", 1.0f, 0x80);
    Ps_Msg(80.0f, 246.0f, "(Fighter mods switch off by themselves online.)", 1.0f, 0x70);
    Ps_Align(1);
    Ps_Text(256.0f, 285.0f, "BACK", 0.56f, 0.0f, 1);
    Ps_Align(0);
}

/* The name's window: over everything else on the screen (drawn last). */
static void Tb_DrawName(void) {
    static char line[40];

    Ps_Panel(TBO_KIT_WINDOW, 64.0f, 62.0f, 448.0f, 340.0f, 0x80);
    Ps_Text(84.0f, 70.0f, "TYPE YOUR NAME", 0.6f, 0.0f, 2);
    Ps_Pill(TBO_KIT_BAR, 84.0f, 94.0f, 428.0f, 124.0f, 0x80);
    Ps_Copy(line, sTb->typed, 40);
    Ps_Cat(line, (sTb->frames / 16) & 1 ? "_" : " ", 40);
    Ps_Text(100.0f, 97.0f, line, 0.86f, 310.0f, 1);
    Tb_Keypad(94.0f, 134.0f, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4, 34.0f);
}

static void Tb_DrawSpar(void) {
    Tb_Hosts(TBO_HOSTS_CHEER, 406.0f, 350.0f, 200.0f);
    Tb_DrawRows(3, sTb->spCur, 110.0f);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 230.0f, 300.0f, 326.0f, 0x80);
}

static void Tb_DrawSparText(void) {
    static char line[64];
    s32 secs = (sTb->frames - sTb->waitFrom) / 60;

    Ps_Text(26.0f, 76.0f, "SPARRING AT THE TOURNAMENT", 0.6f, 270.0f, 2);
    Ps_Text(36.0f, 115.0f, "You", 0.66f, 70.0f, sTb->spCur == 0 ? 1 : 0);
    Ps_Text(36.0f, 149.0f, "Partner", 0.66f, 80.0f, sTb->spCur == 1 ? 1 : 0);
    Ps_Text(36.0f, 183.0f, "Start Training", 0.66f, 200.0f, sTb->spCur == 2 ? 1 : 0);
    Ps_Align(2);
    Ps_Text(266.0f, 117.0f, Tb_Fighter(sTb->spMe), 0.54f, 170.0f, 3);
    Ps_Text(266.0f, 151.0f, Tb_Fighter(sTb->spFoe), 0.54f, 170.0f, 3);
    Ps_Align(0);
    Ps_Text(28.0f, 240.0f, sTb->host == 2 ? "QUICK MATCH SEARCH" : "JOINING A LOBBY", 0.5f, 260.0f, 2);
    sprintf(line, Tb_Fmt("SEARCHING  %d:%02d"), (int)(secs / 60), (int)(secs % 60));
    Ps_Text(28.0f, 264.0f, line, 0.52f, 260.0f, 5);
    Ps_Text(28.0f, 292.0f, "THE MATCH STARTS THE MOMENT", 0.42f, 260.0f, 0);
    Ps_Text(28.0f, 308.0f, "YOUR RIVAL ARRIVES", 0.42f, 260.0f, 0);
}

static void Tb_DrawQuick(void) {
    Tb_Hosts(TBO_HOSTS_MIC_WAVE, 404.0f, 350.0f, 240.0f);
    Tb_DrawRows(3, sTb->qkCur, 110.0f);
    Ps_Panel(TBO_KIT_WINDOW, 14.0f, 230.0f, 300.0f, 330.0f, 0x80);
}

static void Tb_DrawQuickText(void) {
    static char line[128];
    s32 q;

    Ps_Text(26.0f, 76.0f, "PICK YOUR BATTLE", 0.62f, 0.0f, 2);
    Ps_Text(36.0f, 115.0f, "Battle", 0.66f, 110.0f, sTb->qkCur == 0 ? 1 : 0);
    Ps_Align(2);
    Ps_Text(266.0f, 117.0f, sTb->queue ? "TEAMS (UP TO 5)" : "ONE ON ONE", 0.54f, 140.0f, 3);
    Ps_Align(0);
    Ps_Text(36.0f, 149.0f, "Region", 0.66f, 110.0f, sTb->qkCur == 1 ? 1 : 0);
    Ps_Align(2);
    Ps_Text(266.0f, 151.0f, sTbRegionName[sTb->region], 0.54f, 150.0f, 3);
    Ps_Align(0);
    Ps_Text(36.0f, 183.0f, "Search", 0.66f, 110.0f, sTb->qkCur == 2 ? 1 : 0);
    Ps_Text(28.0f, 238.0f, "WAITING RIGHT NOW", 0.52f, 0.0f, 2);
    for (q = 0; q < 2; q++) {
        s32 n = Port_LobbyQueueWaiting(q);

        Ps_Text(36.0f, 262.0f + 22.0f * (f32)q, q ? "Teams" : "One on One", 0.56f, 120.0f, q == sTb->queue ? 1 : 0);
        if (n < 0) {
            sprintf(line, "...");
        } else {
            sprintf(line, Tb_Fmt("%d WAITING"), (int)n);
        }
        Ps_Align(2);
        Ps_Text(286.0f, 264.0f + 22.0f * (f32)q, line, 0.5f, 120.0f, n > 0 ? 5 : 3);
        Ps_Align(0);
    }
    /* (the queues count everyone; what the region choice means instead of the rules, which the hosts' line says) */
    sprintf(line, Tb_Fmt("PLAYERS THERE FIRST, EVERYONE AFTER %d S"), (int)QK_REGION_WIDEN);
    Ps_Text(28.0f, 308.0f, sTb->region == 0 ? "RIVALS NEAR YOU FIRST, THEN ANYWHERE" : sTb->region == QK_REGIONS - 1 ? "THE NEXT RIVAL, WHEREVER: THE FASTEST" : line,
            0.42f, 264.0f, 3);
}

static void Tb_DrawProfile(void) {
    Tb_Hosts(TBO_HOSTS_THUMBS_UP, 408.0f, 350.0f, 250.0f);
    Tb_DrawRows(PR_COUNT, sTb->prCur, 110.0f);
}

static void Tb_DrawProfileText(void) {
    static char value[PR_COUNT][32];
    static char *label[PR_COUNT] = {"Name"};
    s32 i;

    Ps_Copy(value[PR_NAME], Port_NetNameGet(), 32);
    Ps_Text(26.0f, 76.0f, "PLAYER CARD", 0.62f, 0.0f, 2);
    for (i = 0; i < PR_COUNT; i++) {
        f32 y = 110.0f + 34.0f * (f32)i;

        Ps_Text(36.0f, Ps_TextTop(y + 13.0f, 0.66f), label[i], 0.66f, 110.0f, i == sTb->prCur ? 1 : 0);
        Ps_Align(2);
        Ps_Text(266.0f, Ps_TextTop(y + 13.0f, 0.54f), value[i], 0.54f, 140.0f, 3);
        Ps_Align(0);
    }
}

/* ---------------------------------------------------------------------------------------------- the lobby */
#define TB_BOX_LINE 224 /* (a line of the box, in the game's 16-bit letters) */
/* A lobby of up to eight (port/src/gs/net_lobby.c; docs/port/README.md, "Lobbies"): the owner's game keeps it, this
   page shows the copy every member has (Port_LobbyView) and leaves its wishes with Port_LobbyDo. On the left the
   eight places (1P and 2P play, the six others watch), on the right the code, the rules and the buttons; the box at
   the foot of the screen has what happened last (who came and went, the matches, the chat). The owner moves people
   (a name, Move, then the place: the two swap), removes them, and changes the rules with left / right. When the
   owner starts a match every copy goes into it from here, and comes back here when it ends (the game is put back to
   this moment: gs/state.c). */
#define LB_ROWS 8
#define LB_RULES 9 /* (this modded copy: + Stage, My Fighter and Mic / Speaker) */
#define LB_BTN 9 /* the right side's items: the rules 0..8 (the mode first), then the buttons 9..12 (two rows of two) */
#define LB_RIGHT_COUNT 13
#define LB_MINE 7 /* (this modded copy) the first of the rows every member sets for itself (My Fighter, Mic / Speaker) */
#define TB_RULE_FIGHTER 100 /* (not a lobby rule: this player's own fighter, Port_LobbyFighterSet) */
#define TB_RULE_VOICE 101   /* (not a lobby rule: this player's mic and speaker, net_voice.c) */
#define LB_HX (sTbLv.stage >= 0 ? 424.0f : 490.0f) /* (this modded copy) the code panel's right texts: left of the map card */
#define LB_POP_MEMBER 1
#define LB_POP_LEAVE 2
#define LB_POP_CALLOFF 3 /* the owner switches a lobby with a tournament on back to Versus: called off first */
#define LB_ACT_START 1
#define LB_ACT_READY 2
#define LB_ACT_CHAT 3
#define LB_ACT_LEAVE 4
#define LB_ACT_BRACKET 5


static char *sTbBattleName[5] = {"SINGLE BATTLE", "TEAM BATTLE", "DP BATTLE: 10 DP", "DP BATTLE: 15 DP", "DP BATTLE: 20 DP"};
static char *sTbRuleName[LB_RULES] = {"Mode", "Battle", "Time Limit", "Game Speed", "Rollback", "Input Delay", "Stage", "My Fighter", "Mic / Speaker"};
/* The rule of the page's row i (the mode first, then the lobby's own in their order: LOBBY_RULE_). In Tournament
   the battle's row is the Entrants rule (a tournament's matches are single battles). */
static s32 Tb_LbRule(s32 i) {
    return i == 0 ? LOBBY_RULE_MODE : i == 1 && sTbLv.mode ? LOBBY_RULE_ENTRANTS : i == 6 ? LOBBY_RULE_STAGE : i == 7 ? TB_RULE_FIGHTER : i == 8 ? TB_RULE_VOICE : i - 1;
}

/* (this modded copy) A row this player sets for itself, the owner or not. */
static s32 Tb_RowMine(s32 i) {
    return i >= LB_MINE && i < LB_RULES;
}

static char *Tb_RuleName(s32 i) {
    return Tb_LbRule(i) == LOBBY_RULE_ENTRANTS ? "Entrants" : sTbRuleName[i];
}

/* A rule row that cannot change now (the owner's): the entrants while a tournament is on. */
static s32 Tb_RuleFixed(s32 i) {
    return Tb_LbRule(i) == LOBBY_RULE_ENTRANTS && sTbLv.tour == 1;
}
/* What the lobby says, written by port/src/gs/net_lobby.c in English: here so that the translation file has them
   (a whole line is looked up where it is drawn; a line with a name in it is matched by its end, Tb_LobbyLine). */
static char *sTbLobbyLines[] = {
    "The owner went back to the lobby.",
    "The two players could not connect to each other.",
    "The lobby was closed by its owner.",
    "The lobby's owner removed you from the lobby.",
    "The connection to the lobby's owner was lost: the lobby is closed.",
    "This lobby is full (8 places).",
    "The lobby owner's game is a different version: joining needs the same release.",
    "The game at that address is a different version: joining needs the same release.",
    "Someone with another version of the game tried to join.",
    "The lobby owner's game data are not the same as yours (a modified disc image or mods on one side): you cannot join.",
    "That address is not known.",
    "No socket could be opened.",
    "Lobbies need the game's state list (the .mem file beside the program): copy all the files of the release.",
    "The tournament was called off.",
    "The match will be played again.",
    "No winner: the match will be played again.",
    "The players' results differ: the match will be played again.",
    "Only one player's result came: the match will be played again.",
    "The two games disagree on this match: the owner chooses the winner.",
};
/* What the network says when a join or a Watch fails (port/src/gs/net.c, net_match.c, in English: here so that the
   translation file has them; the hosts say them in their box, Tb_Say, which looks the whole line up). */
static char *sTbNetLines[] = {
    "The host's game data are not the same as yours (a modified disc image or mods on one side): you cannot watch this match.",
    "This match already has as many spectators as it can take (6).",
    "The host does not let anyone watch its matches.",
    "This match cannot be watched (it was not started from the online menus).",
    "That is the address of the player who joined, not of the host: spectators connect to the host.",
    "This match is a lobby's: join the lobby (its code, or its owner's address) to watch it.",
    "The host's game is a different version: watching needs the same release as the host's.",
    "No answer from the host. Check the address and port. Watching a match needs a release newer than 0.1.38.7 on the host as well (an older host does not answer spectators).",
    "Your game data and the other player's are not the same (a modified disc image or mods on one side): an online match needs the same on both.",
    "Too many have asked to watch that room in the last two minutes; try again soon.",
    "No room with that code, or the matchmaking service does not take spectators yet. (Codes last ten minutes; a host on 0.1.38.7 or older gives its room up when the match begins.)",
    "The matchmaking service could not be reached (is the network up?).",
    "Too many wrong codes from this address; try again in an hour.",
};
#define TB_LOBBY_NAMED 11
static char *sTbLobbyNamed[TB_LOBBY_NAMED] = {"%s joined the lobby", "%s left the lobby", "%s was removed from the lobby", "%s lost the connection to the lobby",
                                              "%s won the match", "%s won by walkover", "%s is the champion!",
                                              "%s lost the connection: the place is held for 90 s", "%s is back in the tournament",
                                              "%s did not come back in time", "%s won the match (the owner's choice)"};

/* `fmt` (in the chosen language: Tb_Fmt) with its %s parts the names a, b and its %d the number. */
static void Tb_Subst(char *out, s32 size, char *fmt, const char *a, const char *b, s32 num) {
    char *f = Tb_Fmt(fmt);
    s32 n = 0;
    s32 names = 0;

    while (*f != 0 && n < size - 1) {
        if (f[0] == '%' && f[1] == 's') {
            const char *v = names++ == 0 ? a : b;

            while (v != NULL && *v != 0 && n < size - 1) {
                out[n++] = *v++;
            }
            f += 2;
        } else if (f[0] == '%' && f[1] == 'd') {
            char digits[16];
            s32 k = 0;

            sprintf(digits, "%d", (int)num);
            while (digits[k] != 0 && n < size - 1) {
                out[n++] = digits[k++];
            }
            f += 2;
        } else if (f[0] == '%' && f[1] == '%') {
            out[n++] = '%';
            f += 2;
        } else {
            out[n++] = *f++;
        }
    }
    out[n] = 0;
}

/* A line of the lobby's (a note or an error) in the chosen language: a whole line by the translation file, a line
   with a name in it by its end, "Match N: A vs B" by its parts; anything else as it is. */
static void Tb_LobbyLine(char *out, s32 size, const char *in) {
    s32 len = Ps_Len(in);
    s32 k;

    for (k = 0; k < TB_LOBBY_NAMED; k++) {
        char *end = sTbLobbyNamed[k] + 2; /* (what follows the name) */
        s32 e = Ps_Len(end);

        if (len > e && strcmp(in + len - e, end) == 0) {
            char name[24];
            s32 i;

            for (i = 0; i < len - e && i < 23; i++) {
                name[i] = in[i];
            }
            name[i] = 0;
            Tb_Subst(out, size, sTbLobbyNamed[k], name, NULL, 0);
            return;
        }
    }
    if (strncmp(in, "Tournament: ", 12) == 0) { /* "Tournament: N entrants" */
        const char *p = in + 12;
        s32 num = 0;

        while (*p >= '0' && *p <= '9') {
            num = num * 10 + (*p++ - '0');
        }
        if (strcmp(p, " entrants") == 0) {
            Tb_Subst(out, size, "Tournament: %d entrants", NULL, NULL, num);
            return;
        }
    }
    if (strncmp(in, "Match ", 6) == 0) {
        const char *p = in + 6;
        s32 num = 0;

        while (*p >= '0' && *p <= '9') {
            num = num * 10 + (*p++ - '0');
        }
        if (p[0] == ':' && p[1] == ' ') {
            char a[24];
            char b[24];
            s32 i = 0;

            p += 2;
            while (*p != 0 && strncmp(p, " vs ", 4) != 0 && i < 23) {
                a[i++] = *p++;
            }
            a[i] = 0;
            if (strncmp(p, " vs ", 4) == 0) {
                Ps_Copy(b, p + 4, 24);
                Tb_Subst(out, size, "Match %d: %s vs %s", a, b, num);
                return;
            }
        }
    }
    (void)sTbLobbyLines; /* (they are translated as whole lines, by Ps_Copy) */
    (void)sTbNetLines;
    Ps_Copy(out, in, size); /* (a whole line of the file in its language, as it is otherwise) */
}

/* The value of the page's rule row i. */
static void Tb_RuleValue(char *out, s32 i) {
    PortLobbyView *v = &sTbLv;

    switch (Tb_LbRule(i)) {
    case LOBBY_RULE_MODE:
        Ps_Copy(out, v->mode ? "TOURNAMENT" : "VERSUS", 32);
        break;
    case LOBBY_RULE_ENTRANTS:
        sprintf(out, Tb_Fmt("%d PLAYERS"), (int)v->entrants);
        break;
    case LOBBY_RULE_BATTLE:
        Ps_Copy(out, sTbBattleName[v->battle % 5], 32);
        break;
    case LOBBY_RULE_TIME:
        Ps_Copy(out, sTbTime[v->time % 5], 32);
        break;
    case LOBBY_RULE_SPEED:
        sprintf(out, v->speed == Port_NetSpeedStandard() ? Tb_Fmt("%d%% (STANDARD)") : Tb_Fmt("%d%%"), (int)v->speed);
        break;
    case LOBBY_RULE_ROLLBACK:
        if (v->rollback <= 0) {
            Ps_Copy(out, "OFF", 32);
        } else {
            sprintf(out, Tb_Fmt("UP TO %d FRAMES"), (int)v->rollback);
        }
        break;
    case LOBBY_RULE_STAGE: {
        extern const char *Port_StageNameEn(int stage); /* gs/fight_panels_ui.cpp */
        const char *nm = v->stage < 0 ? 0 : Port_StageNameEn(v->stage);
        if (nm != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
            Ps_Copy(out, (char *)nm, 40);
        } else {
            Ps_Copy(out, v->stage < 0 ? "PLAYERS CHOOSE" : "STAGE", 40);
        }
        break;
    }
    case TB_RULE_FIGHTER: {
        extern const char *Port_FighterNameEn(int chara); /* gs/fight_panels_ui.cpp */
        extern int Port_LobbyFighter(void);
        int f = Port_LobbyFighter() - 1;
        const char *nm = f < 0 ? 0 : Port_FighterNameEn(f);
        if (nm != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
            Ps_Copy(out, (char *)nm, 40);
        } else {
            Ps_Copy(out, "NONE", 40);
        }
        break;
    }
    case TB_RULE_VOICE: {
        extern int PortVoice_Mode(void);
        extern int PortVoice_SpeakerOn(void);
        int m = PortVoice_Mode();
        sprintf(out, Tb_Fmt("%s / %s"), m == 1 ? "ON" : m == 2 ? "HOLD V" : "OFF", PortVoice_SpeakerOn() ? "ON" : "OFF");
        break;
    }
    default:
        Tb_DelayText(out, v->delay - 1); /* (the lobby's 0 is automatic, else the frames + 1) */
        break;
    }
}

/* The page opens (from New Lobby, Join with a lobby's code, Join by Address, or the screens opened with a lobby on). */
static void Tb_LobbyOpen(void) {
    /* the hosts of the page it comes from go off to the right while the lobby's windows come in from the left (the
       lobby's page has no room for them) */
    s32 join = sTb->mode == TB_JOIN || sTb->mode == TB_ADDR;

    sTb->lbHostPose = sTb->mode == TB_HUB ? TBO_HOSTS_MIC_WAVE : sTb->mode == TB_CREATE ? TBO_HOSTS_ARMS_CROSSED : join ? TBO_HOSTS_PUZZLED
                    : sTb->mode == TB_WAIT ? (sTb->found ? TBO_HOSTS_CHEER : TBO_HOSTS_BINOCULARS) : -1;
    sTb->lbHostX = sTb->mode == TB_HUB ? 396.0f : sTb->mode == TB_CREATE ? 408.0f : join ? 432.0f : sTb->found ? 426.0f : 434.0f;
    sTb->lbHostH = sTb->mode == TB_HUB ? 262.0f : sTb->mode == TB_CREATE ? 250.0f : join ? 200.0f : sTb->found ? 180.0f : 210.0f;
    sTb->lbPopClose = 0;
    sTb->lbHostT = 0;
    sTb->lbSeenState = sTbLv.state;
    sTb->lbTourSeen = sTbLv.tourGen;
    sTb->lbCol = 0;
    sTb->lbPlace = 0;
    sTb->lbRight = LB_BTN;
    sTb->lbFocus = -1;
    sTb->lbRules = 0;
    sTb->lbPick = 0;
    sTb->lbQuick = 0;
    sTb->lbCount = 0;
    sTb->lbPicked = -1;
    sTb->lbPop = 0;
    sTb->lbChat = 0;
    sTb->ended = Port_NetSessionsEnded();
    Port_LobbyCancel(); /* (the search that found it: the lobby has its socket now) */
    Tb_SetMode(TB_LOBBY);
}

/* New Lobby: a lobby owned by this game, with a code (byCode) or on this PC's port (Host by Address); the rules to
   begin with are the last ones set on a lobby's page (Tb_LobbyKeepRules). */
static void Tb_LobbyCreate(s32 byCode) {
    if (!Tb_Vanilla(0)) {
        return;
    }
    Snd_PlaySe(1, 1);
    Tb_SaveChoices(); /* (the port) */
    Port_LobbyCancel();
    Port_NetNameSet(Port_NetNameGet());
    Port_LobbyCreate(byCode, byCode ? 0 : sTb->port, sTb->battle, sTb->time, sTb->speed, sTb->roll, sTb->delay + 1);
    Port_LobbyView(&sTbLv);
    Tb_LobbyOpen();
}

/* The owner's rules, kept for the next lobby when they change (they were Create Room's choices before 0.1.39). */
static void Tb_LobbyKeepRules(void) {
    PortLobbyView *v = &sTbLv;

    if (!v->owner || v->state != 2) {
        return;
    }
    if (v->battle != sTb->battle || v->time != sTb->time || v->speed != sTb->speed || v->rollback != sTb->roll || v->delay - 1 != sTb->delay) {
        sTb->battle = v->battle;
        sTb->time = v->time;
        sTb->speed = v->speed;
        sTb->roll = v->rollback;
        sTb->delay = v->delay - 1;
        Tb_SaveChoices();
    }
}

/* The buttons on the right, by place (0 top left, 1 top right, 2 bottom left, 3 bottom right): LB_ACT_, 0 none. The
   owner has Start, Ready and Chat, and Bracket beside Chat while a tournament has one; a member Ready and Chat, and
   Bracket across the bottom row. */
static s32 Tb_LobbyAct(s32 k) {
    static const s32 own[4] = {LB_ACT_START, LB_ACT_READY, LB_ACT_CHAT, LB_ACT_BRACKET};
    static const s32 member[4] = {LB_ACT_READY, LB_ACT_CHAT, LB_ACT_BRACKET, 0}; /* (leaving: triangle, with its yes / no) */
    static const s32 ownTour[4] = {LB_ACT_START, LB_ACT_CHAT, LB_ACT_BRACKET, 0}; /* (Tournament: no Ready, the places say who plays) */
    static const s32 memberTour[4] = {LB_ACT_CHAT, LB_ACT_BRACKET, 0, 0};
    s32 act = sTbLv.mode ? (sTbLv.owner ? ownTour[k & 3] : memberTour[k & 3]) : sTbLv.owner ? own[k & 3] : member[k & 3];

    return act == LB_ACT_BRACKET && sTbLv.tour == 0 ? 0 : act;
}

static char *Tb_LobbyActName(s32 act) {
    PortLobbyView *v = &sTbLv;

    switch (act) {
    case LB_ACT_START:
        if (v->phase) {
            return "Match On";
        }
        if (v->mode) {
            return v->tour == 1 ? "Start Next Match" : v->tour == 2 ? "New Tournament" : "Start Tournament";
        }
        return "Start Match";
    case LB_ACT_BRACKET:
        return "Bracket";
    case LB_ACT_READY:
        return v->me >= 0 && v->ready[v->me] ? "Not Ready" : "Ready";
    case LB_ACT_CHAT:
        return "Chat";
    case LB_ACT_LEAVE:
        return v->owner ? "Close Lobby" : "Leave Lobby";
    }
    return "";
}

/* A tournament's next match can begin: there is one, and neither of its two is away (a held place). */
static s32 Tb_TourNextReady(void) {
    PortLobbyView *v = &sTbLv;
    s32 m = v->tourCur;

    return m >= 0 && v->tourChoose < 0 && v->tourA[m] >= 0 && v->tourB[m] >= 0 && v->tourDrop[v->tourA[m]] == 0 && v->tourDrop[v->tourB[m]] == 0;
}

static s32 Tb_LobbyCanStart(void) {
    PortLobbyView *v = &sTbLv;

    if (!v->owner || v->phase) {
        return 0;
    }
    if (v->mode) { /* a tournament: its next match; or a new one, of those in the player places */
        return v->tour == 1 ? Tb_TourNextReady() : v->entrantCount >= 2;
    }
    return v->taken[0] && v->taken[1];
}

static void Tb_BracketOpen(void);
static void Tb_LobbyStart(void) {
    PortLobbyView *v = &sTbLv;

    if (Tb_LobbyCanStart()) {
        Snd_PlaySe(1, 1);
        Port_LobbyDo(v->mode && v->tour != 1 ? LOBBY_TOUR_NEW : LOBBY_START, 0, 0);
    } else {
        Snd_PlaySe(1, 2);
        Tb_Note(v->phase ? "A MATCH IS ON ALREADY"
                : !v->mode ? "TWO PLAYERS ARE NEEDED: ONE IN 1P, ONE IN 2P"
                : v->tour == 1 ? (v->tourChoose >= 0 ? "CHOOSE THE WINNER OF THE DISPUTED MATCH ON THE BRACKET" : v->tourCur >= 0 ? "WAITING FOR A PLAYER WHO LOST THE CONNECTION" : "NO MATCH LEFT TO PLAY")
                               : "PUT AT LEAST TWO PLAYERS IN THE PLAYER PLACES");
    }
}

static void Tb_LobbyAction(s32 act) {
    PortLobbyView *v = &sTbLv;

    switch (act) {
    case LB_ACT_START:
        Tb_LobbyStart();
        break;
    case LB_ACT_READY:
        if (v->me >= 0) {
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_READY, v->ready[v->me] ? 0 : 1, 0);
        }
        break;
    case LB_ACT_CHAT:
        Snd_PlaySe(1, 1);
        sTb->lbChat = 1;
        sTb->chatLen = 0;
        sTb->chat[0] = 0;
        sTb->keyRow = 0;
        sTb->keyCol = 0;
        sTb->typing = 1;
        Port_TextMode(1);
        break;
    case LB_ACT_BRACKET:
        Snd_PlaySe(1, 1);
        Tb_BracketOpen();
        break;
    case LB_ACT_LEAVE:
        Snd_PlaySe(1, 0);
        sTb->lbPop = LB_POP_LEAVE;
        sTb->lbPopT = 0;
        sTb->lbPopClose = 0;
        sTb->lbPopCur = 1; /* (on No) */
        break;
    }
}

/* What the chat's keypad types: the name keypad's letters, and from the PC keyboard any plain character but the
   one that starts a tag of the game's text box. */
static void Tb_ChatAdd(s32 c, s32 any) {
    if (sTb->chatLen < TB_CHAT_MAX && (any ? c >= 32 && c < 127 && c != '<' && c != '>' : Tb_NameKey(c))) {
        sTb->chat[sTb->chatLen++] = (char)c;
        sTb->chat[sTb->chatLen] = 0;
        Snd_PlaySe(1, 0);
    }
}

static void Tb_ChatClose(void) {
    sTb->lbChat = 0;
    sTb->typing = 0;
    Port_TextMode(0);
}

static void Tb_ChatUpdate(void) {
    Pad *pad = &gPad[0];
    s32 c;
    s32 done = 0;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(1, "Delete");
    Ps_Prompt(7, "Send");
    Ps_Prompt(2, "Cancel");
    while ((c = Port_TextRead()) != 0) {
        if (c == 13) {
            done = 1;
        } else if (c == 27) {
            done = -1;
            break;
        } else if (c == 8) {
            if (sTb->chatLen > 0) {
                sTb->chat[--sTb->chatLen] = 0;
                Snd_PlaySe(1, 2);
            }
        } else {
            Tb_ChatAdd(c, 1);
        }
    }
    if (!done) {
        c = Tb_PadUpdate(NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        if (c > 0) {
            Tb_ChatAdd(c, 0);
        } else if (c == -TB_KEY_SPACE) {
            Tb_ChatAdd(' ', 0);
        } else if (c == -TB_KEY_CASE) {
            sTb->lower = !sTb->lower;
            Snd_PlaySe(1, 0);
        } else if (c == -TB_KEY_DELETE || (pad->gamePressed & PADG_SQUARE)) {
            if (sTb->chatLen > 0) {
                sTb->chat[--sTb->chatLen] = 0;
                Snd_PlaySe(1, 2);
            }
        } else if (c == -TB_KEY_OK || (pad->gamePressed & PADG_START)) {
            done = 1;
        } else if (pad->gamePressed & PADG_TRIANGLE) {
            done = -1;
        }
    }
    if (done == 1) {
        while (sTb->chatLen > 0 && sTb->chat[sTb->chatLen - 1] == ' ') {
            sTb->chat[--sTb->chatLen] = 0;
        }
        if (sTb->chatLen > 0) {
            Port_LobbySay(sTb->chat);
        }
        Snd_PlaySe(1, 1);
        Tb_ChatClose();
    } else if (done == -1) {
        Snd_PlaySe(1, 2);
        Tb_ChatClose();
    }
}

/* The owner's window over a place: Move, Remove from the Lobby (not for the owner's own place), Back. */
/* ---- (this modded copy, 18 Nov 2026) the lobby as the user's approved mockup ("make it exactly like this", BGMI style)
 * Desktop\dragon ball z\Lobby mockup (BGMI style).png: the code at the top left, LEAVE at the top right, who watches
 * down the left, the two players standing in 3D in the middle (their names and the leader's crown over them), round
 * MIC / SPEAKER / INVITE / RANKING buttons and the chat at the lower left, the map card, the rules, Change Fighter,
 * the online friends and a big START down the right. Every button takes the controller (the arrows go to the
 * nearest button that way, cross presses it) and the mouse (pointing selects, a click presses). The rules, the
 * stage and the fighter are changed in the rules window (the page's old right side, over the page).
 * The mockup's 1280 x 720 places are spread over the whole window (its left and right edges), as the mockup was
 * drawn for a 16:9 screen. */
#include "../../port/src/gs/net_friends.h" /* (the online friends: plain C, no pointers in its view) */
extern s32 Mm_PairIsOpen(void);
extern void Mm_PairOpen(void);
extern void Mm_PairClose(void);
extern void Mm_PairUpdate(s32 want0, s32 want1, s32 filesFree);
extern void Mm_PairDrawFrac(f32 x, f32 feet, f32 h, s32 *ready0, s32 *ready1);
extern int Port_MenuPointerPoll(void);
extern f32 cosf(f32 x); /* (the C library's: no math.h in the game's files) */
extern f32 sinf(f32 x);
extern f32 sqrtf(f32 x);
extern int Port_MenuPointerX(void);
extern int Port_MenuPointerY(void);
extern int PortVoice_Mode(void);
extern int PortVoice_SpeakerOn(void);
extern void PortVoice_ModeSet(int mode);
extern void PortVoice_SpeakerSet(int on);
extern int Port_NetSession(void);

enum {
    LBI_COPY, LBI_LEAVE, LBI_P1, LBI_P2, LBI_W0, LBI_MIC = LBI_W0 + 6, LBI_SPK, LBI_INVITE, LBI_RANK, LBI_QUICK, LBI_CHAT,
    LBI_MAP, LBI_RULES, LBI_FIGHTER, LBI_FRIENDS, LBI_START,
    LBI_MICT, LBI_SPKT, LBI_DAILY, LBI_TOURN, LBI_HISTORY, LBI_COSTUME, /* (18 Nov 2026: the new design's) */ LBI_COUNT
};
/* the boxes (1280 x 720 pixels): 18 Nov 2026, the user's new design (Super-Characters/lobby-design-18Nov/design.png,
   1672 x 941; its places x 0.7656) */
static const s16 kLbBox[LBI_COUNT][4] = {
    {271, 45, 344, 73},     /* COPY */
    {1174, 16, 1264, 45},   /* LEAVE / CLOSE */
    {373, 100, 559, 147},   /* player 1's name plate */
    {717, 100, 900, 147},   /* player 2's */
    {29, 134, 191, 169}, {29, 175, 191, 210}, {29, 216, 191, 251}, {29, 257, 191, 292}, {29, 298, 191, 333}, {29, 339, 191, 374},
    {37, 437, 93, 492},     /* MIC (round) */
    {106, 437, 162, 492},   /* SPEAKER */
    {176, 437, 232, 492},   /* INVITE */
    {245, 437, 301, 492},   /* RANKING */
    {314, 437, 370, 492},   /* QUICK CHAT */
    {17, 525, 357, 687},    /* the chat */
    {991, 90, 1264, 243},   /* the map card */
    {991, 253, 1264, 393},  /* the rules */
    {991, 403, 1264, 439},  /* CHANGE FIGHTER */
    {991, 447, 1264, 553},  /* the online friends */
    {981, 570, 1270, 689},  /* START */
    {1095, 54, 1169, 81},   /* the microphone, at the top */
    {1175, 54, 1252, 81},   /* the speaker */
    {595, 582, 682, 681},   /* DAILY CHALLENGE */
    {684, 582, 771, 681},   /* TOURNAMENT */
    {774, 582, 860, 681},   /* MATCH HISTORY */
    {864, 582, 951, 681},   /* COSTUME / AURA */
};
#define LB_SQUAD_X1 475.0f  /* player 1's feet across (player 2: 1280 - this) */
#define LB_SQUAD_FEET 505.0f
#define LB_SQUAD_H 330.0f
static s32 sLb3d[2];               /* a side's model stands (its picture is not drawn) */
static PortFriendsView sLbFriends; /* (read twice a second) */

static f32 Lb_X(f32 px) { /* the mockup's x over the whole window */
    f32 l = Ps_Left();

    return l + px * (512.0f - 2.0f * l) / 1280.0f;
}

static f32 Lb_Y(f32 py) {
    return py * 448.0f / 720.0f;
}

static void Lb_Box(s32 it, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    *x0 = Lb_X((f32)kLbBox[it][0]);
    *y0 = Lb_Y((f32)kLbBox[it][1]);
    *x1 = Lb_X((f32)kLbBox[it][2]);
    *y1 = Lb_Y((f32)kLbBox[it][3]);
}

/* The place a box is about (the players' plates, the watchers' rows), -1 none. */
static s32 Lb_Place(s32 it) {
    if (it == LBI_P1) {
        return 0;
    }
    if (it == LBI_P2) {
        return 1;
    }
    if (it >= LBI_W0 && it < LBI_W0 + 6) {
        return 2 + (it - LBI_W0);
    }
    return -1;
}

/* The button under the mouse, -1 none (the pointer's game pixels to the page's units). */
static s32 Lb_Hit(void) {
    s32 px = Port_MenuPointerX();
    s32 py = Port_MenuPointerY();
    f32 ax = Ps_X(0.0f);
    f32 bx = Ps_X(512.0f);
    f32 ay = Ps_Y(0.0f);
    f32 by = Ps_Y(448.0f);
    f32 x;
    f32 y;
    s32 it;

    if (px < 0 || bx - ax < 1.0f || by - ay < 1.0f) {
        return -1;
    }
    x = ((f32)px - ax) * 512.0f / (bx - ax);
    y = ((f32)py - ay) * 448.0f / (by - ay);
    for (it = 0; it < LBI_COUNT; it++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        Lb_Box(it, &x0, &y0, &x1, &y1);
        if (x >= x0 && x <= x1 && y >= y0 && y <= y1) {
            return it;
        }
    }
    return -1;
}

/* The nearest button the way the arrow points (dx, dy: -1, 0 or 1), the same one if none. */
static s32 Lb_Nav(s32 from, s32 dx, s32 dy) {
    f32 ax0;
    f32 ay0;
    f32 ax1;
    f32 ay1;
    f32 cx;
    f32 cy;
    f32 best = 1.0e9f;
    s32 pick = from;
    s32 it;

    Lb_Box(from, &ax0, &ay0, &ax1, &ay1);
    cx = (ax0 + ax1) * 0.5f;
    cy = (ay0 + ay1) * 0.5f;
    for (it = 0; it < LBI_COUNT; it++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        f32 ox;
        f32 oy;
        f32 along;
        f32 aside;
        f32 score;

        if (it == from) {
            continue;
        }
        Lb_Box(it, &x0, &y0, &x1, &y1);
        ox = (x0 + x1) * 0.5f - cx;
        oy = (y0 + y1) * 0.5f - cy;
        along = dx != 0 ? ox * (f32)dx : oy * (f32)dy;
        aside = dx != 0 ? oy : ox;
        if (along < 4.0f) {
            continue; /* (not that way) */
        }
        if (aside < 0.0f) {
            aside = -aside;
        }
        score = along + aside * 2.5f;
        if (score < best) {
            best = score;
            pick = it;
        }
    }
    return pick;
}

/* The button START is: the owner's START (or the bracket), a member's READY. */
static s32 Lb_StartAct(void) {
    s32 k;

    for (k = 0; k < 4; k++) {
        s32 act = Tb_LobbyAct(k);

        if (act == LB_ACT_START || act == LB_ACT_READY || act == LB_ACT_BRACKET) {
            return act;
        }
    }
    return 0;
}

static void Lb_PickOpen(s32 kind);
static s32 Lb_Pointer(f32 *x, f32 *y);
/* (18 Nov 2026, BGMI's quick messages) one press, a line of chat to everyone */
#define LB_QUICK_N 8
static char *const kLbQuick[LB_QUICK_N] = {"Good luck!", "GG", "Rematch?", "Ready!", "Nice!", "Let's go!", "Wait for me", "Change the map?"};

static void Lb_QuickBox(s32 i, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    f32 cx = (i % 2) == 0 ? 382.0f : 478.0f;
    f32 cy = 569.0f + 28.5f * (f32)(i / 2);

    *x0 = Lb_X(cx);
    *x1 = Lb_X(cx + 92.0f);
    *y0 = Lb_Y(cy);
    *y1 = Lb_Y(cy + 24.0f);
}

/* The leader's START: a countdown of three seconds, said in the chat to everyone, then the match. */
static void Lb_CountStart(void) {
    sTb->lbCount = 181;
    Port_LobbySay("Match starting in 3...");
    Snd_PlaySe(1, 1);
}

static void Lb_RulesOpen(s32 row) {
    sTb->lbRules = 1;
    sTb->lbCol = 1;
    sTb->lbRight = row;
    Snd_PlaySe(1, 1);
}

static void Lb_Press(s32 it, s32 own) {
    PortLobbyView *v = &sTbLv;
    s32 i = Lb_Place(it);

    if (i >= 0) {
        if (sTb->lbPicked >= 0) {
            if (i != sTb->lbPicked && own) {
                Snd_PlaySe(1, 1);
                Port_LobbyDo(LOBBY_MOVE, sTb->lbPicked, i);
            } else {
                Snd_PlaySe(1, 2);
            }
            sTb->lbPicked = -1;
        } else if (own && v->taken[i]) {
            Snd_PlaySe(1, 1);
            sTb->lbPop = LB_POP_MEMBER;
            sTb->lbPopT = 0;
            sTb->lbPopClose = 0;
            sTb->lbPopPlace = i;
            sTb->lbPopCur = 0;
        } else if (v->taken[i] && i != v->me) { /* (anyone: Add Friend on another player) */
            Snd_PlaySe(1, 1);
            sTb->lbPop = LB_POP_MEMBER;
            sTb->lbPopT = 0;
            sTb->lbPopClose = 0;
            sTb->lbPopPlace = i;
            sTb->lbPopCur = 0;
        } else if (!v->taken[i]) {
            Snd_PlaySe(1, 1);
            PortFriends_Show(0);
            Tb_Note("INVITE: PRESS INVITE NEXT TO AN ONLINE FRIEND (THE FRIENDS WINDOW)");
        } else if (v->owner && v->phase) {
            Snd_PlaySe(1, 2);
            Tb_Note("NOT DURING A MATCH: THE PLACES CHANGE BETWEEN MATCHES");
        } else {
            Snd_PlaySe(1, 2);
            Tb_Note("THE LEADER CHOOSES WHO PLAYS");
        }
        return;
    }
    switch (it) {
    case LBI_COPY:
        if (v->code[0] != 0) {
            PortTbo_Copy(v->code);
            Snd_PlaySe(1, 1);
            Tb_Note("COPIED: PASTE THE CODE TO THE OTHERS");
        } else if (v->owner && v->port > 0 && Tb_HostAddr(v->port)[0] != 0) {
            PortTbo_Copy(Tb_HostAddr(v->port));
            Snd_PlaySe(1, 1);
            Tb_Note("COPIED: PASTE THE ADDRESS TO THE OTHERS");
        } else {
            Snd_PlaySe(1, 2);
        }
        break;
    case LBI_LEAVE:
        Tb_LobbyAction(LB_ACT_LEAVE);
        break;
    case LBI_MIC: { /* on, then push to talk (hold V), then off */
        s32 m = PortVoice_Mode();

        PortVoice_ModeSet(m == 1 ? 2 : m == 2 ? 0 : 1);
        Snd_PlaySe(1, 0);
        break;
    }
    case LBI_SPK:
        PortVoice_SpeakerSet(!PortVoice_SpeakerOn());
        Snd_PlaySe(1, 0);
        break;
    case LBI_INVITE:
    case LBI_FRIENDS:
        Snd_PlaySe(1, 1);
        PortFriends_Show(0);
        Tb_Note("FRIENDS: PRESS INVITE NEXT TO AN ONLINE FRIEND");
        break;
    case LBI_RANK:
        Snd_PlaySe(1, 1);
        PortFriends_Show(3);
        Tb_Note("RANKING: THE LEADERBOARD OF RANKED MATCHES");
        break;
    case LBI_QUICK:
        Snd_PlaySe(1, 1);
        sTb->lbQuick = 1;
        sTb->lbQuickCur = 0;
        break;
    case LBI_CHAT:
        Tb_LobbyAction(LB_ACT_CHAT);
        break;
    case LBI_MAP:
        if (own) {
            Lb_PickOpen(2);
        } else {
            Snd_PlaySe(1, 2);
            Tb_Note("THE LEADER PICKS THE MAP");
        }
        break;
    case LBI_RULES:
        Lb_RulesOpen(own ? 0 : LB_MINE);
        break;
    case LBI_FIGHTER:
        Lb_PickOpen(1);
        break;
    case LBI_START:
        if (Lb_StartAct() == LB_ACT_START && !Tb_LobbyCanStart()) {
            Snd_PlaySe(1, 2);
            Tb_Note("WAITING FOR BOTH PLAYERS");
        } else if (Lb_StartAct() == LB_ACT_START) {
            Lb_CountStart();
        } else if (Lb_StartAct() != 0) {
            Tb_LobbyAction(Lb_StartAct());
        }
        break;
    case LBI_MICT: { /* (the top's: as the round ones) */
        s32 m = PortVoice_Mode();

        PortVoice_ModeSet(m == 1 ? 2 : m == 2 ? 0 : 1);
        Snd_PlaySe(1, 0);
        break;
    }
    case LBI_SPKT:
        PortVoice_SpeakerSet(!PortVoice_SpeakerOn());
        Snd_PlaySe(1, 0);
        break;
    case LBI_DAILY:
        Snd_PlaySe(1, 2);
        Tb_Note("DAILY CHALLENGES: COMING SOON");
        break;
    case LBI_TOURN:
        if (own && sTbLv.phase == 0 && sTbLv.tour != 1) {
            Port_LobbyDo(LOBBY_RULE, LOBBY_RULE_MODE, 1);
            Snd_PlaySe(1, 1);
            Tb_Note(sTbLv.mode ? "BACK TO A VERSUS MATCH" : "TOURNAMENT: 2 TO 8 PLAYERS, THE LEADER STARTS IT");
        } else {
            Snd_PlaySe(1, 2);
            Tb_Note("THE LEADER CHOOSES TOURNAMENT OR VERSUS");
        }
        break;
    case LBI_HISTORY:
        Snd_PlaySe(1, 1);
        PortFriends_Show(1);
        Tb_Note("MATCH HISTORY: THE PLAYERS YOU MET");
        break;
    case LBI_COSTUME:
        Lb_PickOpen(1);
        Tb_Note("COSTUMES AND AURAS: AT THE FIGHT'S CHARACTER SELECT");
        break;
    }
}

/* The page's own input (no window over it). */
static void Lb_Update(s32 live, s32 own) {
    Pad *pad = &gPad[0];
    PortLobbyView *v = &sTbLv;
    s32 ev = Port_MenuPointerPoll();
    s32 hit = Lb_Hit();
    s32 f = sTb->lbFocus;

    if (sTb->lbPicked >= 0) {
        Ps_Prompt(0, "Move Here");
        Ps_Prompt(2, "Cancel");
    }
    if (!live) {
        return;
    }
    if (sTb->lbCount > 0) { /* the countdown: triangle or a right click calls it off */
        if ((pad->gamePressed & PADG_TRIANGLE) || (ev & 4) || v->phase != 0 || !Tb_LobbyCanStart()) {
            sTb->lbCount = 0;
            Port_LobbySay("Start called off");
            Snd_PlaySe(1, 2);
            return;
        }
        sTb->lbCount--;
        if (sTb->lbCount == 120) {
            Port_LobbySay("2...");
        } else if (sTb->lbCount == 60) {
            Port_LobbySay("1...");
        } else if (sTb->lbCount == 0) {
            Tb_LobbyAction(LB_ACT_START);
        }
        return;
    }
    if (sTb->lbQuick) { /* the quick messages: up / down / cross, or a click; triangle, a right click back */
        s32 q = sTb->lbQuickCur;
        s32 i;
        f32 mx;
        f32 my;

        if (Lb_Pointer(&mx, &my)) {
            for (i = 0; i < LB_QUICK_N; i++) {
                f32 x0;
                f32 y0;
                f32 x1;
                f32 y1;

                Lb_QuickBox(i, &x0, &y0, &x1, &y1);
                if (mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                    if (ev & 1) {
                        q = i;
                    }
                    if (ev & 2) {
                        Port_LobbySay(kLbQuick[i]);
                        Snd_PlaySe(1, 1);
                        sTb->lbQuick = 0;
                        return;
                    }
                }
            }
        }
        if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
            q = (q + 1) % LB_QUICK_N;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
            q = (q + LB_QUICK_N - 1) % LB_QUICK_N;
            Snd_PlaySe(1, 0);
        }
        sTb->lbQuickCur = q;
        if (pad->gamePressed & PADG_CROSS) {
            Port_LobbySay(kLbQuick[q]);
            Snd_PlaySe(1, 1);
            sTb->lbQuick = 0;
        } else if ((pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) || (ev & 4)) {
            Snd_PlaySe(1, 2);
            sTb->lbQuick = 0;
        }
        return;
    }
    { /* (18 Nov 2026: the quick chat is always on the page: a click on one of its lines sends it) */
        f32 mx;
        f32 my;
        s32 i;

        if ((ev & 2) && Lb_Pointer(&mx, &my)) {
            for (i = 0; i < LB_QUICK_N; i++) {
                f32 qx0;
                f32 qy0;
                f32 qx1;
                f32 qy1;

                Lb_QuickBox(i, &qx0, &qy0, &qx1, &qy1);
                if (mx >= qx0 && mx <= qx1 && my >= qy0 && my <= qy1) {
                    Port_LobbySay(kLbQuick[i]);
                    Snd_PlaySe(1, 1);
                    return;
                }
            }
        }
    }
    if (f < 0 || f >= LBI_COUNT) {
        f = LBI_START;
    }
    if ((ev & 1) && hit >= 0 && hit != f) { /* pointing selects */
        f = hit;
        Snd_PlaySe(1, 0);
    }
    if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
        f = Lb_Nav(f, 0, -1);
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
        f = Lb_Nav(f, 0, 1);
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
        f = Lb_Nav(f, -1, 0);
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
        f = Lb_Nav(f, 1, 0);
        Snd_PlaySe(1, 0);
    }
    sTb->lbFocus = f;
    if ((ev & 2) && hit >= 0) { /* a click presses */
        sTb->lbFocus = hit;
        Lb_Press(hit, own);
    } else if (pad->gamePressed & PADG_CROSS) {
        Lb_Press(f, own);
    } else if ((pad->gamePressed & PADG_SQUARE) && sTb->lbPicked < 0) {
        Lb_Press(LBI_COPY, own);
    } else if ((pad->gamePressed & PADG_START) && v->owner && sTb->lbPicked < 0) {
        if (Tb_LobbyCanStart()) {
            Lb_CountStart();
        } else {
            Tb_LobbyStart();
        }
    } else if ((pad->gamePressed & PADG_TRIANGLE) || (ev & 4)) {
        if (sTb->lbPicked >= 0) {
            Snd_PlaySe(1, 2);
            sTb->lbPicked = -1;
        } else if (pad->gamePressed & PADG_TRIANGLE) {
            Tb_LobbyAction(LB_ACT_LEAVE);
        }
    }
}

/* An ellipse (the platforms the players stand on). */
static void Lb_Ellipse(f32 cx, f32 cy, f32 rx, f32 ry, u32 mid, u32 edge) {
    s32 k;

    for (k = 0; k < 32; k++) {
        f32 a0 = (f32)k * 6.2831853f / 32.0f;
        f32 a1 = (f32)(k + 1) * 6.2831853f / 32.0f;

        Ps_Quad(cx, cy, cx, cy, cx + cosf(a0) * rx, cy + sinf(a0) * ry, cx + cosf(a1) * rx, cy + sinf(a1) * ry, mid, mid, edge, edge);
    }
}

/* The cursor's mark behind a button. */
static void Lb_Focus(s32 it) {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;

    if (sTb->lbFocus != it || sTb->lbRules || sTb->lbPick || sTb->lbQuick || sTb->lbPop != 0 || sTb->lbChat) {
        return;
    }
    Lb_Box(it, &x0, &y0, &x1, &y1);
    if (it >= LBI_MIC && it <= LBI_QUICK) { /* the round buttons: a ring */
        Ps_Disc((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, (y1 - y0) * 0.5f + 3.5f, Ps_Rgba(0xFF, 0xD2, 0x3C, 0x80), Ps_Rgba(0xFF, 0xB0, 0x20, 0x80));
    } else if (it == LBI_COPY || it == LBI_MICT || it == LBI_SPKT) { /* the pill-shaped ones: a pill */
        Ps_Pill(TBO_KIT_SEL, x0 - 3.0f, y0 - 3.0f, x1 + 3.0f, y1 + 3.0f, 0x80);
    } else {
        /* 9 Dec 2026 (the user: "when I hover, the outline is circular when the box is rectangle"): the gold pill's
           round ends stood out past every rectangular box (START, the places, the panels, the tiles). A frame of the
           box's own shape instead: a soft gold band around it and a bright line at its edge. */
        f32 o = 3.0f;
        f32 t = 1.4f;
        u32 soft = Ps_Rgba(0xFF, 0xC8, 0x30, 0x30);
        u32 line = Ps_Rgba(0xFF, 0xD8, 0x50, 0x80);

        Ps_Rect(x0 - o, y0 - o, x1 + o, y0, soft, soft);
        Ps_Rect(x0 - o, y1, x1 + o, y1 + o, soft, soft);
        Ps_Rect(x0 - o, y0, x0, y1, soft, soft);
        Ps_Rect(x1, y0, x1 + o, y1, soft, soft);
        Ps_Rect(x0 - o, y0 - o, x1 + o, y0 - o + t, line, line);
        Ps_Rect(x0 - o, y1 + o - t, x1 + o, y1 + o, line, line);
        Ps_Rect(x0 - o, y0 - o + t, x0 - o + t, y1 + o - t, line, line);
        Ps_Rect(x1 + o - t, y0 - o + t, x1 + o, y1 + o - t, line, line);
    }
}

/* The players standing: in 3D when the models are in (src/menu/port_modmgr.c), their pictures until then. */
static void Lb_Squad(void) {
    PortLobbyView *v = &sTbLv;
    s32 want[2];
    s32 k;
    s32 on = Port_Setting("lobby_3d", 1) != 0 && v->state == 2 && !Port_NetSession() && sTb->mode == TB_LOBBY && !sTb->leaving;

    sLb3d[0] = 0;
    sLb3d[1] = 0;
    for (k = 0; k < 2; k++) { /* the platforms */
        f32 cx = Lb_X(k == 0 ? LB_SQUAD_X1 : 1280.0f - LB_SQUAD_X1);

        Lb_Ellipse(cx, Lb_Y(LB_SQUAD_FEET), Lb_X(640.0f + 118.0f) - Lb_X(640.0f), Lb_Y(26.0f), Ps_Rgba(0x60, 0xC8, 0xFF, 0x30), Ps_Rgba(0xA0, 0xF0, 0xFF, 0x60));
    }
    if (on && !Mm_PairIsOpen()) {
        Mm_PairOpen();
    } else if (!on && Mm_PairIsOpen()) {
        Mm_PairClose();
    }
    if (on) {
        for (k = 0; k < 2; k++) {
            want[k] = v->taken[k] && v->fighter[k] > 0 ? (v->fighter[k] - 1) * 4 : -1;
        }
        Mm_PairUpdate(want[0], want[1], 1);
        Mm_PairDrawFrac(Ps_X(Lb_X(LB_SQUAD_X1)) / 512.0f, Ps_Y(Lb_Y(LB_SQUAD_FEET)) / 448.0f,
                        (Ps_Y(Lb_Y(LB_SQUAD_FEET)) - Ps_Y(Lb_Y(LB_SQUAD_FEET - LB_SQUAD_H))) / 448.0f, &sLb3d[0], &sLb3d[1]);
    }
    for (k = 0; k < 2; k++) { /* (their pictures meanwhile, as the character select's) */
        if (!sLb3d[k] && v->taken[k] && v->fighter[k] > 0) {
            f32 cx = Lb_X(k == 0 ? LB_SQUAD_X1 : 1280.0f - LB_SQUAD_X1);
            f32 h = Lb_Y(LB_SQUAD_H);
            f32 w = h * 0.5f * 0.857f;
            f32 feet = Lb_Y(LB_SQUAD_FEET + 6.0f);

            Ps_Sprite(TBO_FIGHTER_BASE + v->fighter[k] - 1, cx - w * 0.5f, feet - h, cx + w * 0.5f, feet, k == 0 ? 0.0f : 1.0f, 0.0f, k == 0 ? 1.0f : 0.0f, 1.0f, PS_PLAIN, 0x80);
        }
    }
}

/* 18 Nov 2026: the lobby redrawn after the user's new design (Super-Characters/lobby-design-18Nov/design.png, made
   with an image AI; its pieces in tbo/ui/lb2_*.png, made by Super-Characters/tools/lobby_art.py): glass panels on
   the Kame House sunset, the rank / record / region bar at the top, name plates with a badge and READY over the two
   fighters, a VS between them, the quick chat always open beside the chat, four tiles (daily challenge, tournament,
   match history, costume) and a gold START with dragon balls. The words are the game's (Lb_DrawText). */
static void Lb_Pic(s32 id, f32 x0, f32 y0, f32 x1, f32 y1, s32 alpha) {
    Ps_Sprite(id, Lb_X(x0), Lb_Y(y0), Lb_X(x1), Lb_Y(y1), 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, alpha);
}

static void Lb_BoxPic(s32 it, s32 id, s32 alpha) {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;

    Lb_Box(it, &x0, &y0, &x1, &y1);
    Ps_Sprite(id, x0, y0, x1, y1, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, alpha);
}

static void Lb_Bar(f32 x0, f32 y0, f32 x1, f32 y1, u32 c) {
    Ps_Quad(Lb_X(x0), Lb_Y(y0), Lb_X(x1), Lb_Y(y0), Lb_X(x0), Lb_Y(y1), Lb_X(x1), Lb_Y(y1), c, c, c, c);
}

/* the strength bars of a connection, low to high */
static void Lb_Signal(f32 x, f32 y1) {
    s32 k;
    u32 c = Ps_Rgba(0x40, 0xE8, 0x80, 0x80);

    for (k = 0; k < 4; k++) {
        Lb_Bar(x + 5.0f * (f32)k, y1 - 4.0f - 3.5f * (f32)k, x + 5.0f * (f32)k + 3.0f, y1, c);
    }
}

int gPortLobbyPageShown; /* (read by port/src/gs/ui.cpp: the old mic badge is not drawn over this page) */

/* A Dragon Ball that floats and shines (cx, cy, r: the mockup's pixels): its glow breathing behind it, a shadow
   under it, a light sliding over its top and a star of light now and then. */
static u32 sLbTick;
static void Lb_Ball(f32 cx, f32 cy, f32 r, s32 pic, f32 power, f32 t) {
    f32 bob = 1.8f * sinf(t * 2.4f);
    f32 pulse = 0.5f + 0.5f * sinf(t * 4.2f);
    f32 spark = sinf(t * 1.7f);
    f32 rx = Lb_X(cx + r) - Lb_X(cx);
    f32 ry = Lb_Y(cy + r) - Lb_Y(cy);
    f32 sx;
    f32 sy;
    f32 sl;

    Ps_Disc(Lb_X(cx), Lb_Y(cy + bob), ry * (1.45f + 0.25f * pulse), Ps_Rgba(0xFF, 0xD0, 0x50, (s32)((0x30 + 0x38 * pulse) * power)), Ps_Rgba(0xFF, 0x80, 0x10, 0x00));
    Lb_Ellipse(Lb_X(cx), Lb_Y(cy + r + 3.0f), rx * 0.75f, ry * 0.16f, Ps_Rgba(0x40, 0x18, 0x00, 0x40), Ps_Rgba(0x40, 0x18, 0x00, 0x00));
    Ps_Sprite(pic, Lb_X(cx - r), Lb_Y(cy - r + bob), Lb_X(cx + r), Lb_Y(cy + r + bob), 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
    Ps_Disc(Lb_X(cx - r * 0.34f + r * 0.12f * sinf(t * 1.3f)), Lb_Y(cy - r * 0.42f + bob), ry * 0.22f, Ps_Rgba(0xFF, 0xFF, 0xF0, (s32)(0x50 * power)), Ps_Rgba(0xFF, 0xFF, 0xF0, 0x00));
    if (spark > 0.6f) { /* the twinkle */
        u32 c = Ps_Rgba(0xFF, 0xFF, 0xE0, (s32)(0x80 * power * (spark - 0.6f) / 0.4f));

        sx = Lb_X(cx + r * 0.55f);
        sy = Lb_Y(cy - r * 0.55f + bob);
        sl = ry * 0.6f * (spark - 0.6f) / 0.4f;
        Ps_Quad(sx - sl, sy - 0.5f, sx + sl, sy - 0.5f, sx - sl, sy + 0.5f, sx + sl, sy + 0.5f, c, c, c, c);
        Ps_Quad(sx - 0.5f, sy - sl, sx + 0.5f, sy - sl, sx - 0.5f, sy + sl, sx + 0.5f, sy + sl, c, c, c, c);
    }
}

static void Lb_Draw(void) {
    PortLobbyView *v = &sTbLv;
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    s32 it;
    s32 i;

    gPortLobbyPageShown = 4;
    Lb_Squad();
    /* the top left: the logo, the arena's name, the code, COPY */
    Ps_Panel(TBO_LB2_TOPBAR, Lb_X(8.0f), Lb_Y(6.0f), Lb_X(352.0f), Lb_Y(78.0f), 0x58);
    Lb_Pic(TBO_LB2_LOGO, 12.0f, 6.0f, 80.0f, 74.0f, 0x80);
    Lb_Focus(LBI_COPY);
    Lb_BoxPic(LBI_COPY, TBO_LB2_COPY, 0x80);
    /* the top bar: rank, record, region */
    Ps_Panel(TBO_LB2_TOPBAR, Lb_X(362.0f), Lb_Y(8.0f), Lb_X(858.0f), Lb_Y(66.0f), 0x80);
    Lb_Pic(TBO_LB2_EMBLEM, 384.0f, 13.0f, 430.0f, 59.0f, 0x80);
    Lb_Bar(553.0f, 20.0f, 554.5f, 54.0f, Ps_Rgba(0x9C, 0xB4, 0xE8, 0x50));
    Lb_Bar(690.0f, 20.0f, 691.5f, 54.0f, Ps_Rgba(0x9C, 0xB4, 0xE8, 0x50));
    Lb_Pic(TBO_LB2_I_GLOBE, 717.0f, 18.0f, 748.0f, 50.0f, 0x80);
    Lb_Signal(822.0f, 34.0f);
    /* LEAVE or CLOSE, and the microphone and the speaker */
    Lb_Focus(LBI_LEAVE);
    Lb_BoxPic(LBI_LEAVE, v->owner ? TBO_LB2_CLOSE : TBO_LB2_LEAVE, 0x80);
    for (it = LBI_MICT; it <= LBI_SPKT; it++) {
        s32 on = it == LBI_MICT ? PortVoice_Mode() != 0 : PortVoice_SpeakerOn();
        s32 pic = it == LBI_MICT ? (on ? TBO_LB2_R_MIC : TBO_LB2_R_MIC_OFF) : (on ? TBO_LB2_R_SPK : TBO_LB2_R_SPK_OFF);

        Lb_Focus(it);
        Lb_Box(it, &x0, &y0, &x1, &y1);
        Ps_Pill(TBO_LB2_BTN_DARK, x0, y0, x1, y1, 0x80);
        Ps_Sprite(pic, x0 + 2.0f, y0 + 1.0f, x0 + 2.0f + (y1 - y0 - 2.0f) * 0.857f, y1 - 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
    }
    /* who watches */
    Ps_Panel(TBO_LB2_GLASS, Lb_X(17.0f), Lb_Y(90.0f), Lb_X(204.0f), Lb_Y(422.0f), 0x80);
    Lb_Pic(TBO_LB2_I_EYE, 31.0f, 101.0f, 58.0f, 120.0f, 0x80);
    for (it = LBI_W0; it < LBI_W0 + 6; it++) {
        i = Lb_Place(it);
        Lb_Focus(it);
        Lb_Box(it, &x0, &y0, &x1, &y1);
        if (v->taken[i] && v->talking[i]) {
            Ps_Pill(TBO_KIT_GOLD, x0 - 1.0f, y0 - 1.0f, x1 + 1.0f, y1 + 1.0f, 0x80);
        }
        Ps_Panel(TBO_LB2_GLASS, x0, y0, x1, y1, v->taken[i] ? 0x80 : 0x68);
        if (v->taken[i] && v->fighter[i] > 0) {
            f32 s = (y1 - y0) - 6.0f;

            Ps_Sprite(TBO_FACE_BASE + v->fighter[i] - 1, x0 + 4.0f, y0 + 3.0f, x0 + 4.0f + s * 0.857f, y0 + 3.0f + s, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
        }
    }
    /* the two players: the leader's crown, the plate and its badge, READY */
    for (it = LBI_P1; it <= LBI_P2; it++) {
        f32 dx = it == LBI_P1 ? 0.0f : 344.0f;

        i = Lb_Place(it);
        Lb_Focus(it);
        Lb_Box(it, &x0, &y0, &x1, &y1);
        if (v->taken[i] && v->talking[i]) {
            Ps_Pill(TBO_KIT_GOLD, x0 - 3.0f, y0 - 3.0f, x1 + 3.0f, y1 + 3.0f, 0x80);
        }
        Ps_Panel(TBO_LB2_PLATE, x0, y0, x1, y1, 0x80);
        if (i == sTb->lbPicked) {
            Ps_Pill(TBO_KIT_GOLD, x0 + 4.0f, y0 + 4.0f, x1 - 4.0f, y1 - 4.0f, 0x60);
        }
        if (v->taken[i]) {
            Lb_Pic(TBO_LB2_BADGE, 374.0f + dx, 99.0f, 420.0f + dx, 145.0f, 0x80);
            if (v->isOwner[i]) {
                Lb_Pic(TBO_LB2_CROWN, 449.0f + dx, 67.0f, 495.0f + dx, 98.0f, 0x80);
            }
            if (v->ready[i] || v->isOwner[i]) {
                Lb_Pic(TBO_LB2_READY, 406.0f + dx, 150.0f, 534.0f + dx, 177.0f, 0x80);
            }
        }
    }
    /* the round buttons */
    for (it = LBI_MIC; it <= LBI_QUICK; it++) {
        s32 pic = it == LBI_MIC ? (PortVoice_Mode() != 0 ? TBO_LB2_R_MIC : TBO_LB2_R_MIC_OFF)
                : it == LBI_SPK ? (PortVoice_SpeakerOn() ? TBO_LB2_R_SPK : TBO_LB2_R_SPK_OFF)
                : it == LBI_INVITE ? TBO_LB2_R_INV : it == LBI_RANK ? TBO_LB2_R_RANK : TBO_LB2_R_CHAT;

        Lb_Focus(it);
        Lb_BoxPic(it, pic, 0x80);
    }
    /* the chat: its tabs, the last lines, the line to type in */
    Lb_Focus(LBI_CHAT);
    Lb_Box(LBI_CHAT, &x0, &y0, &x1, &y1);
    Ps_Panel(TBO_LB2_GLASS, x0, y0, x1, y1, 0x80);
    Lb_Pic(TBO_LB2_TABS, 21.0f, 529.0f, 235.0f, 555.0f, 0x80);
    Lb_Pic(TBO_LB2_CHATIN, 23.0f, 638.0f, 351.0f, 678.0f, 0x80);
    /* the quick chat, always open beside it */
    Ps_Panel(TBO_LB2_GLASS, Lb_X(374.0f), Lb_Y(540.0f), Lb_X(576.0f), Lb_Y(688.0f), 0x80);
    Lb_Pic(TBO_LB2_I_BOLT, 383.0f, 546.0f, 400.0f, 564.0f, 0x80);
    for (i = 0; i < LB_QUICK_N; i++) {
        Lb_QuickBox(i, &x0, &y0, &x1, &y1);
        Ps_Panel(TBO_LB2_GLASS, x0, y0, x1, y1, sTb->lbQuick && i == sTb->lbQuickCur ? 0x80 : 0x70);
        if (sTb->lbQuick && i == sTb->lbQuickCur) {
            Ps_Pill(TBO_KIT_SEL, x0 - 1.5f, y0 - 1.5f, x1 + 1.5f, y1 + 1.5f, 0x80);
        }
    }
    /* the four tiles */
    for (it = LBI_DAILY; it <= LBI_COSTUME; it++) {
        Lb_Focus(it);
        Lb_BoxPic(it, it == LBI_DAILY ? TBO_LB2_F_DAILY : it == LBI_TOURN ? TBO_LB2_F_TOUR : it == LBI_HISTORY ? TBO_LB2_F_HISTORY : TBO_LB2_F_COSTUME, 0x80);
    }
    /* the map card */
    Lb_Focus(LBI_MAP);
    Lb_Box(LBI_MAP, &x0, &y0, &x1, &y1);
    Ps_Panel(TBO_LB2_GLASS, x0, y0, x1, y1, 0x80);
    if (v->stage >= 0) {
        Lb_Pic(TBO_STAGE_BASE + v->stage, 996.0f, 95.0f, 1259.0f, 217.0f, 0x80);
    }
    {
        u32 clear = Ps_Rgba(0x06, 0x0E, 0x1C, 0x00);
        u32 dark = Ps_Rgba(0x06, 0x0E, 0x1C, 0x70);

        Ps_Quad(Lb_X(996.0f), Lb_Y(170.0f), Lb_X(1259.0f), Lb_Y(170.0f), Lb_X(996.0f), Lb_Y(217.0f), Lb_X(1259.0f), Lb_Y(217.0f), clear, clear, dark, dark);
    }
    Lb_Pic(TBO_LB2_I_PIN, 1001.0f, 220.0f, 1015.0f, 235.0f, 0x80);
    /* the rules */
    Lb_Focus(LBI_RULES);
    Lb_Box(LBI_RULES, &x0, &y0, &x1, &y1);
    Ps_Panel(TBO_LB2_GLASS, x0, y0, x1, y1, 0x80);
    Lb_Pic(TBO_LB2_I_RULES, 1003.0f, 258.0f, 1024.0f, 278.0f, 0x80);
    for (i = 0; i < 5; i++) {
        static const s32 kIcon[5] = {TBO_LB2_I_BATTLE, TBO_LB2_I_TIME, TBO_LB2_I_SPEED, TBO_LB2_I_ROLL, TBO_LB2_I_DELAY};
        f32 cy = 296.0f + 20.5f * (f32)i;

        Lb_Pic(kIcon[i], 1006.0f, cy - 9.0f, 1026.0f, cy + 9.0f, 0x80);
    }
    /* CHANGE FIGHTER */
    Lb_Focus(LBI_FIGHTER);
    Lb_BoxPic(LBI_FIGHTER, TBO_LB2_CHANGE, 0x80);
    /* the online friends: their round faces and a button each */
    Lb_Focus(LBI_FRIENDS);
    Lb_Box(LBI_FRIENDS, &x0, &y0, &x1, &y1);
    Ps_Panel(TBO_LB2_GLASS, x0, y0, x1, y1, 0x80);
    Lb_Pic(TBO_LB2_I_FRIENDS, 997.0f, 451.0f, 1025.0f, 470.0f, 0x80);
    {
        s32 shown = 0;
        s32 k;

        for (k = 0; k < sLbFriends.friendCount && shown < 2; k++) {
            f32 cy = 488.0f + 28.0f * (f32)shown;

            if (!sLbFriends.friends[k].online) {
                continue;
            }
            Ps_Disc(Lb_X(1013.0f), Lb_Y(cy), Lb_Y(11.0f), Ps_Rgba(0x5C, 0xA8, 0x6C, 0x80), Ps_Rgba(0x2C, 0x6C, 0x3C, 0x80));
            Ps_Pill(TBO_LB2_BTN_BLUE, Lb_X(1184.0f), Lb_Y(cy - 10.0f), Lb_X(1255.0f), Lb_Y(cy + 10.0f), 0x80);
            shown++;
        }
    }
    /* START */
    Lb_Focus(LBI_START);
    Lb_BoxPic(LBI_START, TBO_LB2_START, Lb_StartAct() == LB_ACT_START && !Tb_LobbyCanStart() ? 0x68 : 0x80);
    { /* (10 Dec 2026, the user: "the dragon balls should come good and blinking, like 3D") */
        f32 t = (f32)(sLbTick++) / 60.0f;
        s32 can = !(Lb_StartAct() == LB_ACT_START && !Tb_LobbyCanStart());

        Lb_Ball(1015.5f, 629.5f, 26.0f, MM2_BALL_LIT_4, can ? 1.0f : 0.45f, t);
        Lb_Ball(1243.0f, 629.5f, 26.0f, MM2_BALL_LIT_7, can ? 1.0f : 0.45f, t + 1.3f);
    }
}

/* One line of what happened (a note, or "Name: chat"), for the chat panel. */
static void Lb_LogLine(char *out, s32 e) {
    PortLobbyView *v = &sTbLv;
    s32 t;
    s32 k;

    if (v->logName[e][0] != 0) {
        Ps_Copy(out, v->logName[e], 120);
        Ps_Cat(out, ": ", 120);
        t = Ps_Len(out);
        for (k = 0; v->logText[e][k] != 0 && t < 118; k++) {
            out[t++] = v->logText[e][k];
        }
        out[t] = 0;
    } else {
        Tb_LobbyLine(out, 120, v->logText[e]);
    }
}

/* The page's words (Tb_DrawLobbyText). */
/* the design's colours of words: top, bottom, outline */
#define LB_WHITE Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80), Ps_Rgba(0xDC, 0xE6, 0xFF, 0x80), Ps_Rgba(0x08, 0x12, 0x26, 0x80)
#define LB_GOLD Ps_Rgba(0xFF, 0xE6, 0x80, 0x80), Ps_Rgba(0xFF, 0x9C, 0x1E, 0x80), Ps_Rgba(0x3A, 0x16, 0x00, 0x80)
#define LB_CYAN Ps_Rgba(0xA8, 0xEE, 0xFF, 0x80), Ps_Rgba(0x5C, 0xC8, 0xFF, 0x80), Ps_Rgba(0x06, 0x14, 0x2A, 0x80)
#define LB_GREEN Ps_Rgba(0x9C, 0xFF, 0xB4, 0x80), Ps_Rgba(0x2E, 0xD0, 0x70, 0x80), Ps_Rgba(0x06, 0x20, 0x0E, 0x80)
#define LB_RED Ps_Rgba(0xFF, 0x9C, 0x9C, 0x80), Ps_Rgba(0xE0, 0x3C, 0x3C, 0x80), Ps_Rgba(0x28, 0x06, 0x06, 0x80)
#define LB_GREY Ps_Rgba(0xB4, 0xC0, 0xD8, 0x80), Ps_Rgba(0x8C, 0x9A, 0xB8, 0x80), Ps_Rgba(0x0A, 0x10, 0x20, 0x80)
#define LB_BROWN Ps_Rgba(0x5C, 0x2C, 0x00, 0x80), Ps_Rgba(0x3C, 0x1C, 0x00, 0x80), Ps_Rgba(0xFF, 0xE8, 0x90, 0x80)

/* A line of words at the design's place (x, the middle of its capitals y), in its colours; align 0 left, 1 centre,
   2 right; squeezed to w (design pixels; 0 no limit). */
static void Lb_Txt(f32 x, f32 y, char *s, f32 sc, f32 w, s32 align, u32 top, u32 bot, u32 line) {
    Ps_Align(align);
    Ps_TextEx(Lb_X(x), Ps_TextTop(Lb_Y(y), sc), s, sc, w > 0.0f ? Lb_X(x + w) - Lb_X(x) : 0.0f, top, bot, line);
    Ps_Align(0);
}

/* The ranked tier of a rating (as the friends window's). */
static char *Lb_Tier(s32 r) {
    return r >= 1850 ? "ULTRA INSTINCT" : r >= 1700 ? "SUPER SAIYAN BLUE" : r >= 1550 ? "SUPER SAIYAN GOD" : r >= 1400 ? "SUPER SAIYAN 3"
         : r >= 1250 ? "SUPER SAIYAN 2" : r >= 1100 ? "SUPER SAIYAN" : r >= 900 ? "SAIYAN" : "SAIBAMAN";
}

static void Lb_DrawText(void) {
    static char line[128];
    static char line2[64];
    PortLobbyView *v = &sTbLv;
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    s32 it;
    s32 i;
    s32 watch = 0;

    /* 18 Nov 2026 (the user's screenshots: the page's words over the pickers and the rules window): the words are
       drawn after every picture, so what a window covers is left out here: all of the page under a picker */
    if (sTb->lbPick) {
        return;
    }
    if ((sTb->frames % 30) == 0) { /* (the friends service's view, twice a second: the rank, the record, the friends) */
        PortFriends_View(&sLbFriends);
    }
    /* the arena's name and the code */
    Lb_Txt(88.0f, 28.0f, "KAME HOUSE ARENA", 0.98f, 258.0f, 0, LB_GOLD);
    if (v->code[0] != 0) {
        Ps_Copy(line, "LOBBY  ", 128);
        Ps_Cat(line, v->code, 128);
    } else if (v->owner && v->port > 0) {
        sprintf(line, "PORT  %d", (int)v->port);
    } else {
        Ps_Copy(line, "LOBBY", 128);
    }
    Lb_Txt(88.0f, 59.0f, line, 0.7f, 178.0f, 0, LB_WHITE);
    /* the top bar: this player's ranked tier and rating, record, region */
    if (sLbFriends.known && sLbFriends.wins + sLbFriends.losses > 0) {
        Ps_Copy(line, Lb_Tier(sLbFriends.rating), 128);
        sprintf(line2, "%d RP", (int)sLbFriends.rating);
    } else {
        Ps_Copy(line, "UNRANKED", 128);
        Ps_Copy(line2, "PLAY A RANKED MATCH", 64);
    }
    Lb_Txt(436.0f, 27.0f, line, 0.6f, 112.0f, 0, LB_WHITE);
    Lb_Txt(436.0f, 46.0f, line2, 0.39f, 112.0f, 0, LB_GREY);
    sprintf(line, "W: %d   L: %d", (int)sLbFriends.wins, (int)sLbFriends.losses);
    Lb_Txt(622.0f, 27.0f, line, 0.6f, 128.0f, 1, LB_WHITE);
    if (sLbFriends.wins + sLbFriends.losses > 0) {
        sprintf(line, "(%d%%)", (int)(sLbFriends.wins * 100 / (sLbFriends.wins + sLbFriends.losses)));
    } else {
        Ps_Copy(line, "NO MATCHES YET", 128);
    }
    Lb_Txt(622.0f, 46.0f, line, 0.42f, 128.0f, 1, LB_GREY);
    Lb_Txt(756.0f, 27.0f, "WORLDWIDE", 0.6f, 62.0f, 0, LB_WHITE);
    Lb_Txt(818.0f, 46.0f, "ONLINE", 0.4f, 0.0f, 2, LB_CYAN);
    /* the microphone and the speaker */
    for (it = LBI_MICT; it <= LBI_SPKT; it++) {
        s32 on = it == LBI_MICT ? PortVoice_Mode() != 0 : PortVoice_SpeakerOn();

        Lb_Box(it, &x0, &y0, &x1, &y1);
        Ps_Align(1);
        if (on) {
            Ps_TextEx((x0 + x1) * 0.5f + (y1 - y0) * 0.4f, Ps_TextTop((y0 + y1) * 0.5f, 0.55f),
                      it == LBI_MICT && PortVoice_Mode() == 2 ? "HOLD V" : "ON", 0.55f, x1 - x0 - (y1 - y0), LB_GREEN);
        } else {
            Ps_TextEx((x0 + x1) * 0.5f + (y1 - y0) * 0.4f, Ps_TextTop((y0 + y1) * 0.5f, 0.55f), "OFF", 0.55f, x1 - x0 - (y1 - y0), LB_RED);
        }
        Ps_Align(0);
    }
    /* who watches */
    for (i = 2; i < LB_ROWS; i++) {
        watch += v->taken[i];
    }
    sprintf(line, v->entrants > 2 ? "PLACES 3-8" : "WATCHING %d/6", (int)watch);
    Lb_Txt(66.0f, 110.0f, line, 0.56f, 130.0f, 0, LB_WHITE);
    for (it = LBI_W0; it < LBI_W0 + 6; it++) {
        i = Lb_Place(it);
        Lb_Box(it, &x0, &y0, &x1, &y1);
        if (v->taken[i]) {
            f32 nx = x0 + (v->fighter[i] > 0 ? (y1 - y0) * 0.857f + 4.0f : 8.0f);

            Ps_TextEx(nx, Ps_TextTop((y0 + y1) * 0.5f, 0.5f), v->name[i], 0.5f, x1 - nx - 4.0f, i == v->me ? Ps_Rgba(0xFF, 0xE6, 0x80, 0x80) : Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80),
                      Ps_Rgba(0xDC, 0xE6, 0xFF, 0x80), Ps_Rgba(0x08, 0x12, 0x26, 0x80));
        } else if (i != sTb->lbPicked) {
            Ps_Align(1);
            Ps_TextEx((x0 + x1) * 0.5f, Ps_TextTop((y0 + y1) * 0.5f, 0.52f), "+  Invite", 0.52f, 0.0f, LB_GREY);
            Ps_Align(0);
        }
    }
    /* the two players: name, fighter, the badge's P1 / P2 */
    for (it = LBI_P1; it <= LBI_P2; it++) {
        f32 dx = it == LBI_P1 ? 0.0f : 344.0f;

        i = Lb_Place(it);
        if (it == LBI_P2 && sTb->lbRules) { /* (under the rules window: its words would show through) */
            continue;
        }
        if (v->taken[i]) {
            Lb_Txt(397.0f + dx, 122.0f, it == LBI_P1 ? "P1" : "P2", 0.6f, 0.0f, 1, LB_GOLD);
            Lb_Txt(490.0f + dx, 113.0f, v->name[i], 0.63f, 130.0f, 1, LB_WHITE);
            line[0] = 0;
            if (v->fighter[i] > 0) {
                const char *fn = Port_FighterNameEn(v->fighter[i] - 1);

                if (fn != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
                    Ps_Copy(line, (char *)fn, 128);
                }
            }
            if (i == v->me) {
                Ps_Cat(line, line[0] != 0 ? "  -  YOU" : "YOU", 128);
            }
            Lb_Txt(490.0f + dx, 134.0f, line, 0.46f, 130.0f, 1, LB_CYAN);
            if (v->talking[i]) {
                Lb_Txt(562.0f + dx, 124.0f, "speaking", 0.4f, 0.0f, 0, LB_GOLD);
            }
            if (!v->ready[i] && !v->isOwner[i] && !v->mode) { /* (the READY badge's place: the plate's player is not set yet) */
                Lb_Txt(470.0f + dx, 163.0f, "NOT READY", 0.5f, 0.0f, 1, LB_GREY);
            }
        } else {
            Lb_Txt(466.0f + dx, 124.0f, "+  INVITE", 0.72f, 0.0f, 1, sTb->lbFocus == it ? Ps_Rgba(0xFF, 0xE6, 0x80, 0x80) : Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80),
                   Ps_Rgba(0xDC, 0xE6, 0xFF, 0x80), Ps_Rgba(0x08, 0x12, 0x26, 0x80));
        }
    }
    /* VS, or the leader's countdown */
    if (sTb->lbCount > 0) {
        Lb_Txt(643.0f, 287.0f, sTb->lbCount > 120 ? "3" : sTb->lbCount > 60 ? "2" : "1", 4.6f, 0.0f, 1, LB_GOLD);
        Lb_Txt(643.0f, 360.0f, "TRIANGLE: CALL IT OFF", 0.5f, 0.0f, 1, LB_WHITE);
    } else {
        Lb_Txt(643.0f, 287.0f, "VS", 3.8f, 0.0f, 1, Ps_Rgba(0xFF, 0xF4, 0x90, 0x80), Ps_Rgba(0xFF, 0x7A, 0x10, 0x80), Ps_Rgba(0x6C, 0x10, 0x00, 0x80));
    }
    if (v->phase || v->tour != 0) {
        Lb_Txt(643.0f, 84.0f, v->phase ? "A MATCH IS ON" : v->tour == 1 ? "TOURNAMENT ON" : "TOURNAMENT OVER", 0.52f, 0.0f, 1, LB_GOLD);
    }
    /* the round buttons' names */
    for (it = LBI_MIC; it <= LBI_QUICK; it++) {
        char *name = it == LBI_INVITE ? "INVITE" : it == LBI_RANK ? "RANKING" : "QUICK CHAT";

        if (it == LBI_MIC) {
            name = PortVoice_Mode() == 1 ? "MIC" : PortVoice_Mode() == 2 ? "HOLD V" : "MIC OFF";
        } else if (it == LBI_SPK) {
            name = PortVoice_SpeakerOn() ? "SPEAKER" : "SPEAKER OFF";
        }
        Lb_Box(it, &x0, &y0, &x1, &y1);
        Ps_Align(1);
        if (sTb->lbFocus == it) {
            Ps_TextEx((x0 + x1) * 0.5f, Ps_TextTop(Lb_Y(500.0f), 0.42f), name, 0.42f, x1 - x0 + 16.0f, LB_GOLD);
        } else {
            Ps_TextEx((x0 + x1) * 0.5f, Ps_TextTop(Lb_Y(500.0f), 0.42f), name, 0.42f, x1 - x0 + 16.0f, LB_WHITE);
        }
        Ps_Align(0);
    }
    /* the chat: the last three things that happened */
    for (i = 0; i < 3; i++) {
        s32 e = v->logCount - 3 + i;

        if (e >= 0) {
            Lb_LogLine(line, e);
            Lb_Txt(28.0f, 574.0f + 22.0f * (f32)i, line, 0.52f, 318.0f, 0, LB_WHITE);
        }
    }
    /* the quick chat */
    Lb_Txt(406.0f, 555.0f, "QUICK CHAT", 0.53f, 0.0f, 0, LB_WHITE);
    for (i = 0; i < LB_QUICK_N; i++) {
        Lb_QuickBox(i, &x0, &y0, &x1, &y1);
        Ps_Align(1);
        if (sTb->lbQuick && i == sTb->lbQuickCur) {
            Ps_TextEx((x0 + x1) * 0.5f, Ps_TextTop((y0 + y1) * 0.5f, 0.4f), kLbQuick[i], 0.4f, x1 - x0 - 4.0f, LB_GOLD);
        } else {
            Ps_TextEx((x0 + x1) * 0.5f, Ps_TextTop((y0 + y1) * 0.5f, 0.4f), kLbQuick[i], 0.4f, x1 - x0 - 4.0f, LB_WHITE);
        }
        Ps_Align(0);
    }
    /* the tiles' own words are in their pictures: what is new about them */
    Lb_Txt(677.0f, 590.0f, "SOON", 0.34f, 0.0f, 2, LB_GOLD);
    if (v->mode == 1) {
        Lb_Txt(767.0f, 590.0f, "ON", 0.34f, 0.0f, 2, LB_GREEN);
    }
    if (sTb->lbRules) { /* (the right side, under the rules window: left out) */
        goto lb_start;
    }
    /* the map card */
    if (v->stage >= 0) {
        extern const char *Port_StageNameEn(int stage); /* gs/fight_panels_ui.cpp */
        const char *nm = Port_StageNameEn(v->stage);

        if (nm != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
            Ps_Copy(line, (char *)nm, 128);
        } else {
            Ps_Copy(line, "STAGE", 128);
        }
    } else {
        Ps_Copy(line, "PLAYERS CHOOSE", 128);
    }
    Lb_Txt(1002.0f, 203.0f, line, 0.78f, 250.0f, 0, LB_WHITE);
    Lb_Txt(1019.0f, 228.0f, v->owner ? "MAP: CLICK TO CHANGE (LEADER ONLY)" : "MAP: THE LEADER PICKS", 0.39f, 236.0f, 0, LB_WHITE);
    /* the rules */
    Lb_Txt(1030.0f, 268.0f, "RULES", 0.6f, 0.0f, 0, sTb->lbFocus == LBI_RULES ? Ps_Rgba(0xFF, 0xF4, 0xB0, 0x80) : Ps_Rgba(0xFF, 0xE6, 0x80, 0x80),
           Ps_Rgba(0xFF, 0x9C, 0x1E, 0x80), Ps_Rgba(0x3A, 0x16, 0x00, 0x80));
    for (i = 0; i < 5; i++) {
        Tb_RuleValue(line2, i + 1);
        Ps_Copy(line, i == 2 ? "SPEED " : i == 3 ? "ROLLBACK " : i == 4 ? "INPUT DELAY " : "", 128);
        Ps_Cat(line, line2, 128);
        Lb_Txt(1034.0f, 296.0f + 20.5f * (f32)i, line, 0.48f, 222.0f, 0, LB_WHITE);
    }
    /* the online friends */
    {
        s32 shown = 0;
        s32 online = 0;
        s32 k;

        for (k = 0; k < sLbFriends.friendCount; k++) {
            online += sLbFriends.friends[k].online != 0;
        }
        Lb_Txt(1030.0f, 460.0f, "ONLINE FRIENDS", 0.53f, 0.0f, 0, LB_WHITE);
        if (online > 0) {
            sprintf(line, "%d ONLINE", (int)online);
            Lb_Txt(1144.0f, 460.0f, line, 0.53f, 0.0f, 0, LB_CYAN);
        }
        for (k = 0; k < sLbFriends.friendCount && shown < 2; k++) {
            PortFriend *fr = &sLbFriends.friends[k];
            f32 cy = 488.0f + 28.0f * (f32)shown;

            if (!fr->online) {
                continue;
            }
            line2[0] = fr->name[0];
            line2[1] = 0;
            Lb_Txt(1013.0f, cy, line2, 0.5f, 0.0f, 1, LB_WHITE);
            Lb_Txt(1031.0f, cy, fr->name, 0.5f, 146.0f, 0, LB_WHITE);
            Lb_Txt(1219.0f, cy, fr->state[0] != 0 ? "JOIN" : "INVITE", 0.42f, 0.0f, 1, LB_WHITE);
            shown++;
        }
        Lb_Txt(1127.0f, 541.0f, sLbFriends.known ? "No friend online: press to add" : "Press to open the friends", 0.38f, 250.0f, 1, LB_GREY);
    }
lb_start:
    /* START: the countdown over it, the word, what it waits for */
    Lb_Box(LBI_START, &x0, &y0, &x1, &y1);
    {
        s32 act = Lb_StartAct();
        char *big = "START";
        char *small = "Both players ready";

        if (act == LB_ACT_READY && v->me >= 0 && v->ready[v->me]) { /* (19 Nov 2026, the user: both, as PUBG) */
            big = "CANCEL";
            small = "You are ready - press to cancel";
        } else if (act == LB_ACT_READY) {
            big = "READY";
            small = "Press when you are set";
        } else if (act == LB_ACT_BRACKET) {
            big = "BRACKET";
            small = "The tournament's matches";
        } else if (act == LB_ACT_START && !Tb_LobbyCanStart()) {
            small = "Waiting for both players...";
        } else if (act == 0) {
            big = "WAIT";
            small = "The leader starts the match";
        }
        if (sTb->lbCount > 0) {
            Lb_Txt(1125.0f, 594.0f, sTb->lbCount > 120 ? "-   3   -" : sTb->lbCount > 60 ? "-   2   -" : "-   1   -", 0.8f, 0.0f, 1, LB_BROWN);
        }
        Lb_Txt(1125.0f, 631.0f, big, 1.48f, 200.0f, 1, LB_BROWN);
        Lb_Txt(1125.0f, 665.0f, small, 0.52f, 200.0f, 1, Ps_Rgba(0x5C, 0x30, 0x00, 0x80), Ps_Rgba(0x5C, 0x30, 0x00, 0x80), Ps_Rgba(0xFF, 0xE8, 0x90, 0x00));
    }
}

/* The rules window's rows under the mouse (the page's old right side): a rule 0..8, a button LB_BTN + k, -1 none;
   *outside 1 when the pointer is off the window. */
/* (10 Dec 2026, the user's design) the rules window on the right, in the mockup's pixels: a crown and RULES, nine
   rows with an icon each (the chosen one gold with its arrows), Start Match and Ready, Chat under them */
#define LB_RW_X0 795.0f
#define LB_RW_X1 1262.0f
#define LB_RW_Y0 104.0f
#define LB_RW_Y1 556.0f
#define LB_RW_TOP 156.0f /* the first row */
#define LB_RW_ROW 33.0f
#define LB_RW_H 30.0f
static f32 Tb_LobbyRuleY(s32 i);
static void Tb_LobbyBtnBox(s32 k, f32 *x0, f32 *y0, f32 *x1, f32 *y1);
static s32 Lb_RulesHit(s32 *outside) {
    s32 px = Port_MenuPointerX();
    s32 py = Port_MenuPointerY();
    f32 ax = Ps_X(0.0f);
    f32 bx = Ps_X(512.0f);
    f32 ay = Ps_Y(0.0f);
    f32 by = Ps_Y(448.0f);
    f32 x;
    f32 y;
    s32 i;
    s32 k;

    *outside = 0;
    if (px < 0 || bx - ax < 1.0f || by - ay < 1.0f) {
        return -1;
    }
    x = ((f32)px - ax) * 512.0f / (bx - ax);
    y = ((f32)py - ay) * 448.0f / (by - ay);
    *outside = x < Lb_X(LB_RW_X0) || x > Lb_X(LB_RW_X1) || y < Lb_Y(LB_RW_Y0) || y > Lb_Y(LB_RW_Y1);
    for (i = 0; i < LB_RULES; i++) {
        f32 ry = Tb_LobbyRuleY(i);

        if (x >= Lb_X(LB_RW_X0 + 8.0f) && x <= Lb_X(LB_RW_X1 - 8.0f) && y >= ry && y <= ry + Lb_Y(LB_RW_H)) {
            return i;
        }
    }
    for (k = 0; k < 4; k++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        if (Tb_LobbyAct(k) == 0) {
            continue;
        }
        Tb_LobbyBtnBox(k, &x0, &y0, &x1, &y1);
        if (x >= x0 && x <= x1 && y >= y0 && y <= y1) {
            return LB_BTN + k;
        }
    }
    return -1;
}

/* ---- (this modded copy, 18 Nov 2026) the lobby's own pickers: CHANGE FIGHTER opens every fighter as a grid of faces
 * for this player alone, the map card (the leader's) every map as pictures; a pick and the page is back (the user:
 * "when I click select player only that player sees the character list, picks, back to the lobby; the same with the
 * map"). The fighter goes to the others as the lobby's places do; the map is the leader's rule. */
extern int Port_CharaCount(void);
extern int PortStages_Count(void);
extern int Port_LobbyFighter(void);
extern void Port_LobbyFighterSet(int idPlus1);
extern const char *Port_FighterNameEn(int chara);
extern const char *Port_StageNameEn(int stage);

/* (9 Dec 2026, the user's design) The lobby's player selection: race tabs over a grid of faces, the one under the
   cursor large on the right with the game's own numbers for it (health, ki at the start, blast stocks: the table the
   battle reads, BtlMemberParam in common file 2 at header word 8, with a package's own numbers over it, as the battle
   takes them) and its other forms. The disc has no attack or defence numbers and no move names as text (the skill
   list draws them as pictures), so neither is shown. The races and the forms are tables of this file. */
/* each disc fighter's race (10 Dec 2026, by their names): S Saiyan (and the half-Saiyans, the fusions), E Earthling,
   N Namekian, A Android (Cell too), M Majin Buu (his forms), O others; D Destroyer is for the added ones only */
static const char kLbFsRace[] =
    "SSSSSSSSSSSSSSSSSSSSSSNNNEEEESSSSSSSSSSSSSSSSSSSSSSSSSSEEEOO"
    "EOOSEEEEEEASSSSSSSSOSSOOOOOOOOOOOOOOOOOOAAAAAAAAAAOOMMMMMMOO"
    "OSSNNOOOAAASSSOOOOOOOOOOAOOOEEEOEENNAEESS"
    ;
/* the first fighter of each one's transformations (its forms are the ones with the same first) */
static const u8 kLbFsFirst[161] = {
    0, 1, 1, 3, 3, 3, 3, 7, 7, 7, 7, 11, 12, 13, 14, 14, 14, 17, 17, 17,
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 29, 31, 31, 31, 34, 34, 34, 37, 34, 39,
    39, 41, 41, 41, 44, 44, 46, 46, 48, 48, 48, 51, 51, 53, 54, 55, 56, 57, 58, 59,
    60, 61, 62, 63, 64, 64, 66, 66, 68, 69, 70, 71, 71, 73, 73, 75, 75, 77, 77, 79,
    80, 80, 82, 82, 84, 85, 86, 87, 88, 89, 90, 91, 91, 91, 91, 91, 96, 97, 98, 99,
    100, 101, 102, 103, 104, 105, 106, 107, 107, 109, 110, 111, 112, 113, 114, 114, 114, 117, 118, 118,
    120, 121, 121, 123, 123, 125, 126, 126, 128, 129, 129, 131, 131, 131, 134, 135, 135, 137, 137, 139,
    140, 140, 140, 140, 144, 145, 146, 147, 148, 149, 150, 151, 152, 152, 154, 155, 156, 157, 158, 159,
    159,
};

extern int Port_CharaBase(int chara);                    /* plat_charas.c: an added character's base; others as they are */
extern int Port_CharaStat(int chara, int which, int value); /* plat_charas.c: a package's number, else `value` */
extern int Port_HealthX(void); /* plat_charas.c: everyone's health times this */

#define LB_FS_COLS 12
#define LB_FS_GX0 52.0f /* (mockup pixels) the grid */
#define LB_FS_GX1 842.0f
#define LB_FS_GY0 148.0f
#define LB_FS_GY1 606.0f
#define LB_FS_CH 57.0f /* a row's height */

static s32 sLbFsRace;      /* the tab: 0 all, 1 Saiyan, 2 Earthling, 3 Namekian, 4 Android, 5 Majin Buu, 6 Destroyer, 7 others */
static s32 sLbFsList[512]; /* the tab's fighters (the disc's 0..160, the added ones from 198) */
static s32 sLbFsCount;
static u32 sLbFsSeed = 0x2545F491u; /* (Random: this page's own numbers, not the game's) */
static const char *const kLbFsTab[8] = {"ALL", "SAIYAN", "EARTHLING", "NAMEKIAN", "ANDROID", "MAJIN BUU", "DESTROYER", "OTHERS"};

static s32 Lb_FsBase(s32 id) {
    return id >= 198 ? Port_CharaBase(id) : id;
}

/* An added fighter's race by its name (their packages' bases are only whose moves they borrow): 0 not known. */
static s32 Lb_FsHas(const char *n, const char *w) {
    s32 i;
    s32 k;

    for (i = 0; n[i] != 0; i++) {
        for (k = 0; w[k] != 0 && n[i + k] != 0; k++) {
            char a = n[i + k];
            char b = w[k];

            if (a >= 'a' && a <= 'z') {
                a -= 32;
            }
            if (a != b) {
                break;
            }
        }
        if (w[k] == 0) {
            return 1;
        }
    }
    return 0;
}

static s32 Lb_FsAddedRace(s32 id) {
    const char *n = Port_FighterNameEn(id);

    if (n == NULL || Lb_FsHas(n, "POWER ")) {
        return 0; /* (a disc fighter's stronger copy: as the disc's) */
    }
    if (Lb_FsHas(n, "BEERUS") || Lb_FsHas(n, "CHAMPA")) {
        return 6;
    }
    if (Lb_FsHas(n, "ZAMASU") || Lb_FsHas(n, "ZENO") || Lb_FsHas(n, "JIREN") || Lb_FsHas(n, "HIT") || Lb_FsHas(n, "FRIEZA")) {
        return 7;
    }
    if (Lb_FsHas(n, "GAMMA") || Lb_FsHas(n, "CELL")) {
        return 4;
    }
    if (Lb_FsHas(n, "PICCOLO")) {
        return 3;
    }
    if (Lb_FsHas(n, "GOKU") || Lb_FsHas(n, "VEGETA") || Lb_FsHas(n, "GOHAN") || Lb_FsHas(n, "TRUNKS") || Lb_FsHas(n, "BROLY") ||
        Lb_FsHas(n, "GOGETA") || Lb_FsHas(n, "VEGITO") || Lb_FsHas(n, "CAULIFLA") || Lb_FsHas(n, "KALE") || Lb_FsHas(n, "KEFLA") ||
        Lb_FsHas(n, "ROSE") || Lb_FsHas(n, "BLACK")) {
        return 1;
    }
    return 0;
}

static s32 Lb_FsRaceOf(s32 id) {
    s32 b = Lb_FsBase(id);

    if (id >= 198 && Lb_FsAddedRace(id) != 0) {
        return Lb_FsAddedRace(id);
    }
    if (b < 0 || b >= 161) {
        return 7;
    }
    switch (kLbFsRace[b]) {
    case 'S':
        return 1;
    case 'E':
        return 2;
    case 'N':
        return 3;
    case 'A':
        return 4;
    case 'M':
        return 5;
    default:
        return 7;
    }
}

static u32 Lb_FsRaceColor(s32 race, s32 a) {
    switch (race) {
    case 1:
        return Ps_Rgba(0xFF, 0xC0, 0x30, a);
    case 2:
        return Ps_Rgba(0x40, 0xA8, 0xFF, a);
    case 3:
        return Ps_Rgba(0x40, 0xE0, 0x70, a);
    case 4:
        return Ps_Rgba(0xB0, 0xB8, 0xD0, a);
    case 5:
        return Ps_Rgba(0xFF, 0x60, 0xC8, a);
    case 6:
        return Ps_Rgba(0xA0, 0x60, 0xFF, a);
    default:
        return Ps_Rgba(0xFF, 0xD8, 0x40, a);
    }
}

static void Lb_FsFilter(void) {
    s32 n = 161 + Port_CharaCount();
    s32 i;

    sLbFsCount = 0;
    for (i = 0; i < n && sLbFsCount < 512; i++) {
        s32 id = i < 161 ? i : 198 + (i - 161);

        if (sLbFsRace == 0 || Lb_FsRaceOf(id) == sLbFsRace) {
            sLbFsList[sLbFsCount++] = id;
        }
    }
}

/* (10 Dec 2026, the user's design) The map page: tabs (all, Earth, planets, tournament arenas, special and added
   places) over a grid of the maps' pictures with their names, the one under the cursor large on the right with its
   kind of place and time of day (from its name where it says it). */
static s32 sLbMpCat;       /* the tab: 0 all, 1 Earth, 2 planet, 3 tournament, 4 special */
static s32 sLbMpList[256]; /* the tab's maps: -1 the players choose, the disc's 0..34, the added ones from 36 */
static s32 sLbMpCount;
static const char *const kLbMpTab[5] = {"ALL", "EARTH", "PLANET", "TOURNAMENT", "SPECIAL"};
/* each disc map's tab (10 Dec 2026, corrected): E Earth, P another planet, T tournament arenas (and the Cell Games), S
   the other worlds (Supreme Kai's World, the Time Chamber, Outer Space, Hell) */
static const char kLbMpCatOf[] = "EEPPTETSSEEEEPEESESEEEEEEEETTEEEEEP";
static const char *const kLbMpEnv[35] = {
    "WASTELAND", "ROCKY CANYON", "NAMEK", "NAMEK (EXPLODING)", "TOURNAMENT ARENA", "SKY PALACE", "TOURNAMENT ARENA",
    "SACRED WORLD", "ENDLESS WHITE VOID", "CITY", "MOUNTAINS", "ISLANDS AND SEA", "ISLAND", "ALIEN PLANET", "ICE",
    "RUINED WORLD", "SPACE", "VILLAGE", "UNDERWORLD", "DESERT", "CASTLE TOWN", "TOWER", "FOREST", "WASTELAND",
    "WASTELAND", "ROCKY CANYON", "ROCKY CANYON", "TOURNAMENT ARENA", "TOURNAMENT ARENA", "CITY", "CITY", "DESERT",
    "DESERT", "MOUNTAINS", "ALIEN PLANET",
};

static s32 Lb_MpCatOf(s32 id) {
    if (id < 0) {
        return 0;
    }
    if (id >= 35) {
        return 1; /* (the added maps: River Valley, Festival City) */
    }
    switch (kLbMpCatOf[id]) {
    case 'E':
        return 1;
    case 'P':
        return 2;
    case 'T':
        return 3;
    default:
        return 4;
    }
}

static void Lb_MpFilter(void) {
    s32 n = 1 + 35 + PortStages_Count();
    s32 i;

    sLbMpCount = 0;
    for (i = 0; i < n && sLbMpCount < 256; i++) {
        s32 id = i == 0 ? -1 : i <= 35 ? i - 1 : i;

        if (sLbMpCat == 0 || (id >= 0 && Lb_MpCatOf(id) == sLbMpCat)) {
            sLbMpList[sLbMpCount++] = id;
        }
    }
}

static s32 Lb_PickCount(void) {
    return sTb->lbPick == 1 ? sLbFsCount : sLbMpCount;
}

/* The fighter's id (the disc's 0..160, the added ones from 198), or the stage's (-1 the players choose). */
static s32 Lb_PickId(s32 i) {
    if (sTb->lbPick == 1) {
        return i >= 0 && i < sLbFsCount ? sLbFsList[i] : 0;
    }
    if (i >= 0 && i < sLbMpCount) {
        return sLbMpList[i];
    }
    return i == 0 ? -1 : i <= 35 ? i - 1 : i;
}

static s32 Lb_PickCols(void) {
    return sTb->lbPick == 1 ? 22 : 8;
}

static f32 Lb_PickCellH(f32 w) {
    return sTb->lbPick == 1 ? w / 0.857f : w * 0.857f * 0.5625f + 15.0f;
}

#define LB_PICK_TOP 118.0f  /* (mockup pixels) the grid's top */
#define LB_PICK_FOOT 600.0f /* and the room it has down to */

/* Cell i's box (its row shifted by the rows scrolled away); 0 when it is not in the window. */
static s32 Lb_PickBox(s32 i, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    s32 cols = Lb_PickCols();
    f32 left = Lb_X(70.0f);
    f32 w = (Lb_X(1210.0f) - left) / (f32)cols;
    f32 h = Lb_PickCellH(w);
    s32 row = i / cols - sTb->lbPickTop;

    *x0 = left + w * (f32)(i % cols) + 1.5f;
    *x1 = *x0 + w - 3.0f;
    *y0 = Lb_Y(LB_PICK_TOP) + h * (f32)row + 1.5f;
    *y1 = *y0 + h - 3.0f;
    return row >= 0 && *y1 <= Lb_Y(LB_PICK_FOOT);
}

static s32 Lb_PickRows(void) {
    s32 cols = Lb_PickCols();
    f32 w = (Lb_X(1210.0f) - Lb_X(70.0f)) / (f32)cols;
    s32 rows = (s32)((Lb_Y(LB_PICK_FOOT) - Lb_Y(LB_PICK_TOP)) / Lb_PickCellH(w));

    return rows < 1 ? 1 : rows;
}

static void Lb_PickOpen(s32 kind) {
    PortLobbyView *v = &sTbLv;
    s32 n;
    s32 i;

    sTb->lbPick = kind;
    sTb->lbPickTop = 0;
    sTb->lbPickCur = 0;
    if (kind == 1) { /* (every fighter first) */
        sLbFsRace = 0;
        Lb_FsFilter();
    } else {
        sLbMpCat = 0;
        Lb_MpFilter();
    }
    n = Lb_PickCount();
    for (i = 0; i < n; i++) { /* (on what is chosen now) */
        if ((kind == 1 && Lb_PickId(i) == Port_LobbyFighter() - 1) || (kind == 2 && Lb_PickId(i) == v->stage)) {
            sTb->lbPickCur = i;
        }
    }
    Snd_PlaySe(1, 1);
}

/* The pointer in the page's units, 0 off the picture. */
static s32 Lb_Pointer(f32 *x, f32 *y) {
    s32 px = Port_MenuPointerX();
    s32 py = Port_MenuPointerY();
    f32 ax = Ps_X(0.0f);
    f32 bx = Ps_X(512.0f);
    f32 ay = Ps_Y(0.0f);
    f32 by = Ps_Y(448.0f);

    if (px < 0 || bx - ax < 1.0f || by - ay < 1.0f) {
        return 0;
    }
    *x = ((f32)px - ax) * 512.0f / (bx - ax);
    *y = ((f32)py - ay) * 448.0f / (by - ay);
    return 1;
}

static void Lb_PickChoose(s32 i) {
    s32 id = Lb_PickId(i);

    if (sTb->lbPick == 1) {
        Port_LobbyFighterSet(id + 1);
        Tb_Note("YOUR FIGHTER IS CHANGED");
    } else if (sTbLv.owner) {
        Port_LobbyDo(LOBBY_RULE, LOBBY_RULE_STAGE, 1000 + id + 1); /* (net_lobby.c: that stage at once) */
        Tb_Note(id < 0 ? "THE PLAYERS CHOOSE THE MAP" : "MAP CHANGED");
    }
    Snd_PlaySe(1, 1);
    sTb->lbPick = 0;
}

static void Lb_FsUpdate(s32 live);
static void Lb_MpUpdate(s32 live);

static void Lb_PickUpdate(s32 live) {
    if (sTb->lbPick == 1) {
        Lb_FsUpdate(live);
        return;
    }
    Lb_MpUpdate(live);
    return;
    Pad *pad = &gPad[0];
    s32 n = Lb_PickCount();
    s32 cols = Lb_PickCols();
    s32 cur = sTb->lbPickCur;
    s32 ev = Port_MenuPointerPoll();
    s32 hit = -1;
    s32 rows = Lb_PickRows();
    s32 i;
    f32 mx;
    f32 my;

    Ps_Prompt(0, "Choose");
    Ps_Prompt(2, "Back");
    if (!live) {
        return;
    }
    if (sTbLv.phase != 0 || (sTb->lbPick == 2 && !sTbLv.owner)) { /* (a match began; or no longer the leader) */
        sTb->lbPick = 0;
        return;
    }
    if (Lb_Pointer(&mx, &my)) {
        for (i = 0; i < n; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;

            if (Lb_PickBox(i, &x0, &y0, &x1, &y1) && mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                hit = i;
            }
        }
    }
    if ((ev & 1) && hit >= 0) {
        cur = hit;
    }
    if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
        cur = (cur + 1) % n;
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
        cur = (cur + n - 1) % n;
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
        cur = cur + cols < n ? cur + cols : cur % cols;
        Snd_PlaySe(1, 0);
    } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
        cur = cur - cols >= 0 ? cur - cols : ((n - 1) / cols) * cols + cur % cols < n ? ((n - 1) / cols) * cols + cur % cols : cur;
        Snd_PlaySe(1, 0);
    }
    sTb->lbPickCur = cur;
    if (cur / cols < sTb->lbPickTop) { /* (the cursor kept in the window) */
        sTb->lbPickTop = cur / cols;
    } else if (cur / cols >= sTb->lbPickTop + rows) {
        sTb->lbPickTop = cur / cols - rows + 1;
    }
    if ((ev & 2) && hit >= 0) {
        Lb_PickChoose(hit);
    } else if (pad->gamePressed & PADG_CROSS) {
        Lb_PickChoose(cur);
    } else if ((pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) || (ev & 4)) {
        Snd_PlaySe(1, 2);
        sTb->lbPick = 0;
    }
}

/* A plain frame t thick around a box (18 Nov 2026: the rounded pills under the square pictures looked broken). */
static void Lb_Frame(f32 x0, f32 y0, f32 x1, f32 y1, f32 t, u32 c) {
    Ps_Quad(x0 - t, y0 - t, x1 + t, y0 - t, x0 - t, y0, x1 + t, y0, c, c, c, c);
    Ps_Quad(x0 - t, y1, x1 + t, y1, x0 - t, y1 + t, x1 + t, y1 + t, c, c, c, c);
    Ps_Quad(x0 - t, y0, x0, y0, x0 - t, y1, x0, y1, c, c, c, c);
    Ps_Quad(x1, y0, x1 + t, y0, x1, y1, x1 + t, y1, c, c, c, c);
}

static void Lb_FsDraw(void);
static void Lb_MpDraw(void);

static void Lb_PickDraw(void) {
    if (sTb->lbPick == 1) {
        Lb_FsDraw();
        return;
    }
    Lb_MpDraw();
    return;
    PortLobbyView *v = &sTbLv;
    s32 n = Lb_PickCount();
    s32 i;
    f32 l = Ps_Left();
    u32 dim = Ps_Rgba(0, 0, 0, 0x50);

    Ps_Quad(l, 0.0f, 512.0f - l, 0.0f, l, 448.0f, 512.0f - l, 448.0f, dim, dim, dim, dim);
    Ps_Panel(TBO_KIT_WINDOW, Lb_X(40.0f), Lb_Y(50.0f), Lb_X(1240.0f), Lb_Y(690.0f), 0x80);
    for (i = 0; i < n; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        s32 id = Lb_PickId(i);
        s32 chosen = sTb->lbPick == 1 ? id == Port_LobbyFighter() - 1 : id == v->stage;

        if (!Lb_PickBox(i, &x0, &y0, &x1, &y1)) {
            continue;
        }
        if (i == sTb->lbPickCur) { /* (a light behind the one under the cursor) */
            u32 glow = Ps_Rgba(0xFF, 0xD8, 0x40, 0x30);

            Ps_Quad(x0, y0, x1, y0, x0, y1, x1, y1, glow, glow, glow, glow);
        }
        if (sTb->lbPick == 1) {
            Ps_Sprite(TBO_FACE_BASE + id, x0 + 1.0f, y0 + 1.0f, x1 - 1.0f, y1 - 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
        } else if (id >= 0) {
            Ps_Sprite(TBO_STAGE_BASE + id, x0 + 1.0f, y0 + 1.0f, x1 - 1.0f, y1 - 15.0f, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, x0 + 1.0f, y0 + 1.0f, x1 - 1.0f, y1 - 15.0f, 0x80);
        }
        if (i == sTb->lbPickCur) {
            Lb_Frame(x0, y0, x1, y1, 1.6f, Ps_Rgba(0xFF, 0xE0, 0x30, 0x80));
        } else if (chosen) {
            Lb_Frame(x0, y0, x1, y1, 0.9f, Ps_Rgba(0x50, 0xE0, 0x70, 0x80));
        }
    }
}

static void Lb_FsDrawText(void);
static void Lb_MpDrawText(void);

static void Lb_PickDrawText(void) {
    if (sTb->lbPick == 1) {
        Lb_FsDrawText();
        return;
    }
    Lb_MpDrawText();
    return;
    static char line[96];
    PortLobbyView *v = &sTbLv;
    s32 n = Lb_PickCount();
    s32 id = Lb_PickId(sTb->lbPickCur);
    const char *nm = 0;
    s32 i;

    Ps_Text(Lb_X(70.0f), Ps_TextTop(Lb_Y(84.0f), 0.7f), sTb->lbPick == 1 ? "CHOOSE YOUR FIGHTER" : "CHOOSE THE MAP", 0.7f, 0.0f, 1);
    Ps_Align(2);
    Ps_Text(Lb_X(1210.0f), Ps_TextTop(Lb_Y(84.0f), 0.42f), sTb->lbPick == 1 ? "ONLY YOU SEE THIS LIST" : "THE LEADER'S CHOICE", 0.42f, 0.0f, 3);
    Ps_Align(0);
    if (sTb->lbPick == 2) { /* each map's name under its picture */
        for (i = 0; i < n; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;
            s32 sid = Lb_PickId(i);
            const char *sn = 0;

            if (!Lb_PickBox(i, &x0, &y0, &x1, &y1)) {
                continue;
            }
            if (sid >= 0) {
                sn = Port_StageNameEn(sid);
            }
            if (sn != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
                Ps_Copy(line, (char *)sn, 96);
            } else {
                Ps_Copy(line, sid < 0 ? "PLAYERS CHOOSE" : "STAGE", 96);
            }
            Ps_Align(1);
            Ps_Text((x0 + x1) * 0.5f, Ps_TextTop(y1 - 7.0f, 0.3f), line, 0.3f, x1 - x0 - 2.0f, i == sTb->lbPickCur ? 1 : 0);
            Ps_Align(0);
        }
    }
    /* the one under the cursor, large */
    if (sTb->lbPick == 1) {
        nm = Port_FighterNameEn(id);
    } else if (id >= 0) {
        nm = Port_StageNameEn(id);
    }
    if (nm != NULL) {
        Ps_Copy(line, (char *)nm, 96);
    } else {
        Ps_Copy(line, sTb->lbPick == 1 ? "FIGHTER" : "PLAYERS CHOOSE THE MAP", 96);
    }
    Ps_Align(1);
    Ps_Text(Lb_X(640.0f), Ps_TextTop(Lb_Y(628.0f), 0.8f), line, 0.8f, Lb_X(1100.0f) - Lb_X(180.0f), 1);
    Ps_Text(Lb_X(640.0f), Ps_TextTop(Lb_Y(668.0f), 0.36f), "CROSS OR CLICK: CHOOSE      TRIANGLE OR RIGHT CLICK: BACK", 0.36f, 0.0f, 3);
    Ps_Align(0);
}


/* ---- the map page (Lb_Mp*: its tabs and list are above Lb_PickCount) ---- */
#define LB_MP_COLS 6
#define LB_MP_GX0 44.0f
#define LB_MP_GX1 848.0f
#define LB_MP_GY0 150.0f
#define LB_MP_GY1 612.0f
#define LB_MP_CH 92.0f

static s32 Lb_MpRows(void) {
    return (s32)((LB_MP_GY1 - LB_MP_GY0) / LB_MP_CH);
}

static s32 Lb_MpBox(s32 i, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    f32 cw = (LB_MP_GX1 - LB_MP_GX0) / (f32)LB_MP_COLS;
    s32 row = i / LB_MP_COLS - sTb->lbPickTop;
    f32 mx = LB_MP_GX0 + cw * (f32)(i % LB_MP_COLS);
    f32 my = LB_MP_GY0 + LB_MP_CH * (f32)row;

    *x0 = Lb_X(mx + 4.0f);
    *x1 = Lb_X(mx + cw - 4.0f);
    *y0 = Lb_Y(my + 4.0f);
    *y1 = Lb_Y(my + LB_MP_CH - 4.0f);
    return row >= 0 && row < Lb_MpRows();
}

static void Lb_MpTabBox(s32 t, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    static const f32 kA[5] = {72.0f, 182.0f, 322.0f, 462.0f, 640.0f};
    static const f32 kB[5] = {172.0f, 312.0f, 452.0f, 630.0f, 780.0f};

    *x0 = Lb_X(kA[t]);
    *x1 = Lb_X(kB[t]);
    *y0 = Lb_Y(100.0f);
    *y1 = Lb_Y(134.0f);
}

/* A star of five points (the mockup's pixels): the Special tab's mark. */
static void Lb_Star(f32 cx, f32 cy, f32 r, u32 c) {
    s32 k;

    for (k = 0; k < 5; k++) {
        f32 ao = (-90.0f + 72.0f * (f32)k) * 0.0174533f;
        f32 a0 = (-90.0f - 36.0f + 72.0f * (f32)k) * 0.0174533f;
        f32 a1 = (-90.0f + 36.0f + 72.0f * (f32)k) * 0.0174533f;
        f32 ri = r * 0.45f;

        Ps_Quad(Lb_X(cx), Lb_Y(cy), Lb_X(cx + cosf(a0) * ri), Lb_Y(cy + sinf(a0) * ri), Lb_X(cx + cosf(a1) * ri), Lb_Y(cy + sinf(a1) * ri),
                Lb_X(cx + cosf(ao) * r), Lb_Y(cy + sinf(ao) * r), c, c, c, c);
    }
}

/* What a map's name says of its time of day, else its own. */
static const char *Lb_MpTime(s32 id, const char *name) {
    s32 n;
    s32 i;

    if (name != NULL) {
        for (n = 0; name[n] != 0; n++) {
        }
        for (i = 0; i + 3 <= n; i++) {
            const char *p = name + i;

            if (p[0] == 'N' && p[1] == 'i' && p[2] == 'g') {
                return "NIGHT";
            }
            if (p[0] == 'E' && p[1] == 'v' && p[2] == 'e') {
                return "EVENING";
            }
            if (p[0] == 'N' && p[1] == 'o' && p[2] == 'o') {
                return "NOON";
            }
            if (p[0] == 'D' && p[1] == 'a' && p[2] == 'y') {
                return "DAY";
            }
        }
    }
    if (id == 8) {
        return "TIMELESS";
    }
    if (id == 16 || id == 18) {
        return "ALWAYS DARK";
    }
    return id >= 35 ? "-" : "DAY";
}

static void Lb_MpUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 n = sLbMpCount;
    s32 rows = Lb_MpRows();
    s32 cur = sTb->lbPickCur;
    s32 ev = Port_MenuPointerPoll();
    s32 hit = -1;
    s32 tab = -1;
    s32 newTab = -1;
    s32 i;
    f32 mx;
    f32 my;

    Ps_Prompt(0, "Select");
    Ps_Prompt(4, "Back");
    Ps_Prompt(2, "Random");
    if (!live) {
        return;
    }
    if (sTbLv.phase != 0 || !sTbLv.owner) { /* (a match began; or no longer the leader) */
        sTb->lbPick = 0;
        return;
    }
    sLbFsSeed = sLbFsSeed * 1103515245u + 12345u;
    if (cur >= n) {
        cur = n > 0 ? n - 1 : 0;
    }
    if (Lb_Pointer(&mx, &my)) {
        for (i = 0; i < n; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;

            if (Lb_MpBox(i, &x0, &y0, &x1, &y1) && mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                hit = i;
            }
        }
        for (i = 0; i < 5; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;

            Lb_MpTabBox(i, &x0, &y0, &x1, &y1);
            if (mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                tab = i;
            }
        }
    }
    if ((ev & 1) && hit >= 0) {
        cur = hit;
    }
    if (n > 0) {
        if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
            cur = (cur + 1) % n;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
            cur = (cur + n - 1) % n;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
            cur = cur + LB_MP_COLS < n ? cur + LB_MP_COLS : cur % LB_MP_COLS;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
            s32 last = ((n - 1) / LB_MP_COLS) * LB_MP_COLS + cur % LB_MP_COLS;

            cur = cur - LB_MP_COLS >= 0 ? cur - LB_MP_COLS : last < n ? last : last - LB_MP_COLS;
            Snd_PlaySe(1, 0);
        }
    }
    if (pad->gamePressed & PADG_L1) {
        newTab = (sLbMpCat + 4) % 5;
    } else if (pad->gamePressed & PADG_R1) {
        newTab = (sLbMpCat + 1) % 5;
    } else if ((ev & 2) && tab >= 0) {
        newTab = tab;
    }
    if (newTab >= 0 && newTab != sLbMpCat) {
        s32 id = n > 0 ? sLbMpList[cur] : -2;

        sLbMpCat = newTab;
        Lb_MpFilter();
        n = sLbMpCount;
        cur = 0;
        for (i = 0; i < n; i++) {
            if (sLbMpList[i] == id) {
                cur = i;
            }
        }
        sTb->lbPickTop = 0;
        Snd_PlaySe(1, 0);
        ev &= ~2;
    }
    if ((pad->gamePressed & PADG_TRIANGLE) && n > 0) { /* Random */
        cur = (s32)((sLbFsSeed >> 8) % (u32)n);
        Snd_PlaySe(1, 0);
    }
    sTb->lbPickCur = cur;
    if (cur / LB_MP_COLS < sTb->lbPickTop) {
        sTb->lbPickTop = cur / LB_MP_COLS;
    } else if (cur / LB_MP_COLS >= sTb->lbPickTop + rows) {
        sTb->lbPickTop = cur / LB_MP_COLS - rows + 1;
    }
    if ((ev & 2) && hit >= 0) {
        Lb_PickChoose(hit);
    } else if ((pad->gamePressed & PADG_CROSS) && n > 0) {
        Lb_PickChoose(cur);
    } else if ((pad->gamePressed & PADG_CIRCLE) || (ev & 4)) {
        Snd_PlaySe(1, 2);
        sTb->lbPick = 0;
    }
}

static void Lb_MpDraw(void) {
    s32 n = sLbMpCount;
    s32 cur = sTb->lbPickCur < n ? sTb->lbPickCur : 0;
    s32 id = n > 0 ? sLbMpList[cur] : -2;
    f32 l = Ps_Left();
    f32 t = (f32)(sLbTick++) / 60.0f;
    s32 i;

    Ps_Rect(l, 0.0f, 512.0f - l, 448.0f, Ps_Rgba(0x08, 0x10, 0x3C, 0x6C), Ps_Rgba(0x02, 0x06, 0x1C, 0x78));
    /* the title's plate and its Dragon Ball */
    Ps_Quad(Lb_X(84.0f), Lb_Y(26.0f), Lb_X(620.0f), Lb_Y(26.0f), Lb_X(58.0f), Lb_Y(86.0f), Lb_X(594.0f), Lb_Y(86.0f),
            Ps_Rgba(0x10, 0x30, 0x90, 0x70), Ps_Rgba(0x04, 0x10, 0x40, 0x40), Ps_Rgba(0x10, 0x30, 0x90, 0x70), Ps_Rgba(0x04, 0x10, 0x40, 0x10));
    Ps_Quad(Lb_X(58.0f), Lb_Y(84.0f), Lb_X(620.0f), Lb_Y(84.0f), Lb_X(56.0f), Lb_Y(87.0f), Lb_X(618.0f), Lb_Y(87.0f),
            Ps_Rgba(0x60, 0xD0, 0xFF, 0x80), Ps_Rgba(0x60, 0xD0, 0xFF, 0x00), Ps_Rgba(0x60, 0xD0, 0xFF, 0x80), Ps_Rgba(0x60, 0xD0, 0xFF, 0x00));
    Lb_Ball(66.0f, 56.0f, 30.0f, MM2_BALL_LIT_4, 1.0f, t);
    /* the left panel: tabs and grid */
    Ps_Rect(Lb_X(30.0f), Lb_Y(140.0f), Lb_X(862.0f), Lb_Y(652.0f), Ps_Rgba(0x0C, 0x1A, 0x50, 0x64), Ps_Rgba(0x06, 0x0C, 0x2C, 0x6C));
    Lb_Frame(Lb_X(30.0f), Lb_Y(140.0f), Lb_X(862.0f), Lb_Y(652.0f), 1.0f, Ps_Rgba(0x40, 0x98, 0xFF, 0x68));
    for (i = 0; i < 5; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        f32 a;

        Lb_MpTabBox(i, &x0, &y0, &x1, &y1);
        if (i == sLbMpCat) {
            Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x50, 0xC0, 0xFF, 0x80), Ps_Rgba(0x10, 0x60, 0xE0, 0x80));
            Lb_Frame(x0, y0, x1, y1, 0.6f, Ps_Rgba(0xC0, 0xF0, 0xFF, 0x80));
        } else {
            Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x14, 0x24, 0x60, 0x58), Ps_Rgba(0x0A, 0x14, 0x3C, 0x58));
            Lb_Frame(x0, y0, x1, y1, 0.5f, Ps_Rgba(0x40, 0x84, 0xE0, 0x40));
        }
        a = i == 1 ? 182.0f : i == 2 ? 322.0f : i == 3 ? 462.0f : 640.0f;
        if (i == 1) {
            Lb_Pic(TBO_LB2_I_GLOBE, a + 10.0f, 105.0f, a + 34.0f, 129.0f, 0x80);
        } else if (i == 2) {
            Ps_Disc(Lb_X(a + 22.0f), Lb_Y(117.0f), Lb_Y(10.0f), Ps_Rgba(0xB0, 0x90, 0xFF, 0x80), Ps_Rgba(0x50, 0x30, 0xC0, 0x80));
            Ps_Rect(Lb_X(a + 8.0f), Lb_Y(116.0f), Lb_X(a + 36.0f), Lb_Y(118.5f), Ps_Rgba(0xE0, 0xD8, 0xFF, 0x80), Ps_Rgba(0xE0, 0xD8, 0xFF, 0x80));
        } else if (i == 3) {
            Lb_Pic(TBO_LB2_R_RANK, a + 8.0f, 103.0f, a + 36.0f, 131.0f, 0x80);
        } else if (i == 4) {
            Lb_Star(a + 22.0f, 117.0f, 12.0f, Ps_Rgba(0xFF, 0xD0, 0x30, 0x80));
        }
    }
    for (i = 0; i < n; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        f32 nb;
        s32 sid = sLbMpList[i];

        if (!Lb_MpBox(i, &x0, &y0, &x1, &y1)) {
            continue;
        }
        nb = y1 - Lb_Y(22.0f) + Lb_Y(0.0f);
        Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x14, 0x24, 0x60, 0x78), Ps_Rgba(0x08, 0x10, 0x34, 0x78));
        if (sid >= 0) {
            Ps_Sprite(TBO_STAGE_BASE + sid, x0 + 1.0f, y0 + 1.0f, x1 - 1.0f, nb, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
        } else {
            Ps_Rect(x0 + 1.0f, y0 + 1.0f, x1 - 1.0f, nb, Ps_Rgba(0x30, 0x60, 0xC0, 0x80), Ps_Rgba(0x10, 0x28, 0x70, 0x80));
            Lb_Ball(LB_MP_GX0 + (LB_MP_GX1 - LB_MP_GX0) / (f32)LB_MP_COLS * ((f32)(i % LB_MP_COLS) + 0.5f),
                    LB_MP_GY0 + LB_MP_CH * (f32)(i / LB_MP_COLS - sTb->lbPickTop) + 36.0f, 20.0f, MM2_BALL_LIT_1, 0.8f, t);
        }
        Ps_Rect(x0, nb, x1, y1, Ps_Rgba(0x06, 0x0E, 0x30, 0x7C), Ps_Rgba(0x04, 0x08, 0x20, 0x7C));
        if (i == cur) {
            Lb_Frame(x0 - 1.5f, y0 - 1.5f, x1 + 1.5f, y1 + 1.5f, 2.0f, Ps_Rgba(0xFF, 0xC8, 0x30, 0x50));
            Lb_Frame(x0, y0, x1, y1, 1.3f, Ps_Rgba(0xFF, 0xE8, 0x60, 0x80));
        } else if (sid == sTbLv.stage) {
            Lb_Frame(x0, y0, x1, y1, 1.0f, Ps_Rgba(0x50, 0xE0, 0x70, 0x80));
        } else {
            Lb_Frame(x0, y0, x1, y1, 0.5f, Ps_Rgba(0x50, 0x90, 0xF0, 0x50));
        }
    }
    { /* the scroll bar */
        s32 rowsAll = (n + LB_MP_COLS - 1) / LB_MP_COLS;
        f32 t0 = Lb_Y(LB_MP_GY0 + 4.0f);
        f32 t1 = Lb_Y(LB_MP_GY1 - 4.0f);

        if (rowsAll > Lb_MpRows()) {
            f32 a = t0 + (t1 - t0) * (f32)sTb->lbPickTop / (f32)rowsAll;
            f32 b = t0 + (t1 - t0) * (f32)(sTb->lbPickTop + Lb_MpRows()) / (f32)rowsAll;

            Ps_Rect(Lb_X(851.0f), t0, Lb_X(856.0f), t1, Ps_Rgba(0x10, 0x20, 0x50, 0x70), Ps_Rgba(0x10, 0x20, 0x50, 0x70));
            Ps_Rect(Lb_X(850.0f), a, Lb_X(857.0f), b, Ps_Rgba(0x90, 0xE0, 0xFF, 0x80), Ps_Rgba(0x30, 0x90, 0xFF, 0x80));
        }
    }
    /* the right panel: the map large, its name, what it is */
    Ps_Rect(Lb_X(878.0f), Lb_Y(150.0f), Lb_X(1262.0f), Lb_Y(640.0f), Ps_Rgba(0x0C, 0x1C, 0x58, 0x6C), Ps_Rgba(0x05, 0x0C, 0x30, 0x74));
    Lb_Frame(Lb_X(878.0f), Lb_Y(150.0f), Lb_X(1262.0f), Lb_Y(640.0f), 1.2f, Ps_Rgba(0x50, 0xB0, 0xFF, 0x70));
    Lb_Frame(Lb_X(878.0f) - 2.0f, Lb_Y(150.0f) - 2.0f, Lb_X(1262.0f) + 2.0f, Lb_Y(640.0f) + 2.0f, 1.5f, Ps_Rgba(0x30, 0x80, 0xFF, 0x30));
    if (id >= 0) {
        Ps_Sprite(TBO_STAGE_BASE + id, Lb_X(890.0f), Lb_Y(162.0f), Lb_X(1250.0f), Lb_Y(364.0f), 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
    } else if (id == -1) {
        Ps_Rect(Lb_X(890.0f), Lb_Y(162.0f), Lb_X(1250.0f), Lb_Y(364.0f), Ps_Rgba(0x30, 0x60, 0xC0, 0x80), Ps_Rgba(0x10, 0x28, 0x70, 0x80));
        Lb_Ball(1070.0f, 263.0f, 56.0f, MM2_BALL_LIT_1, 1.0f, t);
    }
    Lb_Frame(Lb_X(890.0f), Lb_Y(162.0f), Lb_X(1250.0f), Lb_Y(364.0f), 0.8f, Ps_Rgba(0x80, 0xD0, 0xFF, 0x70));
    Ps_Rect(Lb_X(894.0f), Lb_Y(430.0f), Lb_X(1246.0f), Lb_Y(431.5f), Ps_Rgba(0x80, 0xD0, 0xFF, 0x70), Ps_Rgba(0x80, 0xD0, 0xFF, 0x70));
    Ps_Rect(Lb_X(894.0f), Lb_Y(486.0f), Lb_X(1246.0f), Lb_Y(487.0f), Ps_Rgba(0x80, 0xD0, 0xFF, 0x50), Ps_Rgba(0x80, 0xD0, 0xFF, 0x50));
    Lb_Pic(TBO_LB2_I_PIN, 900.0f, 506.0f, 920.0f, 530.0f, 0x80);
    Ps_Disc(Lb_X(910.0f), Lb_Y(560.0f), Lb_Y(9.0f), Ps_Rgba(0xFF, 0xE0, 0x50, 0x80), Ps_Rgba(0xFF, 0x90, 0x10, 0x80));
}

static void Lb_MpDrawText(void) {
    static char line[96];
    s32 n = sLbMpCount;
    s32 cur = sTb->lbPickCur < n ? sTb->lbPickCur : 0;
    s32 id = n > 0 ? sLbMpList[cur] : -2;
    const char *nm = 0;
    s32 i;

    Ps_TextExOuter(Lb_X(110.0f), Ps_TextTop(Lb_Y(56.0f), 0.9f), "CHOOSE THE MAP", 0.9f, Lb_X(590.0f) - Lb_X(110.0f),
                   Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80), Ps_Rgba(0x70, 0xD4, 0xFF, 0x80), Ps_Rgba(0x06, 0x16, 0x50, 0x80),
                   Ps_Rgba(0x10, 0x50, 0xFF, 0x50), 2.0f);
    Lb_Txt(1258.0f, 76.0f, "THE LEADER'S CHOICE", 0.42f, 0.0f, 2, LB_CYAN);
    for (i = 0; i < 5; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        Lb_MpTabBox(i, &x0, &y0, &x1, &y1);
        Ps_Copy(line, (char *)kLbMpTab[i], 96);
        Ps_Align(1);
        Ps_Text(i == 0 ? (x0 + x1) * 0.5f : (x0 + x1) * 0.5f + (Lb_X(18.0f) - Lb_X(0.0f)), Ps_TextTop((y0 + y1) * 0.5f, 0.46f), line, 0.46f,
                x1 - x0 - (Lb_X(40.0f) - Lb_X(0.0f)), i == sLbMpCat ? 0 : 4);
        Ps_Align(0);
    }
    for (i = 0; i < n; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        s32 sid = sLbMpList[i];
        const char *sn = 0;

        if (!Lb_MpBox(i, &x0, &y0, &x1, &y1)) {
            continue;
        }
        if (sid >= 0) {
            sn = Port_StageNameEn(sid);
        }
        if (sn != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
            Ps_Copy(line, (char *)sn, 96);
        } else {
            Ps_Copy(line, sid < 0 ? "PLAYERS CHOOSE" : "STAGE", 96);
        }
        Ps_Align(1);
        Ps_Text((x0 + x1) * 0.5f, Ps_TextTop(y1 - (Lb_Y(11.0f) - Lb_Y(0.0f)), 0.36f), line, 0.36f, x1 - x0 - 3.0f, i == cur ? 1 : 0);
        Ps_Align(0);
    }
    if (n == 0) {
        Lb_Txt(446.0f, 380.0f, "NO MAPS IN THIS GROUP", 0.5f, 0.0f, 1, LB_GREY);
    }
    if (id == -2) {
        return;
    }
    if (id >= 0) {
        nm = Port_StageNameEn(id);
    }
    if (nm != NULL) {
        Ps_Copy(line, (char *)nm, 96);
    } else {
        Ps_Copy(line, id < 0 ? "PLAYERS CHOOSE" : "STAGE", 96);
    }
    Ps_TextExOuter(Lb_X(896.0f), Ps_TextTop(Lb_Y(400.0f), 0.95f), line, 0.95f, Lb_X(1250.0f) - Lb_X(896.0f), Ps_Rgba(0xFF, 0xF0, 0x90, 0x80),
                   Ps_Rgba(0xFF, 0x9C, 0x1E, 0x80), Ps_Rgba(0x3A, 0x16, 0x00, 0x80), Ps_Rgba(0x00, 0x00, 0x00, 0x40), 2.0f);
    Lb_Txt(898.0f, 458.0f, id < 0 ? "Both players pick; the game takes one of them." : id >= 35 ? "An added map: everyone needs the same files."
           : Lb_MpCatOf(id) == 3 ? "An arena made for legendary battles!" : Lb_MpCatOf(id) == 2 ? "A battle far away from Earth!"
           : Lb_MpCatOf(id) == 4 ? "A place like no other!" : "Wide open ground for an all-out fight!", 0.46f, 346.0f, 0, LB_WHITE);
    Lb_Txt(930.0f, 518.0f, "ENVIRONMENT:", 0.46f, 0.0f, 0, LB_CYAN);
    Lb_Txt(1058.0f, 518.0f, id < 0 ? "ANY" : id >= 35 ? "ADDED MAP" : (char *)kLbMpEnv[id], 0.46f, 190.0f, 0, LB_WHITE);
    Lb_Txt(930.0f, 560.0f, "TIME OF DAY:", 0.46f, 0.0f, 0, LB_CYAN);
    Lb_Txt(1058.0f, 560.0f, id < 0 ? "ANY" : (char *)Lb_MpTime(id, line), 0.46f, 190.0f, 0, LB_WHITE);
}

/* ---- the lobby's player selection (Lb_Fs*: the tables, the tab and its list are above Lb_PickCount) ---- */
#include "sys/common.h" /* (gCommonRes: the fighters' numbers) */

/* The game's numbers for fighter `id`: health and ki at the start (10000 a bar, 20000 a ki bar), blast stocks.
   0 when the table is not there or looks wrong (then nothing is shown rather than a guess). */
static s32 Lb_FsStats(s32 id, s32 *hp, s32 *ki, s32 *bl) {
    s32 b = Lb_FsBase(id);
    u32 *f;
    s32 *t;

    if (gCommonRes == NULL || gCommonRes->data[0] == NULL || b < 0 || b >= 161) {
        return 0;
    }
    f = (u32 *)gCommonRes->data[0];
    if (f[8] < 0x40 || (f[8] & 3) != 0 || f[8] + 161 * 16 > (u32)gCommonRes->size[0]) {
        return 0;
    }
    t = (s32 *)(f + f[8] / 4) + b * 4;
    if (t[0] <= 0 || t[0] > 1000000 || t[3] < 0 || t[3] > 20) {
        return 0;
    }
    *hp = Port_CharaStat(id, 0, t[0]) * Port_HealthX(); /* (as the fight gives it: btl_char_member.c) */
    *ki = Port_CharaStat(id, 1, t[1]);
    *bl = Port_CharaStat(id, 2, t[3]);
    return 1;
}

/* Fighter id's forms (itself among them, in the disc's order): an added fighter is its own only. */
static s32 Lb_FsForms(s32 id, s32 *out, s32 max) {
    s32 n = 0;
    s32 i;

    if (id < 0 || id >= 161) {
        out[n++] = id;
        return n;
    }
    for (i = kLbFsFirst[id]; i < 161 && n < max; i++) {
        if (kLbFsFirst[i] == kLbFsFirst[id]) {
            out[n++] = i;
        }
    }
    return n;
}

static s32 Lb_FsRows(void) {
    return (s32)((LB_FS_GY1 - LB_FS_GY0) / LB_FS_CH);
}

static s32 Lb_FsPages(void) {
    s32 rows = (sLbFsCount + LB_FS_COLS - 1) / LB_FS_COLS;

    return rows <= Lb_FsRows() ? 1 : (rows - Lb_FsRows() + Lb_FsRows() - 1) / Lb_FsRows() + 1;
}

/* Cell i's box (page units); 0 when it is not in the window. */
static s32 Lb_FsBox(s32 i, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    f32 cw = (LB_FS_GX1 - LB_FS_GX0) / (f32)LB_FS_COLS;
    s32 row = i / LB_FS_COLS - sTb->lbPickTop;
    f32 mx = LB_FS_GX0 + cw * (f32)(i % LB_FS_COLS);
    f32 my = LB_FS_GY0 + LB_FS_CH * (f32)row;

    *x0 = Lb_X(mx + 3.0f);
    *x1 = Lb_X(mx + cw - 3.0f);
    *y0 = Lb_Y(my + 3.0f);
    *y1 = Lb_Y(my + LB_FS_CH - 3.0f);
    return row >= 0 && row < Lb_FsRows();
}

/* Tab t's box: ALL a short one, then six of the same width. */
static void Lb_FsTabBox(s32 t, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    f32 a = t == 0 ? 50.0f : 122.0f + 104.5f * (f32)(t - 1); /* (eight: Majin Buu and Destroyer added) */
    f32 b = t == 0 ? 116.0f : a + 99.0f;

    *x0 = Lb_X(a);
    *x1 = Lb_X(b);
    *y0 = Lb_Y(106.0f);
    *y1 = Lb_Y(136.0f);
}

/* Form k of n's box, under the numbers on the right. */
static void Lb_FsFormBox(s32 k, s32 n, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    f32 w = 66.0f;
    f32 gap = 8.0f;
    f32 left = 1078.0f - ((f32)n * w + (f32)(n - 1) * gap) * 0.5f;

    *x0 = Lb_X(left + (w + gap) * (f32)k);
    *x1 = Lb_X(left + (w + gap) * (f32)k + w);
    *y0 = Lb_Y(578.0f);
    *y1 = Lb_Y(634.0f);
}

/* The page arrows: -1 the left one, 1 the right one, 0 none at (x, y). */
static s32 Lb_FsArrowAt(f32 x, f32 y) {
    if (y < Lb_Y(612.0f) || y > Lb_Y(644.0f)) {
        return 0;
    }
    if (x >= Lb_X(446.0f) && x <= Lb_X(478.0f)) {
        return -1;
    }
    if (x >= Lb_X(522.0f) && x <= Lb_X(554.0f)) {
        return 1;
    }
    return 0;
}

static void Lb_FsChooseId(s32 id) {
    Port_LobbyFighterSet(id + 1);
    Tb_Note("YOUR FIGHTER IS CHANGED");
    Snd_PlaySe(1, 1);
    sTb->lbPick = 0;
}

static void Lb_FsUpdate(s32 live) {
    Pad *pad = &gPad[0];
    s32 n = sLbFsCount;
    s32 rows = Lb_FsRows();
    s32 cur = sTb->lbPickCur;
    s32 ev = Port_MenuPointerPoll();
    s32 hit = -1;
    s32 tab = -1;
    s32 form = -1;
    s32 arrow = 0;
    s32 newTab = -1;
    s32 forms[8];
    s32 nf = 0;
    s32 i;
    f32 mx;
    f32 my;

    Ps_Prompt(0, "Select");
    Ps_Prompt(4, "Back");
    Ps_Prompt(2, "Random");
    if (!live) {
        return;
    }
    if (sTbLv.phase != 0) { /* (a match began) */
        sTb->lbPick = 0;
        return;
    }
    sLbFsSeed = sLbFsSeed * 1103515245u + 12345u;
    if (cur >= n) {
        cur = n > 0 ? n - 1 : 0;
    }
    if (n > 0) {
        nf = Lb_FsForms(sLbFsList[cur], forms, 6);
    }
    if (Lb_Pointer(&mx, &my)) {
        for (i = 0; i < n; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;

            if (Lb_FsBox(i, &x0, &y0, &x1, &y1) && mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                hit = i;
            }
        }
        for (i = 0; i < 8; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;

            Lb_FsTabBox(i, &x0, &y0, &x1, &y1);
            if (mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                tab = i;
            }
        }
        for (i = 0; i < nf; i++) {
            f32 x0;
            f32 y0;
            f32 x1;
            f32 y1;

            Lb_FsFormBox(i, nf, &x0, &y0, &x1, &y1);
            if (mx >= x0 && mx <= x1 && my >= y0 && my <= y1) {
                form = i;
            }
        }
        arrow = Lb_FsArrowAt(mx, my);
    }
    if ((ev & 1) && hit >= 0) {
        cur = hit;
    }
    if (n > 0) {
        if (pad->gameRepeat & (PADG_RIGHT | PADG_RIGHT2)) {
            cur = (cur + 1) % n;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_LEFT | PADG_LEFT2)) {
            cur = (cur + n - 1) % n;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
            cur = cur + LB_FS_COLS < n ? cur + LB_FS_COLS : cur % LB_FS_COLS;
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
            s32 last = ((n - 1) / LB_FS_COLS) * LB_FS_COLS + cur % LB_FS_COLS;

            cur = cur - LB_FS_COLS >= 0 ? cur - LB_FS_COLS : last < n ? last : last - LB_FS_COLS;
            Snd_PlaySe(1, 0);
        }
    }
    if (pad->gamePressed & PADG_L1) { /* the tabs: L1 / R1, or a click */
        newTab = (sLbFsRace + 7) % 8;
    } else if (pad->gamePressed & PADG_R1) {
        newTab = (sLbFsRace + 1) % 8;
    } else if ((ev & 2) && tab >= 0) {
        newTab = tab;
    }
    if (newTab >= 0 && newTab != sLbFsRace) { /* (the cursor stays on its fighter when the new tab has it) */
        s32 id = n > 0 ? sLbFsList[cur] : -1;

        sLbFsRace = newTab;
        Lb_FsFilter();
        n = sLbFsCount;
        cur = 0;
        for (i = 0; i < n; i++) {
            if (sLbFsList[i] == id) {
                cur = i;
            }
        }
        sTb->lbPickTop = 0;
        Snd_PlaySe(1, 0);
        ev &= ~2;
    }
    if (((ev & 2) && arrow != 0) || (pad->gameRepeat & (PADG_L2 | PADG_R2))) { /* a page */
        s32 dir = arrow != 0 ? arrow : (pad->gameRepeat & PADG_L2) ? -1 : 1;
        s32 maxTop = (n - 1) / LB_FS_COLS - rows + 1;
        s32 top = sTb->lbPickTop + dir * rows;

        if (maxTop < 0) {
            maxTop = 0;
        }
        top = top < 0 ? 0 : top > maxTop ? maxTop : top;
        if (top != sTb->lbPickTop && n > 0) {
            sTb->lbPickTop = top;
            cur = top * LB_FS_COLS + cur % LB_FS_COLS;
            cur = cur >= n ? n - 1 : cur;
            Snd_PlaySe(1, 0);
        }
        ev &= ~2;
    }
    if ((pad->gamePressed & PADG_TRIANGLE) && n > 0) { /* Random: the cursor to one of the tab's fighters */
        cur = (s32)((sLbFsSeed >> 8) % (u32)n);
        Snd_PlaySe(1, 0);
    }
    sTb->lbPickCur = cur;
    if (cur / LB_FS_COLS < sTb->lbPickTop) { /* (the cursor kept in the window) */
        sTb->lbPickTop = cur / LB_FS_COLS;
    } else if (cur / LB_FS_COLS >= sTb->lbPickTop + rows) {
        sTb->lbPickTop = cur / LB_FS_COLS - rows + 1;
    }
    if ((ev & 2) && hit >= 0) {
        Lb_PickChoose(hit);
    } else if ((ev & 2) && form >= 0) {
        Lb_FsChooseId(forms[form]);
    } else if ((pad->gamePressed & PADG_CROSS) && n > 0) {
        Lb_PickChoose(cur);
    } else if ((pad->gamePressed & PADG_CIRCLE) || (ev & 4)) {
        Snd_PlaySe(1, 2);
        sTb->lbPick = 0;
    }
}

/* A face in a tile: the tile, then the picture square on the screen in its middle. */
static void Lb_FsTile(s32 id, f32 x0, f32 y0, f32 x1, f32 y1) {
    f32 cx = (x0 + x1) * 0.5f;
    f32 cy = (y0 + y1) * 0.5f;
    f32 h = (y1 - y0) - 2.0f;
    f32 w = h * (Lb_X(100.0f) - Lb_X(0.0f)) / Lb_Y(100.0f); /* (a mockup pixel is square on the screen) */

    Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x1E, 0x34, 0x80, 0x70), Ps_Rgba(0x0A, 0x14, 0x40, 0x70));
    Lb_Frame(x0, y0, x1, y1, 0.5f, Ps_Rgba(0x3C, 0x68, 0xC8, 0x50));
    if (w > x1 - x0 - 2.0f) {
        w = x1 - x0 - 2.0f;
    }
    Ps_Sprite(TBO_FACE_BASE + id, cx - w * 0.5f, cy - h * 0.5f, cx + w * 0.5f, cy + h * 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
}

static void Lb_FsCursor(f32 x0, f32 y0, f32 x1, f32 y1) {
    Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x60, 0xC8, 0xFF, 0x28), Ps_Rgba(0x60, 0xC8, 0xFF, 0x10));
    Lb_Frame(x0 - 1.0f, y0 - 1.0f, x1 + 1.0f, y1 + 1.0f, 1.2f, Ps_Rgba(0x40, 0xB0, 0xFF, 0x60));
    Lb_Frame(x0, y0, x1, y1, 1.0f, Ps_Rgba(0xF0, 0xFC, 0xFF, 0x80));
}

static void Lb_FsDraw(void) {
    s32 n = sLbFsCount;
    s32 cur = sTb->lbPickCur < n ? sTb->lbPickCur : 0;
    s32 id = n > 0 ? sLbFsList[cur] : -1;
    s32 mine = Port_LobbyFighter() - 1;
    f32 l = Ps_Left();
    s32 forms[8];
    s32 nf = 0;
    s32 hp;
    s32 ki;
    s32 bl;
    s32 i;

    /* the page over the lobby: night blue */
    Ps_Rect(l, 0.0f, 512.0f - l, 448.0f, Ps_Rgba(0x08, 0x10, 0x3C, 0x6C), Ps_Rgba(0x02, 0x06, 0x1C, 0x78));
    Ps_Disc(Lb_X(1085.0f), Lb_Y(230.0f), Lb_Y(210.0f), Ps_Rgba(0x30, 0x78, 0xFF, 0x38), Ps_Rgba(0x10, 0x30, 0xA0, 0x00));
    /* the title's plate */
    Ps_Quad(Lb_X(84.0f), Lb_Y(34.0f), Lb_X(640.0f), Lb_Y(34.0f), Lb_X(58.0f), Lb_Y(90.0f), Lb_X(614.0f), Lb_Y(90.0f),
            Ps_Rgba(0x10, 0x30, 0x90, 0x70), Ps_Rgba(0x04, 0x10, 0x40, 0x40), Ps_Rgba(0x10, 0x30, 0x90, 0x70), Ps_Rgba(0x04, 0x10, 0x40, 0x10));
    Ps_Quad(Lb_X(58.0f), Lb_Y(88.0f), Lb_X(640.0f), Lb_Y(88.0f), Lb_X(56.0f), Lb_Y(91.0f), Lb_X(638.0f), Lb_Y(91.0f),
            Ps_Rgba(0x60, 0xD0, 0xFF, 0x80), Ps_Rgba(0x60, 0xD0, 0xFF, 0x00), Ps_Rgba(0x60, 0xD0, 0xFF, 0x80), Ps_Rgba(0x60, 0xD0, 0xFF, 0x00));
    Ps_Quad(Lb_X(66.0f), Lb_Y(40.0f), Lb_X(74.0f), Lb_Y(40.0f), Lb_X(46.0f), Lb_Y(86.0f), Lb_X(54.0f), Lb_Y(86.0f),
            Ps_Rgba(0x80, 0xE0, 0xFF, 0x80), Ps_Rgba(0x80, 0xE0, 0xFF, 0x80), Ps_Rgba(0x20, 0x80, 0xFF, 0x80), Ps_Rgba(0x20, 0x80, 0xFF, 0x80));

    /* the left panel: tabs, grid, footer */
    Ps_Rect(Lb_X(33.0f), Lb_Y(98.0f), Lb_X(872.0f), Lb_Y(652.0f), Ps_Rgba(0x0C, 0x1A, 0x50, 0x64), Ps_Rgba(0x06, 0x0C, 0x2C, 0x6C));
    Lb_Frame(Lb_X(33.0f), Lb_Y(98.0f), Lb_X(872.0f), Lb_Y(652.0f), 0.8f, Ps_Rgba(0x40, 0x90, 0xFF, 0x60));
    for (i = 0; i < 8; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        Lb_FsTabBox(i, &x0, &y0, &x1, &y1);
        if (i == sLbFsRace) {
            Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x50, 0xC0, 0xFF, 0x80), Ps_Rgba(0x10, 0x60, 0xE0, 0x80));
            Lb_Frame(x0, y0, x1, y1, 0.6f, Ps_Rgba(0xC0, 0xF0, 0xFF, 0x80));
        } else {
            Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x14, 0x24, 0x60, 0x50), Ps_Rgba(0x0A, 0x14, 0x3C, 0x50));
        }
        if (i > 0) {
            Ps_Disc(x0 + Lb_X(18.0f) - Lb_X(0.0f), (y0 + y1) * 0.5f, Lb_Y(8.0f), Lb_FsRaceColor(i, 0x80), Ps_Mix(Lb_FsRaceColor(i, 0x80), Ps_Rgba(0, 0, 0, 0x80), 0.5f));
        }
    }
    Ps_Rect(Lb_X(52.0f), Lb_Y(141.0f), Lb_X(852.0f), Lb_Y(142.0f), Ps_Rgba(0x40, 0x90, 0xFF, 0x40), Ps_Rgba(0x40, 0x90, 0xFF, 0x40));
    for (i = 0; i < n; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        if (!Lb_FsBox(i, &x0, &y0, &x1, &y1)) {
            continue;
        }
        Lb_FsTile(sLbFsList[i], x0, y0, x1, y1);
        if (i == cur) {
            Lb_FsCursor(x0, y0, x1, y1);
        } else if (sLbFsList[i] == mine) {
            Lb_Frame(x0, y0, x1, y1, 1.0f, Ps_Rgba(0x50, 0xE0, 0x70, 0x80));
        }
    }
    { /* the scroll bar */
        s32 rowsAll = (n + LB_FS_COLS - 1) / LB_FS_COLS;
        f32 t0 = Lb_Y(LB_FS_GY0 + 3.0f);
        f32 t1 = Lb_Y(LB_FS_GY1 - 3.0f);

        Ps_Rect(Lb_X(852.0f), t0, Lb_X(857.0f), t1, Ps_Rgba(0x10, 0x20, 0x50, 0x70), Ps_Rgba(0x10, 0x20, 0x50, 0x70));
        if (rowsAll > Lb_FsRows()) {
            f32 a = t0 + (t1 - t0) * (f32)sTb->lbPickTop / (f32)rowsAll;
            f32 b = t0 + (t1 - t0) * (f32)(sTb->lbPickTop + Lb_FsRows()) / (f32)rowsAll;

            Ps_Rect(Lb_X(851.0f), a, Lb_X(858.0f), b, Ps_Rgba(0x90, 0xE0, 0xFF, 0x80), Ps_Rgba(0x30, 0x90, 0xFF, 0x80));
        }
    }
    Ps_Disc(Lb_X(64.0f), Lb_Y(628.0f), Lb_Y(9.0f), Ps_Rgba(0x40, 0xA0, 0xFF, 0x80), Ps_Rgba(0x20, 0x60, 0xD0, 0x80));
    Ps_Disc(Lb_X(462.0f), Lb_Y(628.0f), Lb_Y(14.0f), Ps_Rgba(0x20, 0x44, 0xA0, 0x78), Ps_Rgba(0x40, 0x90, 0xFF, 0x78));
    Ps_Disc(Lb_X(538.0f), Lb_Y(628.0f), Lb_Y(14.0f), Ps_Rgba(0x20, 0x44, 0xA0, 0x78), Ps_Rgba(0x40, 0x90, 0xFF, 0x78));
    Ps_Rect(Lb_X(482.0f), Lb_Y(616.0f), Lb_X(518.0f), Lb_Y(640.0f), Ps_Rgba(0x0A, 0x16, 0x44, 0x70), Ps_Rgba(0x06, 0x0C, 0x2C, 0x70));

    /* the right side: the fighter large, its name, race, numbers and forms */
    if (id < 0) {
        return;
    }
    Ps_Sprite(TBO_FIGHTER_BASE + id, Lb_X(945.0f), Lb_Y(40.0f), Lb_X(1235.0f), Lb_Y(400.0f), 0.0f, 0.0f, 1.0f, 0.62f, PS_PLAIN, 0x80);
    Ps_Rect(Lb_X(900.0f), Lb_Y(320.0f), Lb_X(1275.0f), Lb_Y(402.0f), Ps_Rgba(0x04, 0x0A, 0x26, 0x00), Ps_Rgba(0x04, 0x0A, 0x26, 0x70));
    Ps_Quad(Lb_X(1192.0f), Lb_Y(96.0f), Lb_X(1262.0f), Lb_Y(96.0f), Lb_X(1180.0f), Lb_Y(132.0f), Lb_X(1250.0f), Lb_Y(132.0f),
            Ps_Rgba(0x20, 0x60, 0xE0, 0x70), Ps_Rgba(0x10, 0x30, 0x90, 0x70), Ps_Rgba(0x10, 0x30, 0x90, 0x70), Ps_Rgba(0x06, 0x18, 0x60, 0x70));
    Ps_Quad(Lb_X(906.0f), Lb_Y(408.0f), Lb_X(1062.0f), Lb_Y(408.0f), Lb_X(898.0f), Lb_Y(436.0f), Lb_X(1054.0f), Lb_Y(436.0f),
            Ps_Rgba(0x58, 0x3C, 0x08, 0x78), Ps_Rgba(0x20, 0x14, 0x04, 0x20), Ps_Rgba(0x58, 0x3C, 0x08, 0x78), Ps_Rgba(0x20, 0x14, 0x04, 0x10));
    Ps_Disc(Lb_X(920.0f), Lb_Y(422.0f), Lb_Y(8.0f), Lb_FsRaceColor(Lb_FsRaceOf(id), 0x80), Ps_Mix(Lb_FsRaceColor(Lb_FsRaceOf(id), 0x80), Ps_Rgba(0, 0, 0, 0x80), 0.5f));
    Ps_Rect(Lb_X(893.0f), Lb_Y(444.0f), Lb_X(1262.0f), Lb_Y(548.0f), Ps_Rgba(0x0C, 0x1A, 0x50, 0x68), Ps_Rgba(0x06, 0x0E, 0x30, 0x70));
    Lb_Frame(Lb_X(893.0f), Lb_Y(444.0f), Lb_X(1262.0f), Lb_Y(548.0f), 0.6f, Ps_Rgba(0x40, 0x90, 0xFF, 0x50));
    if (Lb_FsStats(id, &hp, &ki, &bl)) {
        static const u32 kTop[3] = {0x40F070, 0x50B0FF, 0xFFB040};
        static const u32 kBottom[3] = {0x10A040, 0x2060E0, 0xE06010};
        f32 fill[3];
        s32 k;

        fill[0] = (f32)hp / 70000.0f;
        fill[1] = (f32)ki / 100000.0f;
        fill[2] = (f32)bl / 7.0f;
        for (k = 0; k < 3; k++) {
            f32 y = 462.0f + 32.0f * (f32)k;
            f32 f = fill[k] < 0.0f ? 0.0f : fill[k] > 1.0f ? 1.0f : fill[k];
            u32 top = Ps_Rgba(kTop[k] >> 16, (kTop[k] >> 8) & 0xFF, kTop[k] & 0xFF, 0x80);
            u32 bottom = Ps_Rgba(kBottom[k] >> 16, (kBottom[k] >> 8) & 0xFF, kBottom[k] & 0xFF, 0x80);

            Ps_Disc(Lb_X(914.0f), Lb_Y(y), Lb_Y(7.0f), top, bottom);
            Ps_Rect(Lb_X(1048.0f), Lb_Y(y - 4.0f), Lb_X(1178.0f), Lb_Y(y + 4.0f), Ps_Rgba(0x06, 0x0C, 0x28, 0x80), Ps_Rgba(0x10, 0x1C, 0x40, 0x80));
            if (f > 0.0f) {
                Ps_Rect(Lb_X(1048.0f), Lb_Y(y - 4.0f), Lb_X(1048.0f + 130.0f * f), Lb_Y(y + 4.0f), top, bottom);
            }
        }
    }
    nf = Lb_FsForms(id, forms, 6);
    for (i = 0; i < nf; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        Lb_FsFormBox(i, nf, &x0, &y0, &x1, &y1);
        Lb_FsTile(forms[i], x0, y0, x1, y1);
        if (forms[i] == id) {
            Lb_FsCursor(x0, y0, x1, y1);
        } else if (forms[i] == mine) {
            Lb_Frame(x0, y0, x1, y1, 1.0f, Ps_Rgba(0x50, 0xE0, 0x70, 0x80));
        }
    }
}

static void Lb_FsDrawText(void) {
    static char line[96];
    s32 n = sLbFsCount;
    s32 cur = sTb->lbPickCur < n ? sTb->lbPickCur : 0;
    s32 id = n > 0 ? sLbFsList[cur] : -1;
    const char *nm = 0;
    s32 hp;
    s32 ki;
    s32 bl;
    s32 i;

    Ps_TextExOuter(Lb_X(92.0f), Ps_TextTop(Lb_Y(62.0f), 0.8f), "LOBBY PLAYER SELECTION", 0.8f, Lb_X(600.0f) - Lb_X(92.0f),
                   Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80), Ps_Rgba(0x70, 0xD4, 0xFF, 0x80), Ps_Rgba(0x06, 0x16, 0x50, 0x80),
                   Ps_Rgba(0x10, 0x50, 0xFF, 0x50), 2.0f);
    Ps_Align(2);
    Ps_Text(Lb_X(866.0f), Ps_TextTop(Lb_Y(80.0f), 0.36f), "ONLY YOU SEE THIS LIST", 0.36f, 0.0f, 3);
    Ps_Align(0);
    for (i = 0; i < 8; i++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;

        Lb_FsTabBox(i, &x0, &y0, &x1, &y1);
        Ps_Copy(line, (char *)kLbFsTab[i], 96);
        if (i == 0) {
            Ps_Align(1);
            Ps_Text((x0 + x1) * 0.5f, Ps_TextTop((y0 + y1) * 0.5f, 0.46f), line, 0.46f, 0.0f, 0);
            Ps_Align(0);
        } else {
            Ps_Text(x0 + Lb_X(32.0f) - Lb_X(0.0f), Ps_TextTop((y0 + y1) * 0.5f, 0.4f), line, 0.4f, x1 - x0 - (Lb_X(36.0f) - Lb_X(0.0f)), i == sLbFsRace ? 0 : 4);
        }
    }
    sprintf(line, "TOTAL FIGHTERS: %d", (int)(161 + Port_CharaCount()));
    Ps_Text(Lb_X(80.0f), Ps_TextTop(Lb_Y(628.0f), 0.4f), line, 0.4f, 0.0f, 2);
    Ps_Align(1);
    sprintf(line, "%d / %d", (int)(sTb->lbPickTop / (Lb_FsRows() > 0 ? Lb_FsRows() : 1) + 1 > Lb_FsPages() ? Lb_FsPages() : sTb->lbPickTop / (Lb_FsRows() > 0 ? Lb_FsRows() : 1) + 1), (int)Lb_FsPages());
    if (sTb->lbPickTop > 0 && sTb->lbPickTop + Lb_FsRows() >= (n + LB_FS_COLS - 1) / LB_FS_COLS) { /* (the last page, however it was reached) */
        sprintf(line, "%d / %d", (int)Lb_FsPages(), (int)Lb_FsPages());
    }
    Ps_Text(Lb_X(500.0f), Ps_TextTop(Lb_Y(628.0f), 0.42f), line, 0.42f, 0.0f, 0);
    Ps_Text(Lb_X(462.0f), Ps_TextTop(Lb_Y(628.0f), 0.5f), "<", 0.5f, 0.0f, 0);
    Ps_Text(Lb_X(538.0f), Ps_TextTop(Lb_Y(628.0f), 0.5f), ">", 0.5f, 0.0f, 0);
    if (n == 0) {
        Ps_Text(Lb_X(447.0f), Ps_TextTop(Lb_Y(370.0f), 0.5f), "NO FIGHTERS IN THIS GROUP", 0.5f, 0.0f, 4);
    }
    Ps_Align(0);
    if (id < 0) {
        return;
    }
    Ps_Align(1);
    if (sTbLv.me == 0 || sTbLv.me == 1) {
        sprintf(line, "P%d", (int)sTbLv.me + 1);
    } else {
        Ps_Copy(line, "YOU", 96);
    }
    Ps_TextExOuter(Lb_X(1221.0f), Ps_TextTop(Lb_Y(114.0f), 0.62f), line, 0.62f, 0.0f, Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80),
                   Ps_Rgba(0x90, 0xE0, 0xFF, 0x80), Ps_Rgba(0x06, 0x16, 0x50, 0x80), Ps_Rgba(0x10, 0x50, 0xFF, 0x50), 2.0f);
    Ps_Align(0);
    nm = Port_FighterNameEn(id);
    if (nm != NULL) { /* (not `?:` between a name and a literal: the 32-bit pointers) */
        Ps_Copy(line, (char *)nm, 96);
    } else {
        Ps_Copy(line, "FIGHTER", 96);
    }
    Ps_TextExOuter(Lb_X(904.0f), Ps_TextTop(Lb_Y(380.0f), 1.0f), line, 1.0f, Lb_X(1262.0f) - Lb_X(904.0f), Ps_Rgba(0xFF, 0xFF, 0xFF, 0x80),
                   Ps_Rgba(0xD0, 0xE8, 0xFF, 0x80), Ps_Rgba(0x06, 0x16, 0x50, 0x80), Ps_Rgba(0x10, 0x50, 0xFF, 0x60), 2.5f);
    Ps_Copy(line, (char *)kLbFsTab[Lb_FsRaceOf(id)], 96);
    Ps_Text(Lb_X(936.0f), Ps_TextTop(Lb_Y(422.0f), 0.42f), line, 0.42f, 0.0f, 1);
    if (Lb_FsStats(id, &hp, &ki, &bl)) {
        static const char *const kName[3] = {"HEALTH", "KI AT START", "BLAST STOCKS"};
        s32 k;

        for (k = 0; k < 3; k++) {
            f32 y = 462.0f + 32.0f * (f32)k;
            s32 v = k == 0 ? hp : k == 1 ? ki : bl;

            Ps_Copy(line, (char *)kName[k], 96);
            Ps_Text(Lb_X(930.0f), Ps_TextTop(Lb_Y(y), 0.38f), line, 0.38f, 0.0f, 0);
            if (k == 2) {
                sprintf(line, "%d", (int)v);
            } else {
                s32 per = k == 0 ? 10000 : 20000; /* a bar */
                s32 tenths = (v * 10 + per / 2) / per;

                if (tenths % 10 == 0) {
                    sprintf(line, tenths == 10 ? "1 BAR" : "%d BARS", (int)(tenths / 10));
                } else {
                    sprintf(line, "%d.%d BARS", (int)(tenths / 10), (int)(tenths % 10));
                }
            }
            Ps_Align(2);
            Ps_Text(Lb_X(1252.0f), Ps_TextTop(Lb_Y(y), 0.38f), line, 0.38f, 0.0f, 3);
            Ps_Align(0);
        }
    } else {
        Ps_Align(1);
        Ps_Text(Lb_X(1078.0f), Ps_TextTop(Lb_Y(494.0f), 0.38f), "NO NUMBERS FOR THIS FIGHTER", 0.38f, 0.0f, 4);
        Ps_Align(0);
    }
    Ps_Text(Lb_X(904.0f), Ps_TextTop(Lb_Y(562.0f), 0.44f), "FORMS", 0.44f, 0.0f, 1);
}

static s32 Tb_LobbyPopCount(void) {
    if (sTb->lbPop != LB_POP_MEMBER) {
        return 2;
    }
    if (!sTbLv.owner) {
        return 2; /* Add Friend, Back */
    }
    return sTbLv.isOwner[sTb->lbPopPlace] || sTb->lbPopPlace == sTbLv.me ? 2 : 4; /* (the leader: Move, Remove, Add Friend, Back) */
}

static char *Tb_LobbyPopItem(s32 i) {
    if (sTb->lbPop == LB_POP_LEAVE || sTb->lbPop == LB_POP_CALLOFF) {
        return i == 0 ? "Yes" : "No";
    }
    if (!sTbLv.owner) {
        return i == 0 ? "Add Friend" : "Back";
    }
    if (sTbLv.isOwner[sTb->lbPopPlace] || sTb->lbPopPlace == sTbLv.me) {
        return i == 0 ? "Move" : "Back";
    }
    return i == 0 ? "Move" : i == 1 ? "Remove from the Lobby" : i == 2 ? "Add Friend" : "Back";
}

#define TB_POP_IN 10  /* frames a window over the lobby's page takes to come in */
#define TB_POP_OUT 8  /* ... and to go */

/* How far in a window over the page is, 0..1 (eased as the pages' slide, Tb_In). */
static f32 Tb_LobbyPopIn(void) {
    f32 t = sTb->lbPopClose > 0 ? (f32)sTb->lbPopClose / (f32)TB_POP_OUT : (f32)sTb->lbPopT / (f32)TB_POP_IN;

    if (t > 1.0f) {
        t = 1.0f;
    }
    t = 1.0f - t;
    return 1.0f - t * t * t;
}

static void Tb_LobbyPopUpdate(void) {
    Pad *pad = &gPad[0];
    s32 count = Tb_LobbyPopCount();
    char *item;

    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    Ps_Move(&sTb->lbPopCur, count);
    if (pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) {
        Snd_PlaySe(1, 2);
        sTb->lbPopClose = TB_POP_OUT; /* (it slides out first) */
        return;
    }
    if (!(pad->gamePressed & PADG_CROSS)) {
        return;
    }
    item = Tb_LobbyPopItem(sTb->lbPopCur);
    if (sTb->lbPop == LB_POP_LEAVE || sTb->lbPop == LB_POP_CALLOFF) {
        if (sTb->lbPopCur == 0) {
            Snd_PlaySe(1, 1);
            if (sTb->lbPop == LB_POP_CALLOFF) { /* (called off, then the lobby back to Versus) */
                Port_LobbyDo(LOBBY_TOUR_CALLOFF, 0, 0);
                Port_LobbyDo(LOBBY_RULE, LOBBY_RULE_MODE, 1);
            } else {
                Port_LobbyDo(LOBBY_LEAVE, 0, 0);
            }
        } else {
            Snd_PlaySe(1, 2);
        }
        sTb->lbPopClose = TB_POP_OUT; /* (it slides out first) */
        return;
    }
    if (strcmp(item, "Move") == 0) {
        Snd_PlaySe(1, 1);
        sTb->lbPicked = sTb->lbPopPlace;
        sTb->lbCol = 0;
    } else if (strcmp(item, "Back") == 0) {
        Snd_PlaySe(1, 2);
    } else if (strcmp(item, "Add Friend") == 0) { /* (this modded copy) by the code the friends service met them under */
        s32 k;
        s32 found = -1;
        s32 already = 0;

        PortFriends_View(&sLbFriends);
        for (k = 0; k < sLbFriends.friendCount; k++) {
            if (strcmp(sLbFriends.friends[k].name, sTbLv.name[sTb->lbPopPlace]) == 0) {
                already = 1;
            }
        }
        for (k = 0; k < sLbFriends.recentCount && found < 0; k++) {
            if (strcmp(sLbFriends.recent[k].name, sTbLv.name[sTb->lbPopPlace]) == 0) {
                found = k;
            }
        }
        if (already) {
            Snd_PlaySe(1, 2);
            Tb_Note("ALREADY FRIENDS");
        } else if (found >= 0) {
            Snd_PlaySe(1, 1);
            PortFriends_Add(sLbFriends.recent[found].code);
            Tb_Note("FRIEND REQUEST SENT");
        } else {
            Snd_PlaySe(1, 2);
            PortFriends_Refresh();
            Tb_Note("NOT KNOWN TO THE FRIENDS SERVICE YET: TRY AGAIN IN A MOMENT");
        }
    } else {
        Snd_PlaySe(1, 1);
        Port_LobbyDo(LOBBY_KICK, sTb->lbPopPlace, 0);
        Tb_Note("REMOVED FROM THE LOBBY");
    }
    sTb->lbPopClose = TB_POP_OUT; /* (it slides out first) */
}

/* Up (-1) and down (1) on the right side: the rules (the owner's), then the two rows of buttons, and round. */
static s32 Tb_LobbyNext(s32 r, s32 dir) {
    s32 first = sTbLv.owner ? 0 : LB_MINE; /* (this modded copy: a member sets its own rows) */
    s32 row1 = Tb_LobbyAct(2) != 0; /* (a second row of buttons) */

    if (dir > 0) {
        if (r < LB_BTN) {
            return r + 1; /* (the last rule: to the first button) */
        }
        if (r < LB_BTN + 2) {
            return row1 ? (Tb_LobbyAct(r - LB_BTN + 2) != 0 ? r + 2 : LB_BTN + 2) : first;
        }
        return first;
    }
    if (r <= first) {
        return row1 ? LB_BTN + 2 : LB_BTN;
    }
    if (r < LB_BTN) {
        return r - 1;
    }
    if (r < LB_BTN + 2) {
        return LB_BTN - 1;
    }
    return LB_BTN;
}

/* Back from a match (the game was put back to the moment it was asked for): the page as it was, a tournament's
   bracket shown; and a tournament just drawn shows its bracket. 1: the bracket was opened. */
static s32 Tb_LobbyNews(void) {
    PortLobbyView *v = &sTbLv;
    s32 back = sTb->ended != Port_NetSessionsEnded();

    if (back) {
        sTb->ended = Port_NetSessionsEnded();
        sTb->lbPop = 0;
        sTb->lbPicked = -1;
        if (sTb->lbChat) {
            Tb_ChatClose();
        }
    }
    if (v->state == 2 && v->tour != 0 && (back || (v->tourGen != sTb->lbTourSeen && v->tour == 1))) {
        sTb->lbTourSeen = v->tourGen;
        if (sTb->mode != TB_BRACKET) {
            Tb_BracketOpen();
        }
        return 1;
    }
    sTb->lbTourSeen = v->tourGen;
    return 0;
}

static void Tb_LobbyUpdate(s32 live) {
    Pad *pad = &gPad[0];
    PortLobbyView *v = &sTbLv;
    s32 own;

    if (Tb_LobbyNews()) {
        return;
    }
    sTb->lbHostT++;
    if (v->state == 2 && sTb->lbSeenState == 1) {
        sTb->modeT = 0; /* reached (joined, or the code came): the page's windows come in now, as a page's do */
    }
    sTb->lbSeenState = v->state;
    if (v->state == 0) { /* left, or closed and read */
        if (sTb->lbChat) {
            Tb_ChatClose();
        }
        Tb_SetMode(TB_HUB);
        return;
    }
    own = v->owner && v->phase == 0;
    Tb_LobbyKeepRules();
    if (v->state != 2) { /* under way, or closed: the window says it (Tb_DrawLobbyWin) */
        if (sTb->lbChat) {
            Tb_ChatClose();
        }
        sTb->lbPop = 0;
        Ps_Prompt(v->state == 3 ? 0 : 2, v->state == 3 ? "OK" : "Cancel");
        if (!live) {
            return;
        }
        if (v->state == 3 && (pad->gamePressed & (PADG_CROSS | PADG_CIRCLE | PADG_TRIANGLE))) {
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_OK, 0, 0);
        } else if (v->state == 1 && (pad->gamePressed & (PADG_CIRCLE | PADG_TRIANGLE))) {
            Snd_PlaySe(1, 2);
            Port_LobbyDo(LOBBY_LEAVE, 0, 0);
        }
        return;
    }
    if (!own) {
        sTb->lbPicked = -1;
        if (sTb->lbPop == LB_POP_MEMBER) {
            sTb->lbPop = 0;
        }
    }
    if (sTb->lbChat) {
        if (live) {
            Tb_ChatUpdate();
        }
        return;
    }
    if (sTb->lbPop != 0) {
        sTb->lbPopT++;
        if (sTb->lbPopClose > 0) { /* going: no input meanwhile */
            if (--sTb->lbPopClose == 0) {
                sTb->lbPop = 0;
            }
        } else if (live) {
            Tb_LobbyPopUpdate();
        }
        return;
    }
    if (sTb->lbPick) { /* (this modded copy) a picker over the page: the fighters, the maps */
        Lb_PickUpdate(live);
        return;
    }
    if (!sTb->lbRules) { /* (this modded copy) the page as the mockup: its own buttons, the controller and the mouse */
        Lb_Update(live, own);
        return;
    }
    if (live) { /* the rules window: circle, a right click or a click off it close it; pointing picks a row */
        s32 ev = Port_MenuPointerPoll();
        s32 outside;
        s32 hit = Lb_RulesHit(&outside);

        if ((pad->gamePressed & PADG_CIRCLE) || (ev & 4) || ((ev & 2) && outside)) {
            Snd_PlaySe(1, 2);
            sTb->lbRules = 0;
            return;
        }
        if (hit >= 0 && (own || hit >= LB_MINE || hit >= LB_BTN) && (ev & 3)) {
            sTb->lbRight = hit;
            if (ev & 2) {
                if (hit < LB_BTN && sTbLv.phase == 0 && ((Tb_LbRule(hit) == LOBBY_RULE_STAGE && own) || Tb_LbRule(hit) == TB_RULE_FIGHTER)) {
                    /* 18 Nov 2026 (the user: "I click some map, it selects some other"): a click on Stage or My
                       Fighter stepped to the next one in the list; it opens the pictures to choose from instead */
                    sTb->lbRules = 0;
                    Lb_PickOpen(Tb_LbRule(hit) == LOBBY_RULE_STAGE ? 2 : 1);
                    return;
                } else if (hit < LB_BTN) {
                    pad->gameRepeat |= PADG_RIGHT; /* (a click on a rule: its next value) */
                } else {
                    pad->gamePressed |= PADG_CROSS;
                }
            }
        }
    }
    sTb->lbCol = 1;
    pad->gamePressed &= ~(PADG_L1 | PADG_R1);
    if (sTb->lbPicked >= 0) {
        Ps_Prompt(0, "Move Here");
        Ps_Prompt(2, "Cancel");
    } else {
        if (sTb->lbCol == 1 && sTb->lbRight < LB_BTN && (own || Tb_RowMine(sTb->lbRight))) {
            Ps_Prompt(3, "Change");
        }
        Ps_Prompt(0, "Enter");
        if (v->code[0] != 0) {
            Ps_Prompt(1, "Copy Code");
        } else if (v->owner && v->port > 0 && Tb_HostAddr(v->port)[0] != 0) {
            Ps_Prompt(1, "Copy Address");
        }
        if (Tb_LobbyCanStart() && !(sTb->lbCol == 1 && sTb->lbRight < LB_BTN)) {
            Ps_Prompt(7, Tb_LobbyActName(LB_ACT_START));
        }
        Ps_Prompt(2, "Back");
    }
    if (!live) {
        return;
    }
    if (!v->owner && sTb->lbRight < LB_MINE) {
        sTb->lbRight = LB_BTN;
    }
    if (pad->gamePressed & (PADG_L1 | PADG_R1)) { /* the shoulder buttons: the other side of the page */
        sTb->lbCol = !sTb->lbCol;
        Snd_PlaySe(1, 0);
    } else if (sTb->lbCol == 0) {
        s32 side = Ps_Side();

        Ps_Move(&sTb->lbPlace, LB_ROWS);
        if (side != 0 && sTb->lbPicked < 0) {
            sTb->lbCol = 1;
            Snd_PlaySe(1, 0);
        }
    } else {
        s32 r = sTb->lbRight;
        s32 side = Ps_Side();

        if (pad->gameRepeat & (PADG_DOWN | PADG_DOWN2)) {
            r = Tb_LobbyNext(r, 1);
            Snd_PlaySe(1, 0);
        } else if (pad->gameRepeat & (PADG_UP | PADG_UP2)) {
            r = Tb_LobbyNext(r, -1);
            Snd_PlaySe(1, 0);
        }
        sTb->lbRight = r;
        if (side != 0 && r < LB_BTN && Tb_LbRule(r) == TB_RULE_FIGHTER) { /* (anyone: this player's own fighter) */
            extern int Port_LobbyFighter(void);
            extern void Port_LobbyFighterSet(int idPlus1);
            extern int Port_CharaCount(void);
            int f = Port_LobbyFighter() - 1, added = Port_CharaCount(), n = 161 + added, cur;
            cur = f < 0 ? 0 : f < 161 ? f : f >= 198 && f < 198 + added ? 161 + (f - 198) : 0;
            cur = (cur + side + n) % n;
            Port_LobbyFighterSet((cur < 161 ? cur : 198 + (cur - 161)) + 1);
            Snd_PlaySe(1, 0);
        } else if (side != 0 && r < LB_BTN && Tb_LbRule(r) == TB_RULE_VOICE) { /* (anyone: mic and speaker) */
            extern int PortVoice_Mode(void);
            extern int PortVoice_SpeakerOn(void);
            extern void PortVoice_ModeSet(int mode);
            extern void PortVoice_SpeakerSet(int on);
            /* the steps: mic on + speaker on, push to talk + speaker on, mic off + speaker on, both off */
            static const s32 kMic[4] = {1, 2, 0, 0}, kSpk[4] = {1, 1, 1, 0};
            s32 m = PortVoice_Mode(), sp = PortVoice_SpeakerOn() != 0, cur = 0, j;
            for (j = 0; j < 4; j++) {
                if (kMic[j] == m && kSpk[j] == sp) {
                    cur = j;
                }
            }
            cur = (cur + side + 4) % 4;
            PortVoice_ModeSet(kMic[cur]);
            PortVoice_SpeakerSet(kSpk[cur]);
            Snd_PlaySe(1, 0);
        } else if (side != 0 && r < LB_BTN) {
            if (own && Tb_LbRule(r) == LOBBY_RULE_MODE && v->tour == 1) { /* (a tournament on: called off first, if so) */
                Snd_PlaySe(1, 0);
                sTb->lbPop = LB_POP_CALLOFF;
                sTb->lbPopT = 0;
                sTb->lbPopClose = 0;
                sTb->lbPopCur = 1; /* (on No) */
            } else if (own && Tb_RuleFixed(r)) {
                Snd_PlaySe(1, 2);
                Tb_Note("THE ENTRANTS CANNOT CHANGE DURING A TOURNAMENT");
            } else if (own) {
                Port_LobbyDo(LOBBY_RULE, Tb_LbRule(r), side);
                Snd_PlaySe(1, 0);
            } else if (v->owner) {
                Snd_PlaySe(1, 2);
                Tb_Note("THE RULES CANNOT CHANGE DURING A MATCH");
            }
        } else if (side != 0) {
            s32 k = r - LB_BTN;

            if (side < 0 && (k & 1) == 0) {
                sTb->lbCol = 0;
            } else if (side > 0 && (k & 1) == 0 && Tb_LobbyAct(k + 1) != 0) {
                sTb->lbRight = r + 1;
            } else if (side < 0) {
                sTb->lbRight = r - 1;
            }
            Snd_PlaySe(1, 0);
        }
    }
    if (pad->gamePressed & PADG_CROSS) {
        if (sTb->lbCol == 0) {
            s32 i = sTb->lbPlace;

            if (sTb->lbPicked >= 0) {
                if (i != sTb->lbPicked && own) {
                    Snd_PlaySe(1, 1);
                    Port_LobbyDo(LOBBY_MOVE, sTb->lbPicked, i);
                } else {
                    Snd_PlaySe(1, 2);
                }
                sTb->lbPicked = -1;
            } else if (own && v->taken[i]) {
                Snd_PlaySe(1, 1);
                sTb->lbPop = LB_POP_MEMBER;
                sTb->lbPopT = 0;
                sTb->lbPopClose = 0;
                sTb->lbPopPlace = i;
                sTb->lbPopCur = 0;
            } else if (v->owner && v->phase) {
                Snd_PlaySe(1, 2);
                Tb_Note("NOT DURING A MATCH: THE PLACES CHANGE BETWEEN MATCHES");
            } else if (!v->owner) {
                Snd_PlaySe(1, 2);
                Tb_Note("THE LOBBY'S OWNER CHOOSES WHO PLAYS");
            }
        } else if (sTb->lbRight < LB_BTN) {
            Snd_PlaySe(1, 0);
            sTb->lbRight++;
        } else {
            Tb_LobbyAction(Tb_LobbyAct(sTb->lbRight - LB_BTN));
        }
    } else if ((pad->gamePressed & PADG_SQUARE) && v->code[0] != 0 && sTb->lbPicked < 0) {
        PortTbo_Copy(v->code);
        Snd_PlaySe(1, 1);
        Tb_Note("COPIED: PASTE THE CODE TO THE OTHERS");
    } else if ((pad->gamePressed & PADG_SQUARE) && v->owner && v->port > 0 && Tb_HostAddr(v->port)[0] != 0 && sTb->lbPicked < 0) {
        PortTbo_Copy(Tb_HostAddr(v->port)); /* (this PC's address on its network and the port: over the internet the
                                                public address, which this game does not know) */
        Snd_PlaySe(1, 1);
        Tb_Note("COPIED: PASTE THE ADDRESS TO THE OTHERS");
    } else if ((pad->gamePressed & PADG_START) && v->owner && sTb->lbPicked < 0) {
        Tb_LobbyStart();
    } else if (pad->gamePressed & PADG_TRIANGLE) {
        if (sTb->lbPicked >= 0) {
            Snd_PlaySe(1, 2);
            sTb->lbPicked = -1;
        } else { /* (this modded copy: the rules window closes; LEAVE is the page's) */
            Snd_PlaySe(1, 2);
            sTb->lbRules = 0;
        }
    }
}

/* ---- the lobby's drawing ---- */
#define LB_L0 12.0f   /* the places' window */
#define LB_L1 250.0f
#define LB_R0 258.0f  /* the code, the rules, the buttons */
#define LB_R1 502.0f

/* The places: the players' first (1P and 2P; a tournament's Entrants rule makes 2 to 8 of them), then the
   spectators' under their heading. */
static f32 Tb_LobbyRowY(s32 i) {
    return 76.0f + 25.0f * (f32)i + (i >= sTbLv.entrants ? 24.0f : 0.0f);
}

static f32 Tb_LobbyRuleY(s32 i) { /* row i's top (page units; a row is LB_RW_H of the mockup's pixels) */
    return Lb_Y(LB_RW_TOP + LB_RW_ROW * (f32)i);
}

/* Button k's box in the mockup's pixels: two side by side, a button alone in its row narrower in the middle. */
static void Lb_RwBtn(s32 k, f32 *a, f32 *t, f32 *b, f32 *u) {
    s32 alone = (k & 1) == 0 && Tb_LobbyAct(k + 1) == 0;

    *t = Tb_LobbyAct(2) == 0 ? 488.0f : k < 2 ? 464.0f : 512.0f;
    *u = *t + (k < 2 ? 38.0f : 36.0f);
    *a = alone ? 915.0f : (k & 1) ? 1033.0f : 805.0f;
    *b = alone ? 1142.0f : (k & 1) ? 1252.0f : 1024.0f;
}

static void Tb_LobbyBtnBox(s32 k, f32 *x0, f32 *y0, f32 *x1, f32 *y1) {
    f32 a;
    f32 t;
    f32 b;
    f32 u;

    Lb_RwBtn(k, &a, &t, &b, &u);
    *x0 = Lb_X(a);
    *x1 = Lb_X(b);
    *y0 = Lb_Y(t);
    *y1 = Lb_Y(u);
}

/* A stroke from (ax, ay) to (bx, by), w thick (the mockup's pixels): the Ready button's tick. */
static void Lb_Stroke(f32 ax, f32 ay, f32 bx, f32 by, f32 w, u32 c) {
    f32 dx = bx - ax;
    f32 dy = by - ay;
    f32 n = sqrtf(dx * dx + dy * dy);
    f32 px = n > 0.0f ? -dy / n * w * 0.5f : 0.0f;
    f32 py = n > 0.0f ? dx / n * w * 0.5f : 0.0f;

    Ps_Quad(Lb_X(ax + px), Lb_Y(ay + py), Lb_X(bx + px), Lb_Y(by + py), Lb_X(ax - px), Lb_Y(ay - py), Lb_X(bx - px), Lb_Y(by - py), c, c, c, c);
}

static void Tb_PageIn(s32 on);
/* The last page's hosts, going off to the right in front of the page's windows and behind the box (16 frames, as a
   page comes in). */
static void Tb_LobbyHostsOut(void) {
    if (sTb->lbHostPose >= 0 && sTb->lbHostT < 16) {
        f32 t = (f32)sTb->lbHostT / 16.0f;

        Ps_SetShift(0.0f);
        Tb_Hosts(sTb->lbHostPose, sTb->lbHostX + t * t * 320.0f, 350.0f, sTb->lbHostH);
        Tb_PageIn(1);
    }
}

static void Tb_DrawLobby(void) {
    PortLobbyView *v = &sTbLv;
    s32 i;
    s32 k;

    if (v->state != 2) {
        if (v->state == 3) { /* (closed: the window says why, the hosts are puzzled) */
            Tb_Hosts(TBO_HOSTS_PUZZLED, 400.0f, 350.0f, 230.0f);
        }
        Tb_LobbyHostsOut();
        return;
    }
    Lb_Draw(); /* (this modded copy) the page as the mockup */
    if (sTb->lbPick) {
        Lb_PickDraw();
        Tb_LobbyHostsOut();
        return;
    }
    if (!sTb->lbRules) {
        Tb_LobbyHostsOut();
        return;
    }
    { /* the rules window over it: the page dimmed */
        f32 l = Ps_Left();
        u32 dim = Ps_Rgba(0, 0, 0, 0x48);

        Ps_Quad(l, 0.0f, 512.0f - l, 0.0f, l, 448.0f, 512.0f - l, 448.0f, dim, dim, dim, dim);
    }
    Ps_Rect(Lb_X(LB_RW_X0), Lb_Y(LB_RW_Y0), Lb_X(LB_RW_X1), Lb_Y(LB_RW_Y1), Ps_Rgba(0x0E, 0x20, 0x60, 0x76), Ps_Rgba(0x05, 0x0C, 0x32, 0x7C));
    Lb_Frame(Lb_X(LB_RW_X0), Lb_Y(LB_RW_Y0), Lb_X(LB_RW_X1), Lb_Y(LB_RW_Y1), 1.2f, Ps_Rgba(0x50, 0xB0, 0xFF, 0x70));
    Lb_Frame(Lb_X(LB_RW_X0) - 2.0f, Lb_Y(LB_RW_Y0) - 2.0f, Lb_X(LB_RW_X1) + 2.0f, Lb_Y(LB_RW_Y1) + 2.0f, 1.5f, Ps_Rgba(0x30, 0x80, 0xFF, 0x30));
    Lb_Pic(TBO_LB2_CROWN, 812.0f, 112.0f, 852.0f, 140.0f, 0x80);
    Ps_Rect(Lb_X(810.0f), Lb_Y(147.0f), Lb_X(1248.0f), Lb_Y(148.5f), Ps_Rgba(0xFF, 0xC8, 0x40, 0x70), Ps_Rgba(0xFF, 0xC8, 0x40, 0x70));
    for (i = 0; i < 0; i++) { /* (the old places' list: the page's own now) */
        f32 y = Tb_LobbyRowY(i);
        s32 on = sTb->lbCol == 0 && i == sTb->lbPlace && !sTb->lbChat;

        if (on) {
            Ps_Pill(TBO_KIT_SEL, LB_L0 + 6.0f, y - 2.0f, LB_L1 - 6.0f, y + 24.0f, 0x80);
        } else if (i == sTb->lbPicked) {
            Ps_Pill(TBO_KIT_GOLD, LB_L0 + 8.0f, y, LB_L1 - 8.0f, y + 22.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, LB_L0 + 8.0f, y, LB_L1 - 8.0f, y + 22.0f, v->taken[i] ? 0x80 : 0x58);
        }
        if (v->taken[i] && (v->isOwner[i] || i == v->me)) { /* the owner's mark, and this game's own place */
            Ps_Pill(TBO_KIT_STEEL, 160.0f, y + 5.0f, 200.0f, y + 17.0f, 0x80);
        }
        if (v->taken[i] && v->talking[i]) { /* (this modded copy) the place's voice is heard: a gold frame */
            Ps_Pill(TBO_KIT_GOLD, 51.0f, y - 1.0f, 77.0f, y + 23.0f, 0x80);
        }
        if (v->taken[i] && v->fighter[i] > 0) { /* (this modded copy) the place's fighter: its face */
            Ps_Sprite(TBO_FACE_BASE + v->fighter[i] - 1, 54.0f, y + 1.0f, 74.0f, y + 21.0f, 0.0f, 0.0f, 1.0f, 1.0f, PS_PLAIN, 0x80);
        }
    }
    for (i = 0; i < LB_RULES; i++) {
        f32 y = Tb_LobbyRuleY(i);
        s32 on = sTb->lbCol == 1 && sTb->lbRight == i && !sTb->lbChat;

        static const s32 kIcon[LB_RULES] = {TBO_LB2_I_BOLT, TBO_LB2_I_BATTLE, TBO_LB2_I_TIME, TBO_LB2_I_SPEED, TBO_LB2_I_ROLL,
                                            TBO_LB2_I_DELAY, TBO_LB2_I_PIN, TBO_LB2_I_FRIENDS, TBO_LB2_R_MIC};
        f32 my = LB_RW_TOP + LB_RW_ROW * (f32)i;
        f32 x0 = Lb_X(805.0f);
        f32 x1 = Lb_X(1252.0f);
        f32 y1 = y + Lb_Y(LB_RW_H);

        if (on) {
            Lb_Frame(x0 - 1.5f, y - 1.5f, x1 + 1.5f, y1 + 1.5f, 1.8f, Ps_Rgba(0xFF, 0xC0, 0x30, 0x40));
            Ps_Rect(x0, y, x1, y1, Ps_Rgba(0xFF, 0xDC, 0x58, 0x80), Ps_Rgba(0xE8, 0x96, 0x14, 0x80));
            Lb_Frame(x0, y, x1, y1, 0.9f, Ps_Rgba(0xFF, 0xF4, 0xC0, 0x80));
        } else {
            Ps_Rect(x0, y, x1, y1, Ps_Rgba(0x18, 0x2C, 0x6C, 0x70), Ps_Rgba(0x0A, 0x16, 0x40, 0x70));
            Lb_Frame(x0, y, x1, y1, 0.5f, Ps_Rgba(0x40, 0x84, 0xE0, 0x48));
        }
        Lb_Pic(kIcon[i], 813.0f, my + 4.0f, 839.0f, my + 26.0f, 0x80);
    }
    for (k = 0; k < 4; k++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        s32 act = Tb_LobbyAct(k);
        s32 on = sTb->lbCol == 1 && sTb->lbRight == LB_BTN + k && !sTb->lbChat;

        if (act == 0) {
            continue;
        }
        Tb_LobbyBtnBox(k, &x0, &y0, &x1, &y1);
        {
            f32 a;
            f32 t;
            f32 b;
            f32 u;
            f32 mid;

            Lb_RwBtn(k, &a, &t, &b, &u);
            mid = (t + u) * 0.5f;
            if (act == LB_ACT_READY) {
                Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x48, 0xB4, 0xFF, 0x80), Ps_Rgba(0x10, 0x58, 0xD8, 0x80));
            } else {
                Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0x1C, 0x32, 0x78, 0x7A), Ps_Rgba(0x0A, 0x14, 0x40, 0x7A));
            }
            Lb_Frame(x0, y0, x1, y1, 0.8f, Ps_Rgba(0x78, 0xC8, 0xFF, 0x70));
            if (on) {
                Lb_Frame(x0 - 1.0f, y0 - 1.0f, x1 + 1.0f, y1 + 1.0f, 1.6f, Ps_Rgba(0xFF, 0xD8, 0x40, 0x80));
            }
            if (act == LB_ACT_READY) { /* a green tick */
                Lb_Stroke(a + 22.0f, mid, a + 30.0f, mid + 8.0f, 5.0f, Ps_Rgba(0x50, 0xF0, 0x70, 0x80));
                Lb_Stroke(a + 29.0f, mid + 8.0f, a + 46.0f, mid - 10.0f, 5.0f, Ps_Rgba(0x50, 0xF0, 0x70, 0x80));
            } else {
                s32 pic = act == LB_ACT_START ? TBO_LB2_I_BATTLE : act == LB_ACT_CHAT ? TBO_LB2_R_CHAT : TBO_LB2_I_RULES;

                Lb_Pic(pic, a + 20.0f, mid - 12.0f, a + 46.0f, mid + 12.0f, 0x80);
            }
            if (act == LB_ACT_START && !Tb_LobbyCanStart()) {
                Ps_Rect(x0, y0, x1, y1, Ps_Rgba(0, 0, 0, 0x30), Ps_Rgba(0, 0, 0, 0x30));
            }
        }
    }
    Tb_LobbyHostsOut();
}

static void Tb_DrawLobbyText(void) {
    static char line[96];
    PortLobbyView *v = &sTbLv;
    s32 i;
    s32 k;
    s32 watch = 0;

    if (v->state != 2) {
        return; /* (Tb_DrawLobbyWin) */
    }
    if (sTb->lbPick) { /* (the lists cover the page: its words would show through) */
        Lb_PickDrawText();
        return;
    }
    Lb_DrawText(); /* (this modded copy) the page as the mockup; the rest below is the rules window's */
    if (!sTb->lbRules) {
        return;
    }
    for (i = v->entrants; i < LB_ROWS; i++) {
        watch += v->taken[i];
    }
    if (watch < 0) { /* (the old page's words, kept out of sight: the places, the code) */
    if (v->mode) {
        sprintf(line, Tb_Fmt("PLAYERS  %d / %d"), (int)v->entrantCount, (int)v->entrants);
        Ps_Text(26.0f, Ps_TextTop(64.0f, 0.5f), line, 0.5f, 210.0f, 2);
    } else {
        Ps_Text(26.0f, Ps_TextTop(64.0f, 0.5f), "PLAYERS", 0.5f, 0.0f, 2);
    }
    if (v->entrants < LB_ROWS) {
        sprintf(line, Tb_Fmt("SPECTATORS  %d / %d"), (int)watch, (int)(LB_ROWS - v->entrants));
        Ps_Text(26.0f, Ps_TextTop(Tb_LobbyRowY(v->entrants) - 12.0f, 0.5f), line, 0.5f, 210.0f, 2);
    }
    for (i = 0; i < LB_ROWS; i++) {
        f32 y = Tb_LobbyRowY(i);
        f32 mid = y + 11.0f;
        s32 on = sTb->lbCol == 0 && i == sTb->lbPlace && !sTb->lbChat;
        char tag[4];

        if (i < v->entrants) {
            sprintf(tag, v->mode ? "%d" : "%dP", (int)(i + 1)); /* (a tournament's places: 1..N) */
        } else {
            sprintf(tag, "%d", (int)(i - v->entrants + 1));
        }
        Ps_Align(1);
        Ps_Text(37.0f, Ps_TextTop(mid, 0.5f), tag, 0.5f, 0.0f, on ? 1 : 4);
        Ps_Align(0);
        if (v->taken[i]) {
            f32 nx = v->fighter[i] > 0 || v->talking[i] ? 80.0f : 54.0f; /* (this modded copy: after the face) */
            Ps_Text(nx, Ps_TextTop(mid, 0.6f), v->name[i], 0.6f, (v->isOwner[i] || i == v->me ? 102.0f : 140.0f) - (nx - 54.0f), on ? 1 : i == v->me ? 3 : 0);
            if (v->isOwner[i] || i == v->me) {
                Ps_Align(1);
                Ps_Text(180.0f, Ps_TextTop(mid, 0.34f), v->isOwner[i] ? "OWNER" : "YOU", 0.34f, 36.0f, 0);
                Ps_Align(0);
            }
            if (v->ready[i] && !v->mode) { /* (Tournament: the places say who plays) */
                Ps_Align(2);
                Ps_Text(228.0f, Ps_TextTop(mid, 0.42f), "READY", 0.42f, 36.0f, 5); /* (inside the bar's round end) */
                Ps_Align(0);
            }
        } else {
            Ps_Text(54.0f, Ps_TextTop(mid, 0.5f), i == sTb->lbPicked ? "" : "EMPTY", 0.5f, 0.0f, 4);
        }
    }
    /* the code */
    if (v->code[0] != 0) {
        Ps_Text(270.0f, Ps_TextTop(65.0f, 0.46f), "LOBBY CODE", 0.46f, 0.0f, 2);
        Ps_Text(270.0f, Ps_TextTop(83.0f, 0.95f), v->code, 0.95f, 120.0f, 0);
        Ps_Align(2);
        Ps_Text(LB_HX, Ps_TextTop(65.0f, 0.4f), v->owner ? "GIVE IT TO THE OTHERS" : "THE OTHERS JOIN WITH IT", 0.4f, 120.0f, 4);
        Ps_Align(0);
    } else if (v->owner && v->port > 0) { /* Host by Address: the port, and this PC's address on its network */
        const char *lan = Port_NetLanAddress();

        Ps_Text(270.0f, Ps_TextTop(65.0f, 0.46f), "PORT", 0.46f, 0.0f, 2);
        sprintf(line, "%d", (int)v->port);
        Ps_Text(270.0f, Ps_TextTop(83.0f, 0.8f), line, 0.8f, 80.0f, 0);
        Ps_Align(2);
        Ps_Text(LB_HX, Ps_TextTop(65.0f, 0.4f), "ON YOUR NETWORK", 0.4f, 130.0f, 4);
        if (lan[0] != 0) { /* (not `?:` between the network's text and a literal: the 32-bit pointers) */
            Ps_Text(LB_HX, Ps_TextTop(83.0f, 0.5f), (char *)lan, 0.5f, 136.0f, 5);
        } else {
            Ps_Text(LB_HX, Ps_TextTop(83.0f, 0.5f), "-", 0.5f, 136.0f, 5);
        }
        Ps_Align(0);
    } else {
        Ps_Text(270.0f, Ps_TextTop(65.0f, 0.46f), "LOBBY", 0.46f, 0.0f, 2);
        Ps_Text(270.0f, Ps_TextTop(83.0f, 0.6f), "JOINED BY ADDRESS", 0.6f, 220.0f, 0);
    }
    if (v->phase || v->tour != 0) {
        Ps_Align(2);
        Ps_Text(LB_HX, Ps_TextTop(84.0f, 0.46f), v->phase ? "A MATCH IS ON" : v->tour == 1 ? "TOURNAMENT ON" : "TOURNAMENT OVER", 0.46f, 110.0f, v->tour == 2 && !v->phase ? 4 : 5);
        Ps_Align(0);
    }
    /* (this modded copy) the two players standing at the foot, as the character select shows them (17 Nov
       2026: drawn here, after the message box, which had covered all but their hair) */
    for (k = 0; k < 2; k++) {
        if (v->taken[k] && v->fighter[k] > 0) {
            f32 cx = k == 0 ? 330.0f : 452.0f, h = 128.0f, w = h * 0.5f;
            Ps_Sprite(TBO_FIGHTER_BASE + v->fighter[k] - 1, cx - w * 0.5f, 444.0f - h, cx + w * 0.5f, 444.0f, k == 0 ? 0.0f : 1.0f, 0.0f, k == 0 ? 1.0f : 0.0f, 1.0f, PS_PLAIN, 0x80);
        }
    }
    /* (this modded copy) VS between the two players standing at the foot */
    if (v->taken[0] && v->taken[1] && v->fighter[0] > 0 && v->fighter[1] > 0) {
        Ps_Align(1);
        Ps_Text(391.0f, Ps_TextTop(392.0f, 1.1f), "VS", 1.1f, 0.0f, 1);
        Ps_Align(0);
    }
    }
    /* the rules */
    Lb_Txt(862.0f, 127.0f, "RULES", 0.78f, 0.0f, 0, LB_GOLD);
    Lb_Txt(958.0f, 129.0f, v->owner ? "(THE LEADER SETS THEM)" : "(THE LEADER'S)", 0.44f, 280.0f, 0, LB_WHITE);
    for (i = 0; i < LB_RULES; i++) {
        f32 mid = LB_RW_TOP + LB_RW_ROW * (f32)i + LB_RW_H * 0.5f;
        s32 on = sTb->lbCol == 1 && sTb->lbRight == i && !sTb->lbChat;
        s32 change = on && (v->owner || Tb_RowMine(i)) && (v->phase == 0 || Tb_LbRule(i) == TB_RULE_VOICE) && !Tb_RuleFixed(i);

        if (on) {
            Lb_Txt(850.0f, mid, Tb_RuleName(i), 0.52f, 200.0f, 0, LB_BROWN);
        } else {
            Lb_Txt(850.0f, mid, Tb_RuleName(i), 0.52f, 200.0f, 0, LB_WHITE);
        }
        Tb_RuleValue(line, i);
        if (change) { /* its value between the arrows */
            Lb_Txt(1062.0f, mid, "<", 0.62f, 0.0f, 1, LB_BROWN);
            Lb_Txt(1236.0f, mid, ">", 0.62f, 0.0f, 1, LB_BROWN);
            Lb_Txt(1149.0f, mid, line, 0.5f, 150.0f, 1, LB_BROWN);
        } else if (on) {
            Lb_Txt(1242.0f, mid, line, 0.5f, 200.0f, 2, LB_BROWN);
        } else if (i == 0 && v->mode) {
            Lb_Txt(1242.0f, mid, line, 0.5f, 200.0f, 2, LB_GOLD);
        } else {
            Lb_Txt(1242.0f, mid, line, 0.5f, 200.0f, 2, LB_WHITE);
        }
    }
    /* the buttons */
    for (k = 0; k < 4; k++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        s32 act = Tb_LobbyAct(k);
        s32 on = sTb->lbCol == 1 && sTb->lbRight == LB_BTN + k && !sTb->lbChat;

        if (act == 0) {
            continue;
        }
        Tb_LobbyBtnBox(k, &x0, &y0, &x1, &y1);
        {
            f32 a;
            f32 t;
            f32 b;
            f32 u;

            Lb_RwBtn(k, &a, &t, &b, &u);
            if (on) {
                Lb_Txt((a + 50.0f + b) * 0.5f, (t + u) * 0.5f, Tb_LobbyActName(act), 0.66f, b - a - 62.0f, 1, LB_GOLD);
            } else if (act == LB_ACT_START && !Tb_LobbyCanStart()) {
                Lb_Txt((a + 50.0f + b) * 0.5f, (t + u) * 0.5f, Tb_LobbyActName(act), 0.66f, b - a - 62.0f, 1, LB_GREY);
            } else {
                Lb_Txt((a + 50.0f + b) * 0.5f, (t + u) * 0.5f, Tb_LobbyActName(act), 0.66f, b - a - 62.0f, 1, LB_WHITE);
            }
        }
    }
}

/* The windows over the page (drawn last): the lobby under way or closed, the owner's choices over a place, leaving,
   and the chat's keypad. */
#define TB_MSG_NOTE 0.88f /* a window's explanation, smaller than its heading (Ps_Heading 0.9) */
static void Tb_MsgLines(f32 x, f32 y, f32 width, const char *text, s32 maxLines) {
    static char part[160];
    s32 at = 0;
    s32 lines = 0;

    while (text[at] != 0 && lines < maxLines) {
        s32 n = 0;
        s32 lastSpace = -1;

        while (text[at + n] != 0 && n < 158) {
            part[n] = text[at + n];
            part[n + 1] = 0;
            if (text[at + n] == ' ') {
                lastSpace = n;
            }
            if (Ps_MsgWidth(part, TB_MSG_NOTE) > width && lastSpace > 0) {
                n = lastSpace;
                break;
            }
            n++;
        }
        part[n] = 0;
        Ps_Msg(x, y + 18.0f * (f32)lines, part, TB_MSG_NOTE, 0x80);
        at += n;
        while (text[at] == ' ') {
            at++;
        }
        lines++;
    }
}

static void Tb_DrawLobbyWin(void) {
    PortLobbyView *v = &sTbLv;
    static char line[256];
    s32 i;


    if (v->state == 1 || v->state == 3) {
        Ps_Panel(TBO_KIT_WINDOW, 40.0f, 110.0f, 330.0f, 250.0f, 0x80);
        if (v->state == 1) {
            Ps_Heading(60.0f, 118.0f, v->owner ? "Opening the Lobby" : "Joining the Lobby", 0.9f, 250.0f, 0x80);
            Ps_Msg(60.0f, 160.0f, !v->owner ? "Looking for the lobby's owner..." : v->port > 0 ? "Opening the port..." : "Asking the matchmaking service for a code...", 0.88f, 0x80);
        } else {
            Ps_Heading(60.0f, 118.0f, "No Longer in the Lobby", 0.9f, 250.0f, 0x80);
            if (v->error[0] != 0) { /* (not `?:` between the view's line and a literal: the 32-bit pointers) */
                Tb_LobbyLine(line, 256, v->error);
            } else {
                Tb_LobbyLine(line, 256, "The lobby is closed.");
            }
            Tb_MsgLines(60.0f, 158.0f, 254.0f, line, 4);
        }
        return;
    }
    if (sTb->lbPop == LB_POP_MEMBER || sTb->lbPop == LB_POP_LEAVE || sTb->lbPop == LB_POP_CALLOFF) {
        s32 count = Tb_LobbyPopCount();
        s32 ask = sTb->lbPop != LB_POP_MEMBER; /* (a yes / no window in the middle) */

        Ps_SetShift((1.0f - Tb_LobbyPopIn()) * -200.0f); /* (it slides in from the left, and out the same way) */
        f32 y0 = ask ? 120.0f : Tb_LobbyRowY(sTb->lbPopPlace) - 8.0f;
        f32 x0 = ask ? 126.0f : 150.0f;
        f32 x1 = ask ? 386.0f : 350.0f;
        f32 top = ask ? 60.0f : 34.0f;

        if (y0 + top + 28.0f * (f32)count + 10.0f > 318.0f) {
            y0 = 318.0f - top - 28.0f * (f32)count - 10.0f;
        }
        Ps_Panel(TBO_KIT_WINDOW, x0, y0, x1, y0 + top + 28.0f * (f32)count + 10.0f, 0x80);
        if (sTb->lbPop == LB_POP_CALLOFF) {
            Ps_Heading(x0 + 16.0f, y0 + 6.0f, "Call Off the Tournament?", 0.9f, x1 - x0 - 32.0f, 0x80);
            Ps_Msg(x0 + 16.0f, y0 + 36.0f, "Its bracket is lost; the lobby is Versus again.", TB_MSG_NOTE, 0x80);
        } else if (sTb->lbPop == LB_POP_LEAVE) {
            Ps_Heading(x0 + 16.0f, y0 + 6.0f, v->owner ? "Close the Lobby?" : "Leave the Lobby?", 0.9f, x1 - x0 - 32.0f, 0x80);
            Ps_Msg(x0 + 16.0f, y0 + 36.0f, v->owner ? "Everyone in it goes back to the menus." : "You go back to the online menu.", TB_MSG_NOTE, 0x80);
        } else {
            Ps_Text(x0 + 16.0f, y0 + 8.0f, v->name[sTb->lbPopPlace], 0.6f, x1 - x0 - 32.0f, 3);
        }
        for (i = 0; i < count; i++) {
            f32 y = y0 + top + 28.0f * (f32)i;
            s32 on = i == sTb->lbPopCur;

            if (on) {
                Ps_Pill(TBO_KIT_SEL, x0 + 10.0f, y - 2.0f, x1 - 10.0f, y + 24.0f, 0x80);
            } else {
                Ps_Pill(TBO_KIT_BAR, x0 + 12.0f, y, x1 - 12.0f, y + 22.0f, 0x80);
            }
            Ps_Text(x0 + 28.0f, Ps_TextTop(y + 11.0f, 0.6f), Tb_LobbyPopItem(i), 0.6f, x1 - x0 - 56.0f, on ? 1 : 0);
        }
        Ps_SetShift(0.0f);
    }
    if (sTb->lbChat) { /* the name's keypad, for a line to everyone */
        static char typed[TB_CHAT_MAX + 2];
        s32 from = 0;

        Ps_Panel(TBO_KIT_WINDOW, 64.0f, 62.0f, 448.0f, 340.0f, 0x80);
        Ps_Text(84.0f, 70.0f, "SAY SOMETHING TO THE LOBBY", 0.6f, 340.0f, 2);
        Ps_Pill(TBO_KIT_BAR, 84.0f, 94.0f, 428.0f, 124.0f, 0x80);
        Ps_Copy(typed, sTb->chat, TB_CHAT_MAX + 2);
        Ps_Cat(typed, (sTb->frames / 16) & 1 ? "_" : " ", TB_CHAT_MAX + 2);
        while (typed[from] != 0 && Ps_TextWidth(typed + from, 0.66f) > 312.0f) { /* (the end of a long line) */
            from++;
        }
        Ps_Text(100.0f, Ps_TextTop(109.0f, 0.66f), typed + from, 0.66f, 0.0f, 1);
        Tb_Keypad(94.0f, 134.0f, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4, 34.0f);
    }
}

/* The box at the foot of the screen on this page: the last three things that happened (notes and chat), newest
   at the bottom, each cut to one line. NULL while nothing has (the hosts' hint then: Tb_Help). In the game's text,
   as Tb_BoxLine makes it; another buffer for another content (the screen reader tells lines apart by that). */
static u16 *Tb_LobbyBox(void) {
    static u16 buf[2][TB_BOX_LINE];
    static unsigned saidTotal = 0xFFFFFFFF;
    static s32 cur;
    PortLobbyView *v = &sTbLv;
    s32 n = 1;
    s32 room = MsgWin_PortLineRoom(400);
    s32 e;
    u16 *out;

    if (v->state != 2 || v->logCount == 0) {
        saidTotal = 0xFFFFFFFF;
        return NULL;
    }
    if (v->logTotal == saidTotal) {
        return buf[cur];
    }
    saidTotal = v->logTotal;
    cur = !cur;
    out = buf[cur];
    out[0] = 0xFEFF;
    out[1] = 0;
    for (e = v->logCount > 3 ? v->logCount - 3 : 0; e < v->logCount; e++) {
        static char text[224];
        s32 start;
        s32 k;

        if (v->logName[e][0] != 0) { /* a line of chat, "Name: what was said" (what a player wrote is not translated) */
            s32 t;

            Ps_Copy(text, v->logName[e], 224);
            Ps_Cat(text, ": ", 224);
            t = Ps_Len(text);
            for (k = 0; v->logText[e][k] != 0 && t < 222; k++) {
                text[t++] = v->logText[e][k];
            }
            text[t] = 0;
        } else {
            Tb_LobbyLine(text, 224, v->logText[e]);
        }
        if (n > 1) {
            out[n++] = '\n';
        }
        start = n;
        for (k = 0; text[k] != 0 && n < TB_BOX_LINE - 5; k++) { /* (UTF-8 to the box's 16-bit letters) */
            u32 c = (u8)text[k];

            if (c >= 0xC0 && c < 0xE0 && text[k + 1] != 0) {
                c = ((c & 0x1F) << 6) | ((u8)text[k + 1] & 0x3F);
                k += 1;
            } else if (c >= 0xE0 && c < 0xF0 && text[k + 1] != 0 && text[k + 2] != 0) {
                c = ((c & 0x0F) << 12) | (((u8)text[k + 1] & 0x3F) << 6) | ((u8)text[k + 2] & 0x3F);
                k += 2;
            }
            out[n++] = (u16)(c == '<' ? '(' : c == '>' ? ')' : c); /* (a < would start a tag of the box) */
            out[n] = 0;
            if (Font_GetWidth(out + start) > room) { /* one line each: the end cut off */
                do {
                    out[--n] = 0;
                } while (n > start + 1 && Font_GetWidth(out + start) > room - 20);
                out[n++] = '.';
                out[n++] = '.';
                out[n++] = '.';
                out[n] = 0;
                break;
            }
        }
        out[n] = 0;
    }
    return out;
}

static void Tb_KeyFocus(char *out, s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb);
/* What the screen reader says the lobby's cursor is on (Tb_Speak). */
static void Tb_LobbyFocus(char *focus, char *now) {
    static char part[64];
    PortLobbyView *v = &sTbLv;
    s32 i = sTb->lbPlace;

    if (v->state == 1) {
        Ps_Copy(focus, v->owner ? "Opening the lobby" : "Joining the lobby", 160);
    } else if (v->state == 3) {
        if (v->error[0] != 0) {
            Tb_LobbyLine(focus, 160, v->error);
        } else {
            Tb_LobbyLine(focus, 160, "The lobby is closed.");
        }
    } else if (sTb->lbChat) {
        Tb_KeyFocus(focus, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        Ps_Copy(now, sTb->chat, 40);
    } else if (sTb->lbPop == LB_POP_LEAVE) {
        Ps_Copy(focus, v->owner ? "Close the lobby? " : "Leave the lobby? ", 160);
        Ps_Cat(focus, Tb_LobbyPopItem(sTb->lbPopCur), 160);
    } else if (sTb->lbPop == LB_POP_CALLOFF) {
        Ps_Copy(focus, "Call off the tournament? ", 160);
        Ps_Cat(focus, Tb_LobbyPopItem(sTb->lbPopCur), 160);
    } else if (sTb->lbPop == LB_POP_MEMBER) {
        Ps_Copy(focus, v->name[sTb->lbPopPlace], 160);
        Ps_Cat(focus, ": ", 160);
        Ps_Cat(focus, Tb_LobbyPopItem(sTb->lbPopCur), 160);
    } else if (sTb->lbCol == 0) {
        if (i < v->entrants) {
            sprintf(part, Tb_Fmt("Player %d"), (int)(i + 1));
        } else {
            sprintf(part, Tb_Fmt("Spectator %d"), (int)(i - v->entrants + 1));
        }
        Ps_Copy(focus, sTb->lbPicked >= 0 ? "Move to " : "", 160);
        Ps_Cat(focus, part, 160);
        Ps_Cat(focus, ": ", 160);
        if (v->taken[i]) {
            Ps_Cat(focus, v->name[i], 160);
        } else {
            Ps_Cat(focus, "empty", 160);
        }
        if (v->taken[i] && v->isOwner[i]) {
            Ps_Cat(focus, ", owner", 160);
        }
        if (v->taken[i] && v->ready[i]) {
            Ps_Cat(focus, ", ready", 160);
        }
    } else if (sTb->lbRight < LB_BTN) {
        Ps_Copy(focus, Tb_RuleName(sTb->lbRight), 160); /* (the row's: Tb_RuleValue takes the row too) */
        Ps_Cat(focus, ": ", 160);
        Tb_RuleValue(part, sTb->lbRight);
        Ps_Cat(focus, part, 160);
    } else {
        Ps_Copy(focus, Tb_LobbyActName(Tb_LobbyAct(sTb->lbRight - LB_BTN)), 160);
    }
}

/* ---------------------------------------------------------------------------------------------- the bracket */
/* A lobby's tournament (port/src/gs/net_lobby.c; docs/port/README.md, "Tournaments"): the bracket the owner's game
   keeps, as every member has it. Two halves meet at the final in the middle, as the game's own tournament draws its
   tree: the entrants' boxes on the outer edges (byes greyed), the lines of each match turning inwards, gold up to
   where an entrant has got, the match to play (or being played) glowing, the champion's box over the final. Under
   it the owner's buttons (Start Next Match or New Tournament, Back to the Lobby), a member's Back to the Lobby; the
   box at the foot says which match is next. Shown by itself when a tournament is drawn and after each of its
   matches; the lobby's page has a Bracket button while there is one. */
#define BR_TOP 86.0f      /* the leaves' span (the halves' first-round entrants), */
#define BR_BOTTOM 266.0f  /* ... whose middle is the final's line */
#define BR_LEAF_X0 22.0f  /* a left leaf's box (the right's: mirrored) */
#define BR_LEAF_X1 128.0f
#define BR_MID_X 200.0f   /* where the halves' lines end, at the champion's box */
#define BR_CH_Y0 114.0f   /* the champion's box */
#define BR_CH_Y1 142.0f
#define BR_BTN_Y 280.0f
#define BR_ACT_START 1
#define BR_ACT_BACK 2
#define BR_ACT_PICK_A 3 /* the owner's choice of a match's winner (its two games disagreed twice): its first, */
#define BR_ACT_PICK_B 4 /* ... its second */

static char *sTbRoundName[3] = {"Final", "Semifinal", "Quarterfinal"};

static f32 Tb_BrMid(void) {
    return (BR_TOP + BR_BOTTOM) * 0.5f;
}

static s32 Tb_BrRounds(void) {
    return sTbLv.tourSize >= 8 ? 3 : sTbLv.tourSize >= 4 ? 2 : 1;
}

static s32 Tb_BrRound(s32 m) {
    s32 r = 0;

    while (r < 2 && m >= sTbLv.tourSize - (sTbLv.tourSize >> (r + 1))) {
        r++;
    }
    return r;
}

/* Match m's round by its name: the final, a semifinal, a quarterfinal (by how many its round has). */
static char *Tb_BrRoundName(s32 m) {
    s32 count = sTbLv.tourSize >> (Tb_BrRound(m) + 1);

    return sTbRoundName[count >= 4 ? 2 : count >= 2 ? 1 : 0];
}

static f32 Tb_BrLeafY(s32 j) { /* the j-th leaf of a half, from the top */
    s32 per = sTbLv.tourSize / 2;

    return BR_TOP + ((f32)j + 0.5f) * (BR_BOTTOM - BR_TOP) / (f32)(per > 0 ? per : 1);
}

/* Where match m's lines meet (its node): x, y. The final's is in the middle. */
static void Tb_BrNode(s32 m, f32 *x, f32 *y) {
    s32 size = sTbLv.tourSize;
    s32 rounds = Tb_BrRounds();
    s32 r = Tb_BrRound(m);
    s32 i = m - (size - (size >> r));
    s32 per = (size >> (r + 1)) / 2; /* (the round's matches in each half) */
    s32 half;
    s32 span;

    if (r == rounds - 1) {
        *x = 256.0f;
        *y = Tb_BrMid();
        return;
    }
    half = i >= per;
    i -= half * per;
    span = 2 << r; /* (the leaves under it) */
    *y = (Tb_BrLeafY(i * span) + Tb_BrLeafY(i * span + span - 1)) * 0.5f;
    *x = BR_LEAF_X1 + (BR_MID_X - BR_LEAF_X1) * (f32)(r + 1) / (f32)rounds;
    if (half) {
        *x = 512.0f - *x;
    }
}

/* Where match m's side s comes from: a leaf's box edge, or the node of the match before. */
static void Tb_BrFrom(s32 m, s32 s, f32 *x, f32 *y) {
    s32 size = sTbLv.tourSize;
    s32 r = Tb_BrRound(m);
    s32 i = m - (size - (size >> r));

    if (r == 0) {
        s32 leaf = 2 * i + s;
        s32 half = leaf >= size / 2;

        *y = Tb_BrLeafY(leaf - half * (size / 2));
        *x = half ? 512.0f - BR_LEAF_X1 : BR_LEAF_X1;
        return;
    }
    Tb_BrNode(size - (size >> (r - 1)) + 2 * i + s, x, y);
}

static s32 Tb_BrPart(s32 m, s32 s) {
    return s == 0 ? sTbLv.tourA[m] : sTbLv.tourB[m];
}

/* Entrant e has lost a match (out of the tournament). */
static s32 Tb_BrOut(s32 e) {
    s32 m;

    for (m = 0; m < sTbLv.tourSize - 1; m++) {
        if (sTbLv.tourWin[m] >= 0 && sTbLv.tourWin[m] != e && (sTbLv.tourA[m] == e || sTbLv.tourB[m] == e)) {
            return 1;
        }
    }
    return 0;
}

/* The match the box and the glow are about: the one being played, else the next. */
static s32 Tb_BrFocusMatch(void) {
    return sTbLv.tourOn >= 0 ? sTbLv.tourOn : sTbLv.tourChoose >= 0 ? sTbLv.tourChoose : sTbLv.tourCur;
}

/* The owner chooses a match's winner now (the bracket's buttons are the two names). */
static s32 Tb_BrChoosing(void) {
    s32 m = sTbLv.tourChoose;

    return sTbLv.owner && !sTbLv.phase && m >= 0 && sTbLv.tourA[m] >= 0 && sTbLv.tourB[m] >= 0;
}

static s32 Tb_BracketCount(void) {
    return Tb_BrChoosing() ? 3 : sTbLv.owner ? 2 : 1;
}

static s32 Tb_BracketAct(s32 k) {
    if (Tb_BrChoosing()) {
        return k == 0 ? BR_ACT_PICK_A : k == 1 ? BR_ACT_PICK_B : BR_ACT_BACK;
    }
    return sTbLv.owner && k == 0 ? BR_ACT_START : BR_ACT_BACK;
}

static char *Tb_BracketActName(s32 act) {
    PortLobbyView *v = &sTbLv;

    if (act == BR_ACT_PICK_A || act == BR_ACT_PICK_B) { /* (a name: not translated) */
        s32 m = v->tourChoose;

        return v->tourName[act == BR_ACT_PICK_A ? v->tourA[m] : v->tourB[m]];
    }
    if (act == BR_ACT_START) {
        return v->phase ? "Match On" : v->tour == 2 ? "New Tournament" : "Start Next Match";
    }
    return "Back to the Lobby";
}

static s32 Tb_BracketCanStart(void) {
    PortLobbyView *v = &sTbLv;

    return v->owner && !v->phase && (v->tour == 1 ? Tb_TourNextReady() : v->mode && v->entrantCount >= 2);
}

static void Tb_BracketOpen(void) {
    sTb->brCur = 0;
    sTb->lbPop = 0;
    sTb->lbPicked = -1;
    if (sTb->lbChat) {
        Tb_ChatClose();
    }
    Tb_SetMode(TB_BRACKET);
}

static void Tb_BracketStart(void) {
    PortLobbyView *v = &sTbLv;

    if (Tb_BracketCanStart()) {
        Snd_PlaySe(1, 1);
        Port_LobbyDo(v->tour == 1 ? LOBBY_START : LOBBY_TOUR_NEW, 0, 0);
    } else {
        Snd_PlaySe(1, 2);
        Tb_Note(v->phase ? "A MATCH IS ON ALREADY" : v->tour == 1 ? (v->tourChoose >= 0 ? "CHOOSE THE WINNER OF THE DISPUTED MATCH ON THE BRACKET" : v->tourCur >= 0 ? "WAITING FOR A PLAYER WHO LOST THE CONNECTION" : "NO MATCH LEFT TO PLAY") : "PUT AT LEAST TWO PLAYERS IN THE PLAYER PLACES");
    }
}

static void Tb_BracketUpdate(s32 live) {
    Pad *pad = &gPad[0];
    PortLobbyView *v = &sTbLv;
    s32 count = Tb_BracketCount();

    Tb_LobbyNews(); /* (back from a match: the bracket stays up) */
    if (v->state != 2 || v->tour == 0) { /* closed, left, called off: the lobby's page says what there is to say */
        sTb->lbHostPose = -1;
        Tb_SetMode(TB_LOBBY);
        return;
    }
    if (sTb->brCur >= count) {
        sTb->brCur = 0;
    }
    Ps_Prompt(0, "Enter");
    Ps_Prompt(2, "Back");
    if (Tb_BracketCanStart()) {
        Ps_Prompt(7, Tb_BracketActName(BR_ACT_START));
    }
    if (!live) {
        return;
    }
    if (Ps_Side() != 0 && count > 1) {
        sTb->brCur = (sTb->brCur + Ps_Side() + count) % count;
        Snd_PlaySe(1, 0);
    }
    if (pad->gamePressed & PADG_CROSS) {
        if (Tb_BracketAct(sTb->brCur) == BR_ACT_START) {
            Tb_BracketStart();
        } else if (Tb_BracketAct(sTb->brCur) != BR_ACT_BACK) { /* the owner's choice of the winner: final */
            Snd_PlaySe(1, 1);
            Port_LobbyDo(LOBBY_TOUR_CHOOSE, Tb_BracketAct(sTb->brCur) == BR_ACT_PICK_A ? 0 : 1, 0);
            sTb->brCur = 0;
        } else {
            Snd_PlaySe(1, 2);
            sTb->lbHostPose = -1;
            Tb_SetMode(TB_LOBBY);
        }
    } else if (pad->gamePressed & (PADG_TRIANGLE | PADG_CIRCLE)) {
        Snd_PlaySe(1, 2);
        sTb->lbHostPose = -1;
        Tb_SetMode(TB_LOBBY);
    } else if ((pad->gamePressed & PADG_START) && v->owner) {
        Tb_BracketStart();
    }
}

/* A line of the bracket, from (x0, y0) along to x1, then up or down to y1 (a match's side: from where its entrant
   comes to the match's node). */
static void Tb_BrLine(f32 x0, f32 y0, f32 x1, f32 y1, u32 c) {
    f32 a = x0 < x1 ? x0 : x1;
    f32 b = x0 < x1 ? x1 : x0;

    Ps_Rect(a - 1.0f, y0 - 1.0f, b + 1.0f, y0 + 1.0f, c, c);
    if (y1 != y0) {
        Ps_Rect(x1 - 1.0f, (y0 < y1 ? y0 : y1) - 1.0f, x1 + 1.0f, (y0 < y1 ? y1 : y0) + 1.0f, c, c);
    }
}

static void Tb_BrBtnBox(s32 k, f32 *x0, f32 *x1) {
    if (Tb_BracketCount() == 3) { /* (the two names, then Back to the Lobby) */
        *x0 = 52.0f + 140.0f * (f32)k;
        *x1 = *x0 + 128.0f;
    } else if (Tb_BracketCount() == 1) {
        *x0 = 186.0f;
        *x1 = 326.0f;
    } else {
        *x0 = k == 0 ? 120.0f : 262.0f;
        *x1 = k == 0 ? 250.0f : 392.0f;
    }
}

static void Tb_DrawBracket(void) {
    PortLobbyView *v = &sTbLv;
    s32 size = v->tourSize;
    s32 focus = Tb_BrFocusMatch();
    u32 dim = Ps_Rgba(0x78, 0x80, 0xB0, 0x70);
    u32 bye = Ps_Rgba(0x50, 0x50, 0x60, 0x40);
    u32 gold = Ps_Rgba(0xFF, 0xD0, 0x48, 0x80);
    u32 glow = Ps_Mix(Ps_Rgba(0x58, 0xD8, 0xFF, 0x80), Ps_Rgba(0xE8, 0xFF, 0xFF, 0x80), Tb_Beat(48)) | 0x80000000u; /* (Ps_Mix: the colour alone) */
    s32 m;
    s32 l;
    s32 k;

    if (v->state != 2 || size < 2) {
        return;
    }
    Ps_Panel(TBO_KIT_WINDOW, 12.0f, 52.0f, 500.0f, 316.0f, 0x80);
    /* the lines: each match's two sides, from where they come to where they meet */
    for (m = 0; m < size - 1; m++) {
        f32 nx;
        f32 ny;
        s32 s;

        Tb_BrNode(m, &nx, &ny);
        for (s = 0; s < 2; s++) {
            s32 p = Tb_BrPart(m, s);
            f32 fx;
            f32 fy;
            u32 c = dim;

            Tb_BrFrom(m, s, &fx, &fy);
            if (p == -2) {
                c = bye;
            } else if (p >= 0 && v->tourWin[m] == p) {
                c = gold;
            } else if (m == focus && p >= 0) {
                c = glow;
            }
            Tb_BrLine(fx, fy, nx, ny, c);
        }
    }
    /* the final up to the champion */
    Ps_Rect(255.0f, BR_CH_Y1, 257.0f, Tb_BrMid() + 1.0f, v->tourChamp >= 0 ? gold : dim, v->tourChamp >= 0 ? gold : dim);
    /* the entrants' boxes */
    for (l = 0; l < size; l++) {
        s32 half = l >= size / 2;
        f32 y = Tb_BrLeafY(l - half * (size / 2));
        f32 x0 = half ? 512.0f - BR_LEAF_X1 : BR_LEAF_X0;
        f32 x1 = half ? 512.0f - BR_LEAF_X0 : BR_LEAF_X1;
        s32 e = v->tourLeaf[l];

        if (e < 0) {
            Ps_Pill(TBO_KIT_BAR, x0, y - 11.0f, x1, y + 11.0f, 0x40);
        } else if (e == v->tourChamp) {
            Ps_Pill(TBO_KIT_GOLD, x0, y - 11.0f, x1, y + 11.0f, 0x80);
        } else if (v->tourDrop[e] > 0) { /* (away: its place held) */
            Ps_Pill(TBO_KIT_BAR, x0, y - 11.0f, x1, y + 11.0f, 0x58);
        } else if (focus >= 0 && (v->tourA[focus] == e || v->tourB[focus] == e)) {
            Ps_Pill(TBO_KIT_SEL, x0 - 2.0f, y - 13.0f, x1 + 2.0f, y + 13.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, x0, y - 11.0f, x1, y + 11.0f, v->tourGone[e] || Tb_BrOut(e) ? 0x58 : 0x80);
        }
    }
    /* the champion's box */
    if (v->tourChamp >= 0) {
        Ps_Pill(TBO_KIT_GOLD, 186.0f, BR_CH_Y0, 326.0f, BR_CH_Y1, 0x80);
    } else {
        Ps_Pill(TBO_KIT_BAR, 196.0f, BR_CH_Y0 + 2.0f, 316.0f, BR_CH_Y1 - 2.0f, 0x58);
    }
    /* the buttons */
    for (k = 0; k < Tb_BracketCount(); k++) {
        f32 x0;
        f32 x1;
        s32 act = Tb_BracketAct(k);

        Tb_BrBtnBox(k, &x0, &x1);
        if (k == sTb->brCur) {
            Ps_Pill(TBO_KIT_SEL, x0 - 2.0f, BR_BTN_Y - 2.0f, x1 + 2.0f, BR_BTN_Y + 26.0f, 0x80);
        } else {
            Ps_Pill(TBO_KIT_BAR, x0, BR_BTN_Y, x1, BR_BTN_Y + 24.0f, act == BR_ACT_START && !Tb_BracketCanStart() ? 0x58 : 0x80);
        }
    }
}

static void Tb_DrawBracketText(void) {
    static char line[96];
    PortLobbyView *v = &sTbLv;
    s32 size = v->tourSize;
    s32 focus = Tb_BrFocusMatch();
    s32 l;
    s32 k;

    if (v->state != 2 || size < 2) {
        return;
    }
    sprintf(line, Tb_Fmt("%d ENTRANTS"), (int)v->tourCount);
    Ps_Text(26.0f, Ps_TextTop(66.0f, 0.46f), line, 0.46f, 160.0f, 2);
    Ps_Align(2);
    Ps_Text(486.0f, Ps_TextTop(66.0f, 0.46f), v->tourOn >= 0 ? "A MATCH IS ON" : v->tour == 2 ? "TOURNAMENT OVER" : "TOURNAMENT ON", 0.46f, 160.0f, v->tour == 2 ? 4 : 5);
    Ps_Align(0);
    for (l = 0; l < size; l++) {
        s32 half = l >= size / 2;
        f32 y = Tb_BrLeafY(l - half * (size / 2));
        f32 x0 = half ? 512.0f - BR_LEAF_X1 : BR_LEAF_X0;
        f32 x1 = half ? 512.0f - BR_LEAF_X0 : BR_LEAF_X1;
        s32 e = v->tourLeaf[l];
        s32 on = e >= 0 && focus >= 0 && (v->tourA[focus] == e || v->tourB[focus] == e) && e != v->tourChamp;
        s32 tag = e >= 0 && v->tourDrop[e] == 0 && (v->tourGone[e] || e == v->tourMe);
        f32 room = x1 - x0 - (tag ? 50.0f : 24.0f);

        Ps_Align(half ? 2 : 0);
        if (e < 0) {
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y, 0.5f), "BYE", 0.5f, 0.0f, 4);
        } else if (v->tourDrop[e] > 0) { /* its game fell silent: the place is held, the time left under the name */
            static char away[48];

            sprintf(away, Tb_Fmt("DISCONNECTED %d:%02d"), (int)(v->tourDrop[e] / 60), (int)(v->tourDrop[e] % 60));
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y - 5.0f, 0.44f), v->tourName[e], 0.44f, x1 - x0 - 24.0f, 4);
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y + 6.0f, 0.38f), away, 0.38f, x1 - x0 - 24.0f, 1);
        } else {
            Ps_Text(half ? x1 - 12.0f : x0 + 12.0f, Ps_TextTop(y, 0.54f), v->tourName[e], 0.54f, room,
                    on ? 1 : v->tourGone[e] || Tb_BrOut(e) ? 4 : e == v->tourMe ? 3 : 0);
        }
        Ps_Align(0);
        if (tag) {
            Ps_Align(1);
            Ps_Text(half ? x0 + 22.0f : x1 - 22.0f, Ps_TextTop(y, 0.34f), v->tourGone[e] ? "LEFT" : "YOU", 0.34f, 30.0f, v->tourGone[e] ? 4 : 0);
            Ps_Align(0);
        }
    }
    Ps_Align(1);
    Ps_Text(256.0f, Ps_TextTop(BR_CH_Y0 - 11.0f, 0.46f), "CHAMPION", 0.46f, 160.0f, 2);
    if (v->tourChamp >= 0) {
        Ps_Text(256.0f, Ps_TextTop((BR_CH_Y0 + BR_CH_Y1) * 0.5f, 0.7f), v->tourName[v->tourChamp], 0.7f, 124.0f, 0);
    } else {
        Ps_Text(256.0f, Ps_TextTop((BR_CH_Y0 + BR_CH_Y1) * 0.5f, 0.6f), "?", 0.6f, 0.0f, 4);
    }
    Ps_Text(256.0f, Ps_TextTop(Tb_BrMid() + 15.0f, 0.42f), "FINAL", 0.42f, 80.0f, focus == size - 2 && v->tour == 1 ? 1 : 4);
    if (v->tourChoose >= 0 && !v->phase) {
        Ps_Text(256.0f, Ps_TextTop(BR_BTN_Y - 9.0f, 0.42f), v->owner ? "THE TWO GAMES DISAGREE ON THIS MATCH: CHOOSE THE WINNER" : "THE OWNER IS CHOOSING THE WINNER",
                0.42f, 440.0f, 1);
    }
    for (k = 0; k < Tb_BracketCount(); k++) {
        f32 x0;
        f32 x1;
        s32 act = Tb_BracketAct(k);

        Tb_BrBtnBox(k, &x0, &x1);
        Ps_Text((x0 + x1) * 0.5f, Ps_TextTop(BR_BTN_Y + 12.0f, 0.54f), Tb_BracketActName(act), 0.54f, x1 - x0 - 14.0f,
                k == sTb->brCur ? 1 : act == BR_ACT_START && !Tb_BracketCanStart() ? 4 : 0);
    }
    Ps_Align(0);
}

/* The box's line on the bracket page: the match on or next, and its round; the champion. */
static char *Tb_BracketHelp(void) {
    static char line[224];
    PortLobbyView *v = &sTbLv;
    s32 m = Tb_BrFocusMatch();

    if (v->tour == 2) {
        if (v->tourChamp >= 0) {
            Tb_Subst(line, 224, "%s is the champion! Congratulations!", v->tourName[v->tourChamp], NULL, 0);
        } else {
            Ps_Copy(line, Tb_Fmt("The tournament is over."), 224);
        }
        if (v->owner) {
            Ps_Cat(line, " ", 224);
            Ps_Cat(line, Tb_Fmt("New Tournament draws another of the player places."), 224);
        }
        return line;
    }
    if (m < 0 || v->tourA[m] < 0 || v->tourB[m] < 0) {
        return "Waiting for the next match...";
    }
    if (v->tourChoose >= 0 && v->tourOn < 0) { /* the two games disagreed twice: the owner's choice */
        Tb_Subst(line, 224, "%s vs %s", v->tourName[v->tourA[m]], v->tourName[v->tourB[m]], 0);
        Ps_Cat(line, ": ", 224);
        Ps_Cat(line, Tb_Fmt(v->owner ? "The two games disagree on this match: choose the winner." : "The owner is choosing the winner."), 224);
        return line;
    }
    Tb_Subst(line, 224, v->tourOn >= 0 ? "Now: %s vs %s" : "Next: %s vs %s", v->tourName[v->tourA[m]], v->tourName[v->tourB[m]], 0);
    Ps_Cat(line, " (", 224);
    Ps_Cat(line, Tb_Fmt(Tb_BrRoundName(m)), 224);
    Ps_Cat(line, ").", 224);
    if (v->tourOn < 0 && (v->tourDrop[v->tourA[m]] > 0 || v->tourDrop[v->tourB[m]] > 0)) {
        static char wait[96];

        Tb_Subst(wait, 96, "Waiting for %s to come back.", v->tourName[v->tourDrop[v->tourA[m]] > 0 ? v->tourA[m] : v->tourB[m]], NULL, 0);
        Ps_Cat(line, " ", 224);
        Ps_Cat(line, wait, 224);
    } else if (v->tourOn < 0) {
        Ps_Cat(line, " ", 224);
        Ps_Cat(line, Tb_Fmt(v->owner ? "Start it when both are here!" : "The owner starts it."), 224);
    }
    return line;
}

/* What the screen reader says the bracket page's cursor is on. */
static void Tb_BracketFocus(char *focus) {
    s32 act = Tb_BracketAct(sTb->brCur);

    Ps_Copy(focus, act == BR_ACT_PICK_A || act == BR_ACT_PICK_B ? "Choose the winner: " : "", 160);
    Ps_Cat(focus, Tb_BracketActName(act), 160);
}

/* What the hosts say in the box at the foot of the screen (two lines at most). */
static char *Tb_Help(void) {
    if (sTb->say > 0) { /* (why a search failed: Tb_Say) */
        return sTb->sayLine;
    }
    switch (sTb->mode) {
    case TB_HUB:
        return sTbHubSay[sTb->hubCur];
    case TB_CREATE:
        return sTb->crCur == CR_ADDR ? "No code: the others type your address and this port on Join by Address. Left / right, L1 / R1 change it."
                                     : "Your lobby gets a code: give it to your friends, they type it on Join. Set the rules on its page!";
    case TB_JOIN:
        return "Enter the lobby's code, or Paste the one they sent you! Then Join: to play, or to watch from the stands.";
    case TB_ADDR:
        return "Type the lobby owner's address, and :port if it is not 7000. Then Join!";
    case TB_WAIT:
        return sTb->found ? "Here we go! The match is starting!" : "Looking for a worthy challenger... Warm up in Training meanwhile!";
    case TB_BLOCK:
        return "Sorry! Quick match is for the game straight off the disc. Modded? Play your friends in a lobby!";
    case TB_SPAR:
        return "Warm up at the tournament while we search! Pick yourself and a sparring partner.";
    case TB_QUICK:
        return sTb->qkCur == 1 ? "Auto: rivals near you first. A region: players there first, everyone after 40 s. Anywhere: the fastest."
                               : "Pick a battle and we'll find you a rival! No time limit, and the game runs a little faster.";
    case TB_NAME:
        return "Pick your letters, then Done! Square deletes, Start finishes.";
    case TB_PROFILE:
        return "Show everyone who you are! This is the name your rivals see.";
    case TB_LOBBY:
        if (sTbLv.state == 1) {
            return !sTbLv.owner ? "Knocking at the lobby's door..." : sTbLv.port > 0 ? "Opening your lobby! The others join it with your address." : "Opening your lobby! The others join it with its code.";
        }
        if (sTbLv.state == 3) {
            return "You are out of that lobby. OK takes you back to the online menu.";
        }
        if (sTb->lbChat) {
            return "Type a line for everyone in the lobby, then Done! Start sends it too.";
        }
        if (!sTbLv.owner) {
            return "Welcome to the lobby! Its owner picks who plays and starts the match. Chat while you wait!";
        }
        if (sTbLv.mode && sTbLv.tour != 1) {
            return "Tournament: Entrants sets the player places. Move people into them (you too, to play), then Start Tournament!";
        }
        return sTbLv.code[0] != 0 ? "Your lobby is open! Give the others its code: they type it on Join. Then put two of you in 1P and 2P."
                                  : "Your lobby is open! The others join with your address and port (Join by Address). Then 1P and 2P.";
    case TB_BRACKET:
        return Tb_BracketHelp();
    }
    return "";
}

/* Each page's title (by TB_ mode), as its heading shows it and the screen reader says it. */
static char *sTbTitle[12] = {"Tenkaichi Budokai Online", "New Lobby", "Join", "Searching", "Profile", "Profile", "Quick Match",
                             "Train While Waiting", "Tenkaichi Budokai Online", "Lobby", "Tournament", "Join by Address"};

/* ---- the screen reader (port/src/gs/a11y.c; silent unless the player has it on). The game's own screens are read
   from their state by port/src/a11y_game.c; these pages say what they show themselves: the page's title as it opens,
   then what the cursor is on (and its value), the code or the name typed so far, and the notes. The hosts' line is
   the box's, which the reader reads as it reads the game's. ---- */
extern void PortA11y_Say(const char *text, int flags);
#define TB_SAY_INTERRUPT 1

/* A lobby's code letter by letter ("J D Y 2 T E"). */
static void Tb_Spell(char *out, const char *code, s32 max) {
    s32 n = 0;
    s32 i;

    for (i = 0; code[i] != 0 && n < max - 3; i++) {
        if (n > 0) {
            out[n++] = ' ';
        }
        out[n++] = code[i];
    }
    out[n] = 0;
}

/* What a keypad's cursor is on: a key's character, or a button's label. */
static void Tb_KeyFocus(char *out, s32 rows, char (*keys)[KEY_COLS + 1], const TbKeyBtn *b, s32 nb) {
    s32 k;

    out[0] = 0;
    if (sTb->keyRow < rows) {
        out[0] = keys[sTb->keyRow][sTb->keyCol];
        out[1] = 0;
        return;
    }
    for (k = 0; k < nb; k++) {
        if (sTb->keyRow == rows + b[k].row && sTb->keyCol >= b[k].c0 && sTb->keyCol <= b[k].c1) {
            Ps_Copy(out, b[k].label, 32);
        }
    }
}

/* Once a frame, after the page's update. */
static void Tb_Speak(void) {
    static s32 mode = -1;
    static char said[160];
    static char typed[40];
    static s32 noted;
    char focus[160];
    char part[64];
    char now[40];

    if (sTb->frames == 0) { /* (the screens opened again) */
        mode = -1;
        typed[0] = 0;
    }
    focus[0] = 0;
    now[0] = 0;
    switch (sTb->mode) {
    case TB_HUB:
        Ps_Copy(focus, sTbHubName[sTb->hubCur], 160);
        if (!sTbHubReady[sTb->hubCur]) {
            Ps_Cat(focus, ", soon", 160);
        }
        break;
    case TB_CREATE: {
        Ps_Copy(focus, sTbCreateLabel[sTb->crCur], 160);
        Tb_CreateValue(part, sTb->crCur);
        if (part[0] != 0) {
            Ps_Cat(focus, ": ", 160);
            Ps_Cat(focus, part, 160);
        }
        break;
    }
    case TB_JOIN:
        Tb_KeyFocus(focus, KEY_ROWS, sTbKeys, sTbJoinBtn, 4);
        Ps_Copy(now, sTb->code, 40);
        break;
    case TB_ADDR:
        Tb_KeyFocus(focus, ADDR_ROWS, sTbAddrKeys, sTbAddrBtn, 3);
        Ps_Copy(now, sTb->addr, 40);
        break;
    case TB_NAME:
        Tb_KeyFocus(focus, NAME_ROWS, sTbNameKeys[sTb->lower], sTbNameBtn, 4);
        Ps_Copy(now, sTb->typed, 40);
        break;
    case TB_WAIT:
        if (sTb->found) {
            Ps_Copy(focus, "Your rival is here! The match begins.", 160);
            if (Port_LobbyRivalRegion()[0] != 0) {
                Ps_Cat(focus, " Your rival is from ", 160);
                Ps_Cat(focus, (char *)Port_LobbyRivalRegion(), 160);
            }
        } else if (sTb->host == 2) {
            Ps_Copy(focus, sTb->queue ? "Quick match, teams: searching" : "Quick match, one on one: searching", 160);
        } else {
            Ps_Copy(focus, "Joining lobby ", 160);
            Tb_Spell(part, sTb->code, 64);
            Ps_Cat(focus, part, 160);
        }
        break;
    case TB_QUICK:
        if (sTb->qkCur == 0) {
            Ps_Copy(focus, sTb->queue ? "Battle: teams" : "Battle: one on one", 160);
        } else if (sTb->qkCur == 1) {
            Ps_Copy(focus, "Region: ", 160);
            Ps_Cat(focus, sTbRegionName[sTb->region], 160);
        } else {
            Ps_Copy(focus, "Search", 160);
        }
        break;
    case TB_SPAR:
        if (sTb->spCur == 0) {
            Ps_Copy(focus, "You: ", 160);
            Ps_Cat(focus, Tb_Fighter(sTb->spMe), 160);
        } else if (sTb->spCur == 1) {
            Ps_Copy(focus, "Partner: ", 160);
            Ps_Cat(focus, Tb_Fighter(sTb->spFoe), 160);
        } else {
            Ps_Copy(focus, "Start training", 160);
        }
        break;
    case TB_BLOCK:
        Ps_Copy(focus, "No quick match. Quick match needs the original disc's data; with friends, both need the same data.", 160);
        break;
    case TB_LOBBY:
        Tb_LobbyFocus(focus, now);
        break;
    case TB_BRACKET:
        Tb_BracketFocus(focus);
        break;
    default:
        Ps_Copy(focus, "Name: ", 160);
        Ps_Cat(focus, (char *)Port_NetNameGet(), 160);
        break;
    }
    if (sTb->mode != mode) {
        static char line[224];

        mode = sTb->mode;
        Ps_Copy(line, sTbTitle[mode], 224);
        Ps_Cat(line, ". ", 224);
        Ps_Cat(line, focus, 224);
        PortA11y_Say(line, TB_SAY_INTERRUPT);
        Ps_Copy(said, focus, 160);
        Ps_Copy(typed, now, 40);
    } else { /* what was typed, then where the cursor went (one line: two in one blank, the second cuts the first) */
        static char line[256];
        s32 k;

        line[0] = 0;
        for (k = 0; now[k] == typed[k] && now[k] != 0; k++) {
        }
        if (now[k] != typed[k]) { /* the code or the name typed so far */
            Ps_Copy(typed, now, 40);
            Ps_Copy(line, sTb->mode == TB_JOIN ? "Code: " : sTb->mode == TB_ADDR ? "Address: " : sTb->mode == TB_LOBBY ? "Chat: " : "Name: ", 256);
            if (sTb->mode == TB_JOIN) {
                Tb_Spell(part, now, 64);
                Ps_Cat(line, now[0] != 0 ? part : "empty", 256);
            } else {
                Ps_Cat(line, now[0] != 0 ? now : "empty", 256);
            }
        }
        for (k = 0; focus[k] == said[k] && focus[k] != 0; k++) {
        }
        if (focus[k] != said[k]) {
            Ps_Copy(said, focus, 160);
            if (line[0] != 0) {
                Ps_Cat(line, ". ", 256);
            }
            Ps_Cat(line, focus, 256);
        }
        if (line[0] != 0) {
            PortA11y_Say(line, TB_SAY_INTERRUPT);
        }
    }
    if (sTb->note > 0 && !noted) { /* a note (copied, a code that did not work ...) */
        PortA11y_Say(sTb->noteLine, 0);
    }
    {   /* the lobby: what happened (who came, the chat) as it comes */
        static unsigned heard;
        static char line[200];

        if (sTb->mode == TB_LOBBY && sTbLv.state == 2 && sTbLv.logCount > 0 && sTbLv.logTotal != heard) {
            s32 e = sTbLv.logCount - 1;

            if (sTbLv.logName[e][0] != 0) {
                Ps_Copy(line, sTbLv.logName[e], 200);
                Ps_Cat(line, ": ", 200);
                Ps_Cat(line, sTbLv.logText[e], 200);
            } else {
                Tb_LobbyLine(line, 200, sTbLv.logText[e]);
            }
            PortA11y_Say(line, 0);
        }
        heard = sTbLv.logTotal;
    }
    noted = sTb->note > 0;
}

/* The hosts' line (Tb_Help) for the game's box, in the game's text: 16-bit, 0xFEFF first, cut at spaces into lines of
   what fits (three at most) up to the step of the box's top right corner (at about 410 of the screen's 512: the box
   is the game's movie, over the whole screen). Another buffer for another line (the screen reader tells them apart by
   that). NULL: no line. */
static u16 *Tb_BoxLine(void) {
    static u16 buf[2][TB_BOX_LINE];
    static char said[TB_BOX_LINE];
    static s32 cur = -1;
    char *say = Tb_Help();
    u16 *out;
    s32 room;
    s32 n;
    s32 start;
    s32 lines;
    s32 at;
    s32 k;

    if (say == NULL || say[0] == 0) {
        return NULL;
    }
    {   /* in the chosen language (its file's line for this one), as the rest of the menu */
        static char tr[512];
        extern int Port_TrLine(const char *original, char *out, int size);

        if (Port_TrLine(say, tr, sizeof(tr))) {
            say = tr;
        }
    }
    for (k = 0; cur >= 0 && say[k] == said[k] && say[k] != 0; k++) {
    }
    if (cur >= 0 && say[k] == said[k]) {
        return buf[cur];
    }
    Ps_Copy(said, say, TB_BOX_LINE);
    cur = cur == 0 ? 1 : 0;
    out = buf[cur];
    room = MsgWin_PortLineRoom(400);
    out[0] = 0xFEFF;
    n = 1;
    start = 1;
    lines = 1;
    at = 0;
    while (say[at] == ' ') {
        at++;
    }
    while (say[at] != 0 && n < TB_BOX_LINE - 2) {
        s32 end = at;
        s32 mark = n;

        while (say[end] != 0 && say[end] != ' ') {
            end++;
        }
        if (n > start) {
            out[n++] = ' ';
        }
        for (k = at; k < end && n < TB_BOX_LINE - 1; k++) { /* (UTF-8 to the box's 16-bit letters: a translation's accents) */
            u32 c = (u8)say[k];

            if (c >= 0xC0 && c < 0xE0 && k + 1 < end) {
                c = ((c & 0x1F) << 6) | ((u8)say[k + 1] & 0x3F);
                k += 1;
            } else if (c >= 0xE0 && c < 0xF0 && k + 2 < end) {
                c = ((c & 0x0F) << 12) | (((u8)say[k + 1] & 0x3F) << 6) | ((u8)say[k + 2] & 0x3F);
                k += 2;
            }
            out[n++] = (u16)c;
        }
        out[n] = 0;
        if (mark > start && lines < 3 && Font_GetWidth(out + start) > room) { /* the word goes to the next line */
            out[mark] = '\n';
            start = mark + 1;
            lines++;
        }
        at = end;
        while (say[at] == ' ') {
            at++;
        }
    }
    out[n] = 0;
    return out;
}

/* What a page draws comes in from the left as it opens, as the hub's bars do (the hub moves its own: Tb_DrawHub);
   the title, the player card and the box stay where they are. The name's keypad comes in over the profile, which
   stays (on: 2 for the keypad). */
static void Tb_PageIn(s32 on) {
    s32 page = on == 2 || (on == 1 && sTb->mode != TB_HUB && sTb->mode != TB_BLOCK && sTb->mode != TB_NAME);

    Ps_SetShift(page ? (1.0f - Tb_In(0)) * -160.0f : 0.0f);
}

static void Tb_Draw(void) {
    Tb_PageIn(1);
    switch (sTb->mode) {
    case TB_HUB:
        Tb_DrawHub();
        break;
    case TB_CREATE:
        Tb_DrawCreate();
        break;
    case TB_JOIN:
        Tb_DrawJoin();
        break;
    case TB_ADDR:
        Tb_DrawAddr();
        break;
    case TB_WAIT:
        Tb_DrawWait();
        break;
    case TB_QUICK:
        Tb_DrawQuick();
        break;
    case TB_SPAR:
        Tb_DrawSpar();
        break;
    case TB_BLOCK:
        break; /* (drawn last, over the rest) */
    case TB_LOBBY:
        Tb_DrawLobby();
        break;
    case TB_BRACKET:
        Tb_DrawBracket();
        break;
    default:
        Tb_DrawProfile();
        break;
    }
    Tb_PageIn(0);
    if (!(sTb->mode == TB_LOBBY && sTbLv.state == 2)) { /* (this modded copy: the lobby's page has its own top) */
        Ps_Panel(TBO_KIT_WINDOW, 300.0f, 10.0f, 504.0f, 44.0f, 0x80); /* the player card: the name alone */
    }
    if (!(sTb->mode == TB_LOBBY && sTbLv.state == 2 && !sTb->lbChat)) { /* (this modded copy: the lobby's own chat panel) */
        /* the game's box with the hosts' line (the buttons under it: Tb_DrawText); in a lobby what happened last */
        u16 *box = NULL;

        if (sTb->mode == TB_LOBBY && !sTb->lbChat && sTb->say <= 0) {
            box = Tb_LobbyBox();
        }
        if (box == NULL) { /* (not `?:`: the 32-bit pointers) */
            box = Tb_BoxLine();
        }
        MsgWin_PortDrawString(box);
    }
    if (sTb->mode == TB_BLOCK) {
        Tb_DrawBlock();
    }
}

static void Tb_DrawText(void) {
    char **title = sTbTitle;

    /* its capitals centred on the crest beside it (y 32); up to the player card */
    if (!(sTb->mode == TB_LOBBY && sTbLv.state == 2)) { /* (this modded copy: the lobby's page has its own top) */
        Ps_Heading(Tb_TitleLeft() + 44.0f, Ps_TextTop(32.0f, 1.3f), title[sTb->mode], 1.3f, 248.0f, 0x80);
    }
    Tb_PageIn(1);
    switch (sTb->mode) {
    case TB_HUB:
        Tb_DrawHubText();
        break;
    case TB_CREATE:
        Tb_DrawCreateText();
        break;
    case TB_JOIN:
        Tb_DrawJoinText();
        break;
    case TB_ADDR:
        Tb_DrawAddrText();
        break;
    case TB_WAIT:
        Tb_DrawWaitText();
        break;
    case TB_QUICK:
        Tb_DrawQuickText();
        break;
    case TB_SPAR:
        Tb_DrawSparText();
        break;
    case TB_BLOCK:
        break;
    case TB_LOBBY:
        Tb_DrawLobbyText();
        break;
    case TB_BRACKET:
        Tb_DrawBracketText();
        break;
    default:
        Tb_DrawProfileText();
        break;
    }
    Tb_PageIn(0);
    if (sTb->mode == TB_LOBBY) {
        Tb_DrawLobbyWin();
    }
    /* (no status and no title under it: "ONLINE" was not whether the game is connected, and the title is the
       screen's heading) */
    if (!(sTb->mode == TB_LOBBY && sTbLv.state == 2)) {
        Ps_Text(322.0f, Ps_TextTop(27.0f, 0.6f), (char *)Port_NetNameGet(), 0.6f, 166.0f, 1);
    }
    if (sTb->mode == TB_BLOCK) {
        Tb_DrawBlockText();
    }
    if (sTb->mode == TB_NAME) {
        Tb_PageIn(2);
        Tb_DrawName();
        Tb_PageIn(0);
    }
    if (sTb->note > 0) {
        s32 a = sTb->note > 16 ? 0x80 : sTb->note * 8;

        Ps_Align(1);
        Ps_TextEx(256.0f, 330.0f, sTb->noteLine, 0.52f, 480.0f, Ps_Rgba(0xFF, 0xF8, 0xB0, a), Ps_Rgba(0xFF, 0xC8, 0x30, a), Ps_Rgba(0x5C, 0x24, 0x08, a));
        Ps_Align(0);
    }
}

/* ----------------------------------------------------------------------------------------------- the frame loop */
/* From the main menu's item until triangle on the hub. Returns 1 when it was left for "Train While Waiting" (the
   search is still on; Duel_Main goes on to the Ultimate Training menu), 0 back to the main menu. */
/* The Duel menu's screen unpacked (the windows' data), while the screens run. */
static void *sTbWinRes;

static void Tb_WinInit(void) {
    void *icons;

    sTbWinRes = Sprite_Unpack(MPACK_AT(gMenuArc5, 1), NULL, NULL); /* (Duel_Main: DuelMenu_Run(1)) */
    icons = MPACK_AT(sTbWinRes, 24);
    Res_RelocateOffsets(&icons, icons, icons);
    IconWin_Init(MPACK_AT(sTbWinRes, 23), icons);
    IconWin_PortHideWords(); /* "Versus Menu" and its emblem: the screens' own title is written there */
    IconWin_Open();
    MsgWin_Init(MPACK_AT(sTbWinRes, 22), MPACK_AT(sTbWinRes, 21), 1, 0);
    MsgWin_SetText(NULL); /* the box only: the hosts' lines are the screens' own (Tb_BoxLine) */
    MsgWin_PortSameTop();
    MsgWin_Open();
}

static void Tb_WinTerm(void) {
    if (sTbWinRes == NULL) {
        return;
    }
    MsgWin_Term();
    IconWin_Term();
    Heap_Free(sTbWinRes);
    sTbWinRes = NULL;
}

s32 PortTbo_Run(void) {
    s32 train;

    sTb = Heap_Alloc(sizeof(TboScreen), 0x20, 0, 2);
    memset(sTb, 0, sizeof(TboScreen));
    sTb->hubCur = HUB_LOBBY;
    sTb->hubY = Tb_HubRowY(HUB_LOBBY);
    Tb_LoadChoices();
    Port_NetNameGet();
    Port_LobbyHelloAsk(); /* (once per opening, as Dragon Net Battle's window did: is this release still let in; the
                             service's clock for the signed requests) */
    gPortTboSpar = 0;
    if (Port_LobbyWantsScreen()) { /* in a lobby (joined from Dragon Net Battle, or the screens left meanwhile): its page */
        Port_LobbyView(&sTbLv);
        Tb_LobbyOpen();
    } else if (Port_LobbyInBackground()) { /* back with a search on (from the main menu after training): its page again */
        Port_LobbyBackground(0);
        sTb->host = sTbBgKind;
        sTb->queue = sTbBgQueue;
        Ps_Copy(sTb->code, sTbBgCode, CODE_LEN + 1);
        sTb->waitBack = TB_HUB;
        Tb_SetMode(TB_WAIT);
    }
    Port_EscQuit(0);
    Tb_WinInit();
    ColorFade_StartIn(0, 0, 0, 0x14);
    while (1) {
        s32 live;

        Job_Run();
        Gfx_BeginFrame();
        Pad_Update();
        if (Port_EscTake() && !sTb->typing) {
            gPad[0].gamePressed |= PADG_TRIANGLE;
        }
        Snd_Update();
        ColorFade_Update();
        live = !sTb->leaving && ColorFade_IsInDone();
        Ps_PromptsClear();
        Port_LobbyView(&sTbLv);
        switch (sTb->mode) {
        case TB_HUB:
            Tb_HubUpdate(live);
            break;
        case TB_CREATE:
            Tb_CreateUpdate(live);
            break;
        case TB_JOIN:
            Tb_JoinUpdate(live);
            break;
        case TB_ADDR:
            Tb_AddrUpdate(live);
            break;
        case TB_WAIT:
            Tb_WaitUpdate(live);
            break;
        case TB_PROFILE:
            Tb_ProfileUpdate(live);
            break;
        case TB_NAME:
            Tb_NameUpdate(live);
            break;
        case TB_QUICK:
            Tb_QuickUpdate(live);
            break;
        case TB_SPAR:
            Tb_SparUpdate(live);
            break;
        case TB_BLOCK:
            Tb_BlockUpdate(live);
            break;
        case TB_LOBBY:
            Tb_LobbyUpdate(live);
            break;
        case TB_BRACKET:
            Tb_BracketUpdate(live);
            break;
        }
        Port_MenuPage(52); /* widescreen menus: the page stretched as before, the message window's text from its left at
                              its true shape (port/src/gs_marker.c) */
        Tb_Speak();
        Ps_PageSet();
        Tb_Backdrop();
        if (!(sTb->mode == TB_LOBBY && sTbLv.state == 2)) { /* (this modded copy: not over the lobby's own top) */
            IconWin_Draw(); /* the clouds in the corners, the emblem, the line under the title */
        }
        Tb_Draw();
        Tb_DrawText();
        Ps_PromptsDraw();
        ColorFade_Draw();
        Port_MenuPage(0);
        File_Stub264D90();
        Gfx_EndFrame(1);
        Dma_Flush();
        sTb->frames++;
        sTb->modeT++;
        if (sTb->note > 0) {
            sTb->note--;
        }
        if (sTb->say > 0) {
            sTb->say--;
        }
        if (sTb->leaving && ColorFade_IsOutDone()) {
            break;
        }
    }
    sceGsSyncPath(0, 0);
    Mm_PairClose(); /* (this modded copy) the lobby's standing players: their models go before a match or the menus */
    Port_EscQuit(1);
    Port_TextMode(0);
    Tb_WinTerm();
    if (!sTb->train && (sTb->mode == TB_WAIT || sTb->mode == TB_SPAR)) {
        Port_LobbyCancel();
    }
    train = sTb->train;
    if (train) {
        static u8 noItems[0x10]; /* an empty set of Z items */
        s32 me = sTb->spMe;
        s32 foe = sTb->spFoe;

        Heap_Free(sTb);
        sTb = NULL;
        Dma_ResetBuffers();
        Battle_ClearWork();
        BattleSetup_SetRule(0, 6, 8, 0, 1, TB_TOURNAMENT_STAGE, 0); /* training: no time limit, a partner who stands */
        BattleSetup_SetSide(0, 0, 0, 1, 1, 1, 0, NULL);
        BattleSetup_SetSide(1, 2, 1, 1, 1, 1, 0, NULL);
        BattleSetup_SetMember(0, 0, me, 0, 0, -1, 100.0f, noItems);
        BattleSetup_SetMember(1, 0, foe, 0, 0, -1, 100.0f, noItems);
        BattleSetup_Finish();
        gPortTboSpar = 1;
        return 1;
    }
    Heap_Free(sTb);
    sTb = NULL;
    Dma_ResetBuffers();
    return train;
}
/* The sign over the sparring fight (battle/hud_a.c, Hud_Draw, every frame): how long it has searched, what for, and
   how to go back. Nothing when the fight is not Train While Waiting's or the search is over. */
static s32 sTbSignFrames;

void PortTbo_SparSign(void) {
    static char line[64];
    s32 secs;

    if (!gPortTboSpar || !Port_LobbyInBackground()) {
        return;
    }
    sTbSignFrames++;
    secs = (sTbBgFrames + sTbSignFrames) / 60;
    Ps_PageSet();
    Ps_Panel(TBO_KIT_DIALOG, 128.0f, 66.0f, 384.0f, 124.0f, 0x70); /* (as much room under the lines as over them) */
    sprintf(line, Tb_Fmt("Searching for a rival...  %d:%02d"), (int)(secs / 60), (int)(secs % 60));
    Ps_Msg(146.0f, 72.0f, line, 1.0f, 0x80);
    if (sTbBgKind == 2) {
        Ps_Copy(line, "Quick Match: ", 64);
        Ps_Cat(line, sTbBgQueue ? "Teams" : "One on One", 64);
    } else {
        Ps_Copy(line, "Joining lobby ", 64);
        Ps_Cat(line, sTbBgCode, 64);
    }
    Ps_Msg(146.0f, 93.0f, line, 1.0f, 0x80);
}
/* ----------------------------------------------------------------------------------------------- the spectator */
/* Watching a match (port/src/gs/net.c, "Spectators"): the line over the match, drawn over every screen of the match
   (character select, fights) from Gfx_EndFrame (sys/gfx.c). The spectator's own pause menu (START or Esc) is the
   game's animated window, as the PC's exit question (port/src/spec_menu.c); while it is up the line is not drawn. */
extern int Port_NetSpectating(void);
extern const char *Port_NetName(int player);
extern int Port_NetSpecView(void);
extern int Port_NetSpecStatus(int *out);
extern int Port_SpecLineShown(void);  /* headless.c: BT3_SPEC_LINE=0, the line left out (tests) */
extern int PortSpecMenu_Frame(int vsyncs); /* port/src/spec_menu.c: the pause menu; 1 while its window is up */

static char *sTbViewName[3] = {"PLAYER 1", "PLAYER 2", "SPLIT SCREEN"};

/* The line over the match: who plays, the view, and how to change it and open the menu; catching up, and a
   desync, when they are. At the foot of the screen, between the two gauges. */
static void Tb_SpecLine(void) {
    static char line[128];
    int st[3] = {-1, 0, 0};
    s32 known = Port_NetSpecStatus(st) != 0;
    f32 y = 382.0f;

    Ps_Panel(TBO_KIT_DIALOG, 136.0f, y, 376.0f, y + 52.0f, 0x60);
    Tb_Subst(line, 128, "Spectating %s vs %s", Port_NetName(0), Port_NetName(1), 0);
    Ps_Align(1);
    Ps_Text(256.0f, y + 4.0f, line, 0.56f, 220.0f, 1);
    if (known && st[0] >= 0) {
        sprintf(line, Tb_Fmt("CATCHING UP WITH THE MATCH... %d%%"), (int)st[0]);
        Ps_Text(256.0f, y + 26.0f, line, 0.46f, 220.0f, 5);
    } else if (known && st[2] != 0) {
        sprintf(line, Tb_Fmt("NO LONGER THE PLAYERS' FIGHT (SINCE FRAME %d)"), (int)st[2]);
        Ps_Text(256.0f, y + 26.0f, line, 0.42f, 220.0f, 4);
    } else {
        Ps_Copy(line, "VIEW: ", 128);
        Ps_Cat(line, sTbViewName[Port_NetSpecView() % 3], 128);
        Ps_Cat(line, "   R1: CHANGE   START: MENU", 128);
        Ps_Text(256.0f, y + 27.0f, line, 0.42f, 224.0f, 0);
    }
    Ps_Align(0);
}

/* Every frame of every screen (sys/gfx.c, Gfx_EndFrame): nothing of the game's touched unless this copy watches a
   match (and shows the line). */
void PortTbo_SpecDraw(s32 vsyncs) {
    if (PortSpecMenu_Frame(vsyncs) || !Port_NetSpectating() || !Port_SpecLineShown()) {
        return;
    }
    Ps_PageSet();
    Ps_SetShift(0.0f);
    Ps_Align(0);
    Tb_SpecLine();
}
#endif
