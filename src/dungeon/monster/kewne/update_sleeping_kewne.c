#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "engine/entity.h"


extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/kewne_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Advances the actor action state, updating its directional animation and callback. */
void update_sleeping_kewne(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state) {
    s32 actor_flags;
    u16 value;
    u16 value_offset;
    DungeonGlobalStatus *global_base;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = kewne_frame_set_1;
        select_sprite_entry(sprite,
            kewne_frame_set_1[VIEW_DIRECTION(actor_state->facing)],
            0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
        do {
            actor->action_phase++;
        } while (0);
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
            global_base = &g_dungeon_status;
            if (global_base->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor_state->hp_delta != 0) {
                if (begin_ready_actor_directional_action(actor, position, sprite, 0) != 0) {
                    return;
                }
            }
            if (actor_state->mp == 0) {
                if (global_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(actor, position, sprite, actor_state);
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                return;
            }
            actor_flags = actor_state->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(actor, position, sprite, actor_state);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(actor, position, sprite, actor_state);
                value = actor->height_offset.parts.high;
                value_offset = actor->action_work.parts.high;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
                actor->height_offset.parts.high = value - value_offset;
                update_kewne_parent_motion(actor, position, sprite, actor_state);
                return;
            }
            if (actor_state->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *owner = primary_actor_record;

                previous_node = owner->previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (check_entity_relation(actor_state,
                        previous_actor) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor_state);
            on_actor_status_updated(actor_state);
            if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = sprite->room_index;

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(actor_state, STATUS_SLEEP);
                    }
                }
            }
            if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
                return;
            }
        }
        sprite->frameTable = kewne_frame_set_2;
        select_sprite_entry(sprite,
            kewne_frame_set_2[VIEW_DIRECTION(actor_state->facing)],
            0);
        actor_state->flags1C |= ACTOR_HOVERING;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->action_callback.handler = kewne_action_resume_address;
            return;
        }
        actor->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        actor->action_callback.handler = kewne_action_resume_address;
        return;
    }
}
