#ifndef FRONTEND_LIBCARD_CARD_CHOOSER_H
#define FRONTEND_LIBCARD_CARD_CHOOSER_H
#include "common.h"
#include "shared/object_node.h"

enum CardRequestMode {
    CARD_REQUEST_MANAGE = 0,
    CARD_REQUEST_SAVE = 1,
    CARD_REQUEST_DUNGEON_SAVE = 2
};

typedef struct CardChooserPresence {
    s32 present[2];
} CardChooserPresence;

enum CardWaitNotice {
    CARD_WAIT_RELEASE = 0,
    CARD_WAIT_HOLD = 1
};

/* The chooser keeps the request, port state and child panels together. */
typedef struct CardChooserBody {
    s32 mode; /* enum CardRequestMode */
    u8 pad_04[8];
    s32 selected_channel;
    u8 pad_10[4];
    struct ObjectNodeHeader *request;
    CardChooserPresence card_presence;
    struct ObjectNodeHeader *backdrop;
    struct ObjectNodeHeader *choices;
    u8 pad_28[4];
    void (*resume_input)(struct CardChooserBody *menu);
    s32 slot_status; /* enum CardStatus */
    s32 status_callback_index; /* set like slot_status and cleared when a new check starts; not read */
    s32 wait_notice_state; /* enum CardWaitNotice */
    s32 format_answer;
    s32 format_countdown;
} CardChooserBody;

/* Both programs save the request for the chooser's next update. */
void card_dev_set_chooser_request_and_mode(CardChooserBody *menu, ObjectNodeHeader *request, s32 mode);
void set_card_chooser_request_and_mode(CardChooserBody *menu, ObjectNodeHeader *request, s32 mode);

extern const char card_memory_assert_format[];

extern const char card_memory_assert_filename[];

/* Node that lets the player choose a memory card. The boot menu and the devkit menu each keep one, and it makes
 * its backdrop and its panels on the first update after a request. */
typedef struct CardChooser {
    ObjectNodeHeader header;
    CardChooserBody body;
} CardChooser;

#endif
