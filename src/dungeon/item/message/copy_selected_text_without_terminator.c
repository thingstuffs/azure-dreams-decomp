#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/item/message.h"
#include "engine/item.h"
#include "sdk/memory.h"
#include "sdk/libc.h"

typedef struct DungeonState {
    u8 pad[0x1C];
    u32 flags;
} DungeonState;

#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Copies the selected text without its terminator and returns the destination end. */
u8 *copy_selected_text_without_terminator(DungeonItemEntry *entry, u8 *dest) {
    s32 text_info;
    u8 *text;
    s32 length;

    if ((dungeon_actor_ring_anchor->flags1C) & ACTOR_BLIND) {
        text = blind_item_name_text[0];
    } else {
        text = (u8 *)select_item_data(entry, &text_info);
    }
    length = strlen(text);
    memcpy(dest, text, length);
    return dest + length;
}
