#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)win_utf8.c 1.1 27/01/01";
#endif
#endif

/*
 * Module:	win_utf8.c
 *
 * Description:
 *
 * Input-method handling for the opt-in UTF-8 key path (XVIEW_UTF8): one
 * XIM per display and one XIC per window, kept in private lists so that no
 * public XView structure changes. Compose sequences, dead keys and
 * input-method server events all go through here before XView looks at the
 * event.
 *
 * Adapted from the open-look project (upstream commit ae905ff). Contexts are
 * released with their window and with their display, always before
 * XCloseDisplay(), and never twice.
 */

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "win_utf8.h"
#include "../../libolgx/ol_utf8.h"

/* Key text buffer used when no input context is available. */
#define XV_UTF8_LATIN_MAX 64

typedef struct xv_utf8_display_entry {
    Display			*display;
    XIM				im;
    struct xv_utf8_display_entry *next;
} Xv_utf8_display_entry;

typedef struct xv_utf8_window_entry {
    Display			*display;
    Window			window;
    XIC				ic;
    struct xv_utf8_window_entry	*next;
} Xv_utf8_window_entry;

static Xv_utf8_display_entry *xv_utf8_displays;
static Xv_utf8_window_entry  *xv_utf8_windows;

/*
 * Xlib destroys the input contexts of an input method when that method goes
 * away. Mark our contexts dead here so a later window teardown does not
 * destroy them a second time.
 */
static void
xv_utf8_im_destroyed(XIM im, XPointer client, XPointer call)
{
    Xv_utf8_display_entry *dpy_entry = (Xv_utf8_display_entry *) client;
    Xv_utf8_window_entry  *win_entry;

    (void) im;
    (void) call;

    dpy_entry->im = (XIM) NULL;
    for (win_entry = xv_utf8_windows; win_entry;
	 win_entry = win_entry->next) {
	if (win_entry->display == dpy_entry->display) {
	    win_entry->ic = (XIC) NULL;
	}
    }
}

/*
 * The input context for a window, creating the display's input method and
 * the context on first use. Returns NULL when the display has no usable
 * input method; that is cached with the display entry so we do not retry on
 * every keystroke.
 */
static XIC
xv_utf8_input_context(Display *display, Window window)
{
    Xv_utf8_display_entry *dpy_entry;
    Xv_utf8_window_entry  *win_entry;

    if (!display) {
	return (XIC) NULL;
    }

    for (win_entry = xv_utf8_windows; win_entry;
	 win_entry = win_entry->next) {
	if (win_entry->display == display && win_entry->window == window) {
	    return win_entry->ic;
	}
    }

    for (dpy_entry = xv_utf8_displays; dpy_entry;
	 dpy_entry = dpy_entry->next) {
	if (dpy_entry->display == display) {
	    break;
	}
    }

    if (!dpy_entry) {
	dpy_entry = (Xv_utf8_display_entry *)
	    calloc(1, sizeof(Xv_utf8_display_entry));
	if (!dpy_entry) {
	    return (XIC) NULL;
	}
	dpy_entry->display = display;
	/*
	 * Use the modifiers the user or XENVIRONMENT asked for. Without an
	 * external input-method server, "@im=none" still gives us the
	 * built-in Compose and dead-key handling.
	 */
	(void) XSetLocaleModifiers("");
	dpy_entry->im = XOpenIM(display, NULL, NULL, NULL);
	if (!dpy_entry->im) {
	    (void) XSetLocaleModifiers("@im=none");
	    dpy_entry->im = XOpenIM(display, NULL, NULL, NULL);
	}
	if (dpy_entry->im) {
	    XIMCallback callback;

	    callback.client_data = (XPointer) dpy_entry;
	    callback.callback = xv_utf8_im_destroyed;
	    (void) XSetIMValues(dpy_entry->im, XNDestroyCallback, &callback,
				(char *) NULL);
	}
	dpy_entry->next = xv_utf8_displays;
	xv_utf8_displays = dpy_entry;
    }

    if (!dpy_entry->im) {
	return (XIC) NULL;
    }

    win_entry = (Xv_utf8_window_entry *)
	calloc(1, sizeof(Xv_utf8_window_entry));
    if (!win_entry) {
	return (XIC) NULL;
    }
    win_entry->display = display;
    win_entry->window = window;
    /*
     * XView draws and edits its own text, so the input method only has to
     * hand back completed characters: no preedit area of its own.
     */
    win_entry->ic = XCreateIC(dpy_entry->im,
			      XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
			      XNClientWindow, window,
			      XNFocusWindow, window,
			      (char *) NULL);
    win_entry->next = xv_utf8_windows;
    xv_utf8_windows = win_entry;
    return win_entry->ic;
}

int
xv_utf8_filter(XEvent *event)
{
    XIC ic;

    if (!event || !ol_utf8_enabled()) {
	return 0;
    }

    if (event->type == KeyPress || event->type == FocusIn ||
	event->type == FocusOut) {
	ic = xv_utf8_input_context(event->xany.display, event->xany.window);
	if (ic) {
	    if (event->type == FocusOut) {
		(void) XUnsetICFocus(ic);
	    } else {
		(void) XSetICFocus(ic);
	    }
	}
    }

    return XFilterEvent(event, (Window) 0) ? 1 : 0;
}

int
xv_utf8_lookup(XKeyEvent *event, char **buffer, size_t *capacity,
               KeySym *keysym, XComposeStatus *compose)
{
    XIC ic;
    Status status;
    int len;

    if (!event || !buffer || !*buffer || !capacity || !keysym) {
	return 0;
    }

    *keysym = NoSymbol;
    (*buffer)[0] = '\0';

    ic = xv_utf8_input_context(event->display, event->window);

    if (ic && event->type == KeyPress) {
	len = Xutf8LookupString(ic, event, *buffer, (int) *capacity - 1,
				keysym, &status);
	if (status == XBufferOverflow) {
	    char *larger;

	    if (len < 0 || len == INT_MAX) {
		return 0;
	    }
	    larger = (char *) realloc(*buffer, (size_t) len + 1);
	    if (!larger) {
		return 0;
	    }
	    *buffer = larger;
	    *capacity = (size_t) len + 1;
	    len = Xutf8LookupString(ic, event, *buffer, len, keysym, &status);
	}
	if (status != XLookupChars && status != XLookupBoth) {
	    len = 0;
	}
	/* Never hand a caller truncated or invalid UTF-8. */
	if (len < 0 || !ol_utf8_valid(*buffer, (size_t) len)) {
	    len = 0;
	}
    } else {
	/*
	 * No input context: XLookupString returns Latin-1, so encode each
	 * high byte as a two-byte UTF-8 sequence rather than passing it on
	 * as if it were UTF-8 already. Xutf8LookupString only accepts
	 * KeyPress, so KeyRelease is keysym-only.
	 */
	char latin[XV_UTF8_LATIN_MAX];
	int i, n;

	len = 0;
	n = XLookupString(event, latin, (int) sizeof(latin), keysym, compose);
	if (event->type == KeyPress) {
	    for (i = 0; i < n && (size_t) len + 2 < *capacity; i++) {
		unsigned char c = (unsigned char) latin[i];

		if (c >= 0x80) {
		    (*buffer)[len++] = (char) (0xc0 | (c >> 6));
		}
		(*buffer)[len++] = (char) (c < 0x80 ? c : 0x80 | (c & 0x3f));
	    }
	}
    }

    (*buffer)[len] = '\0';
    return len;
}

void
xv_utf8_window_destroy(Display *display, Window window)
{
    Xv_utf8_window_entry **link = &xv_utf8_windows, *entry;

    if (!display) {
	return;
    }
    while ((entry = *link) != NULL) {
	if (entry->display != display ||
	    (window && entry->window != window)) {
	    link = &entry->next;
	    continue;
	}
	*link = entry->next;
	/* A context already destroyed with its input method is NULL. */
	if (entry->ic) {
	    (void) XDestroyIC(entry->ic);
	}
	free((char *) entry);
    }
}

void
xv_utf8_display_destroy(Display *display)
{
    Xv_utf8_display_entry **link = &xv_utf8_displays, *entry;

    if (!display) {
	return;
    }
    xv_utf8_window_destroy(display, (Window) 0);
    while ((entry = *link) != NULL) {
	if (entry->display != display) {
	    link = &entry->next;
	    continue;
	}
	*link = entry->next;
	if (entry->im) {
	    (void) XCloseIM(entry->im);
	}
	free((char *) entry);
    }
}
