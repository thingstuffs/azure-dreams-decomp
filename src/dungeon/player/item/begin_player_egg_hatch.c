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
#include "shared/item_ids.h"

/* Show a message and return 0 if the held or temporary floor slot is occupied. Otherwise start hatching, log the
 * use and return 1. */
s32 begin_player_egg_hatch(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor) {
    if ((held_item_record.kind != ITEM_KIND_NONE) || (temporary_item_record.kind != ITEM_KIND_NONE)) {
        if (temporary_item_record.kind != ITEM_KIND_NONE) {
            display_formatted_context_message(dungeon_carry_blocked_temporary_item_message);
            return 0;
        }
        display_message_after_actor_name(&dungeon_player_actor->actor, dungeon_already_carrying_item_suffix_text);
        return 0;
    }
    actor->creature.state_flags |= ACTOR_CARRYING;
    player->carried_or_pushed_object = NULL;
    player->actor.action_id = PLAYER_STATE_HATCH_EGG;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = NULL;
    start_camera_tracking_if_near(NODE_HEADER(player), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    append_packed_action_record(actor, LOG_ACTION_USE_ITEM, get_item_slot_number(player->action_item), 0);
    return 1;
}
