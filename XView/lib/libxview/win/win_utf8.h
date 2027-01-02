/*
 * Private XIM input-context lifecycle for the opt-in UTF-8 input path
 * (XVIEW_UTF8). Not installed; only libxview sources include this.
 *
 * Adapted from the open-look project (upstream commit ae905ff). Public
 * XView structures (Event, Window, win_info) are untouched: the input
 * contexts live in a private list keyed by display and window id.
 */

#ifndef WIN_UTF8_H
#define WIN_UTF8_H

#include <stddef.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

/*
 * Filter an event through the input method (Compose sequences, dead keys,
 * input-method server events). Returns non-zero when the event was consumed
 * and must not be delivered to a window.
 */
int xv_utf8_filter(XEvent *event);

/*
 * Translate a key event into UTF-8 text, storing a NUL-terminated string in
 * *buffer and returning its length. *buffer is borrowed from the caller but
 * may be reallocated (with *capacity updated) when Xlib needs more room than
 * the caller supplied, so callers must pass the address of a pointer they no
 * longer rely on for its previous size.
 *
 * Without an input context this falls back to XLookupString and converts the
 * Latin-1 result to UTF-8, so high bytes are never passed on as if they were
 * already UTF-8. KeyRelease yields a keysym and an empty string.
 */
int xv_utf8_lookup(XKeyEvent *event, char **buffer, size_t *capacity,
                   KeySym *keysym, XComposeStatus *compose);

/*
 * Release the input context for a window (Window window == None releases
 * every window on that display), and all contexts plus the input method for
 * a display. Both must run before the display is closed.
 */
void xv_utf8_window_destroy(Display *display, Window window);
void xv_utf8_display_destroy(Display *display);

#endif /* WIN_UTF8_H */
