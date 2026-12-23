#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect.h"
#include "dungeon.h"
#include "dungeon/actor/motion.h"
#include "engine/entity.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/entity.h"
#include "dungeon/item.h"

#include "dungeon/player/object/action_state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Dispatch an target action and update the actor and destination state. */
void dispatch_target_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    DungeonGlobalStatus *flags = &g_dungeon_status;


    if (!(flags->flags & TURN_ACTORS_MOVE)) {
        if (actor->mp == 0) {
            body->tail.scratch.common.unk_AC.parts.action_marker = 0;
            begin_actor_flagged_action(body, position, sprite, actor);
            return;
        }

        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) == 0) {
            if (!(flags->flags & TURN_ACTORS_CHOOSE)) {
                if (actor->flags1C & ACTOR_PUSH_PENDING) {
                    begin_pushed_actor_move(body, position, sprite, actor);
                    return;
                }

                if (body->action_id != ACTOR_STATE_NO_OP) {
                    body->action_id = ACTOR_STATE_NO_OP;
                }
                body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

                if ((actor->hp_delta != 0) &&
                    (begin_ready_actor_directional_action(body, position, sprite, 0) != 0)) {
                    return;
                }

                if (actor->flags1C & ACTOR_LIFTED) {
                    begin_actor_move_to_target_facing(body, position, sprite, actor);
                    update_actor_transform_from_parent_callback(body, position, sprite, actor);
                    return;
                }

                if (can_entity_gain_level(actor) != 0) {
                    body->tail.scratch.common.unk_AC.parts.action_marker = 0;
                    begin_actor_flagged_action(body, position, sprite, actor);
                    return;
                }
            }

            sprite->room_index = find_active_rect_containing_point(sprite->tile_x,
                                                     sprite->tile_y);
            if (actor->pending_turn_updates <= 0) {
                return;
            }
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (has_pending_actor_or_turn_action(0) != 0) {
                return;
            }
            if (find_compatible_adjacent_actor(actor, sprite->tile_x,
                              sprite->tile_y) != 0) {
                body->tail.scratch.common.unk_AC.parts.action_marker = 0;
                begin_actor_flagged_action(body, position, sprite, actor);
                return;
            }
        } else {
            body->tail.scratch.common.unk_AC.parts.action_marker = 0;
            begin_actor_flagged_action(body, position, sprite, actor);
            return;
        }
        actor->pending_turn_updates = 0;
    }
}
