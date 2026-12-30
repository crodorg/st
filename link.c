/* See LICENSE for license details. */
#include <string.h>
#include <wctype.h>

#include "link.h"

typedef uint_least32_t Rune;

/* "www." is a URL without a scheme; st-open gets it with "http://" added. */
static const char *schemes[] = {
	"https://", "http://", "ftps://", "ftp://", "file://",
	"mailto:", "magnet:?", "www.", NULL
};

static int
isalnumr(Rune u)
{
	if (u < 128)
		return (u >= '0' && u <= '9') || ((u | 32) >= 'a' && (u | 32) <= 'z');
	return iswalnum(u);  /* Größe, ñ, CJK: yes. │, nerd-font glyphs: no */
}

static int
isasciialpha(Rune u)
{
	return u < 128 && (u | 32) >= 'a' && (u | 32) <= 'z';
}

static int
isdigitr(Rune u)
{
	return u >= '0' && u <= '9';
}

static int
inset(Rune u, const char *set)
{
	return u && u < 128 && strchr(set, u);
}

/* RFC 3986 characters, minus the ones prose wraps a URL in ("<>`{}|\^). */
int
linkchar(Rune u)
{
	return isalnumr(u) || inset(u, "-._~:/?#@!$&'*+,;=%()[]");
}

static int
pathchar(Rune u)
{
	return isalnumr(u) || inset(u, "-._~/+@%");
}

/* A URL starting at s[i]. The scheme is case-insensitive and must not follow
 * a letter or digit (no match inside "xhttp://"). Trailing sentence
 * punctuation and markdown emphasis are dropped, and so is a closing bracket
 * with no opener inside the URL: "(see https://x/y)" and "[a](https://x/y)"
 * give https://x/y, while .../Foo_(bar) keeps its ")". */
static int
urlat(const Rune *s, int n, int i, Link *l)
{
	const char *p = NULL;
	int k, e, plen = 0, depth;
	Rune c, o;

	if (i > 0 && isalnumr(s[i - 1]))
		return 0;
	for (k = 0; schemes[k]; k++) {
		p = schemes[k];
		for (plen = 0; p[plen] && i + plen < n; plen++) {
			c = s[i + plen];
			if (c >= 'A' && c <= 'Z')
				c |= 32;
			if (c != (unsigned char)p[plen])
				break;
		}
		if (!p[plen])
			break;
	}
	if (!schemes[k])
		return 0;
	l->www = !strcmp(p, "www.");
	if (l->www && i > 0 && inset(s[i - 1], "./-_@:"))
		return 0;

	for (e = i + plen; e < n && linkchar(s[e]); e++)
		;
	while (e > i + plen) {
		c = s[e - 1];
		if (inset(c, ".,;:!?'*")) {
			e--;
			continue;
		}
		if (c == ')' || c == ']') {
			o = c == ')' ? '(' : '[';
			for (depth = 0, k = i; k < e; k++)
				depth += (s[k] == o) - (s[k] == c);
			if (depth < 0) {
				e--;
				continue;
			}
		}
		break;
	}
	/* a host (or a path) must follow the scheme: a bare "https://" is not a URL */
	for (k = i + plen; k < e && !isalnumr(s[k]); k++)
		;
	if (k == e)
		return 0;
	l->b = i;
	l->e = e;
	l->type = LINK_URL;
	l->line = 0;
	return 1;
}

static int
number(const Rune *s, int n, int *k)
{
	int v = 0;

	for (; *k < n && isdigitr(s[*k]); (*k)++)
		if (v < 100000000)
			v = v * 10 + s[*k] - '0';
	return v;
}

/* A file path starting at s[i]: a word holding a "/" (src/x.c, ~/.profile,
 * /etc/fstab) or a name.ext with a short alphabetic ext (README.md,
 * main.c). It ends at ":" — a ":LINE[:COL]" after it is part of the link
 * (compiler and grep output), and so is Python's `"x.py", line N`. The
 * scanner only checks the shape; st-open checks that the file exists. */
static int
pathat(const Rune *s, int n, int i, Link *l)
{
	int j, k, dot, alpha = 0, slash = 0;
	static const char pyline[] = "\", line ";

	if (!pathchar(s[i]) || (i > 0 && pathchar(s[i - 1])))
		return 0;
	for (j = i; j < n && pathchar(s[j]); j++) {
		alpha |= isasciialpha(s[j]) || s[j] >= 128;
		slash |= s[j] == '/';
	}
	/* a sentence-ending dot is not part of the name: "see foo.c." */
	while (j - i > 1 && s[j - 1] == '.' && s[j - 2] != '.' && s[j - 2] != '/')
		j--;
	if (!alpha)
		return 0;  /* 1.2.3, 1/2 */
	if (!slash) {
		for (dot = j - 1; dot > i && s[dot] != '.'; dot--)
			;
		if (s[dot] != '.' || j - dot - 1 > 8 || dot + 1 >= j ||
		    !isasciialpha(s[dot + 1]))
			return 0;
		for (k = dot + 1; k < j; k++)
			if (!isalnumr(s[k]) || s[k] >= 128)
				return 0;
	}

	l->b = i;
	l->type = LINK_PATH;
	l->www = 0;
	l->line = 0;
	k = j;
	if (k + 1 < n && s[k] == ':' && isdigitr(s[k + 1])) {
		k++;
		l->line = number(s, n, &k);
		if (k + 1 < n && s[k] == ':' && isdigitr(s[k + 1])) {
			k++;
			number(s, n, &k);  /* the column: no editor here takes it */
		}
		l->e = k;
		return 1;
	}
	l->e = j;
	if (i > 0 && s[i - 1] == '"') {
		for (k = 0; pyline[k] && j + k < n && s[j + k] == (Rune)pyline[k]; k++)
			;
		if (!pyline[k] && j + k < n && isdigitr(s[j + k])) {
			k += j;
			l->line = number(s, n, &k);
		}
	}
	return 1;
}

/* The first link at or after s[from]. A URL wins over a path that starts at
 * the same place. */
int
nextlink(const Rune *s, int n, int from, Link *l)
{
	for (int i = from; i < n; i++)
		if (urlat(s, n, i, l) || pathat(s, n, i, l))
			return 1;
	return 0;
}
