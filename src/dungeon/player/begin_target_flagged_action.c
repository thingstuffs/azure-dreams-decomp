#include "dungeon/player/held_item_kind_data.h"

struct ObjectPosition;
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/item/message.h"

#include "shared/dungeon_floor.h"

/* Start the actor action and apply its target effect unless a blocking flag is set. */
s32 begin_target_flagged_action(PlayerRecord *player, s32 action_arg, SpriteFrameState *unused, ActorRecord *target) {
    if ((held_item_kind_alias != 0) || (D_80081471 != 0)) {
        if (D_80081471 != 0) {
            display_formatted_context_message(dungeon_carry_blocked_temporary_item_message);
            return 0;
        }
        adjust_source_value_and_finalize(dungeon_actor_ring_anchor, dungeon_already_carrying_item_suffix_text);
        return 0;
    }
    target->flags1C |= 0x100000;
    player->unk_124 = 0;
    player->actor.action_id = 0x22;
    player->actor.action_phase = 0;
    player->actor.unk_8C.word = 0;
    select_nearby_target_and_initialize_slot(NODE_HEADER(player), action_arg, 8, 0x300);
    /* get_item_slot_number takes the item address as an integer. */
    append_packed_action_record(target, 0x48, get_item_slot_number((unsigned long)player->held_item), 0);
    return 1;
}
