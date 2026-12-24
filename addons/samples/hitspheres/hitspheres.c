/* T7 Single Player Expansion - sample plugin "Hitspheres" (interface 2): draws the fighters' hurt areas ("hurtballs") and attack
 * lines on the game screen, with a switch for each player.
 * Shows the version-2 parts of the interface: the overlay callback, get_bodies, world_to_screen and the draw_* functions.
 *
 * Build (Visual Studio's "x64 Native Tools Command Prompt", in the folder with this file and t7ghost_addon.h):
 *     cl /nologo /O2 /MT /LD hitspheres.c /Fe:hitspheres.dll
 * Install: a folder in  TEKKEN 7\TekkenGame\Binaries\Win64\t7ghost\!ADD-ONs\  with hitspheres.dll and pack.txt.
 * Offline only: its pack.txt does NOT say screen_only, so T7 Single Player Expansion does not call it online (and get_bodies answers
 * nothing online anyway).
 *
 * What it draws
 *   - Hurt areas: the 14 places where a fighter can be hit, each a see-through ball at its real size (blue = player 1,
 *     red = player 2), drawn far to near so overlaps look right.
 *   - Attacks: a T7 attack is a LINE between two body points, active for a few frames. It is drawn as a thick bright yellow
 *     line with a ball at each end on the active frames and fades out over 10 frames; it turns near-white where it passes
 *     through one of the opponent's hurt areas on that frame.
 */
#include <string.h>
#include "t7ghost_addon.h"

static const T7GhostHost *H;
static int g_show[2];          /* "Show P1" / "Show P2" (off until the player ticks them) */
static int g_outlines = 1;
static float g_opacity = 0.6f; /* 0.1 .. 1 */

#define FADE_FRAMES 10

typedef struct Ball { float x, y, r, ppm; int side; } Ball;

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int alpha(float a) { return clampi((int)(a * 255.0f + 0.5f), 0, 255); }

static void draw_balls(const T7GhostBodies *b, float k)
{
	Ball balls[2 * T7GHOST_HURT_COUNT];
	int n = 0, i, j, s;
	for (s = 0; s < 2; ++s)
	{
		if (!g_show[s])
			continue;
		for (i = 0; i < b->p[s].hurt_count && i < 16; ++i)
		{
			const T7GhostHurt *h = &b->p[s].hurt[i];
			float c[3], o[3];
			c[0] = h->x, c[1] = h->y, c[2] = h->z;
			if (h->radius <= 0 || !H->world_to_screen(H, c, o) || n >= 2 * T7GHOST_HURT_COUNT)
				continue;
			balls[n].x = o[0], balls[n].y = o[1], balls[n].r = h->radius * o[2], balls[n].ppm = o[2], balls[n].side = s;
			++n;
		}
	}
	/* far first (fewer pixels per millimetre = farther away) */
	for (i = 1; i < n; ++i)
		for (j = i; j > 0 && balls[j].ppm < balls[j - 1].ppm; --j)
		{
			Ball t = balls[j];
			balls[j] = balls[j - 1], balls[j - 1] = t;
		}
	for (i = 0; i < n; ++i)
	{
		const Ball *q = &balls[i];
		const int r = q->side ? 255 : 60, g = q->side ? 70 : 140, bl = q->side ? 70 : 255;
		H->draw_circle(H, q->x, q->y, q->r, T7GHOST_RGBA(r, g, bl, alpha(g_opacity * 0.30f)), 0);
		/* a soft highlight up and to the left, so it reads as a ball */
		H->draw_circle(H, q->x - q->r * 0.30f, q->y - q->r * 0.32f, q->r * 0.42f, T7GHOST_RGBA(255, 255, 255, alpha(g_opacity * 0.16f)), 0);
		if (g_outlines)
			H->draw_circle(H, q->x, q->y, q->r, T7GHOST_RGBA(r, g, bl, alpha(g_opacity * 0.85f)), 1.5f * k);
	}
}

static void draw_attacks(const T7GhostBodies *b, float k)
{
	int s, i;
	for (s = 0; s < 2; ++s)
	{
		if (!g_show[s])
			continue;
		/* oldest first, so the newest line is drawn on top */
		for (i = b->p[s].attack_count - 1; i >= 0; --i)
		{
			const T7GhostAttack *a = &b->p[s].attack[i];
			float pa[3], pb[3];
			float fade, th, end;
			int al, r, g, bl;
			if (a->age > FADE_FRAMES || !H->world_to_screen(H, a->a, pa) || !H->world_to_screen(H, a->b, pb))
				continue;
			/* author 2026-12-24: thicker and a brighter yellow - full strength whatever the Opacity slider says (it is for the balls) */
			fade = 1.0f - (float)a->age / (FADE_FRAMES + 1);
			al = alpha(fade);
			r = 255, g = a->touching ? 255 : 238, bl = a->touching ? 215 : 0; /* pure bright yellow; near-white where it touches */
			th = (a->age == 0 ? 9.0f : 7.0f) * k;
			end = (a->age == 0 ? 10.0f : 8.0f) * k;
			H->draw_line(H, pa[0], pa[1], pb[0], pb[1], T7GHOST_RGBA(0, 0, 0, al / 2), th + 3.0f * k); /* dark edge */
			H->draw_line(H, pa[0], pa[1], pb[0], pb[1], T7GHOST_RGBA(r, g, bl, al), th);
			H->draw_circle(H, pa[0], pa[1], end, T7GHOST_RGBA(r, g, bl, al), 0);
			H->draw_circle(H, pb[0], pb[1], end, T7GHOST_RGBA(r, g, bl, al), 0);
		}
	}
}

/* every frame the game shows (the render thread): draw */
static void overlay(void *user)
{
	T7GhostFight f;
	T7GhostBodies b;
	float w = 0, h = 0;
	(void)user;
	if (!g_show[0] && !g_show[1])
		return;
	memset(&f, 0, sizeof f);
	f.size = sizeof f;
	if (!H->get_fight(H, &f) || !f.fighting) /* rounds only: intros and win poses use other cameras */
		return;
	memset(&b, 0, sizeof b);
	b.size = sizeof b;
	if (!H->get_bodies(H, &b))
		return;
	H->screen_size(H, &w, &h);
	if (h < 16)
		return;
	draw_balls(&b, h / 1080.0f);
	draw_attacks(&b, h / 1080.0f);
}

/* the F1 menu, while this plugin's part is open */
static void draw(void *user)
{
	(void)user;
	if (H->ui_checkbox(H, "Show P1", &g_show[0]))
		H->set_int(H, "show_p1", g_show[0]);
	if (H->ui_checkbox(H, "Show P2", &g_show[1]))
		H->set_int(H, "show_p2", g_show[1]);
	if (H->ui_slider_float(H, "Opacity", &g_opacity, 0.1f, 1.0f))
		H->set_float(H, "opacity", g_opacity);
	if (H->ui_checkbox(H, "Outlines", &g_outlines))
		H->set_int(H, "outlines", g_outlines);
	H->ui_text(H, "Blue / red balls = where player 1 / player 2 can be hit. Yellow lines = attacks on their active frames "
		"(they fade out afterwards); near-white where they pass through the opponent's hurt areas. Drawn during rounds, offline only.");
}

int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	H = host;
	if (host->api < 2 || !T7GHOST_HAS(host, draw_text) || !T7GHOST_HAS(addon, overlay))
	{
		host->log(host, "needs T7 Single Player Expansion's plugin interface 2 (v2.0 or newer)");
		return 0;
	}
	g_show[0] = host->get_int(host, "show_p1", 0) != 0;
	g_show[1] = host->get_int(host, "show_p2", 0) != 0;
	g_outlines = host->get_int(host, "outlines", 1) != 0;
	g_opacity = host->get_float(host, "opacity", 0.6f);
	if (!(g_opacity >= 0.1f && g_opacity <= 1.0f))
		g_opacity = 0.6f;
	addon->api = T7GHOST_ADDON_API;
	addon->draw = draw;
	addon->overlay = overlay;
	return 1;
}
