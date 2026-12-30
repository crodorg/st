/* See LICENSE for license details. */

/*
 * Link scanner: finds URLs and file paths in a run of screen text. Pure
 * functions over a rune array (no terminal state), so the rules are unit
 * tested on their own.
 */

#include <stdint.h>

enum { LINK_NONE, LINK_URL, LINK_PATH, LINK_HLINK };

typedef struct {
	int b, e;  /* [b, e) in the rune array */
	int type;  /* LINK_URL or LINK_PATH */
	int line;  /* LINK_PATH: line number after the path, 0 = none */
	int www;   /* LINK_URL: starts with "www.", no scheme */
} Link;

int linkchar(uint_least32_t u);
int nextlink(const uint_least32_t *s, int n, int from, Link *l);
