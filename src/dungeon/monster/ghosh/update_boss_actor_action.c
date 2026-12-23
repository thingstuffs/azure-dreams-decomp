#include "shared/actor_status_flags.h"
#include "dungeon/monster/ghosh/entries.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor/motion.h"
struct ActorRecord;
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/actor/state_ids.h"
#include "shared/action_log_codes.h"

/* Updates actor state, directional animation, and action handling. */
void update_boss_actor_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u8 stack_pad[8];

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        func_8016FA84(actor, position, sprite, entity);
        return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (entity->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }
        if (actor->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != ghosh_direction_frames) {
                sprite->frameTable = ghosh_direction_frames;
                select_sprite_entry(sprite, ghosh_direction_frames[VIEW_DIRECTION(entity->facing)], 0);
            }
            actor->action_id = ACTOR_STATE_NO_OP;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (!((entity->hp_delta == 0) || (begin_ready_actor_directional_action(actor, position, sprite, ghosh_boss_hurt_direction_frames) == 0))) {
            return;
        }
        if (entity->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, position, sprite, entity);
            func_8017092C(actor, position, sprite, entity);
            sprite->frameTable = ghosh_direction_frames;
            select_sprite_entry(sprite, ghosh_direction_frames[VIEW_DIRECTION(entity->facing)], 0);
            actor->height_offset.value = 0;
            return;
        }
    }
    sprite->room_index = find_active_rect_containing_point(sprite->tile_x,
        sprite->tile_y);
    if (entity->pending_turn_updates > 0) {
        if (entity->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
            if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || (check_entity_relation(entity, NODE_BODY(primary_actor_record->previous_actor_header)) == 0)) {
                if (system_update_flags & LOG_SCRIPTED_SCENE) {
                    advance_boss_command_stream(actor, position, sprite);
                    entity->movement_queue_state &= PATH_LENGTH_MASK;
                    update_actor_status_and_mp(entity);
                    entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                    return;
                }
                if (update_boss_action_result(actor, position, sprite, 0) == 0) {
                    return;
                }
                entity->action_flags |= ACTOR_ACTION_AUTOMATIC;
            } else {
                return;
            }
        }
        entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        entity->movement_queue_state &= PATH_LENGTH_MASK;
        update_actor_status_and_mp(entity);
        advance_boss_actor_movement_state(actor, position, sprite, entity);
    }
}
