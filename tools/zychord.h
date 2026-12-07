/* MENU+START, the way out of anything (tools/zyhome.c): the chord, apart
 * from the device, so tools/zyhome-check.c can drive it with made-up times.
 *
 * Both held together for ZYCHORD_HOLD_MS, in either order, fires once. It
 * fires again only after both are let go: a hand still on the buttons while
 * the home comes back is not a second press.
 *
 * WHERE THERE IS NO FN KEY (the R36H on the R36S build): SELECT alone held
 * zychord.select_ms is MENU, held (zychord_select_hold), so SELECT then
 * START is the chord there. A button pressed under SELECT before the hold -
 * START, an unlock's pair - makes it no MENU, so a lock's SELECT+START never
 * goes home; the hold is won by holding SELECT on its own first. */
#ifndef ZYCHORD_H
#define ZYCHORD_H

#include <stdbool.h>

#include "../src/device/devinput.h"

#define ZYCHORD_HOLD_MS 1000

/* Which of the chord's buttons a key code is on a handheld, by its input
 * table (src/device/<id>_input.h): the codes it maps to IN_MENU, IN_START
 * and IN_SELECT, whatever they are there */
typedef enum { ZC_NONE, ZC_MENU, ZC_START, ZC_SELECT } zychord_btn;

static inline zychord_btn zychord_btn_of(const dev_input *in, int code)
{
	switch (dev_button_of_code(in, code)) {
	case IN_MENU:   return ZC_MENU;
	case IN_START:  return ZC_START;
	case IN_SELECT: return ZC_SELECT;
	default:        return ZC_NONE;
	}
}

typedef struct {
	bool menu;                 /* held MENU: a key's, or SELECT's hold */
	bool start;                /* START down now */
	bool menu_key;             /* a real MENU key is down */
	bool select;               /* SELECT is down */
	long select_since;         /* when SELECT went down */
	bool select_alone;         /* nothing came under SELECT since */
	bool select_menu;          /* SELECT's hold is MENU now */
	long select_ms;            /* SELECT alone this long is MENU; 0 off */
	long since;                /* when MENU and START went down, or -1 */
	bool fired;                /* until both are up again */
} zychord;

static inline void zychord_init(zychord *c)
{
	c->menu = c->start = c->menu_key = c->select = false;
	c->select_since = 0;
	c->select_alone = c->select_menu = false;
	c->select_ms = 0;
	c->since = -1;
	c->fired = false;
}

/* SELECT alone held `ms` is MENU where the handheld has no FN key: the R36H
 * on the R36S build (src/platform.c, tools/pkkeys.c), the hold's length.
 * 0 or less leaves SELECT a button of its own, as on every other handheld. */
static inline void zychord_select_hold(zychord *c, long ms)
{
	c->select_ms = ms > 0 ? ms : 0;
}

/* Whether SELECT alone has reached its hold: then it is MENU, held */
static inline void zychord_arm(zychord *c, long now)
{
	if (c->select_ms <= 0 || !c->select || !c->select_alone || c->select_menu)
		return;
	if (now - c->select_since < c->select_ms) return;
	c->select_menu = true;
	c->menu = true;
}

/* One button changed: MENU (is_menu) or START, down or up, at `now` */
static inline void zychord_key(zychord *c, bool is_menu, bool down, long now)
{
	zychord_arm(c, now);
	if (is_menu) {
		c->menu_key = down;
	} else {
		/* START under a SELECT not yet MENU: no MENU for this hold
		 * (an unlock's SELECT+START, a tap) */
		if (down && c->select && !c->select_menu) c->select_alone = false;
		c->start = down;
	}
	c->menu = c->menu_key || c->select_menu;
	if (c->menu && c->start) {
		if (c->since < 0) c->since = now;
	} else {
		c->since = -1;
		if (!c->menu && !c->start) c->fired = false;
	}
}

/* SELECT went down or up at `now`, where the handheld has no FN key */
static inline void zychord_select(zychord *c, bool down, long now)
{
	if (down) {
		if (!c->select) {
			c->select = true;
			c->select_since = now;
			c->select_alone = !c->start;
		}
		return;
	}
	if (!c->select) return;
	c->select = false;
	c->select_alone = false;
	c->select_menu = false;
	c->menu = c->menu_key;
	if (!(c->menu && c->start)) {
		c->since = -1;
		if (!c->menu && !c->start) c->fired = false;
	}
}

/* Whether the chord fires at `now`: true once per hold */
static inline bool zychord_due(zychord *c, long now)
{
	zychord_arm(c, now);
	if (c->fired || c->since < 0 || now - c->since < ZYCHORD_HOLD_MS) return false;
	c->fired = true;
	return true;
}

/* How long a poll may sleep before the chord can be due, or SELECT's hold
 * can make it so: -1 for no limit */
static inline int zychord_wait(const zychord *c, long now)
{
	long left, w = -1;

	if (!c->fired && c->since >= 0) {
		left = ZYCHORD_HOLD_MS - (now - c->since);
		w = left < 0 ? 0 : left;
	}
	if (c->select_ms > 0 && c->select && c->select_alone && !c->select_menu) {
		left = c->select_ms - (now - c->select_since);
		if (left < 0) left = 0;
		if (w < 0 || left < w) w = left;
	}
	return w < 0 ? -1 : (int)w;
}

#endif
