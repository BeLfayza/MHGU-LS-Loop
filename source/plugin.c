// LS Loop - newgen-style Long Sword loops for MHGU (Forge plugin)
//
// Tap-driven (no hold-to-attack): each physical tap of the trigger button emits the next button of the loop, so
// spamming X alone gives the Triangle loop and spamming A alone gives the Circle loop. Holding a button does
// nothing after its tap; when the loop times out while the button is still held, that held button is swallowed
// until released so it cannot leak into the game as an extra attack.
//   Triangle loop (tap X):
//       X A X | X A X ...  ->  Overhead Slash > Thrust > Rising Slash > Overhead Slash > ...
//       From sheathed: the first X is the vanilla draw slash (passed through untouched, no A emitted while
//       sheathed, so R+X+A special draw cannot trigger); once the weapon is drawn, the following taps continue
//       with X (Overhead) > A (Thrust) > X (Rising) > X (Overhead) > ...
//   Circle loop (tap A, drawn only):
//       Thrust (A) > Rising Slash (X) > Thrust > Rising Slash > ...
//       MHGU itself refuses A right after Rising Slash, so the Thrust after Rising Slash is started directly by
//       calling the player's action-start function (main+0x2AB670 "do", documented by MHGURecomp's movelog) with
//       the weapon action Thrust (state 0x10, action 4). The forced Thrust waits until the Rising Slash action
//       has run for the configured time (default 1.2 s) before it starts.
//
// How: hooks the gameplay pad translation function (main+0x3DE4B0), which takes the raw held-button bitmask and
// returns the mapped one; pressed/released are derived by the game from it. Each emitted step is one button, so
// the plugin never synthesizes a chord.
// Button bits (raw pad word): R = 0x200, X = 0x1000, A = 0x2000.
// Hunter state offsets as used by other MHGU input plugins (MHGU-Type5, Rise-style LS): local hunter = sPlayer
// slot of the local game control; weapon type +0x14C (7 = Long Sword); drawn +0x114C; action state +0x2506,
// action number +0x250A, animation frame +0x500.

#define EXPORT __attribute__((visibility("default")))

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;
typedef _Bool bool;
#define true 1
#define false 0
#define NULL ((void *)0)

struct PluginInfo {
    u16 major, minor, patch;
    char name[64];
};

// Forge's Hook is 24 bytes: target, detour, original, context, ctx_cell, has_context (+ padding).
struct ForgeHook {
    void *target, *detour, *original, *context;
    void **ctx_cell;
    bool has_ctx;
};

extern u32 forge_mem_getMainTextAddr(void);
extern struct ForgeHook forge_hook_create(void *target, void *detour, void **original);
extern void forge_log(int level, const char *fmt, ...);
extern bool forge_fs_mountSaveData(void);
extern void forge_fs_unmountSaveData(void);
extern const char *forge_fs_getSaveDataMountPoint(void);
extern bool forge_fs_fileExists(const char *path);

// nn::fs from the game's SDK (Result is 0 on success), same as confirm-on-x uses: needed to write settings.
typedef long long s64;
typedef struct { void *handle; } FsFile;
typedef struct { int flags; } FsWriteOption; // 1: flush
enum { FS_READ = 1, FS_WRITE = 2, FS_APPEND = 4 };
extern u32 nnfs_OpenFile(FsFile *out, const char *path, int mode) __asm__("_ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci");
extern void nnfs_CloseFile(FsFile f) __asm__("_ZN2nn2fs9CloseFileENS0_10FileHandleE");
extern u32 nnfs_GetFileSize(s64 *out, FsFile f) __asm__("_ZN2nn2fs11GetFileSizeEPxNS0_10FileHandleE");
extern u32 nnfs_ReadFile(FsFile f, s64 off, void *buf, u32 size) __asm__("_ZN2nn2fs8ReadFileENS0_10FileHandleExPvj");
extern u32 nnfs_CreateFile(const char *path, s64 size) __asm__("_ZN2nn2fs10CreateFileEPKcx");
extern u32 nnfs_SetFileSize(FsFile f, s64 size) __asm__("_ZN2nn2fs11SetFileSizeENS0_10FileHandleEx");
extern u32 nnfs_WriteFile(FsFile f, s64 off, const void *buf, u32 size, const FsWriteOption *opt)
    __asm__("_ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE");
extern u32 nnfs_CommitSaveData(const char *mount) __asm__("_ZN2nn2fs14CommitSaveDataEPKc");

// Purple-lib API version 5 (MIT, (c) 2026 PurplefinNeptuna): optional integration. Your plugin does not link
// against Purple-lib: it exports purplelib_on_register, which Purple-lib calls with this table of functions.
// When Purple-lib is missing nothing calls it and the plugin works as before (defaults apply).
enum {
    PURPLELIB_ROW_LABELS = 0,
    PURPLELIB_ROW_NUMBERS = 1,
    PURPLELIB_ROW_TEXT = 2,
    PURPLELIB_ROW_ACTION = 3,
    PURPLELIB_ROW_PAGE = 4,
};
enum { PURPLELIB_ROW_NO_WRAP = 1, PURPLELIB_ROW_LIST = 2, PURPLELIB_ROW_DISABLED = 4 };

typedef struct {
    const char *name;          // row name
    const char *help;          // help-bar line while the cursor is on the row, or NULL
    const char *const *labels; // labels rows: label_count strings
    u32 label_count;
    u32 kind;
    u32 value_count;
    int first;
    int step;
    const char *suffix;
    u32 flags;
} PurpleLibOptionRow;

typedef struct PurpleLibOptions {
    u32 size;              // sizeof(PurpleLibOptions): 52
    void *context;
    const char *(*title)(void *context, u32 language);
    u32 row_count;
    bool (*row)(void *context, u32 language, u32 index, PurpleLibOptionRow *out);
    u32 (*get)(void *context, u32 index);
    void (*set)(void *context, u32 index, u32 value);
    void (*closed)(void *context);
    const char *(*value_text)(void *context, u32 language, u32 index, u32 value);
    void (*action)(void *context, u32 index);
    const char *(*value_help)(void *context, u32 language, u32 index, u32 value);
    const struct PurpleLibOptions *parent;
    u32 parent_row;
} PurpleLibOptions;

typedef struct {
    u32 version;
    bool (*add_options)(const PurpleLibOptions *options);
    bool (*add_help)(const void *help);
    void (*hold_input)(void);
    bool (*options_shown)(const PurpleLibOptions *options);
    int (*options_row)(const PurpleLibOptions *options);
    bool (*add_set_help)(const PurpleLibOptions *options, const void *help);
    bool (*help_shown)(const PurpleLibOptions *options);
} PurpleLibApi;

// Offsets relative to main text (MHGU 1.4.0 / MHGU Recomp build FB08F1D20FD1204FE7070672777F869B).
enum {
    PAD_TRANSLATE = 0x3de4b0,   // u32 translate(view, raw_held) -> mapped held
    PAD_GLOBAL_GOT = 0x183cbfc, // pointer to the global pad object pointer
    PAD_GAMEPLAY_VIEW = 0x6b98, // the gameplay pad view lives at pad + this
    PAD_RAW_READ = 0xbac204,    // u32 raw_read(a0, a1, a2, u32 *state): builds raw held/pressed (state[0] held word)
    GAME_CONTROL = 0x188ca48,   // game control object
    AREA_TYPE = 0x4c,           // 0xff = in the field / quest
    LOCAL_SLOT = 0x30,          // local player slot
    PLAYER_MANAGER = 0x1885b58, // sPlayer * (player slots at +0x1c)
    PLAYER_SLOTS = 0x1c,
    PLAYER_HP = 0x13d6,         // nonzero while alive / in the field
    HUNTER_EQUIPMENT = 0x13c4,
    HUNTER_WEAPON = 0x14c,      // weapon type, 7 = Long Sword
    HUNTER_DRAWN = 0x114c,      // nonzero = weapon drawn
    HUNTER_ACTION_STATE = 0x2506,  // u16 action state (0x10 = weapon action)
    HUNTER_ACTION_NO = 0x250a,     // u16 action number (4 = Thrust, 7 = Rising Slash)
    HUNTER_ANIM_FRAME = 0x500,     // f32 animation frame
    HUNTER_HEADING = 0xfec,      // u16 facing heading (0..65535)
    HUNTER_TARGET = 0x14a0,      // u32 target heading (direction the hunter turns toward)
    HUNTER_STICK_MAGNITUDE = 0x1410, // s16 left-stick movement magnitude (0..128)
    DO_ACTION = 0x2ab670,       // player "do" action function: (player, act_st, act_no, act_param) (movelog 0x4ab670)
    STICK_WORLD_HEADING = 0x27f678, // void f(player): writes the left-stick world heading into hunter+0x14a0
    ART_SLOT_COUNT = 0x2778ac,  // u32 count(a0, style): Hunter Art slots for a style (2,3,1,1,3,1); callers pass style in r1
};

// Raw pad bits before the game derives pressed/held/released.
enum {
    BTN_R = 0x200,
    BTN_ZR = 0x800,
    BTN_X = 0x1000,
    BTN_A = 0x2000,
    BTN_Y = 0x8000,
};

enum {
    ACT_ST_WEAPON = 0x10,
    ACT_THRUST = 4,
    ACT_OVERHEAD = 6,
    ACT_RISING = 7,
    ACT_FADE_BACK = 8,
    ACT_FADE_SIDE_LEFT = 28,  // stick ~90 degrees left of the hunter heading (clip naming is reversed in the data)
    ACT_FADE_SIDE_RIGHT = 29, // stick ~90 degrees right of the hunter heading
    ACT_SPIRIT_I = 16,
    ACT_SPIRIT_I_LAST = 21,
    ACT_SPIRIT_STAB = 22,
    ACT_SPIRIT_II = 23,
    ACT_SPIRIT_II_LAST = 24,
    ACT_SPIRIT_UPPER = 25,
    ACT_SPIRIT_III = 26,
    ACT_SPIRIT_III_ALT = 27,
    ACT_ROUNDSLASH = 30,
};
enum { MOTION_SPIRIT_III = 0x500 + 108 };
static bool hunter_is_spirit_iii(u32 act) { return act == ACT_SPIRIT_III || act == ACT_SPIRIT_III_ALT; }
// Valor State: the 3-byte style flag word at hunter+0x2749 has bit 0x4000 set while Valor State is active
// (set by the Valor gauge routine at 0x4a34b8 -> 0x4a3514, cleared when the state ends at 0x5027fc).
// That bit lives in byte hunter+0x274a bit 6 (0x40).
enum { HUNTER_VALOR_FLAGS = 0x2749 };
// Adept style Spirit Reckoning: action 67 / motion 0x5BA (WORLD_RECKONING_ACTION from the World-LS mod data).
enum { ACT_RECKONING = 67, ACT_RECKONING_ALT = 117, ACT_DIVIDING = 85, MOTION_RECKONING = 0x5ba, MOTION_DIVIDING = 0x5b9 };
// Just-evade dash motions (state 1, action 0): 0x5B4..0x5B6 when drawn. While sheathed the same run-in uses the
// sheathed motion set: 0x95..0x97 (seen in logs: state 1, action 0, motion 95 > 96 > 97).
enum { MOTION_EVADE_DASH_A = 0x5b4, MOTION_EVADE_DASH_B = 0x5b6 };
enum { MOTION_EVADE_SHEATH_A = 0x95, MOTION_EVADE_SHEATH_B = 0x97 };
#define HUNTER_MOTION 0x4b4u  // u16 current LMT motion slot (motion = 0x500 + slot)
enum { LOG_INFO = 1, LOG_WARN = 2, LOG_ERROR = 3 };
enum { LOOP_NONE = 0, LOOP_X = 1, LOOP_A = 2 };
enum { LONG_SWORD = 7 };

static u32 word(u32 a) { return *(const volatile u32 *)a; }
static u16 half(u32 a) { return *(const volatile u16 *)a; }
static u8 byte(u32 a) { return *(const volatile u8 *)a; }
static bool hunter_valor_state(u32 hunter)
{
    return (byte(hunter + HUNTER_VALOR_FLAGS + 1) & 0x40) != 0;
}

static u32 g_text;
static void *g_orig_pad;
static bool g_hooked;

// Settings. The four toggles are user-facing (Purple-lib's Mod Options page); timing is fixed here.
// Starting the Triangle loop from sheathed is always on.
static struct {
    bool triangle;       // X loop: Overhead > Thrust > Rising (also from the sheathed draw slash)
    bool circle;         // A loop: Thrust > Rising (Thrust forced after Rising)
    bool remap_drawn;    // optional (default off): while drawn, R = sheathe (Y), ZR = spirit (R)
    bool valor_finisher; // optional (default off): Spirit Roundslash after Spirit Slash III before Valor state
    bool valor_fade;     // optional (default off): Valor style allows Fade Slash (X+A) before Valor state
    bool adept_reckoning; // optional (default off): Adept style Spirit Reckoning -> Spirit Roundslash
    bool adept_evade;     // optional (default off): Adept: R after evade does the Spirit move without X first
    bool three_arts;      // optional (default off): all styles can equip 3 Hunter Arts
    bool diff_lv_arts;    // optional (default off): allow different levels of the same Hunter Art at once
    int hold;            // frames each emitted button is held
    int gap;             // minimum frames between two emitted presses
    int grace;           // frames without a tap before the loop resets
    int force_ms;        // circle loop: seconds x10 (120 = 1.2 s) of Rising Slash before forcing Thrust
} g_cfg = { true, true, false, false, false, false, false, false, false, 2, 2, 12, 120 };

// Settings file in the save data root: loaded once at start, written when Purple-lib's page closes after a change.
#define SETTINGS_FILE "ls_loop.ini"
static bool g_settings_loaded;
static bool g_save_pending;
static bool g_plib_registered;
static bool g_plib_called;   // purplelib_on_register ran at least once
static bool g_plib_checked;  // the one-time "Purple-lib not detected" check passed
static bool g_clear_arts_pending; // 3 Hunter Arts was just turned off: clear equip slots 2/3
static void clear_extra_hunter_arts(void);

static int parse_int(const char *s, const char *end)
{
    int v = 0;
    while (s < end && *s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return v;
}

static bool key_is(const char *s, const char *key, u32 klen)
{
    u32 i = 0;
    for (; i < klen && key[i] && s[i] == key[i]; ++i) { }
    return i == klen && key[i] == 0;
}

static void settings_parse(const char *s, const char *end)
{
    while (s < end) {
        const char *eol = s, *eq = 0;
        while (eol < end && *eol != '\n' && *eol != '\r') { if (*eol == '=' && !eq) eq = eol; eol++; }
        if (eq) {
            u32 klen = (u32)(eq - s);
            const char *v = eq + 1;
            while (v < eol && (*v == ' ' || *v == '\t')) ++v;
            int n = parse_int(v, eol);
            if (key_is(s, "triangle_loop", klen)) g_cfg.triangle = n != 0;
            else if (key_is(s, "circle_loop", klen)) g_cfg.circle = n != 0;
            else if (key_is(s, "drawn_controls", klen)) g_cfg.remap_drawn = n != 0;
            else if (key_is(s, "valor_finisher", klen)) g_cfg.valor_finisher = n != 0;
            else if (key_is(s, "valor_fade", klen)) g_cfg.valor_fade = n != 0;
            else if (key_is(s, "adept_reckoning", klen)) g_cfg.adept_reckoning = n != 0;
            else if (key_is(s, "adept_spirit_evade", klen)) g_cfg.adept_evade = n != 0;
            else if (key_is(s, "three_hunter_arts", klen)) g_cfg.three_arts = n != 0;
            else if (key_is(s, "allow_diff_lv_arts", klen)) g_cfg.diff_lv_arts = n != 0;
        }
        s = eol;
        while (s < end && (*s == '\n' || *s == '\r')) s++;
    }
}

static void settings_read_once(void)
{
    if (g_settings_loaded) return;
    // The save data can only be mounted once the game has set up its save (tried from forge_onUpdate).
    if (!forge_fs_mountSaveData()) return;
    g_settings_loaded = true;
    char path[64], buf[256];
    u32 n = 0;
    const char *m = forge_fs_getSaveDataMountPoint();
    for (const char *s = m ? m : "savedata"; *s && n < sizeof(path) - 16; s++) path[n++] = *s;
    for (const char *s = ":/" SETTINGS_FILE; *s; s++) path[n++] = *s;
    path[n] = 0;
    if (forge_fs_fileExists(path)) {
        FsFile f;
        s64 size = 0;
        if (!nnfs_OpenFile(&f, path, FS_READ)) {
            if (!nnfs_GetFileSize(&size, f) && size > 0) {
                u32 rn = size < (s64)sizeof(buf) ? (u32)size : (u32)sizeof(buf);
                if (!nnfs_ReadFile(f, 0, buf, rn)) settings_parse(buf, buf + rn);
            }
            nnfs_CloseFile(f);
        }
        forge_log(LOG_INFO, "[ls-loop] settings read: triangle=%u circle=%u three_arts=%u diff_lv_arts=%u",
                  (u32)g_cfg.triangle, (u32)g_cfg.circle, (u32)g_cfg.three_arts,
                  (u32)g_cfg.diff_lv_arts);
    }
    forge_fs_unmountSaveData();
}

static char *put_line(char *q, const char *key, int v)
{
    while (*key) *q++ = *key++;
    *q++ = '=';
    *q++ = (char)('0' + (v ? 1 : 0));
    *q++ = '\n';
    return q;
}

static void settings_write(void)
{
    if (!forge_fs_mountSaveData()) {
        forge_log(LOG_WARN, "[ls-loop] save data unavailable, settings not saved");
        return;
    }
    char path[64], buf[256], *q = buf;
    u32 n = 0;
    const char *m = forge_fs_getSaveDataMountPoint();
    for (const char *s = m ? m : "savedata"; *s && n < sizeof(path) - 16; s++) path[n++] = *s;
    for (const char *s = ":/" SETTINGS_FILE; *s; s++) path[n++] = *s;
    path[n] = 0;
    q = put_line(q, "triangle_loop", g_cfg.triangle);
    q = put_line(q, "circle_loop", g_cfg.circle);
    q = put_line(q, "drawn_controls", g_cfg.remap_drawn);
    q = put_line(q, "valor_finisher", g_cfg.valor_finisher);
    q = put_line(q, "valor_fade", g_cfg.valor_fade);
    q = put_line(q, "adept_reckoning", g_cfg.adept_reckoning);
    q = put_line(q, "adept_spirit_evade", g_cfg.adept_evade);
    q = put_line(q, "three_hunter_arts", g_cfg.three_arts);
    q = put_line(q, "allow_diff_lv_arts", g_cfg.diff_lv_arts);
    u32 len = (u32)(q - buf);
    bool ok = false;
    FsFile f;
    if (forge_fs_fileExists(path) || !nnfs_CreateFile(path, 0)) {
        if (!nnfs_OpenFile(&f, path, FS_WRITE | FS_APPEND)) {
            FsWriteOption opt = { 1 };
            ok = !nnfs_SetFileSize(f, len) && !nnfs_WriteFile(f, 0, buf, len, &opt);
            nnfs_CloseFile(f);
        }
    }
    if (ok) ok = !nnfs_CommitSaveData(m ? m : "savedata");
    forge_fs_unmountSaveData();
    forge_log(ok ? LOG_INFO : LOG_WARN, "[ls-loop] settings %s", ok ? "saved" : "could not be saved");
}

// ---- Purple-lib page: option toggles ---------------------------------------------------------------
static const char *const k_off_on[] = { "Off", "On" };

static const char *plib_title(void *ctx, u32 language)
{
    (void)ctx; (void)language;
    return "Long Sword Loop";
}

static bool plib_row(void *ctx, u32 language, u32 index, PurpleLibOptionRow *out)
{
    (void)ctx; (void)language;
    switch (index) {
    case 0:
        out->name = "X Attack Loop";
        out->help = "Tap X: Overhead Slash > Thrust > Rising Slash.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 1:
        out->name = "A Attack Loop";
        out->help = "Tap A: Thrust > Rising Slash > Thrust.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 2:
        out->name = "3 Hunter Arts";
        out->help = "Allow bringing 3 Hunter Arts in all styles.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 3:
        out->name = "Allow Diff Lv Hunter Arts";
        out->help = "Allow bringing Hunter Arts with different Levels at once.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 4:
        out->name = "Newgen Drawn Control";
        out->help = "While drawn: R sheathes weapon (Y), ZR does Spirit (R), Special Draw using ZR too. Sheathed controls are unchanged.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 5:
        out->name = "Valor Spirit Roundslash";
        out->help = "Valor style: Press R after Spirit Slash III to do Spirit Roundslash.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 6:
        out->name = "Valor Always Fade Slash";
        out->help = "Valor style: Allow Fade Slash (X+A) before Valor State.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 7:
        out->name = "Adept Reckoning to Roundslash";
        out->help = "Adept style: Change Spirit Reckoning to Spirit Roundslash for easier hit.";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 8:
        out->name = "Adept Spirit Moves after Evade";
        out->help = "Adept style: Skip the need to land a Dividing Slash (X) to perform Spirit Moves (R).";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    default:
        return false;
    }
}

static u32 plib_get(void *ctx, u32 index)
{
    (void)ctx;
    switch (index) {
    case 0: return g_cfg.triangle ? 1u : 0u;
    case 1: return g_cfg.circle ? 1u : 0u;
    case 2: return g_cfg.three_arts ? 1u : 0u;
    case 3: return g_cfg.diff_lv_arts ? 1u : 0u;
    case 4: return g_cfg.remap_drawn ? 1u : 0u;
    case 5: return g_cfg.valor_finisher ? 1u : 0u;
    case 6: return g_cfg.valor_fade ? 1u : 0u;
    case 7: return g_cfg.adept_reckoning ? 1u : 0u;
    case 8: return g_cfg.adept_evade ? 1u : 0u;
    default: return 0;
    }
}

static void plib_set(void *ctx, u32 index, u32 value)
{
    (void)ctx;
    switch (index) {
    case 0: g_cfg.triangle = value != 0; break;
    case 1: g_cfg.circle = value != 0; break;
    case 2:
        if (g_cfg.three_arts && value == 0) {
            // Turning 3 Hunter Arts off clears the equipped slots that the current style cannot normally use
            // (style slot counts 2,3,1,1,3,1), once. Valid slots are left alone and this is not done continuously
            // while the option stays off.
            g_clear_arts_pending = true;
            forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts turned off: clearing extra Hunter Art slots");
            clear_extra_hunter_arts();
        }
        g_cfg.three_arts = value != 0;
        forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts = %u", (u32)g_cfg.three_arts);
        break;
    case 3:
        g_cfg.diff_lv_arts = value != 0;
        forge_log(LOG_INFO, "[ls-loop] Allow Diff Lv Hunter Arts = %u", (u32)g_cfg.diff_lv_arts);
        break;
    case 4: g_cfg.remap_drawn = value != 0; break;
    case 5: g_cfg.valor_finisher = value != 0; break;
    case 6: g_cfg.valor_fade = value != 0; break;
    case 7: g_cfg.adept_reckoning = value != 0; break;
    case 8: g_cfg.adept_evade = value != 0; break;
    default: break;
    }
    // The pad hook checks the toggles every frame: a disabled loop stops at once and hidden input passes through.
}

static void plib_closed(void *ctx)
{
    (void)ctx;
    g_save_pending = true;
}

static PurpleLibOptions k_plib_options = {
    52,                 // size
    0,                  // context
    plib_title,         // title
    9,                  // row_count
    plib_row,           // row
    plib_get,           // get
    plib_set,           // set
    plib_closed,        // closed
    0, 0, 0,            // value_text, action, value_help
    0, 0,               // parent, parent_row
};

// Purple-lib calls this once (from its first forge_onUpdate) with its table of functions. It finds the
// function by this name in the plugin's symbol table (kept global by source/nro.ld).
EXPORT void purplelib_on_register(const PurpleLibApi *api)
{
    if (!api) {
        forge_log(LOG_WARN, "[ls-loop] Purple-lib called with no table");
        return;
    }
    // We only use the version 3 fields (title, row_count, row, get, set, closed): accept any API 3+.
    if (api->version < 3) {
        forge_log(LOG_WARN, "[ls-loop] Purple-lib API version too old (no Mod Options page)");
        return;
    }
    g_plib_called = true;
    g_plib_registered = api->add_options(&k_plib_options);
    forge_log(g_plib_registered ? LOG_INFO : LOG_WARN, "[ls-loop] Purple-lib %s (API v%u)",
              g_plib_registered ? "page registered" : "refused the page", api->version);
}

// Macro state.
static int g_loop;          // LOOP_NONE / LOOP_X / LOOP_A
static int g_step;          // pattern index of the next button to emit (triangle loop)
static int g_press_left;    // frames the current emitted button is still held
static int g_since_press;   // frames since the current/last emitted press started
static u32 g_tick;
static u32 g_last_tap_tick;
static bool g_armed_draw;   // loop started from sheathed, waiting for the draw slash to finish
static u32 g_cur_bit;       // button bit of the press being emitted
static bool g_prev_x;       // previous frame's physical button state (tap edge detection)
static bool g_prev_a;
static bool g_prev_r;       // previous frame's spirit (R) state (valor finisher R trigger)
static u32 g_pulses;        // diagnostic: emitted presses
static u32 g_stale_mask;    // buttons held when the loop timed out: swallowed until released
static bool g_block_r;      // sprint R held at the sheathed draw: swallowed until released
static u32 g_a_x_tick;      // last tick the circle loop emitted X (Rising Slash)

// Forced Thrust (circle loop): after Rising Slash MHGU does not accept A for Thrust, so the action is started
// directly through the player's "do" function once Rising Slash reaches its next-action frame (LMT window).
static bool g_force_pending;
static bool g_force_seen_source; // the source action was observed while the forced action was pending
static u32 g_force_source;       // action the forced chain starts from (Rising 7/25, Spirit Stab 22)
static u32 g_force_target;       // action started directly through the player's "do" function
static u32 g_force_frames;       // next-action frame of the source action (from the LMT clips)
static u32 g_force_player;
static float g_pending_time;
static const char *force_target_name(u32 target)
{
    return target == ACT_THRUST ? "Thrust" : target == ACT_RISING ? "Rising" : target == ACT_OVERHEAD ? "Overhead" : "action";
}
static bool g_valor_pending;
static bool g_valor_seen_iii;
static bool g_valor_r_armed; // R was pressed during Spirit Slash III (only R triggers the finisher)
static u32 g_valor_player;
static float g_valor_time;
static u32 g_valor_src_act = 0xffffffffu;
static u32 g_valor_src_motion = 0xffffffffu;

// Valor always Fade Slash (optional, default off): Valor style blocks Fade Slash (X+A) until Valor state. When X+A is
// pressed while drawn, wait a couple of frames: if the game already started a Fade Slash (action 8 back / 28 / 29 side
// / 40 / 41), do nothing; if nothing happened (Valor pre-state), start Fade Slash through "do" using the stick
// direction relative to the hunter heading: back (8), left side (28) or right side (29).
static bool g_fade_pending;
static u32 g_fade_player;
static u32 g_fade_arm_tick;
static bool g_fade_prev_chord;
static bool g_fade_anchor_active;   // keep the hunter heading/target locked while a forced Fade Slash plays
static u32 g_fade_anchor_player;
static u16 g_fade_anchor_heading;

// Adept Reckoning to Roundslash (optional, default off): when Spirit Reckoning starts (action 67, motion 0x5BA), start
// Spirit Roundslash (action 30) through "do" on the next update instead.
static bool g_adept_pending;
static u32 g_adept_player;

// Adept Spirit Moves after Evade (optional, default off): after an Adept just-evade (the evade counter attack, action
// 85 Dividing Slash / ?????), R no longer needs X first: pressing R (spirit) starts Dividing Slash (85) first
// and then the Spirit move (Reckoning 67, or Roundslash 30 when the Adept Reckoning option is on).
static u32 g_dbg_last_act = 0xffff;  // last logged weapon action (diagnostic)
static u32 g_dbg_last_motion = 0xffff;
static u32 g_prev_weapon_action = 0xffff;
static u32 g_dbg_last_act_all = 0xffff;
static u32 g_dbg_last_motion_all = 0xffff;
static bool g_adept_evade_armed;   // just-evade happened, waiting for R
static bool g_adept_force;         // R was pressed in the dodge window: force the Spirit move next update
static bool g_adept_dividing_done; // Dividing Slash was started for this evade
static u32 g_adept_evade_player;
static u32 g_adept_arm_tick;
static u32 g_adept_r_tick;       // tick when the automatic R press starts (0 = none)
static u32 g_adept_retries;      // automatic R retry count
static bool g_adept_prev_r;      // previous frame's spirit (R) state
static bool g_adept_chord_swallow; // sheathed Spirit chord triggered: keep swallowing it until released

// Frame thresholds taken from the game's LMT clips for the Long Sword (same data the World/Rise style LS mod uses:
// gu_clip 107 = Rising Slash, length 137 frames, next-action window flag 0x300 opens at frame 100; clip 108 =
// Spirit Slash III, length 201, 0x300 opens at frame 160). At that point Guild style accepts the next input (X
// into Overhead Slash, R into Spirit Roundslash), so the plugin starts the forced action at the same moment.
enum {
    FRAME_RISING_CHAIN = 42,
    FRAME_SPIRIT_UPPER_CHAIN = 42,
    FRAME_SPIRIT_STAB_CHAIN = 44,
    FRAME_SPIRIT_III_CHAIN = 110,
};

// Triangle loop pattern as button bits: X (Overhead) A (Thrust) X (Rising) | X (Overhead) ...
static const u32 k_pattern_x[] = { BTN_X, BTN_A, BTN_X };
static const int k_len_x = 3;

typedef u32 (*PadTranslate)(u32 view, u32 raw);
typedef u32 (*PlayerDoAction)(u32 player, u32 act_st, u32 act_no, u32 act_param);

// The local hunter, or 0 when not in the field / dead.
static u32 local_hunter(void)
{
    const u32 control = word(g_text + GAME_CONTROL);
    const u32 manager = word(g_text + PLAYER_MANAGER);
    if (!control || !manager || byte(control + AREA_TYPE) != 0xff) return 0;
    const u32 slot = word(control + LOCAL_SLOT);
    if (slot >= 4) return 0;
    const u32 hunter = word(manager + PLAYER_SLOTS + slot * 4);
    return hunter && half(hunter + PLAYER_HP) ? hunter : 0;
}

// The local player even outside the field (town / equipment screen), for Mod Options actions.
static u32 local_hunter_any(void)
{
    const u32 control = word(g_text + GAME_CONTROL);
    const u32 manager = word(g_text + PLAYER_MANAGER);
    if (!control || !manager) return 0;
    const u32 slot = word(control + LOCAL_SLOT);
    if (slot >= 4) return 0;
    return word(manager + PLAYER_SLOTS + slot * 4);
}

// Hunting style. cAcPlayerEquip (hunter + 0x13C4) byte + 0x4D9 (same hunting-style byte the save keeps in a My
// Set, 0..5); fallbacks hunter + 0x13C8 u32 and hunter + 0x14C u32. 0 Guild, 1 Striker, 2 Aerial, 3 Adept,
// 4 Alchemy, 5 Valor. Anything else = unknown (features then fall back to action signatures only).
enum {
    STYLE_GUILD = 0,
    STYLE_STRIKER = 1,
    STYLE_AERIAL = 2,
    STYLE_ADEPT = 3,
    STYLE_ALCHEMY = 4,
    STYLE_VALOR = 5,
    STYLE_UNKNOWN = 0xff,
};
// Same per-style Hunter Art slot counts as the game's ART_SLOT_COUNT table (main+0x2778AC): 2,3,1,1,3,1.
static const u8 k_style_art_slots[6] = { 2, 3, 1, 1, 3, 1 };
enum { HUNTER_EQUIP = 0x13c4, EQUIP_STYLE_CANDIDATE = 0x4d9, HUNTER_STYLE_FIELD = 0x13c8 };
static u32 hunter_style(u32 hunter)
{
    if (!hunter) return STYLE_UNKNOWN;
    const u32 eq = word(hunter + HUNTER_EQUIP);
    const u32 b = eq ? byte(eq + EQUIP_STYLE_CANDIDATE) : 0xff;
    if (b <= 5) return b;
    const u32 w = word(hunter + HUNTER_STYLE_FIELD);
    if (w <= 5) return w;
    return STYLE_UNKNOWN;
}

// Equipped Hunter Art IDs: u16 slots at equip+0x240/0x242/0x244, SP active flags at equip+0x246 (bits 0..2).
// Turning 3 Hunter Arts off clears only the slots that the current style cannot normally use.
enum { EQUIP_ART_SLOTS = 0x240, EQUIP_ART_SP = 0x246 };
static void clear_extra_hunter_arts(void)
{
    if (!g_text) return;
    const u32 hunter = local_hunter_any();
    const u32 eq = hunter ? word(hunter + HUNTER_EQUIPMENT) : 0;
    if (!hunter || !eq) {
        // Not loaded yet (title / loading / menus): retry every update, but log the wait now and then.
        static u32 last_wait_log;
        if (!last_wait_log || g_tick - last_wait_log >= 180) {
            last_wait_log = g_tick ? g_tick : 1;
            forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts off: waiting for player/equipment (hunter=%x equip=%x)",
                      hunter, eq);
        }
        return;
    }
    const u32 style = hunter_style(hunter);
    if (style > 5) {
        static u32 last_style_log;
        if (!last_style_log || g_tick - last_style_log >= 180) {
            last_style_log = g_tick ? g_tick : 1;
            forge_log(LOG_WARN, "[ls-loop] 3 Hunter Arts off: waiting for hunting style (hunter=%x equip=%x)",
                      hunter, eq);
        }
        return;
    }
    const u32 first_invalid = (u32)k_style_art_slots[style];
    const u16 a0 = half(eq + EQUIP_ART_SLOTS);
    const u16 a1 = half(eq + EQUIP_ART_SLOTS + 2);
    const u16 a2 = half(eq + EQUIP_ART_SLOTS + 4);
    const u16 sp = half(eq + EQUIP_ART_SP);
    if (first_invalid >= 3) {
        g_clear_arts_pending = false;
        forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts off: style %u allows all 3 slots (arts %u %u %u; SP %x); nothing to clear",
                  style, (u32)a0, (u32)a1, (u32)a2, (u32)sp);
        return;
    }
    u16 sp_after = sp;
    for (u32 i = first_invalid; i < 3; ++i) {
        *(volatile u16 *)(eq + EQUIP_ART_SLOTS + i * 2) = 0;
        sp_after &= (u16)~(1u << i);
    }
    *(volatile u16 *)(eq + EQUIP_ART_SP) = sp_after;
    g_clear_arts_pending = false;
    if (first_invalid == 2) {
        forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts off: style %u allows 2 slots; cleared slot 3 (arts %u %u %u; SP %x -> %x)",
                  style, (u32)a0, (u32)a1, (u32)a2, (u32)sp, (u32)sp_after);
    } else {
        forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts off: style %u allows 1 slot; cleared slots 2 and 3 (arts %u %u %u; SP %x -> %x)",
                  style, (u32)a0, (u32)a1, (u32)a2, (u32)sp, (u32)sp_after);
    }
}

static bool is_long_sword(u32 hunter)
{
    if (!hunter) return false;
    const u32 equipment = word(hunter + HUNTER_EQUIPMENT);
    return equipment && word(equipment + HUNTER_WEAPON) == LONG_SWORD;
}

static bool hunter_drawn(u32 hunter)
{
    return hunter && byte(hunter + HUNTER_DRAWN) != 0;
}

static u32 hunter_action(u32 hunter)
{
    return half(hunter + HUNTER_ACTION_STATE) == ACT_ST_WEAPON ? half(hunter + HUNTER_ACTION_NO) : 0;
}

// Spirit Slash I (actions 16..21), Spirit Stab (22), Spirit Slash II (23/24), Spirit Rising (25).
static bool hunter_in_spirit_chain(u32 hunter)
{
    const u32 a = hunter_action(hunter);
    return a >= ACT_SPIRIT_I && a <= ACT_SPIRIT_UPPER;
}

static bool hunter_is_rising(u32 hunter)
{
    const u32 a = hunter_action(hunter);
    return a == ACT_RISING || a == ACT_SPIRIT_UPPER;
}

static float hunter_anim_frame(u32 hunter)
{
    return *(const volatile float *)(hunter + HUNTER_ANIM_FRAME);
}

static void stop_loop(const char *why)
{
    if (g_loop != LOOP_NONE) forge_log(LOG_INFO, "[ls-loop] loop stop: %s (%u presses)", why, g_pulses);
    g_loop = LOOP_NONE;
    g_step = 0;
    g_press_left = 0;
    g_since_press = 0;
    g_cur_bit = 0;
    g_armed_draw = false;
    g_force_pending = false;
    g_force_seen_source = false;
    g_valor_pending = false;
    g_valor_seen_iii = false;
    g_fade_pending = false;
    g_fade_anchor_active = false;
    g_adept_pending = false;
    g_adept_evade_armed = false;
    g_adept_dividing_done = false;
    g_adept_force = false;
    g_adept_r_tick = 0;
    g_adept_retries = 0;
}

// Swallow the sprint R that was held when the sheathed draw started, only until the player releases it.
static u32 mask_sprint_r(u32 native)
{
    u32 out = native;
    if (g_block_r) {
        if (out & BTN_R) out &= ~BTN_R;
        else g_block_r = false;
    }
    return out;
}

static void emit_button(u32 bit)
{
    g_cur_bit = bit;
    g_press_left = g_cfg.hold;
    g_since_press = 0;
    ++g_pulses;
    if (bit == BTN_X && g_loop == LOOP_A) g_a_x_tick = g_tick;
}

static void arm_force_action(u32 hunter, u32 source, u32 target, u32 frames)
{
    if (g_force_pending) return;
    g_force_pending = true;
    g_force_player = hunter;
    g_force_source = source;
    g_force_target = target;
    g_force_frames = frames;
    g_force_seen_source = hunter_action(hunter) == source;
    g_pending_time = 0.0f;
    forge_log(LOG_INFO, "[ls-loop] force %s armed (after action %u)", force_target_name(target), source);
}

// Called from forge_onUpdate every frame: once the source action reaches its next-action window (the same point
// where the game accepts the follow-up on the next input), start the target action directly on the player through "do".
static void service_force_action(float dt)
{
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.25f) dt = 0.25f;
    if (!g_force_pending) return;
    const u32 hunter = local_hunter();
    if (!hunter || hunter != g_force_player || !is_long_sword(hunter) || !hunter_drawn(hunter)) {
        g_force_pending = false;
        g_force_seen_source = false;
        forge_log(LOG_INFO, "[ls-loop] force %s cancelled (hunter left / not LS drawn)", force_target_name(g_force_target));
        return;
    }
    const u32 act = hunter_action(hunter);
    if (act == g_force_source) {
        g_force_seen_source = true;
        const float frame = hunter_anim_frame(hunter);
        if (frame >= (float)g_force_frames) {
            PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
            do_action(hunter, ACT_ST_WEAPON, g_force_target, 0);
            g_force_pending = false;
            g_force_seen_source = false;
            forge_log(LOG_INFO, "[ls-loop] forced %s after action %u (frame %u/%u)", force_target_name(g_force_target),
                      act, (u32)frame, g_force_frames);
        }
        return;
    }
    if (g_force_seen_source) {
        // Source action already ended (the window was missed): start the target now instead of dropping the loop.
        PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
        do_action(hunter, ACT_ST_WEAPON, g_force_target, 0);
        g_force_pending = false;
        g_force_seen_source = false;
        forge_log(LOG_INFO, "[ls-loop] forced %s after action %u ended (now action %u)", force_target_name(g_force_target),
                  g_force_source, act);
        return;
    }
    g_pending_time += dt;
    if (g_pending_time > 1.0f) {
        g_force_pending = false;
        g_force_seen_source = false;
        forge_log(LOG_INFO, "[ls-loop] force %s cancelled (action %u never started)", force_target_name(g_force_target),
                  g_force_source);
    }
}

// Valor always Fade Slash / Valor finisher helpers.
static bool hunter_is_fade(u32 hunter)
{
    const u32 a = hunter_action(hunter);
    return a == 8 || a == 28 || a == 29 || a == 40 || a == 41 || a == 142 || a == 144;
}

static u16 hunter_heading(u32 hunter)
{
    return half(hunter + HUNTER_HEADING);
}

static u16 hunter_stick_magnitude(u32 hunter)
{
    const s32 m = (s32)(s16)half(hunter + HUNTER_STICK_MAGNITUDE);
    return (m > 0 && m <= 128) ? (u16)m : 0;
}

// Camera-relative world heading of the left stick (0..65535), computed by the same game helper the
// research mod uses. The helper overwrites hunter+0x14a0 (target heading) as scratch, so save/restore it.
static u16 hunter_stick_world_heading(u32 hunter)
{
    typedef void (*ComputeStickWorldHeading)(u32 player);
    ComputeStickWorldHeading compute = (ComputeStickWorldHeading)(g_text + STICK_WORLD_HEADING);
    const u32 saved_target = word(hunter + HUNTER_TARGET);
    compute(hunter);
    const u16 heading = half(hunter + HUNTER_TARGET);
    *(volatile u32 *)(hunter + HUNTER_TARGET) = saved_target;
    return heading;
}

// Lock the hunter's facing heading and target for the forced Fade Slash. Without this the game's own
// directional handling turns the hunter toward the held stick during the side Fade Slash.
static void lock_fade_heading(u32 hunter, u16 heading)
{
    *(volatile u16 *)(hunter + HUNTER_HEADING) = heading;
    *(volatile u32 *)(hunter + HUNTER_TARGET) = (u32)heading;
}

static void service_valor_fade(void)
{
    if (g_fade_anchor_active) {
        const u32 h = local_hunter();
        if (g_cfg.valor_fade && h && h == g_fade_anchor_player && is_long_sword(h) && hunter_drawn(h)
            && hunter_style(h) == STYLE_VALOR && !hunter_valor_state(h) && hunter_is_fade(h)) {
            lock_fade_heading(h, g_fade_anchor_heading);
        } else {
            g_fade_anchor_active = false;
        }
    }
    if (!g_fade_pending) return;
    const u32 hunter = local_hunter();
    if (!g_cfg.valor_fade || !hunter || hunter != g_fade_player || !is_long_sword(hunter) || !hunter_drawn(hunter)
        || hunter_style(hunter) != STYLE_VALOR) {
        g_fade_pending = false;
        return;
    }
    // In Valor State the game has its own Fade Slash (action 142/144) that chains into Spirit Reckoning.
    // Forcing the normal Fade Slash there starts the Valor spirit combo instead, which can end
    // in Spirit Roundslash. Leave Valor State's Fade Slash to the game.
    if (hunter_valor_state(hunter)) {
        forge_log(LOG_INFO, "[ls-loop] valor fade slash skipped in Valor State (action %u)", hunter_action(hunter));
        g_fade_pending = false;
        return;
    }
    const u32 act = hunter_action(hunter);
    if (hunter_is_fade(hunter)) { g_fade_pending = false; return; } // vanilla fade already started
    if (g_tick - g_fade_arm_tick < 2) return;
    // Not fading and a couple of frames passed (Valor pre-state swallowed X+A, or the game ignored it): force it.
    // Include Overhead (6) and Rising Slash (7): Valor pre-state also refuses Fade Slash after those.
    if (act <= 7) {
        // Choose the Fade Slash variant from the left stick relative to the hunter's heading:
        // neutral / forward / backward = back Fade Slash (8);
        // stick ~90 degrees left = action 28, ~90 degrees right = action 29 (same mapping as the research
        // mod's ml_choose_fade, which was validated in-game: delta +8192..+24576 -> 28, -24576..-8192 -> 29).
        const u16 heading = hunter_heading(hunter);
        const u16 magnitude = hunter_stick_magnitude(hunter);
        u16 input_heading = heading;
        s32 delta = 0;
        u32 fade_act = ACT_FADE_BACK;
        if (magnitude >= 50) {
            input_heading = hunter_stick_world_heading(hunter);
            delta = (s32)input_heading - (s32)heading;
            if (delta > 32767) delta -= 65536;
            else if (delta < -32768) delta += 65536;
            if (delta >= 8192 && delta <= 24576) fade_act = ACT_FADE_SIDE_LEFT;
            else if (delta <= -8192 && delta >= -24576) fade_act = ACT_FADE_SIDE_RIGHT;
        }
        lock_fade_heading(hunter, heading);
        PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
        do_action(hunter, ACT_ST_WEAPON, fade_act, 0);
        lock_fade_heading(hunter, heading);
        g_fade_anchor_active = true;
        g_fade_anchor_player = hunter;
        g_fade_anchor_heading = heading;
        forge_log(LOG_INFO, "[ls-loop] valor fade slash forced (action %u, prev %u, heading %u input %u delta %d mag %u)",
                  fade_act, act, (u32)heading, (u32)input_heading, delta, (u32)magnitude);
    }
    g_fade_pending = false;
}

// Adept Spirit Moves after Evade (optional): during the Adept just-evade run-in (state 1, action 0, motions
// 0x5B4..0x5B6 — only a perfect evade does this run-in), pressing the Spirit button (R) starts the Spirit move
// directly through the player's "do" function, the same way Thrust is forced after Rising Slash. No X press and
// no X hit is needed. Regular evades go straight to state 2 motion 0x504 and never arm this; other styles never arm it.
static void service_adept_evade(void)
{
    const u32 h = local_hunter();
    // Drawn and sheathed both work: the window is the same Adept just-evade run-in frames.
    const bool ok = g_cfg.adept_evade && h && is_long_sword(h) && hunter_style(h) == STYLE_ADEPT;
    if (!ok) { g_adept_evade_armed = false; g_adept_force = false; g_adept_dividing_done = false; return; }

    if (g_adept_force) {
        g_adept_force = false;
        PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
        const bool round = g_cfg.adept_reckoning != 0;
        const u32 act = hunter_action(h);
        do_action(h, ACT_ST_WEAPON, round ? ACT_ROUNDSLASH : ACT_RECKONING, 0);
        forge_log(LOG_INFO, "[ls-loop] adept evade: forced %s through do (was action %u drawn %u)",
                  round ? "Spirit Roundslash" : "Spirit Reckoning", act, (u32)hunter_drawn(h));
        g_adept_evade_armed = false;
        return;
    }

    const u32 act = hunter_action(h);
    const u32 motion = half(h + HUNTER_MOTION);
    const u32 st = half(h + HUNTER_ACTION_STATE);
    const bool drawn = hunter_drawn(h);
    // Adept just-evade run-in: state 1, action 0. Drawn uses motion 0x5B4..0x5B6; sheathed uses the sheathed
    // motion set 0x95..0x97 (confirmed in logs). Regular evades go straight to state 2 and never open this.
    const bool just_evade = st == 1 && act == 0
        && ((drawn && motion >= MOTION_EVADE_DASH_A && motion <= MOTION_EVADE_DASH_B)
            || (!drawn && motion >= MOTION_EVADE_SHEATH_A && motion <= MOTION_EVADE_SHEATH_B));
    if (just_evade) {
        if (!g_adept_evade_armed) {
            forge_log(LOG_INFO, "[ls-loop] adept just-evade window open (motion %x drawn %u)", motion, (u32)drawn);
        }
        g_adept_evade_armed = true;
        g_adept_evade_player = h;
        g_adept_arm_tick = g_tick;
        return;
    }
    // Close shortly after the run-in ends (small grace for input lag); regular evades never opened it.
    if (g_adept_evade_armed && (h != g_adept_evade_player || g_tick - g_adept_arm_tick > 4)) {
        g_adept_evade_armed = false;
        g_adept_force = false;
    }
}

static void service_adept_reckoning(void)
{
    if (!g_cfg.adept_reckoning) { g_adept_pending = false; return; }
    const u32 hunter = local_hunter();
    if (!hunter || !is_long_sword(hunter) || !hunter_drawn(hunter) || hunter_style(hunter) != STYLE_ADEPT) {
        g_adept_pending = false;
        return;
    }
    const u32 act = hunter_action(hunter);
    const u32 motion = half(hunter + HUNTER_MOTION);
    if (!g_adept_pending) {
        // Adept's Spirit Reckoning: action 67 / motion 0x5BA. Adept style only.
        if (act == ACT_RECKONING || motion == MOTION_RECKONING) {
            g_adept_pending = true;
            g_adept_player = hunter;
            g_adept_arm_tick = g_tick;
            forge_log(LOG_INFO, "[ls-loop] adept reckoning seen (action %u motion %x), switching to Spirit Roundslash", act, motion);
        }
        return;
    }
    if (hunter != g_adept_player) { g_adept_pending = false; return; }
    PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
    do_action(hunter, ACT_ST_WEAPON, ACT_ROUNDSLASH, 0);
    g_adept_pending = false;
    forge_log(LOG_INFO, "[ls-loop] adept: forced Spirit Roundslash (previous action %u motion %x)", act, motion);
}

static void service_valor_finisher(float dt)
{
    (void)dt;
    if (!g_cfg.valor_finisher) {
        g_valor_pending = false;
        g_valor_seen_iii = false;
        g_valor_src_act = 0xffffffffu;
        g_valor_src_motion = 0xffffffffu;
        g_valor_r_armed = false;
        return;
    }
    const u32 hunter = local_hunter();
    if (!hunter || !is_long_sword(hunter) || !hunter_drawn(hunter)) {
        g_valor_pending = false;
        g_valor_seen_iii = false;
        g_valor_src_act = 0xffffffffu;
        g_valor_src_motion = 0xffffffffu;
        g_valor_r_armed = false;
        return;
    }
    const u32 act = hunter_action(hunter);
    const u32 motion = half(hunter + HUNTER_MOTION);
    const u32 style = hunter_style(hunter);
    // Valor finisher: Valor style only.
    if (style != STYLE_VALOR) {
        g_valor_pending = false;
        g_valor_seen_iii = false;
        g_valor_src_act = 0xffffffffu;
        g_valor_src_motion = 0xffffffffu;
        g_valor_r_armed = false;
        return;
    }
    // Valor Spirit Roundslash works outside Valor State. In Valor State the spirit combo (actions 48/49/50,
    // motion 0x56c) chains into Spirit Reckoning instead, so Roundslash must not be forced there.
    const bool valor_state = hunter_valor_state(hunter);
    const bool spirit_iii = !valor_state && (hunter_is_spirit_iii(act)
        || (motion == MOTION_SPIRIT_III && act != ACT_RECKONING && act != ACT_RECKONING_ALT));
    if (act != g_dbg_last_act || motion != g_dbg_last_motion) {
        g_dbg_last_act = act;
        g_dbg_last_motion = motion;
        forge_log(LOG_INFO, "[ls-loop] action %u motion %x frame %u valor=%u", act, motion, (u32)hunter_anim_frame(hunter), (u32)hunter_valor_state(hunter));
    }
    if (!spirit_iii) {
        // Only R triggers the finisher: if R was pressed during Spirit Slash III but its chain window ended
        // before the forced action started, finish with Spirit Roundslash now. X/A never trigger it.
        if (!valor_state && g_valor_pending && g_valor_seen_iii && g_valor_r_armed && hunter == g_valor_player
            && act != ACT_ROUNDSLASH && act != ACT_ROUNDSLASH + 1) {
            PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
            do_action(hunter, ACT_ST_WEAPON, ACT_ROUNDSLASH, 0);
            forge_log(LOG_INFO, "[ls-loop] valor finisher: forced Spirit Roundslash after Spirit Slash III ended (R pressed, action %u)", act);
        }
        g_valor_pending = false;
        g_valor_seen_iii = false;
        g_valor_src_act = 0xffffffffu;
        g_valor_src_motion = 0xffffffffu;
        g_valor_r_armed = false;
        return;
    }
    if (!g_valor_pending) {
        g_valor_pending = true;
        g_valor_seen_iii = true;
        g_valor_player = hunter;
        g_valor_time = 0.0f;
        g_valor_src_act = act;
        g_valor_src_motion = motion;
        forge_log(LOG_INFO, "[ls-loop] valor finisher: Spirit Slash III seen (action %u motion %x)", act, motion);
    }
    if (hunter != g_valor_player) {
        g_valor_pending = false;
        g_valor_seen_iii = false;
        g_valor_src_act = 0xffffffffu;
        g_valor_src_motion = 0xffffffffu;
        g_valor_r_armed = false;
        return;
    }
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.25f) dt = 0.25f;
    g_valor_time += dt;
    if (g_valor_time > 5.0f) {
        g_valor_pending = false;
        g_valor_seen_iii = false;
        g_valor_src_act = 0xffffffffu;
        g_valor_src_motion = 0xffffffffu;
        g_valor_r_armed = false;
        return;
    }
    const float frame = hunter_anim_frame(hunter);
    if (frame < (float)FRAME_SPIRIT_III_CHAIN) return;
    if (!g_valor_r_armed) return; // R must be pressed: X/A do not trigger Spirit Roundslash
    PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
    do_action(hunter, ACT_ST_WEAPON, ACT_ROUNDSLASH, 0);
    forge_log(LOG_INFO, "[ls-loop] valor finisher: forced Spirit Roundslash (R pressed, previous action %u)", act);
    g_valor_pending = false;
    g_valor_seen_iii = false;
    g_valor_src_act = 0xffffffffu;
    g_valor_src_motion = 0xffffffffu;
    g_valor_r_armed = false;
}

// Circle loop: one tap of A picks the next step from the hunter's current action.
static void circle_loop_tap(u32 hunter)
{
    if (g_force_pending) return;
    if (hunter_is_rising(hunter)) {
        // After Rising Slash / Spirit Rising the game refuses A: start Thrust directly at the next-action window.
        arm_force_action(hunter, hunter_action(hunter), ACT_THRUST, FRAME_RISING_CHAIN);
        return;
    }
    const u32 act = hunter_action(hunter);
    if (act == ACT_SPIRIT_STAB) {
        // The game accepts A into Spirit Stab but ignores it during it: start Rising Slash directly at its window.
        arm_force_action(hunter, ACT_SPIRIT_STAB, ACT_RISING, FRAME_SPIRIT_STAB_CHAIN);
        return;
    }
    if (act == ACT_THRUST) {
        // After Thrust: X -> Rising Slash.
        emit_button(BTN_X);
        return;
    }
    if (g_a_x_tick && g_tick - g_a_x_tick <= 12) {
        // X (Rising) was just emitted: queue the forced Thrust; it starts at Rising's next-action window.
        arm_force_action(hunter, act, ACT_THRUST, FRAME_RISING_CHAIN);
        return;
    }
    // Idle / other (including Spirit Slash I/II): A -> Thrust, or interrupts Spirit Slash into Spirit Stab/Rising.
    emit_button(BTN_A);
}

// Triangle loop: one tap of X picks the next step from the hunter's current action, including Spirit Slash
// interrupts: Spirit Slash I + X -> Spirit Stab (thrust-like, next is Rising X); Spirit Slash II + X -> Spirit
// Rising (rising-like, next is Overhead X).
static void x_loop_tap(u32 hunter)
{
    if (g_force_pending) return;
    const u32 act = hunter_action(hunter);
    if (act >= ACT_SPIRIT_I && act <= ACT_SPIRIT_I_LAST) {
        emit_button(BTN_X);
        g_step = 2; // Spirit Stab is thrust-like; next tap is X (Rising)
        forge_log(LOG_INFO, "[ls-loop] X loop: Spirit Slash I -> Spirit Stab");
        return;
    }
    if (act >= ACT_SPIRIT_II && act <= ACT_SPIRIT_II_LAST) {
        emit_button(BTN_X);
        g_step = 0; // Spirit Rising is rising-like; next tap is X (Overhead)
        forge_log(LOG_INFO, "[ls-loop] X loop: Spirit Slash II -> Spirit Rising");
        return;
    }
    if (act == ACT_SPIRIT_STAB) {
        // The game accepts X/A into Spirit Stab but ignores them during it: start the next action directly at
        // its window (X loop: Rising Slash, A loop: Thrust).
        arm_force_action(hunter, ACT_SPIRIT_STAB, ACT_RISING, FRAME_SPIRIT_STAB_CHAIN);
        g_step = 0; // after Rising Slash the next X is Overhead
        return;
    }
    if (act == ACT_SPIRIT_UPPER) {
        // The game accepts X into Spirit Rising but ignores X during it: start Overhead Slash directly at its window.
        arm_force_action(hunter, ACT_SPIRIT_UPPER, ACT_OVERHEAD, FRAME_SPIRIT_UPPER_CHAIN);
        g_step = 1; // after Overhead Slash the next X is Thrust
        return;
    }
    if (act == ACT_THRUST) {
        emit_button(BTN_X);
        g_step = 0; // X (Rising) was emitted; next tap is X (Overhead)
        return;
    }
    if (act == ACT_RISING) {
        emit_button(BTN_X);
        g_step = 1; // X (Overhead) was emitted; next tap is A (Thrust)
        return;
    }
    emit_button(k_pattern_x[g_step]);
    g_step = (g_step + 1) % k_len_x;
}

// Optional drawn controls: while the Long Sword hunter has the sword out, R = sheathe (Y) and ZR = Spirit (R).
// Sheathed input passes through unchanged. This runs even when both loops are off.
static u32 swap_drawn_bits(u32 b)
{
    const u32 r = b & BTN_R, zr = b & BTN_ZR;
    u32 out = b & ~(BTN_R | BTN_ZR);
    if (r) out |= BTN_Y;
    if (zr) out |= BTN_R;
    return out;
}

static u32 apply_drawn_controls(u32 mapped, bool drawn)
{
    (void)mapped; (void)drawn;
    return mapped;
}

// The hunter reads the raw pad state built by main+0xBAC204, not only the translated gameplay word. With the optional
// drawn controls on, the raw held word is swapped there (R = Y sheathe, ZR = R spirit) while the Long Sword is out.
typedef u32 (*PadRawRead)(u32 a0, u32 a1, u32 a2, u32 *state);
static void *g_orig_raw;
static bool g_raw_hooked;

static bool g_was_drawn;       // weapon drawn on the previous raw read (screen: LS only)
static bool g_r_draw_guard;    // R was held across the sheathe -> draw transition: keep it R until released

static u32 hook_pad_raw_read(u32 a0, u32 a1, u32 a2, u32 *state)
{
    PadRawRead original = (PadRawRead)g_orig_raw;
    u32 r = original(a0, a1, a2, state);
    if (!g_cfg.remap_drawn || !state) {
        g_was_drawn = false;
        g_r_draw_guard = false;
        return r;
    }
    const u32 hunter = local_hunter();
    const bool drawn = hunter && is_long_sword(hunter) && hunter_drawn(hunter);
    if (!drawn) {
        // Sheathed: ZR becomes the Special Draw chord R+X+A (raw R, X, A) so it can be drawn straight into the spirit
        // slash with ZR. The gameplay word gets the same chord (see translate_gameplay_pad).
        g_was_drawn = false;
        g_r_draw_guard = false;
        if (hunter && is_long_sword(hunter) && (state[0] & BTN_ZR)) {
            u32 held = state[0] & ~BTN_ZR;
            held |= BTN_R | BTN_X | BTN_A;
            state[0] = held;
        }
        return r;
    }
    const u32 held = state[0];
    if (!g_was_drawn) {
        // Just drawn (e.g. running R + X draw): an R still held from before the draw must not become Y (sheathe).
        g_r_draw_guard = (held & BTN_R) != 0;
        g_was_drawn = true;
    } else if (!(held & BTN_R)) {
        g_r_draw_guard = false;
    }
    u32 out = swap_drawn_bits(held);
    if (g_r_draw_guard) out = (out & ~BTN_Y) | BTN_R;
    state[0] = out;
    return r;
}

static u32 translate_gameplay_pad(u32 view, u32 native)
{
    PadTranslate original = (PadTranslate)g_orig_pad;

    const u32 pad_global = word(g_text + PAD_GLOBAL_GOT);
    const u32 pad = pad_global ? word(pad_global) : 0;
    if (!pad || view != pad + PAD_GAMEPLAY_VIEW) {
        // Not the gameplay pad (menus, etc.): leave input untouched and do not tick the macro.
        if (g_loop != LOOP_NONE) stop_loop("left gameplay pad");
        return original(view, native);
    }

    const bool phys_x = (native & BTN_X) != 0;
    const bool phys_a = (native & BTN_A) != 0;
    const bool tap_x = phys_x && !g_prev_x;
    const bool tap_a = phys_a && !g_prev_a;
    g_prev_x = phys_x;
    g_prev_a = phys_a;

    const u32 hunter = local_hunter();
    const bool ls = hunter && is_long_sword(hunter);
    const bool drawn = hunter_drawn(hunter);
    if (!ls) {
        if (g_loop != LOOP_NONE) stop_loop("not a Long Sword hunter");
        g_fade_prev_chord = false;
        return original(view, native);
    }

    // Newgen Drawn Control while sheathed: ZR presses the Special Draw chord R+X+A (draw straight into spirit).
    if (g_cfg.remap_drawn && !drawn && (native & BTN_ZR)) {
        native = (native & ~BTN_ZR) | BTN_R | BTN_X | BTN_A;
    }

    // Valor always Fade Slash: physical X+A chord tap while drawn (Valor style only).
    {
        const bool chord = phys_x && phys_a;
        if (g_cfg.valor_fade && drawn && chord && !g_fade_prev_chord && hunter_style(hunter) == STYLE_VALOR
            && !hunter_valor_state(hunter)) {
            g_fade_pending = true;
            g_fade_player = hunter;
            g_fade_arm_tick = g_tick;
        }
        g_fade_prev_chord = chord;
    }

    // Valor Spirit Roundslash: R (Spirit) is the only trigger for the finisher after Spirit Slash III.
    {
        const bool spirit = (native & BTN_R) != 0;
        const bool spirit_tap = spirit && !g_prev_r;
        g_prev_r = spirit;
        if (spirit_tap && g_cfg.valor_finisher && drawn && hunter_style(hunter) == STYLE_VALOR) {
            const u32 act = hunter_action(hunter);
            const u32 motion = half(hunter + HUNTER_MOTION);
            if (!hunter_valor_state(hunter)
                && (hunter_is_spirit_iii(act) || (motion == MOTION_SPIRIT_III && act != ACT_RECKONING && act != ACT_RECKONING_ALT))) {
                g_valor_r_armed = true;
                g_valor_player = hunter;
                forge_log(LOG_INFO, "[ls-loop] valor finisher: R pressed during Spirit Slash III (action %u motion %x)", act, motion);
            }
        }
    }

    // Adept Spirit Moves after Evade: during the Adept just-evade window (drawn motions 0x5B4..0x5B6, sheathed
    // motions 0x95..0x97, armed by service_adept_evade, Adept style only), a press of the Spirit button (R, or
    // the sheathed ZR/R+X+A Spirit chord) forces the Spirit move directly (service_adept_evade calls "do"). While
    // the force is pending the Spirit input is swallowed.
    if (g_cfg.adept_evade && hunter_style(hunter) == STYLE_ADEPT) {
        const u32 spirit_bits = BTN_R | BTN_X | BTN_A;
        const bool sheathed_chord = (native & spirit_bits) == spirit_bits;
        const bool spirit = (native & BTN_R) != 0;   // after any drawn-control swap R is Spirit
        const bool spirit_tap = spirit && !g_adept_prev_r;
        g_adept_prev_r = spirit;
        if (!spirit) g_adept_chord_swallow = false;
        else if (g_adept_chord_swallow) native &= ~spirit_bits;
        if (g_adept_force) {
            native &= ~spirit_bits;
        } else if (spirit_tap && g_adept_evade_armed) {
            g_adept_force = true;
            if (sheathed_chord) g_adept_chord_swallow = true;
            native &= ~(sheathed_chord ? spirit_bits : BTN_R);
            forge_log(LOG_INFO, "[ls-loop] adept evade: R pressed in just-evade window (state %u action %u motion %x drawn %u)",
                      (u32)half(hunter + HUNTER_ACTION_STATE), (u32)hunter_action(hunter), (u32)half(hunter + HUNTER_MOTION),
                      (u32)drawn);
        }
    } else {
        g_adept_prev_r = false;
        g_adept_chord_swallow = false;
    }

    if (!g_cfg.triangle && !g_cfg.circle) {
        // Loops off: still apply the optional drawn controls for the Long Sword hunter.
        g_loop = LOOP_NONE;
        const bool hd = drawn;
        const u32 mapped = apply_drawn_controls(native, hd);
        if (mapped != native) {
            static u32 logged_in, logged_out;
            if (mapped != logged_out || native != logged_in) {
                forge_log(LOG_INFO, "[ls-loop] input %x -> %x", native, mapped);
                logged_in = native;
                logged_out = mapped;
            }
        }
        return original(view, mapped);
    }

    // Buttons held since a loop timeout stay swallowed until released.
    if (g_stale_mask) g_stale_mask &= native;

    // Helper for every early return below: pass the (possibly remapped) word to the game.
#define PASS(native_word) original(view, apply_drawn_controls((native_word) & ~g_stale_mask, drawn))

    if (g_loop == LOOP_X && !g_cfg.triangle) stop_loop("triangle loop disabled");
    if (g_loop == LOOP_A && !g_cfg.circle) stop_loop("circle loop disabled");

    if (g_loop == LOOP_NONE) {
        bool start_x = false, start_a = false;
        if (drawn) {
            // Taps only, and only when the other attack button is not held (X+A stays Fade Slash).
            if (tap_x && !phys_a && g_cfg.triangle) start_x = true;
            else if (tap_a && !phys_x && g_cfg.circle) start_a = true;
        } else if (tap_x && !phys_a && g_cfg.triangle) {
            // Sheathed: vanilla draw slash first (physical X passes through untouched, no synthetic A at all).
            start_x = true;
        }
        if (!start_x && !start_a) return PASS(native);

        g_loop = start_x ? LOOP_X : LOOP_A;
        g_step = 0;
        g_press_left = 0;
        g_since_press = g_cfg.hold + g_cfg.gap;
        g_cur_bit = 0;
        g_pulses = 0;
        g_a_x_tick = 0;
        g_last_tap_tick = g_tick;
        if (start_x && !drawn) {
            g_armed_draw = true;
            g_block_r = (native & BTN_R) != 0;
            forge_log(LOG_INFO, "[ls-loop] X loop armed from sheathed (draw slash first)");
            return PASS(mask_sprint_r(native));
        }
        g_armed_draw = false;
        if (start_x) {
            forge_log(LOG_INFO, "[ls-loop] X loop start (drawn)");
            x_loop_tap(hunter);
        } else {
            forge_log(LOG_INFO, "[ls-loop] A loop start (drawn)");
            circle_loop_tap(hunter);
        }
    } else if (g_armed_draw) {
        // Sheathed/drawing phase of the triangle loop: pass vanilla input, no synthetic buttons at all.
        if (!drawn) return PASS(mask_sprint_r(native));
        // Weapon is out: the draw slash was the first hit; the next tap emits X (Overhead).
        g_armed_draw = false;
        g_step = 0;
        g_press_left = 0;
        g_cur_bit = 0;
        g_last_tap_tick = g_tick;
        return PASS(mask_sprint_r(native));
    } else {
        const bool trigger_tap = g_loop == LOOP_X ? tap_x : tap_a;
        const bool other_tap = g_loop == LOOP_X ? tap_a : tap_x;

        if (other_tap) {
            // In a Spirit Slash interrupt window (Spirit Slash I/II -> Spirit Stab/Spirit Rising), tapping the
            // other attack button can continue into that button's loop when that loop is enabled. Otherwise
            // the other button finishes the loop and passes through untouched, as before.
            const bool spirit = hunter_in_spirit_chain(hunter);
            const bool to_a = g_loop == LOOP_X && tap_a && g_cfg.circle && spirit;
            const bool to_x = g_loop == LOOP_A && tap_x && g_cfg.triangle && spirit;
            if (!to_a && !to_x) {
                stop_loop("other attack button tapped");
                return PASS(native);
            }
            g_loop = to_x ? LOOP_X : LOOP_A;
            g_step = 0;
            g_press_left = 0;
            g_since_press = g_cfg.hold + g_cfg.gap;
            g_cur_bit = 0;
            g_pulses = 0;
            g_a_x_tick = 0;
            g_force_pending = false;
            g_force_seen_source = false;
            g_last_tap_tick = g_tick;
            if (to_x) {
                forge_log(LOG_INFO, "[ls-loop] switch to X loop from Spirit Slash");
                x_loop_tap(hunter);
            } else {
                forge_log(LOG_INFO, "[ls-loop] switch to A loop from Spirit Slash");
                circle_loop_tap(hunter);
            }
        } else {
            if (trigger_tap) g_last_tap_tick = g_tick;
            if (!trigger_tap && g_tick - g_last_tap_tick > (u32)g_cfg.grace) {
                stop_loop("no tap (grace timeout)");
                // Swallow whatever is still held so the held button does not leak into the game as an attack.
                g_stale_mask = native & (BTN_X | BTN_A);
                return PASS(native);
            }

            if (trigger_tap && g_since_press >= g_cfg.hold + g_cfg.gap) {
                if (g_loop == LOOP_X) x_loop_tap(hunter);
                else circle_loop_tap(hunter);
            }
        }
    }

    // Build this frame's gameplay word: while a loop is active the physical X/A are hidden, only the emitted
    // button of the current press may appear.
    ++g_since_press;
    bool emitting = false;
    if (g_press_left > 0) {
        emitting = true;
        --g_press_left;
    }
    u32 mapped = native & ~(BTN_X | BTN_A);
    if (emitting) mapped |= g_cur_bit;
    if (g_block_r) mapped = mask_sprint_r(mapped);
    mapped &= ~g_stale_mask;

    mapped = apply_drawn_controls(mapped, drawn);

    if (mapped != native) {
        static u32 last_logged_in, last_logged_out;
        if (mapped != last_logged_out || native != last_logged_in) {
            forge_log(LOG_INFO, "[ls-loop] input %x -> %x", native, mapped);
            last_logged_in = native;
            last_logged_out = mapped;
        }
    }
    return original(view, mapped);
#undef PASS
}

static bool chainable_entry(u32 address)
{
    const u32 w0 = word(address), w1 = word(address + 4), w2 = word(address + 8), w3 = word(address + 12);
    // Original prologue: push {r3, r4, lr}; ldr r0, [pc, #..]; mov r2, #0; ldr pc, [pc, r0]  (as in MHGU-Type5)
    if (w0 == 0xe92d4800u && w1 == 0xe59f0034u && w2 == 0xe3a02000u && w3 == 0xe79fe000u) return true;
    // Already hooked by another plugin: ldr pc, [pc, #-4]; .word target
    if (w0 == 0xe51ff004u && w1 != 0 && (w1 & 3u) == 0 && w2 == 0xe3a02000u && w3 == 0xe79fe000u) return true;
    return false;
}

// 3 Hunter Art (optional, default off): the game's per-style Hunter Art slot count function (style in r1) returns
// 2, 3, 1, 1, 3, 1 for the six styles. While enabled, every valid style returns 3 instead (the same change as the
// "All style Hunter Arts slot 3" cheat at main+0x2778C0, done as a Forge hook because recompiled code cannot be
// patched). Disabled calls the original function unchanged.
typedef u32 (*ArtSlotCount)(u32 a0, u32 style);
static void *g_orig_art_slots;
static bool g_art_hooked;

static u32 hook_art_slot_count(u32 a0, u32 style)
{
    if (g_cfg.three_arts && style <= 5) return 3;
    ArtSlotCount original = (ArtSlotCount)g_orig_art_slots;
    return original ? original(a0, style) : 0;
}

// Hunter Art levels (optional, default off): when equipping an art, the game's helper at main+0x54A388
// (recompiled address 0x74A388) removes every equipped art whose record shares the same family field (+0x0C),
// so only one level of an art (e.g. Sakura Slash I/II/III) can be brought at a time. While either option is on,
// keep different-level arts of the same family; only exact duplicate IDs are still removed.
typedef u32 (*RemoveDuplicateArt)(u32 a0, u32 art_id);
static void *g_orig_remove_dup;
static bool g_dup_hooked;
static bool multi_level_arts_enabled(void)
{
    return g_cfg.diff_lv_arts;
}

static u32 hook_remove_duplicate_art(u32 a0, u32 art_id)
{
    RemoveDuplicateArt original = (RemoveDuplicateArt)g_orig_remove_dup;
    if (!original) return 0;
    if (!multi_level_arts_enabled()) return original(a0, art_id);
    const u32 id = art_id & 0xffffu;
    const u32 hunter = local_hunter_any();
    const u32 eq = hunter ? word(hunter + HUNTER_EQUIPMENT) : 0;
    if (!id || !eq) return 0;
    bool cleared = false;
    for (u32 slot = 0; slot < 3; ++slot) {
        if (half(eq + EQUIP_ART_SLOTS + slot * 2) != id) continue;
        *(volatile u16 *)(eq + EQUIP_ART_SLOTS + slot * 2) = 0;
        const u16 sp = half(eq + EQUIP_ART_SP);
        if (sp & (1u << slot)) *(volatile u16 *)(eq + EQUIP_ART_SP) = (u16)(sp & ~(1u << slot));
        cleared = true;
    }
    return cleared ? 1u : 0u;
}

EXPORT void forge_onLoad(struct PluginInfo *info)
{
    static const char name[] = "LS Loop (Newgen Triangle & Circle)";
    if (!info) return;
    info->major = 1;
    info->minor = 5;
    info->patch = 46;
    u32 i = 0;
    for (; i < sizeof(name) && i < sizeof(info->name); ++i) info->name[i] = name[i];
    for (; i < sizeof(info->name); ++i) info->name[i] = 0;
}

EXPORT void forge_onInit(void)
{
    g_text = forge_mem_getMainTextAddr();
    if (!g_text) {
        forge_log(LOG_ERROR, "[ls-loop] no main text address; not hooked");
        return;
    }
    const u32 target = g_text + PAD_TRANSLATE;
    if (!chainable_entry(target)) {
        forge_log(LOG_ERROR, "[ls-loop] unrecognized pad prologue at %x", target);
        return;
    }
    void *original = 0;
    struct ForgeHook hook = forge_hook_create((void *)target, (void *)translate_gameplay_pad, &original);
    g_orig_pad = original ? original : hook.original;
    g_hooked = g_orig_pad != 0;
    forge_log(g_hooked ? LOG_INFO : LOG_ERROR, "[ls-loop] %s",
              g_hooked ? "pad hook installed" : "pad hook FAILED");
    void *raw_orig = 0;
    struct ForgeHook raw_hook = forge_hook_create((void *)(g_text + PAD_RAW_READ), (void *)hook_pad_raw_read, &raw_orig);
    g_orig_raw = raw_orig ? raw_orig : raw_hook.original;
    g_raw_hooked = g_orig_raw != 0;
    forge_log(g_raw_hooked ? LOG_INFO : LOG_WARN, "[ls-loop] %s",
              g_raw_hooked ? "raw pad hook installed" : "raw pad hook FAILED");
    void *art_orig = 0;
    struct ForgeHook art_hook = forge_hook_create((void *)(g_text + ART_SLOT_COUNT), (void *)hook_art_slot_count, &art_orig);
    g_orig_art_slots = art_orig ? art_orig : art_hook.original;
    g_art_hooked = g_orig_art_slots != 0;
    forge_log(g_art_hooked ? LOG_INFO : LOG_WARN, "[ls-loop] %s",
              g_art_hooked ? "3 Hunter Art hook installed" : "3 Hunter Art hook FAILED");
    void *dup_orig = 0;
    struct ForgeHook dup_hook = forge_hook_create((void *)(g_text + 0x54a388), (void *)hook_remove_duplicate_art, &dup_orig);
    g_orig_remove_dup = dup_orig ? dup_orig : dup_hook.original;
    g_dup_hooked = g_orig_remove_dup != 0;
    forge_log(g_dup_hooked ? LOG_INFO : LOG_WARN, "[ls-loop] %s",
              g_dup_hooked ? "Hunter Art level hook installed" : "Hunter Art level hook FAILED");
}

EXPORT void forge_onUpdate(float dt)
{
    settings_read_once();
    if (g_clear_arts_pending) clear_extra_hunter_arts();
    else if (g_cfg.three_arts == 0 && (g_tick % 30u) == 0) {
        // Keep the extra slots clear while 3 Hunter Arts is off (equip screens / loadouts can write them again).
        const u32 h = local_hunter_any();
        const u32 eq = h ? word(h + HUNTER_EQUIPMENT) : 0;
        const u32 style = h ? hunter_style(h) : STYLE_UNKNOWN;
        if (eq && style <= 5 && k_style_art_slots[style] < 3) {
            const u32 first = (u32)k_style_art_slots[style];
            for (u32 i = first; i < 3; ++i) {
                const u16 v = half(eq + EQUIP_ART_SLOTS + i * 2);
                if (v) {
                    const u16 sp = half(eq + EQUIP_ART_SP);
                    *(volatile u16 *)(eq + EQUIP_ART_SLOTS + i * 2) = 0;
                    if (sp & (1u << i)) *(volatile u16 *)(eq + EQUIP_ART_SP) = (u16)(sp & ~(1u << i));
                    forge_log(LOG_INFO, "[ls-loop] 3 Hunter Arts off: cleared extra slot %u art %u (style %u)",
                              i + 1, (u32)v, style);
                }
            }
        }
    }
    if (g_save_pending) {
        g_save_pending = false;
        settings_write();
    }
    ++g_tick;
    if (!g_plib_checked && g_tick >= 2) {
        g_plib_checked = true;
        if (!g_plib_called) {
            forge_log(LOG_WARN, "[ls-loop] Purple-lib did not call purplelib_on_register (Purple-lib missing/too old, or it started after this plugin)");
        }
    }
    if (!g_hooked) return;
    {
        const u32 h = local_hunter();
        if (h && is_long_sword(h) && hunter_drawn(h)) {
            const u32 a = hunter_action(h);
            const u32 m = half(h + HUNTER_MOTION);
            if (a != g_dbg_last_act_all) g_prev_weapon_action = g_dbg_last_act_all;
            if (a != g_dbg_last_act_all || m != g_dbg_last_motion_all) {
                g_dbg_last_act_all = a;
                g_dbg_last_motion_all = m;
                forge_log(LOG_INFO, "[ls-loop] act state=%u action=%u motion=%x", (u32)half(h + HUNTER_ACTION_STATE), a, m);
            }
        }
    }
    {
        static u32 logged_style = 0xffffffffu;
        const u32 h = local_hunter();
        if (h && is_long_sword(h) && hunter_drawn(h)) {
            const u32 stv = hunter_style(h);
            if (stv != logged_style) {
                logged_style = stv;
                const u32 eq = word(h + HUNTER_EQUIP);
                forge_log(LOG_INFO, "[ls-loop] style=%u (equip byte4d9=%u, field13c8=%u, word14c=%u)",
                          stv, eq ? (u32)byte(eq + EQUIP_STYLE_CANDIDATE) : 0xffu, word(h + HUNTER_STYLE_FIELD),
                          eq ? word(eq + 0x14c) : 0u);
            }
        }
    }
    service_force_action(dt);
    service_valor_finisher(dt);
    service_valor_fade();
    service_adept_reckoning();
    service_adept_evade();
}
