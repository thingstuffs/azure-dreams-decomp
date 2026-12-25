#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/kewne.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"


#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/maximum_frames.h"

#include "dungeon/actor/state.h"


#include "dungeon/monster/maximum.h"
#include "dungeon/actor/state_ids.h"

/* Updates entity state, directional animation, and color fading. */
void update_entity_animation_and_color_fade(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 flags;
    s8 floor;
    DungeonGlobalStatus *counter_base;
    SpriteFrameState *floor_base;

    if (body->action_phase < ACTOR_REST_END) {
        if (sprite->color.c.r >= 0x33U) {
            sprite->color.word += -0x30303;
        }
    } else if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
        sprite->color.word += 0x30303;
    }

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        entity->flags1C |= ACTOR_NO_STATUS_TINT;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, maximum_frame_set_2, entity->facing);
        counter_base = &g_dungeon_status;
        counter_base->activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(entity, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, maximum_frame_set_1, entity->facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                entity->flags1C &= ~ACTOR_ASLEEP;
                entity->flags1C &= ~ACTOR_NO_STATUS_TINT;
                sprite->color.word = COLOR_NEUTRAL;
                body->action_callback.handler = dispatch_monster_actions_without_special;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                return;
            }
        }
        if (entity->mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            advance_actor_pending_action(body, position, sprite, entity);
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        flags = entity->flags1C;
        if (flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, entity);
            return;
        }
        if (flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, entity);
            update_carried_monster(body, position, sprite, entity);
            return;
        }
        if (entity->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            if (check_entity_relation(
                     entity,
                     NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
            floor_base = &reference_tile_object;
            floor = sprite->room_index;
            if (((floor == floor_base->room_index) && (floor >= 0)) ||
                get_tile_chebyshev_distance(floor_base, sprite) < 2) {
                if ((generate_random_value() & 7) == 0) {
                    clear_slots_of_type(entity, STATUS_SLEEP);
                }
            }
        }

        if (get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, maximum_frame_set_1, entity->facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            entity->flags1C &= ~ACTOR_ASLEEP;
            entity->flags1C &= ~ACTOR_NO_STATUS_TINT;
            sprite->color.word = COLOR_NEUTRAL;
            body->action_callback.handler = dispatch_monster_actions_without_special;
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
                return;
            }
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        entity->flags1C &= ~ACTOR_NO_STATUS_TINT;
        sprite->color.word = COLOR_NEUTRAL;
        entity->flags1C &= ~ACTOR_ASLEEP;
        body->action_callback.handler = dispatch_monster_actions_without_special;

        return;
    default:
        return;
    }
}
