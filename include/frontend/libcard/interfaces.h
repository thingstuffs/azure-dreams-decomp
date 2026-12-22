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
#include "modules/main_server_callbacks.h"
struct Object_800128C8;

/* One callback per card event: index zero is null, indices 1 to 4 return the next operation status. */
typedef struct CallbackSet {
    card_event_callback_fn value[5];
} CallbackSet;

/* Stack copies of the two callback tables of the card event dispatcher. */
typedef struct CallbackWork {
    CallbackSet first;
    s32 pad;
    CallbackSet second;
} CallbackWork;

/* Directory entry the BIOS firstfile and nextfile calls fill (DIRENTRY): name with attribute, size, then the link,
 * the first sector and the system word. */
typedef struct MainCardDirectoryEntry {
    u8 name[0x18];
    s32 size;
    u8 tail[0xC];
} MainCardDirectoryEntry;

void func_80023730(void *sprite, void *data, void *context);
void card_boot_wait_before_copying_slot(void *record_data);

#endif
