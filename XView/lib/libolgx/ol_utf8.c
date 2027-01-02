#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)ol_utf8.c 1.1 27/01/01";
#endif
#endif

/*
 * Module:	ol_utf8.c
 *
 * Description:
 *
 * Opt-in UTF-8 support for XView/OLGX text handling: decoding, grapheme
 * aware cursor stepping, and XFontSet based metrics and drawing.
 *
 * Adapted from the open-look project (upstream commit ae905ff) for the
 * Imake build. Nothing here is public: no exported symbol used by existing
 * clients changes, and no structure layout changes. With XVIEW_UTF8
 * unset, ol_utf8_enabled() is 0 and no caller takes a UTF-8 path, so the
 * behaviour of every existing application is unchanged.
 *
 * See ol_utf8.h for the two deliberate deviations from upstream: failure
 * is reported instead of a zero width or a silent no-draw, and the Unicode
 * fallback font pattern can be overridden.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <langinfo.h>

#include <X11/Xlib.h>
#include <X11/Xatom.h>

#include "ol_utf8.h"

/* Longest composed fontset pattern: core font name plus fallback. */
#define OL_UTF8_PATTERN_MAX 2048

/* Cached enabled state: -1 unknown, 0 off, 1 on. */
static int	ol_utf8_on = -1;

/*
 * One fontset per (display, core font) pair. Xlib needs the fontsets
 * released before the display is closed, so callers must use
 * ol_utf8_forget_font() when a font goes away and ol_utf8_close() when a
 * display goes away.
 */
typedef struct ol_utf8_font_entry {
    Display		*display;
    Font		font;
    XFontSet		set;
    struct ol_utf8_font_entry *next;
} Ol_utf8_font_entry;

static Ol_utf8_font_entry *ol_utf8_fonts;

/*
 * European combining accents. Deliberately not a full Unicode
 * grapheme-break implementation (no emoji ZWJ sequences, no Indic
 * conjuncts); it covers the accents XView users actually compose.
 */
static int
ol_utf8_combining(unsigned long codepoint)
{
    return (codepoint >= 0x300 && codepoint <= 0x36f) ||
	(codepoint >= 0x1ab0 && codepoint <= 0x1aff) ||
	(codepoint >= 0x1dc0 && codepoint <= 0x1dff) ||
	(codepoint >= 0xfe20 && codepoint <= 0xfe2f);
}

int
ol_utf8_enabled(void)
{
    const char *value;

    if (ol_utf8_on < 0) {
	value = getenv(OL_UTF8_ENV_ENABLE);
	ol_utf8_on = (value != NULL && strcmp(value, "1") == 0);
    }
    return ol_utf8_on;
}

int
ol_utf8_init(void)
{
    if (!ol_utf8_enabled()) {
	return 0;
    }

    /*
     * Only character handling may change: numeric, monetary and time
     * parsing must keep seeing the locale the application chose. Respect a
     * UTF-8 locale the application already selected, then try the
     * environment, then the always-present C.UTF-8.
     */
    if (strcmp(nl_langinfo(CODESET), "UTF-8") != 0) {
	(void) setlocale(LC_CTYPE, "");
	if (strcmp(nl_langinfo(CODESET), "UTF-8") != 0) {
	    (void) setlocale(LC_CTYPE, "C.UTF-8");
	}
    }

    if (strcmp(nl_langinfo(CODESET), "UTF-8") != 0 || !XSupportsLocale()) {
	(void) fprintf(stderr,
		       "XView: UTF-8 locale unavailable; using legacy text\n");
	ol_utf8_on = 0;
    }
    return ol_utf8_on;
}

int
ol_utf8_decode(const char *text, size_t len, unsigned long *codepoint)
{
    const unsigned char *p = (const unsigned char *) text;
    unsigned long value;
    int n, i;

    if (!len) {
	return 0;
    }
    if (p[0] < 0x80) {
	*codepoint = p[0];
	return 1;
    }
    /* 0xc0 and 0xc1 are only ever overlong encodings of ASCII. */
    if (p[0] >= 0xc2 && p[0] <= 0xdf) {
	n = 2;
	value = p[0] & 31;
    } else if (p[0] >= 0xe0 && p[0] <= 0xef) {
	n = 3;
	value = p[0] & 15;
    } else if (p[0] >= 0xf0 && p[0] <= 0xf4) {
	n = 4;
	value = p[0] & 7;
    } else {
	return 0;
    }
    if (len < (size_t) n) {
	return 0;
    }
    for (i = 1; i < n; i++) {
	if ((p[i] & 0xc0) != 0x80) {
	    return 0;
	}
	value = (value << 6) | (p[i] & 63);
    }
    /* Reject overlong forms, surrogates and anything past U+10FFFF. */
    if ((n == 3 && value < 0x800) || (n == 4 && value < 0x10000) ||
	(value >= 0xd800 && value <= 0xdfff) || value > 0x10ffff) {
	return 0;
    }
    *codepoint = value;
    return n;
}

size_t
ol_utf8_prefix(const char *text, size_t len)
{
    size_t pos = 0;
    unsigned long codepoint;
    int n;

    while (pos < len && (n = ol_utf8_decode(text + pos, len - pos,
					   &codepoint)) > 0) {
	pos += n;
    }
    return pos;
}

int
ol_utf8_valid(const char *text, size_t len)
{
    return ol_utf8_prefix(text, len) == len;
}

int
ol_utf8_next(const char *text, int pos)
{
    size_t len = strlen(text);
    unsigned long codepoint;
    int n;

    if (pos < 0) {
	pos = 0;
    }
    if ((size_t) pos >= len) {
	return (int) len;
    }
    n = ol_utf8_decode(text + pos, len - pos, &codepoint);
    pos += n > 0 ? n : 1;
    /* A combining accent is part of the cluster we just stepped over. */
    while ((size_t) pos < len &&
	   (n = ol_utf8_decode(text + pos, len - pos, &codepoint)) > 0 &&
	   ol_utf8_combining(codepoint)) {
	pos += n;
    }
    return pos;
}

int
ol_utf8_floor(const char *text, int pos)
{
    int i = 0, next;

    while (text[i] && (next = ol_utf8_next(text, i)) <= pos) {
	i = next;
    }
    return i;
}

int
ol_utf8_prev(const char *text, int pos)
{
    return ol_utf8_floor(text, pos > 0 ? pos - 1 : 0);
}

/*
 * The fontset for a core font, or NULL when none can be built. A failed
 * attempt is cached as NULL so a host without any ISO10646 core font does
 * not retry on every string.
 */
static XFontSet
ol_utf8_font_set(Display *display, Font font)
{
    Ol_utf8_font_entry *entry;
    XFontStruct *core;
    unsigned long atom;
    char *name, *def, **missing;
    char pattern[OL_UTF8_PATTERN_MAX];
    const char *fallback;
    int count;

    if (!display || !font) {
	return (XFontSet) NULL;
    }
    for (entry = ol_utf8_fonts; entry; entry = entry->next) {
	if (entry->display == display && entry->font == font) {
	    return entry->set;
	}
    }
    entry = (Ol_utf8_font_entry *) calloc(1, sizeof(Ol_utf8_font_entry));
    if (!entry) {
	return (XFontSet) NULL;
    }

    /*
     * The caller's own core font stays first so Latin-1 text keeps its
     * current appearance; the Unicode pattern only supplies glyphs the
     * core font lacks.
     */
    name = (char *) NULL;
    core = XQueryFont(display, font);
    if (core && XGetFontProperty(core, XA_FONT, &atom)) {
	name = XGetAtomName(display, atom);
    }
    fallback = getenv(OL_UTF8_ENV_FONT);
    if (!fallback || !*fallback) {
	fallback = OL_UTF8_DEFAULT_FONT;
    }
    (void) snprintf(pattern, sizeof(pattern), "%s,%s",
		    name ? name : "fixed", fallback);

    entry->set = XCreateFontSet(display, pattern, &missing, &count, &def);
    if (count > 0) {
	XFreeStringList(missing);
    }
    if (name) {
	XFree(name);
    }
    if (core) {
	XFreeFontInfo(NULL, core, 1);
    }
    entry->display = display;
    entry->font = font;
    entry->next = ol_utf8_fonts;
    ol_utf8_fonts = entry;
    return entry->set;
}

int
ol_utf8_width(Display *display, Font font, const char *text, int len)
{
    XFontSet set;

    if (len <= 0) {
	return 0;
    }
    /*
     * XFontSet metrics depend on the process locale: measuring UTF-8 text
     * under a non-UTF-8 LC_CTYPE gives wrong widths. Report unavailable so
     * the caller uses the core path instead of a wrong number.
     */
    if (!ol_utf8_enabled()) {
	return OL_UTF8_UNAVAILABLE;
    }
    set = ol_utf8_font_set(display, font);
    if (!set || !ol_utf8_valid(text, (size_t) len)) {
	return OL_UTF8_UNAVAILABLE;
    }
    return Xutf8TextEscapement(set, text, len);
}

int
ol_utf8_draw(Display *display, Drawable drawable, Font font, GC gc,
             int x, int y, const char *text, int len)
{
    XFontSet set;

    if (len <= 0) {
	return 1;
    }
    if (!ol_utf8_enabled()) {
	return 0;
    }
    set = ol_utf8_font_set(display, font);
    if (!set || !ol_utf8_valid(text, (size_t) len)) {
	return 0;
    }
    Xutf8DrawString(display, drawable, set, gc, x, y, text, len);
    return 1;
}

int
ol_utf8_extents(Display *display, Font font, const char *text, int len,
                XRectangle *logical)
{
    XFontSet set;
    XRectangle ink;

    if (len <= 0 || !logical) {
	return 0;
    }
    if (!ol_utf8_enabled()) {
	return 0;
    }
    set = ol_utf8_font_set(display, font);
    if (!set || !ol_utf8_valid(text, (size_t) len)) {
	return 0;
    }
    Xutf8TextExtents(set, text, len, &ink, logical);
    return 1;
}

void
ol_utf8_forget_font(Display *display, Font font)
{
    Ol_utf8_font_entry **link = &ol_utf8_fonts, *entry;

    while ((entry = *link) != NULL) {
	if (!display || entry->display != display ||
	    (font && entry->font != font)) {
	    link = &entry->next;
	    continue;
	}
	*link = entry->next;
	if (entry->set) {
	    XFreeFontSet(display, entry->set);
	}
	free((char *) entry);
    }
}

void
ol_utf8_close(Display *display)
{
    ol_utf8_forget_font(display, (Font) 0);
}
