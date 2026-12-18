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
    DO_ACTION = 0x2ab670,       // player "do" action function: (player, act_st, act_no, act_param) (movelog 0x4ab670)
};

// Raw pad bits before the game derives pressed/held/released.
enum {
    BTN_R = 0x200,
    BTN_X = 0x1000,
    BTN_A = 0x2000,
};

enum { ACT_ST_WEAPON = 0x10, ACT_THRUST = 4, ACT_RISING = 7 };
enum { LOG_INFO = 1, LOG_WARN = 2, LOG_ERROR = 3 };
enum { LOOP_NONE = 0, LOOP_X = 1, LOOP_A = 2 };
enum { LONG_SWORD = 7 };

static u32 word(u32 a) { return *(const volatile u32 *)a; }
static u16 half(u32 a) { return *(const volatile u16 *)a; }
static u8 byte(u32 a) { return *(const volatile u8 *)a; }

static u32 g_text;
static void *g_orig_pad;
static bool g_hooked;

// Settings. Only the two loop toggles are user-facing (Purple-lib's Mod Options page); timing is fixed here.
// Starting the Triangle loop from sheathed is always on.
static struct {
    bool triangle;    // X loop: Overhead > Thrust > Rising (also from the sheathed draw slash)
    bool circle;      // A loop: Thrust > Rising (Thrust forced after Rising)
    int hold;         // frames each emitted button is held
    int gap;          // minimum frames between two emitted presses
    int grace;        // frames without a tap before the loop resets
    int force_ms;     // circle loop: seconds x10 (120 = 1.2 s) of Rising Slash before forcing Thrust
} g_cfg = { true, true, 2, 2, 12, 120 };

// Settings file in the save data root: loaded once at start, written when Purple-lib's page closes after a change.
#define SETTINGS_FILE "ls_loop.ini"
static bool g_settings_loaded;
static bool g_save_pending;
static bool g_plib_registered;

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
    char path[64], buf[128];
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
        forge_log(LOG_INFO, "[ls-loop] settings read: triangle=%u circle=%u", (u32)g_cfg.triangle, (u32)g_cfg.circle);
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
    char path[64], buf[128], *q = buf;
    u32 n = 0;
    const char *m = forge_fs_getSaveDataMountPoint();
    for (const char *s = m ? m : "savedata"; *s && n < sizeof(path) - 16; s++) path[n++] = *s;
    for (const char *s = ":/" SETTINGS_FILE; *s; s++) path[n++] = *s;
    path[n] = 0;
    q = put_line(q, "triangle_loop", g_cfg.triangle);
    q = put_line(q, "circle_loop", g_cfg.circle);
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

// ---- Purple-lib page: only the two loop toggles -------------------------------------------------
static const char *const k_off_on[] = { "Off", "On" };

static const char *plib_title(void *ctx, u32 language)
{
    (void)ctx; (void)language;
    return "LS Loop";
}

static bool plib_row(void *ctx, u32 language, u32 index, PurpleLibOptionRow *out)
{
    (void)ctx; (void)language;
    switch (index) {
    case 0:
        out->name = "Triangle loop (X)";
        out->help = "Tap X: Overhead Slash > Thrust > Rising Slash, also from sheathed (draw slash).";
        out->labels = k_off_on;
        out->label_count = 2;
        return true;
    case 1:
        out->name = "Circle loop (A)";
        out->help = "Tap A: Thrust > Rising Slash > Thrust (Thrust forced 1.2 s into Rising Slash).";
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
    if (index == 0) return g_cfg.triangle ? 1u : 0u;
    if (index == 1) return g_cfg.circle ? 1u : 0u;
    return 0;
}

static void plib_set(void *ctx, u32 index, u32 value)
{
    (void)ctx;
    if (index == 0) g_cfg.triangle = value != 0;
    else if (index == 1) g_cfg.circle = value != 0;
    // The pad hook checks the toggles every frame: a disabled loop stops at once and hidden input passes through.
}

static void plib_closed(void *ctx)
{
    (void)ctx;
    g_save_pending = true;
}

static const PurpleLibOptions k_plib_options = {
    52,                 // size
    0,                  // context
    plib_title,         // title
    2,                  // row_count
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
    if (!api || api->version < 5) {
        forge_log(LOG_INFO, "[ls-loop] Purple-lib too old or missing (no Mod Options page)");
        return;
    }
    g_plib_registered = api->add_options(&k_plib_options);
    forge_log(LOG_INFO, "[ls-loop] Purple-lib %s", g_plib_registered ? "page registered" : "refused the page");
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
static u32 g_pulses;        // diagnostic: emitted presses
static u32 g_stale_mask;    // buttons held when the loop timed out: swallowed until released
static bool g_block_r;      // sprint R held at the sheathed draw: swallowed until released
static u32 g_a_x_tick;      // last tick the circle loop emitted X (Rising Slash)

// Forced Thrust (circle loop): after Rising Slash MHGU does not accept A for Thrust, so the action is started
// directly through the player's "do" function once Rising Slash has been running for the configured time
// (default 1.2 s), measured in real frame time (forge_onUpdate dt), so it works at any frame rate.
static bool g_force_pending;
static bool g_force_seen_rising; // Rising Slash action was observed while the Thrust was pending
static u32 g_force_player;
static u32 g_force_arm_tick;
static float g_rising_time;      // seconds Rising Slash has been observed running while pending
static float g_pending_time;     // seconds since the forced Thrust was queued (timeout for "Rising never starts")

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

static bool hunter_is_rising(u32 hunter)
{
    return half(hunter + HUNTER_ACTION_STATE) == ACT_ST_WEAPON && half(hunter + HUNTER_ACTION_NO) == ACT_RISING;
}

static bool hunter_is_thrust(u32 hunter)
{
    return half(hunter + HUNTER_ACTION_STATE) == ACT_ST_WEAPON && half(hunter + HUNTER_ACTION_NO) == ACT_THRUST;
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
    g_force_seen_rising = false;
    g_rising_time = 0.0f;
    g_pending_time = 0.0f;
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

static void arm_force_thrust(u32 hunter)
{
    if (g_force_pending) return;
    g_force_pending = true;
    g_force_player = hunter;
    g_force_arm_tick = g_tick;
    g_force_seen_rising = false;
    g_rising_time = 0.0f;
    g_pending_time = 0.0f;
    forge_log(LOG_INFO, "[ls-loop] force Thrust armed (after Rising Slash has run its time)");
}

// Called from forge_onUpdate every frame with the frame time: while Rising Slash is playing accumulate its time; once
// it has run `force_ms` tenths of a second (default 1.2 s), start Thrust directly on the player through "do".
static void service_force_thrust(float dt)
{
    if (!g_force_pending) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.25f) dt = 0.25f;
    const float need = (float)g_cfg.force_ms / 10.0f;

    const u32 hunter = local_hunter();
    if (!hunter || hunter != g_force_player || !is_long_sword(hunter) || !hunter_drawn(hunter)) {
        g_force_pending = false;
        forge_log(LOG_INFO, "[ls-loop] force Thrust cancelled (hunter left / not LS drawn)");
        return;
    }
    if (hunter_is_rising(hunter) && !g_force_seen_rising) {
        // Rising Slash just started: its force timer starts now.
        g_force_seen_rising = true;
        forge_log(LOG_INFO, "[ls-loop] Rising Slash started, forcing Thrust after %d ms", g_cfg.force_ms * 100);
    }
    if (!g_force_seen_rising) {
        // The Rising Slash action has not shown up yet (X was just emitted or the tap came early): wait for it.
        g_pending_time += dt;
        if (g_pending_time > 1.0f) {
            g_force_pending = false;
            forge_log(LOG_INFO, "[ls-loop] force Thrust cancelled (Rising Slash never started)");
        }
        return;
    }
    // Time since Rising Slash started (keeps counting even if the short Rising action already ended).
    g_rising_time += dt;
    if (g_rising_time >= need) {
        const u32 act = half(hunter + HUNTER_ACTION_NO);
        PlayerDoAction do_action = (PlayerDoAction)(g_text + DO_ACTION);
        do_action(hunter, ACT_ST_WEAPON, ACT_THRUST, 0);
        g_force_pending = false;
        g_force_seen_rising = false;
        g_rising_time = 0.0f;
        forge_log(LOG_INFO, "[ls-loop] forced Thrust after Rising (previous action %u)", act);
    }
}

// Circle loop: one tap of A picks the next step from the hunter's current action.
static void circle_loop_tap(u32 hunter)
{
    if (g_force_pending) return;
    if (hunter_is_rising(hunter)) {
        // After Rising Slash the game refuses A: start Thrust directly once Rising Slash is over.
        arm_force_thrust(hunter);
        return;
    }
    if (hunter_is_thrust(hunter)) {
        // After Thrust: X -> Rising Slash.
        emit_button(BTN_X);
        return;
    }
    if (g_a_x_tick && g_tick - g_a_x_tick <= 12) {
        // X (Rising) was just emitted: queue the forced Thrust; it starts after Rising Slash has run its time.
        arm_force_thrust(hunter);
        return;
    }
    // Idle / other: A -> Thrust (vanilla).
    emit_button(BTN_A);
}

static u32 translate_gameplay_pad(u32 view, u32 native)
{
    PadTranslate original = (PadTranslate)g_orig_pad;
    if (!g_cfg.triangle && !g_cfg.circle) {
        g_loop = LOOP_NONE;
        return original(view, native);
    }

    const u32 pad_global = word(g_text + PAD_GLOBAL_GOT);
    const u32 pad = pad_global ? word(pad_global) : 0;
    if (!pad || view != pad + PAD_GAMEPLAY_VIEW) {
        // Not the gameplay pad (menus, etc.): leave input untouched and do not tick the macro.
        if (g_loop != LOOP_NONE) stop_loop("left gameplay pad");
        return original(view, native);
    }

    ++g_tick;
    const bool phys_x = (native & BTN_X) != 0;
    const bool phys_a = (native & BTN_A) != 0;
    const bool tap_x = phys_x && !g_prev_x;
    const bool tap_a = phys_a && !g_prev_a;
    g_prev_x = phys_x;
    g_prev_a = phys_a;

    // Buttons held since a loop timeout stay swallowed until released.
    if (g_stale_mask) g_stale_mask &= native;

    const u32 hunter = local_hunter();
    const bool ls = hunter && is_long_sword(hunter);
    const bool drawn = hunter_drawn(hunter);

    if (!ls) {
        if (g_loop != LOOP_NONE) stop_loop("not a Long Sword hunter");
        return original(view, native & ~g_stale_mask);
    }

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
        if (!start_x && !start_a) return original(view, native & ~g_stale_mask);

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
            return original(view, mask_sprint_r(native) & ~g_stale_mask);
        }
        g_armed_draw = false;
        if (start_x) {
            forge_log(LOG_INFO, "[ls-loop] X loop start (drawn)");
            emit_button(k_pattern_x[0]);
            g_step = 1;
        } else {
            forge_log(LOG_INFO, "[ls-loop] A loop start (drawn)");
            circle_loop_tap(hunter);
        }
    } else if (g_armed_draw) {
        // Sheathed/drawing phase of the triangle loop: pass vanilla input, no synthetic buttons at all.
        if (!drawn) return original(view, mask_sprint_r(native) & ~g_stale_mask);
        // Weapon is out: the draw slash was the first hit; the next tap emits X (Overhead).
        g_armed_draw = false;
        g_step = 0;
        g_press_left = 0;
        g_cur_bit = 0;
        g_last_tap_tick = g_tick;
        return original(view, mask_sprint_r(native) & ~g_stale_mask);
    } else {
        const bool trigger_tap = g_loop == LOOP_X ? tap_x : tap_a;
        const bool other_tap = g_loop == LOOP_X ? tap_a : tap_x;

        // Non-trigger attack button tapped (e.g. finishing with the other button, or X+A Fade Slash): bail out
        // and let this frame's input through untouched.
        if (other_tap) {
            stop_loop("other attack button tapped");
            return original(view, native & ~g_stale_mask);
        }

        if (trigger_tap) g_last_tap_tick = g_tick;
        if (!trigger_tap && g_tick - g_last_tap_tick > (u32)g_cfg.grace) {
            stop_loop("no tap (grace timeout)");
            // Swallow whatever is still held so the held button does not leak into the game as an attack.
            g_stale_mask = native & (BTN_X | BTN_A);
            return original(view, native & ~g_stale_mask);
        }

        if (trigger_tap && g_since_press >= g_cfg.hold + g_cfg.gap) {
            if (g_loop == LOOP_X) {
                emit_button(k_pattern_x[g_step]);
                g_step = (g_step + 1) % k_len_x;
            } else {
                circle_loop_tap(hunter);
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

    if (mapped != native) {
        static u32 last_logged_in, last_logged_out;
        if (mapped != last_logged_out || native != last_logged_in) {
            forge_log(LOG_INFO, "[ls-loop] input %x -> %x", native, mapped);
            last_logged_in = native;
            last_logged_out = mapped;
        }
    }
    return original(view, mapped);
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

EXPORT void forge_onLoad(struct PluginInfo *info)
{
    static const char name[] = "LS Loop (Newgen Triangle & Circle)";
    if (!info) return;
    info->major = 1;
    info->minor = 4;
    info->patch = 3;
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
}

EXPORT void forge_onUpdate(float dt)
{
    settings_read_once();
    if (g_save_pending) {
        g_save_pending = false;
        settings_write();
    }
    if (!g_hooked) return;
    service_force_thrust(dt);
}
