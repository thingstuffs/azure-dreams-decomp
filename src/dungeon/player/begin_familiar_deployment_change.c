#include "common.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"

/* Starts the player's familiar change action, keeping the given tile as its target, and records a familiar call or
 * return in the action log. */
void begin_familiar_deployment_change(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                      s32 target_x, s16 target_y) {
    s32 action_kind;
    ActorRecord *action_obj;
    s32 familiar_slot;
    s32 logged_item_slot;
    u8 *direction_table = familiar_summon_frames;
    s32 item_slot;
    u16 saved_x;

    actor->action_id = PLAYER_STATE_FAMILIAR_CHANGE;
    actor->action_phase = FAMILIAR_CHANGE_BEGIN;
    actor->action_callback.handler = NULL;
    sprite->frameTable = direction_table;
    saved_x = target_x;
    set_sprite_animation_frame(
        sprite,
        direction_table[VIEW_DIRECTION(actor->creature.facing)],
        0,
        PLAYER_SPRITE_SLOT);

    actor->creature.target_tile_x = saved_x;
    actor->creature.target_tile_y = target_y;

    if (selected_item_record_alias.subject.item != NULL) {
        item_slot = get_item_slot_number(selected_item_record_alias.subject.item);
        action_obj = actor;
        action_kind = LOG_ACTION_FAMILIAR_CALL;
        familiar_slot = actor->creature.action_param;
        logged_item_slot = item_slot;
    } else {
        action_kind = LOG_ACTION_FAMILIAR_RETURN;
        action_obj = actor;
        familiar_slot = action_obj->creature.action_param;
        logged_item_slot = 0;
    }
    append_packed_action_record(action_obj, action_kind, familiar_slot, logged_item_slot);
}
