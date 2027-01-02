/*
 * Private opt-in UTF-8 helpers for libolgx / libxview.
 *
 * No public XView or OLGX symbol, header or structure layout changes: this
 * header is private to the build and is never installed.  libxview therefore
 * reaches it by relative path ("../../libolgx/ol_utf8.h"): this Imake has no
 * per-directory include variable, <xview_private/...> resolves only from the
 * installed headers, so a newly added private header would break any tree
 * that has not installed it yet, and the alternative this tree uses today
 * for cross-library calls is no declaration at all.
 *
 * The whole layer is gated on XVIEW_UTF8=1 (see ol_utf8_enabled()). With
 * the switch off -- or when the process cannot obtain a UTF-8 LC_CTYPE --
 * every helper reports itself unavailable so callers keep the original
 * Latin-1 code paths, unchanged.
 *
 * Adapted from the open-look project (upstream commit ae905ff) for the
 * Imake build. Two deliberate deviations from upstream, both to protect
 * existing behaviour:
 *
 * 1. The metrics and drawing helpers report failure (OL_UTF8_UNAVAILABLE /
 *    0) instead of returning 0 width or drawing nothing. Upstream returns
 *    zero on both "empty text" and "no usable fontset", which makes
 *    callers silently render nothing at all on a host without an ISO10646
 *    core font. Callers must fall back to the core text path whenever
 *    these report unavailable.
 * 2. The Unicode fallback font pattern is not hardcoded: it can be
 *    overridden with XVIEW_UTF8_FONT for sites whose core font path
 *    differs (see ol_utf8_font_pattern()).
 */

#ifndef OL_UTF8_H
#define OL_UTF8_H

#include <stddef.h>
#include <X11/Xlib.h>

/*
 * A width helper cannot use 0 for "unavailable": 0 is also a legitimate
 * width for empty text. Callers treat OL_UTF8_UNAVAILABLE as "use the
 * original Latin-1 path".
 */
#define OL_UTF8_UNAVAILABLE (-1)

/*
 * Environment switches (read once, then cached).
 *   XVIEW_UTF8       set to "1" to enable UTF-8 text handling
 *   XVIEW_UTF8_FONT  optional fallback font pattern for the fontset
 */
#define OL_UTF8_ENV_ENABLE    "XVIEW_UTF8"
#define OL_UTF8_ENV_FONT      "XVIEW_UTF8_FONT"
#define OL_UTF8_DEFAULT_FONT  "-misc-fixed-medium-r-normal--13-*-*-*-*-*-iso10646-1"

/* 1 when UTF-8 handling is enabled and usable, 0 otherwise. */
int ol_utf8_enabled(void);

/*
 * Enable UTF-8 handling for the process, adjusting LC_CTYPE only (numeric
 * and time formatting must keep the locale the application chose). Returns
 * ol_utf8_enabled() after the call; disables itself when the locale or
 * Xlib cannot do UTF-8. Safe to call more than once.
 */
int ol_utf8_init(void);

/*
 * Decode one UTF-8 sequence from text[0..len-1]. Returns its length in
 * bytes and stores the code point, or 0 when the sequence is truncated,
 * overlong, a surrogate, or above U+10FFFF.
 */
int ol_utf8_decode(const char *text, size_t len, unsigned long *codepoint);

/* 1 when text[0..len-1] is entirely valid UTF-8. */
int ol_utf8_valid(const char *text, size_t len);

/* Byte offset just past the last valid UTF-8 sequence in text[0..len-1]. */
size_t ol_utf8_prefix(const char *text, size_t len);

/*
 * Grapheme-aware byte stepping. A combining accent travels with its base
 * character, so a cursor never lands inside a cluster. ol_utf8_floor() maps
 * any offset down to the start of the cluster containing it.
 */
int ol_utf8_next(const char *text, int pos);
int ol_utf8_prev(const char *text, int pos);
int ol_utf8_floor(const char *text, int pos);

/*
 * Text metrics and drawing through an XFontSet built from `font' plus the
 * Unicode fallback pattern. Cached per display and font, released by
 * ol_utf8_forget_font()/ol_utf8_close() before the display is closed.
 *
 * All three report "unavailable" whenever UTF-8 handling is off (switch
 * unset, or no UTF-8 locale), because fontset metrics are only meaningful
 * under a UTF-8 LC_CTYPE. Callers therefore keep their core text path.
 *
 * ol_utf8_width()  escapement, or OL_UTF8_UNAVAILABLE (fall back to
 *                  XTextWidth); len <= 0 yields 0.
 * ol_utf8_draw()   1 when the text was drawn, 0 when the caller must draw
 *                  it with the core text path.
 * ol_utf8_extents() 1 when *logical was filled, 0 when unavailable.
 * The text is borrowed for the duration of each call only.
 */
int ol_utf8_width(Display *display, Font font, const char *text, int len);
int ol_utf8_draw(Display *display, Drawable drawable, Font font, GC gc,
                 int x, int y, const char *text, int len);
int ol_utf8_extents(Display *display, Font font, const char *text, int len,
                    XRectangle *logical);

/* Drop cached fontsets for one font, or for a whole display. */
void ol_utf8_forget_font(Display *display, Font font);
void ol_utf8_close(Display *display);

#endif /* OL_UTF8_H */
