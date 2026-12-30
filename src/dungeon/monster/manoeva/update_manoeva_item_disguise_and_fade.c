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

/* Turn of a creature Manoeva made: it reacts to hits and pushes, and fades out without MP, asleep, at a level-up or
 * beside a foe. */
void update_manoeva_item_disguise_and_fade(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status = &g_dungeon_status;

    if (!(dungeon_status->flags & TURN_ACTORS_MOVE)) {
        if (actor->creature.mp == 0) {
            body->tail.scratch.manoeva.disguised = 0;
            begin_actor_fade_out(body, position, sprite, actor);
            return;
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            if (!(dungeon_status->flags & TURN_ACTORS_CHOOSE)) {
                if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
                    begin_pushed_actor_move(body, position, sprite, actor);
                    return;
                }

                if (body->action_id != ACTOR_STATE_NO_OP) {
                    body->action_id = ACTOR_STATE_NO_OP;
                }
                body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

                if ((actor->creature.hp_delta != 0) &&
                    (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0)) {
                    return;
                }

                if (actor->creature.state_flags & ACTOR_LIFTED) {
                    begin_carried_actor_state(body, position, sprite, actor);
                    update_carried_manoeva_item_disguise(body, position, sprite, actor);
                    return;
                }

                if (can_entity_gain_level(actor) != 0) {
                    body->tail.scratch.manoeva.disguised = 0;
                    begin_actor_fade_out(body, position, sprite, actor);
                    return;
                }
            }

            sprite->room_index = find_active_room_at_tile(sprite->tile_x,
                                                          sprite->tile_y);
            if (actor->creature.pending_turn_updates <= 0) {
                return;
            }
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (has_pending_actor_or_turn_action(NULL) != 0) {
                return;
            }
            if (find_compatible_adjacent_actor(actor, sprite->tile_x,
                                               sprite->tile_y) != NULL) {
                body->tail.scratch.manoeva.disguised = 0;
                begin_actor_fade_out(body, position, sprite, actor);
                return;
            }
        } else {
            body->tail.scratch.manoeva.disguised = 0;
            begin_actor_fade_out(body, position, sprite, actor);
            return;
        }
        actor->creature.pending_turn_updates = 0;
    }
}
