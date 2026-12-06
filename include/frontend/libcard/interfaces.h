#ifndef FRONTEND_LIBCARD_INTERFACES_H
#define FRONTEND_LIBCARD_INTERFACES_H
#include "shared/object_node.h"
#include "frontend/libcard/save_menu.h"
struct CardChoiceOwner;
struct CardSlotMenuState;
struct CardMessageDialogBody;
struct CardSaveHeadingDisplayPrefix;

#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/command_panel.h"
struct Object_800128C8;

void func_80023730(void *sprite, void *data, void *context);
void card_boot_position_dialog_selection_marker(struct CardMessageDialogBody *context, s32 column, s32 mode, s32 row, s32 row_value);
void card_boot_wait_before_copying_slot(void *record_data);

#endif
