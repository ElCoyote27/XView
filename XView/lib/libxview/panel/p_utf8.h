/*
 * Private panel TEXT helpers for the opt-in UTF-8 mode (XVIEW_UTF8).
 * Not installed; only p_txt.c and p_utf8.c include this.
 *
 * Positions and storage limits in Text_info stay byte counts, as they
 * always have been; these helpers only ever move them to the start or end
 * of a UTF-8 cluster (a base character plus its combining accents), so the
 * caret, selections and truncation never split a cluster.
 *
 * Widths still come from xv_pf_textwidth(), which becomes UTF-8 aware in
 * pf_text.c and falls back to core metrics when it cannot be.
 *
 * Adapted from the open-look project (upstream commit ae905ff).
 */

#ifndef P_UTF8_H
#define P_UTF8_H

#include <xview_private/panel_impl.h>

/* 1 when every character of text[0..len-1] may be inserted or pasted. */
int panel_utf8_printable(const char *text, int len);

/* 1 when the first character of text is one of the item's terminators. */
int panel_utf8_terminator(const char *terminators, const char *text);

/*
 * Insert text at the caret and update the undo record. Returns 0 - without
 * touching the item - when the text is not printable or does not fit.
 */
int panel_utf8_insert(Item_info *ip, const char *text);

/*
 * Delete one cluster backward (backward != 0) or forward from the caret.
 * Returns 0 at the respective end of the value.
 */
int panel_utf8_delete(Item_info *ip, int backward);

/*
 * Recompute first_char/last_char/value_offset/caret_offset/text_rect for
 * the value. `shift' scrolls the view by that many clusters (0 keeps it),
 * and `follow' scrolls as needed to keep the caret visible.
 */
void panel_utf8_layout(Item_info *ip, int shift, int follow);

/* Widen a selection range so it starts and ends on cluster boundaries. */
void panel_utf8_selection(Text_info *dp, int rank);

#endif /* P_UTF8_H */
