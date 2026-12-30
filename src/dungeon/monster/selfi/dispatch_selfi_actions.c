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

/* Updates the Selfi boss: handles movement, pushes and hits, and on its turn takes the next scripted command or
 * chooses an action. */
void dispatch_selfi_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u8 stack_pad[8];

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_entity_along_path(actor, position, sprite, entity);
        return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }
        if (actor->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != ghosh_selfi_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, ghosh_selfi_direction_frames, entity->creature.facing);
            }
            actor->action_id = ACTOR_STATE_NO_OP;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (!((entity->creature.hp_delta == 0) || (apply_healing_or_begin_recoil(actor, position, sprite, ghosh_boss_hurt_direction_frames) == 0))) {
            return;
        }
        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, position, sprite, entity);
            install_selfi_action_handler(actor, position, sprite, entity);
            SELECT_VIEW_FRAMES(sprite, ghosh_selfi_direction_frames, entity->creature.facing);
            actor->height_offset.value = 0;
            return;
        }
    }
    sprite->room_index = find_active_room_at_tile(sprite->tile_x,
        sprite->tile_y);
    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || (move_actor_after_in_turn_order(entity, NODE_BODY(primary_actor_record->creature.previous_actor_header)) == 0)) {
                if (system_update_flags & LOG_SCRIPTED_SCENE) {
                    advance_selfi_command_stream(actor, position, sprite);
                    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    update_actor_status_and_mp(entity);
                    entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                    return;
                }
                if (resolve_selfi_turn_choice(actor, position, sprite, 0) == 0) {
                    return;
                }
                entity->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            } else {
                return;
            }
        }
        entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        update_actor_status_and_mp(entity);
        choose_selfi_move(actor, position, sprite, entity);
    }
}
