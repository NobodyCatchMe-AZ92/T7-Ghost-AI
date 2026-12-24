/* T7 Single Player Expansion - plugin interface, version 2 (plain C; usable from C and C++).
 * Version 2 (v2.0, 2026-12-24) adds drawing on the game screen: the `overlay` callback, the draw_* functions,
 * world_to_screen and get_bodies (the fighters' hurt areas and attack lines, offline only). Plugins made for
 * version 1 keep working unchanged.
 *
 * A plugin is a 64-bit .dll or .asi inside an add-on in  TEKKEN 7\TekkenGame\Binaries\Win64\t7ghost\!ADD-ONs\
 * that EXPORTS the function
 *
 *     int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon);
 *
 * T7 Single Player Expansion loads it once per game start (after its own hooks) and calls that function once:
 *   - `host`  : what the mod offers the plugin. It stays valid until the game closes - keep the pointer. It is the
 *               first argument of every host function (that is how the mod knows which plugin is calling).
 *   - `addon` : filled in by the plugin (it arrives zeroed, with `api` and `size` set to what the MOD knows).
 *               Set `api = T7GHOST_ADDON_API` and the callbacks you have; leave the others NULL.
 *   - return 1 = ready, 0 = "do not use me" (the plugin is then never called again).
 *
 * Rules
 *   - A file without that export is never loaded by T7 Single Player Expansion (helper DLLs next to a plugin are fine: Windows
 *     finds them when the plugin itself needs them).
 *   - A plugin made for a NEWER interface than the installed mod (addon->api > host->api) is not used.
 *   - Switching a plugin on or off in F1 > Add-Ons > Plugins applies from the next game start. A plugin that is
 *     switched off while the game runs is no longer called, but stays in memory until the game closes.
 *   - If a plugin crashes while it starts, T7 Single Player Expansion switches it off and says so in F1.
 *   - While the player is ONLINE, T7 Single Player Expansion does not call a plugin's callbacks unless its add-on's pack.txt says
 *     `screen_only = yes` (= "this plugin only shows things and never changes the game"). Fight information
 *     (get_fight) is available offline AND online.
 *   - A callback that crashes is not called again until the next game start. `game_frame` runs inside the game's
 *     own frame: keep it short (the mod writes a warning to its log when it takes more than 2 ms).
 *   - The ui_* functions work ONLY inside the `draw` callback (they do nothing anywhere else).
 *   - The draw_* functions work ONLY inside the `overlay` callback (version 2).
 *   - A plugin that uses a version-2 field checks `size` first: host->size for the host's fields, addon->size before
 *     setting addon->overlay (T7GHOST_HAS below).
 *   - Text is UTF-8. Keep labels unique inside one plugin.
 */
#ifndef T7GHOST_ADDON_H
#define T7GHOST_ADDON_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define T7GHOST_ADDON_API 2

/* does the struct (as the other side knows it) have this field?  e.g.  T7GHOST_HAS(host, get_bodies) */
#define T7GHOST_HAS(ptr, field) ((ptr)->size >= (uint32_t)((const char *)&(ptr)->field - (const char *)(ptr) + sizeof((ptr)->field)))

/* a colour for the draw_* functions: red, green, blue, alpha, each 0..255 */
#define T7GHOST_RGBA(r, g, b, a) ((uint32_t)(r) | ((uint32_t)(g) << 8) | ((uint32_t)(b) << 16) | ((uint32_t)(a) << 24))

/* ---- fight information (read-only; get_fight) ---- */
#define T7GHOST_MODE_ONLINE 1   /* game_mode: 1 = online, 2 = practice, 3 = replay; any other value = the other modes */
#define T7GHOST_MODE_PRACTICE 2
#define T7GHOST_MODE_REPLAY 3
#define T7GHOST_BATTLE_ARCADE 0 /* battle_type */
#define T7GHOST_BATTLE_TREASURE 1
#define T7GHOST_BATTLE_VS 2
#define T7GHOST_BATTLE_PRACTICE 3

typedef struct T7GhostPlayer
{
	int32_t character;  /* the game's character id; -1 = unknown */
	char name[32];      /* "Devil Jin"; "" when the mod has no name for the id */
	int32_t health;     /* percent, 0..100 */
	float x, y, z;      /* position in the stage (x and z on the floor, y = height), game units - roughly millimetres */
	float distance;     /* to the opponent, as the game holds it */
	int32_t facing;     /* as the game holds it */
	int32_t move_id;    /* the move being done (the game's id within the character's move list) */
	int32_t is_cpu;     /* 1 = the game's CPU (or a Ghost) plays this side */
	int32_t rounds_won;
} T7GhostPlayer;

typedef struct T7GhostFight
{
	uint32_t size;       /* SET THIS to sizeof(T7GhostFight) before calling get_fight */
	int32_t in_fight;    /* 1 = a fight is loaded (offline or online). 0 = menus or loading: everything below is then 0 */
	int32_t fighting;    /* 1 = a round is being fought right now (not the intro, a round's end or the result) */
	int32_t game_mode;   /* T7GHOST_MODE_* */
	int32_t battle_type; /* T7GHOST_BATTLE_* */
	int32_t stage;       /* the game's stage id */
	char stage_name[48]; /* "" when the mod has no name for the id */
	uint32_t frame;      /* the fight's frame counter */
	int32_t round;       /* 1 = the first round */
	int32_t time_left;   /* the round timer in FRAMES (60 = one second; 3600 at "Fight!" of a 60-second round) */
	T7GhostPlayer p[2];  /* [0] = player 1, [1] = player 2 */
} T7GhostFight;

/* ---- the fighters' hurt areas and attack lines (version 2; read-only; get_bodies, OFFLINE only) ----
 * Positions are in the same stage space as T7GhostPlayer.x / y / z (y = up), roughly millimetres.
 * Hurt areas: the 14 places where a fighter can be hit. Each is an upright cylinder (centre, radius, half-height) that
 * follows a bone; in T7 the half-height equals the radius, so they look like balls - the community's "hurtballs".
 * Their order: */
enum
{
	T7GHOST_HURT_L_ANKLE, T7GHOST_HURT_R_ANKLE, T7GHOST_HURT_L_HAND, T7GHOST_HURT_R_HAND, T7GHOST_HURT_L_KNEE,
	T7GHOST_HURT_R_KNEE, T7GHOST_HURT_L_ELBOW, T7GHOST_HURT_R_ELBOW, T7GHOST_HURT_NECK, T7GHOST_HURT_L_SHOULDER,
	T7GHOST_HURT_R_SHOULDER, T7GHOST_HURT_WAIST, T7GHOST_HURT_L_THIGH, T7GHOST_HURT_R_THIGH, T7GHOST_HURT_COUNT
};
typedef struct T7GhostHurt
{
	float x, y, z;     /* centre */
	float radius;      /* across (x / z) */
	float half_height; /* up and down (y) */
} T7GhostHurt;
/* Attacks: a T7 attack is not a sphere but a LINE between two body points (e.g. elbow -> fist), 1 or 2 per move,
 * that exists only on the move's active frames. The game counts a hit when such a line passes through one of the
 * opponent's hurt areas. get_bodies lists the lines of the last 16 game frames, newest first. */
typedef struct T7GhostAttack
{
	float a[3], b[3];  /* the two ends */
	int32_t age;       /* 0 = the newest frame, 1 = the frame before, ... 15 */
	int32_t touching;  /* 1 = on that frame the line passed through one of the opponent's hurt areas (the mod's own
	                      check, close to the game's; a block, an evade or a throw state still decides the result) */
} T7GhostAttack;
typedef struct T7GhostBody
{
	int32_t hurt_count;        /* T7GHOST_HURT_COUNT (14) */
	T7GhostHurt hurt[16];
	int32_t attack_count;      /* 0..8 */
	T7GhostAttack attack[8];
} T7GhostBody;
typedef struct T7GhostBodies
{
	uint32_t size;   /* SET THIS to sizeof(T7GhostBodies) before calling get_bodies */
	int32_t valid;   /* 1 = a fight is loaded and the player is offline; 0 = everything below is 0 */
	uint32_t frame;  /* the game frame these are from (counts up 60 times a second) */
	T7GhostBody p[2];
} T7GhostBodies;

typedef struct T7GhostHost T7GhostHost;
struct T7GhostHost
{
	uint32_t api;            /* the interface version the mod offers */
	uint32_t size;           /* sizeof(T7GhostHost) as the mod knows it: check it before using a newer field */
	const char *mod_version; /* e.g. "2.0" */

	/* a line in t7ghost\t7ghost.log, with the plugin's name in front (a few thousand lines per game start at most) */
	void (*log)(const T7GhostHost *host, const char *text);

	/* the plugin's own settings: its section of t7ghost\addons_settings.ini. set_* writes the file at once - call
	   it when a value CHANGED, not every frame. */
	int (*get_int)(const T7GhostHost *host, const char *key, int fallback);
	void (*set_int)(const T7GhostHost *host, const char *key, int value);
	float (*get_float)(const T7GhostHost *host, const char *key, float fallback);
	void (*set_float)(const T7GhostHost *host, const char *key, float value);
	/* copies the text (or `fallback`) into out, always 0-terminated; returns its length */
	int (*get_text)(const T7GhostHost *host, const char *key, const char *fallback, char *out, int out_size);
	void (*set_text)(const T7GhostHost *host, const char *key, const char *value);

	/* F1 widgets, in the plugin's part of F1 > Add-Ons > Plugins. ONLY inside `draw`. Those with a value return 1
	   in the frame the player changed it; ui_button returns 1 when it was pressed. */
	void (*ui_text)(const T7GhostHost *host, const char *text);
	int (*ui_checkbox)(const T7GhostHost *host, const char *label, int *value); /* *value: 0 or 1 */
	int (*ui_slider_int)(const T7GhostHost *host, const char *label, int *value, int min, int max);
	int (*ui_slider_float)(const T7GhostHost *host, const char *label, float *value, float min, float max);
	int (*ui_button)(const T7GhostHost *host, const char *label);
	int (*ui_combo)(const T7GhostHost *host, const char *label, int *index, const char *const *items, int count);

	/* the fight as of the last game frame, copied into *out (set out->size first). Returns 1 when a fight is
	   loaded, 0 otherwise. Works offline and online. May be called from any callback and any thread. */
	int (*get_fight)(const T7GhostHost *host, T7GhostFight *out);

	/* ---- version 2: check T7GHOST_HAS(host, <field>) before using these ---- */

	/* both fighters' hurt areas and recent attack lines, copied into *out (set out->size first). Returns 1 when a
	   fight is loaded and the player is OFFLINE, else 0 (online it always answers 0, whatever pack.txt says).
	   Inside `overlay` it matches the picture on the screen; elsewhere it is the newest game frame. Any thread. */
	int (*get_bodies)(const T7GhostHost *host, T7GhostBodies *out);
	/* a point of the stage (x, y, z as above) -> the screen: out[0] / out[1] = pixels from the top left,
	   out[2] = pixels per millimetre at that distance (a ball of radius r looks r * out[2] pixels big). Returns 0
	   when the point is behind the camera or no fight camera is known. It uses the fight camera (the rounds); intros
	   and win poses are filmed by other cameras. Inside `overlay` it matches the picture; any thread. */
	int (*world_to_screen)(const T7GhostHost *host, const float xyz[3], float out[3]);
	/* the screen size in pixels (as the draw_* functions count them) */
	void (*screen_size)(const T7GhostHost *host, float *width, float *height);
	/* drawing on the game screen - ONLY inside `overlay`. Pixels from the top left; colour = T7GHOST_RGBA(...).
	   Drawn over the fighters but under the game's HUD and menus (on top of everything when that layer is not
	   available). */
	void (*draw_line)(const T7GhostHost *host, float x1, float y1, float x2, float y2, uint32_t rgba, float thickness);
	void (*draw_circle)(const T7GhostHost *host, float x, float y, float radius, uint32_t rgba, float thickness); /* thickness <= 0: filled */
	void (*draw_text)(const T7GhostHost *host, float x, float y, const char *text, uint32_t rgba, float pixel_height);
};

typedef struct T7GhostAddon
{
	uint32_t api;  /* set this to T7GHOST_ADDON_API */
	uint32_t size; /* leave as it arrives */
	void *user;    /* yours: handed back as the argument of every callback */

	/* called every frame the plugin's part of the F1 menu is open (the game's render thread). Optional. */
	void (*draw)(void *user);

	/* called once per fight frame (60 a second while a fight is loaded), on the GAME's thread, after the mod has
	   read the fight for that frame. Keep it short. Not called in the menus. Optional. */
	void (*game_frame)(void *user);

	/* called about 30 times a second on the mod's own background thread, fight or not. Optional. */
	void (*tick)(void *user);

	/* version 2 - set it only when T7GHOST_HAS(addon, overlay): called every frame the game shows (the render
	   thread), F1 open or not; the draw_* functions work here. Online only for screen_only plugins. Keep it short.
	   Optional. */
	void (*overlay)(void *user);
} T7GhostAddon;

/* the one function a plugin exports */
#ifndef T7GHOST_ADDON_HOST /* (defined by T7 Single Player Expansion itself, which only calls it) */
#ifdef _WIN32
__declspec(dllexport)
#endif
int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon);
#endif

#ifdef __cplusplus
}
#endif

#endif /* T7GHOST_ADDON_H */
