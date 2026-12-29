#ifndef DUNGEON_ITEM_MESSAGE_H
#define DUNGEON_ITEM_MESSAGE_H

#include "dungeon/item/message/text.h"
#include "dungeon/item/message/buffer.h"

void display_formatted_context_message(const u8 *message);

extern const char *blind_item_name_text[];
#endif
