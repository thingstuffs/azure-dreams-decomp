#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/ifrit.h"
#include "engine/entity.h"


extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/ifrit_frames.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"

/* Advance the actor action through animation setup, status handling, and completion. */
void update_sleeping_ifrit(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;
            DungeonGlobalStatus *system_base;

            direction_anims = ifrit_frame_set;
            sprite->frameTable = direction_anims;
            select_sprite_entry(sprite,
                direction_anims[VIEW_DIRECTION(actor->facing)],
                0);
            system_base = &g_dungeon_status;
            system_base->activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            s32 actor_flags;
            DungeonGlobalStatus *system_base;

            system_base = &g_dungeon_status;
            if (system_base->flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((actor->hp_delta != 0) &&
                (begin_ready_actor_directional_action(body, position, sprite, 0) != 0)) {
                return;
            }

            if (actor->mp == 0) {
                if (system_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            actor_flags = actor->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                func_80173F28(body, position, sprite, actor);
                return;
            }

            if (actor->pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);

            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin;
                s8 coordinate;

                origin = &reference_tile_object;
                coordinate = sprite->room_index;
                if ((((coordinate == origin->room_index) &&
                    (coordinate >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) &&
                    ((generate_random_value() & 7) == 0)) {
                    clear_slots_of_type(actor, STATUS_SLEEP);
                }
            }

            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->flags1C &= ~ACTOR_ASLEEP;
                body->action_callback.handler = ifrit_action_resume_address;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->flags1C &= ~ACTOR_ASLEEP;
            body->action_callback.handler = ifrit_action_resume_address;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->flags1C &= ~ACTOR_ASLEEP;
        body->action_callback.handler = ifrit_action_resume_address;
        return;
    }
}
