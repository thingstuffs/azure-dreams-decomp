#ifndef FRONTEND_SETTINGS_CONTROLLER_BODY_H
#define FRONTEND_SETTINGS_CONTROLLER_BODY_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/transition_slots.h"
struct TitleMenuBody;
/* TitleMenuSpriteBody.state of the three entries (update_title_menu_item) and of the two marks beside the
 * selected one (update_title_menu_cursor). */
enum TitleEntryState {
    TITLE_ENTRY_WAITS = 0,
    TITLE_ENTRY_SLIDES = 1,
    TITLE_ENTRY_CENTERS = 2,
    TITLE_ENTRY_STANDS = 16,
    TITLE_ENTRY_BLINKS = 32, /* the chosen one */
    TITLE_ENTRY_LEAVES = 33, /* the others */
    TITLE_ENTRY_REMOVED = 255
};
enum TitleMarkState {
    TITLE_MARK_WAITS = 0,
    TITLE_MARK_FLIES_IN = 1,
    TITLE_MARK_AT_ENTRY = 2,
    TITLE_MARK_FLIES_OUT = 3, /* an entry was chosen */
    TITLE_MARK_REMOVED = 255
};

/* Body of the three items of the title menu and of the two cursors beside the chosen one. */
typedef struct TitleMenuSpriteBody {
    /* 0x00 */ struct TitleMenuBody *owner;
    /* 0x04 */ u8 pad_04[4];
    /* 0x08 */ s16 state; /* enum TitleEntryState or enum TitleMarkState */
    /* 0x0A */ s16 ticks;
    /* 0x0C */ s16 item_or_cursor_side;
} TitleMenuSpriteBody;

/* TitleMenuSpriteBody.item_or_cursor_side identifies the side of a title menu cursor. */
enum TitleCursorSide {
    TITLE_CURSOR_RIGHT = 0, /* Fly in from the right and rest at X 232 */
    TITLE_CURSOR_LEFT = 1, /* Fly in from the left and rest at X 88 */
};

/* TitleMenuBody.state: the title screen from its first fade to the choice. */
enum TitleState {
    TITLE_FADE_IN = 0,
    TITLE_PICTURE_SLIDES = 1,
    TITLE_PICTURE_WAITS = 2,
    TITLE_ENTRIES_SLIDE = 3,
    TITLE_CHOOSE = 4,
    TITLE_SKIP_BEGIN = 16,   /* a button during the first two: fades out and in again with the picture in place */
    TITLE_SKIP_FADE_OUT = 17,
    TITLE_SKIP_FADE_IN = 18,
    TITLE_SHOW_ENTRIES = 19, /* puts the entries in place at once */
    TITLE_CHOSEN = 32,       /* the chosen entry blinks, then it is done */
    TITLE_CLOSE = 253,
    TITLE_START_DEMO = 254,  /* no button held for 1800 ticks while choosing */
    TITLE_DONE = 255         /* nothing more is done; reached after a scene is asked for, also when the chosen entry cannot be started */
};

/* TitleMenuBody.items and the title selection wrap use the same menu size. */
enum TitleMenuSize {
    TITLE_LAST_ITEM = 2, /* Start reverse item loops at the last entry and wrap upward by adding its index */
    TITLE_ITEM_COUNT = 3, /* Create one sprite per choice and wrap the selection across all choices */
};

/* The title screen with its menu of three items. After 1,800 ticks without input it starts a demo. */
typedef struct TitleMenuBody {
    unsigned char pad_00[4];
    ObjectNodeHeader *items[TITLE_ITEM_COUNT];
    ObjectNodeHeader *cursors[2];
    TransitionSlot fade;
    short state; /* enum TitleState */
    unsigned short frames_remaining;
    short selected_item;
    unsigned short flags;
} TitleMenuBody;

/* TitleMenuBody.flags tells the title child objects when to close. */
/* Retire the title sprites, highlight and flare after a choice or when a demo starts */
#define TITLE_REMOVE_CHILDREN 1
#endif
