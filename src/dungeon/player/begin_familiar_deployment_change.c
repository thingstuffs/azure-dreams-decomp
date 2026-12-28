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
void begin_familiar_deployment_change(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite, s32 mode, s16 variant) {
    s32 action_kind;
    ActorRecord *action_obj;
    s32 field_value;
    s32 action_arg;
    u8 *direction_table = familiar_summon_frames;
    s32 lookup_result;
    u16 saved_mode;

    actor->action_id = PLAYER_STATE_FAMILIAR_CHANGE;
    actor->action_phase = 0;
    actor->action_callback.handler = 0;
    sprite->frameTable = direction_table;
    saved_mode = mode;
    set_sprite_animation_frame(
        sprite,
        direction_table[VIEW_DIRECTION(actor->creature.facing)],
        0,
        1);

    actor->creature.target_tile_x = saved_mode;
    actor->creature.target_tile_y = variant;


    if (selected_item_record_alias.subject.item != NULL) {
        lookup_result = get_item_slot_number(selected_item_record_alias.subject.item);
        action_obj = actor;
        action_kind = LOG_ACTION_FAMILIAR_CALL;
        field_value = actor->creature.action_param;
        action_arg = lookup_result;
    } else {
        action_kind = LOG_ACTION_FAMILIAR_RETURN;
        action_obj = actor;
        field_value = action_obj->creature.action_param;
        action_arg = 0;
    }
    append_packed_action_record(action_obj, action_kind, field_value, action_arg);
}

