#ifndef FRONTEND_LIBCARD_INTERFACES_H
#define FRONTEND_LIBCARD_INTERFACES_H
#include "shared/object_node.h"
#include "frontend/libcard/save_menu.h"
struct CardChoiceOwner;
struct CardSlotMenuState;
struct CardMessageDialogBody;

#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/event_callbacks.h"

/* One callback per card event: index zero is null, indices 1 to 4 return the next operation status. */
typedef struct CallbackSet {
    card_event_callback_fn handlers[5];
} CallbackSet;

/* Stack copies of the two callback tables of the card event dispatcher. */
typedef struct CallbackWork {
    CallbackSet software;
    s32 pad;
    CallbackSet hardware;
} CallbackWork;

/* Directory entry that the BIOS calls firstfile and nextfile fill (DIRENTRY). The menus of the game and of the
 * devkit keep an array of them: they look for a file by the start of its name and add up the sizes for the free
 * blocks. */
typedef struct MainCardDirectoryEntry {
    u8 name[0x18]; /* file name, with the attribute behind it */
    s32 size; /* length of the file in bytes */
    u8 tail[0xC]; /* link, first sector and system word; not read */
} MainCardDirectoryEntry;

void func_80023730(void *sprite, void *data, void *context);
void card_boot_wait_before_copying_slot(void *record_data);

#endif
