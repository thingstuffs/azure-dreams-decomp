#include "dungeon/player/held_item_kind_data.h"

struct ObjectPosition;
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/item/message.h"

#include "shared/dungeon_floor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/action_log_codes.h"

/* Start the actor action and apply its target effect unless a blocking flag is set. */
s32 begin_target_flagged_action(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *unused_sprite, ActorRecord *target) {
    if ((held_item_kind_alias != 0) || (temporary_item_record.kind != 0)) {
        if (temporary_item_record.kind != 0) {
            display_formatted_context_message(dungeon_carry_blocked_temporary_item_message);
            return 0;
        }
        adjust_source_value_and_finalize(dungeon_actor_ring_anchor, dungeon_already_carrying_item_suffix_text);
        return 0;
    }
    target->flags1C |= ACTOR_CARRYING;
    player->carried_or_pushed_object = 0;
    player->actor.action_id = PLAYER_STATE_HATCH_EGG;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = 0;
    select_nearby_target_and_initialize_slot(NODE_HEADER(player), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    append_packed_action_record(target, LOG_ACTION_USE_ITEM, get_item_slot_number(player->held_item), 0);
    return 1;
}
