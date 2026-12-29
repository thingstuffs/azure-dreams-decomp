#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/item/message.h"
#include "engine/item.h"
#include "sdk/memory.h"
#include "sdk/libc.h"

#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Copies the selected text without its terminator and returns the destination end. */
u8 *copy_selected_text_without_terminator(DungeonItemEntry *item, u8 *dest) {
    s32 text_mode;
    const char *text;
    s32 length;

    if (dungeon_player_actor->actor.creature.state_flags & ACTOR_BLIND) {
        text = blind_item_name_text[0];
    } else {
        text = get_item_label_and_text_style(item, &text_mode);
    }
    length = strlen(text);
    memcpy(dest, text, length);
    return dest + length;
}
