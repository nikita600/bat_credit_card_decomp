/* The function tables at the head of the loaded overlays 4, 5 and 6.
 *
 * The original keeps the address LoadEntryToBuffer returns in a variable and calls through the table. The reference build
 * does the same, so that C and original code can be mixed: both fill and read the same table pointers. Ports have the
 * overlay code linked in and call the functions directly. */
#ifndef OVERLAY_TABLES_H
#define OVERLAY_TABLES_H

#include "types.h"

/* OVERLAY6, memory card: DeviceOps (front end) and ViewerDriverTable (Batcomputer). */
enum {
    CARD_ALLOC_BUFFER, CARD_FREE_BUFFER, CARD_SLOT_LABEL, CARD_SAVE_SLOT, CARD_COPY_SLOT, CARD_LOAD_FILE, CARD_FORMAT,
    CARD_CHECK, CARD_READ_CRITICAL, CARD_SLOT_USED, CARD_RESULT_MESSAGE, CARD_CURRENT, CARD_SAVE_TEXT, CARD_FREE_BLOCKS
};

/* OVERLAY5, Batcomputer: Overlay5FunctionTable. */
enum { BATCOMP_INIT, BATCOMP_EXIT, BATCOMP_UPDATE, BATCOMP_MENU_DATA, BATCOMP_ICON_STRIP };

/* OVERLAY4, minigame: BC->ovl4Table (the first 16 words of the image are zero). */
enum { NOSTALGIA_INIT = 16, NOSTALGIA_EXIT, NOSTALGIA_UPDATE };

#ifdef BAT_ORIGINAL_LAYOUT
/* Call `function` through the entry `slot` of a table; `function` gives the type. */
#define OVL_CALL(table, slot, function) ((__typeof__(&function))(table)[slot])
/* Load an overlay and keep the table pointer; the value is the pointer. */
#define OVL_LOAD(table, entry, area) ((table) = (void **)LoadEntryToBuffer((entry), (area)))
#else
#define OVL_CALL(table, slot, function) function
#define OVL_LOAD(table, entry, area) LoadEntryToBuffer((entry), (area))
#endif

#endif
