#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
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
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/nyuel.h"


extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/nyuel_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Updates entity dimming, status behavior, and brightness recovery. */
void update_entity_dimming_and_brightness(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 entity_flags;
    u8 shade;
    u8 *facing_frames;
    s32 cleared_flags_2;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        shade = sprite->color.c.b - 0xC;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_1;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite,
            facing_frames[
                VIEW_DIRECTION(entity->facing)],
            0);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(entity, STATUS_SLEEP) == 0) {
            if (sprite->flags & SPRITE_OFFSCREEN) {
                s32 cleared_flags;

                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                cleared_flags = entity->flags1C & ~ACTOR_NO_STATUS_TINT;
                entity->flags1C = cleared_flags & ~ACTOR_ASLEEP;
                body->action_callback.handler = nyuel_action_resume_address;
                return;
            }
        } else {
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
            entity_flags = entity->flags1C;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, entity);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, entity);
                func_801737C4(body, position, sprite, entity);
                return;
            }
            if (entity->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *owner = primary_actor_record;

                previous_node = owner->previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (check_entity_relation(entity,
                        previous_actor) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(entity);
            on_actor_status_updated(entity);
            if ((s16)get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = sprite->room_index;

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(entity, STATUS_SLEEP);
                    }
                }
            }
            if ((s16)get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
                return;
            }

            if (sprite->flags & SPRITE_OFFSCREEN) {
                s32 cleared_flags;

                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                cleared_flags = entity->flags1C & ~ACTOR_NO_STATUS_TINT;
                entity->flags1C = cleared_flags & ~ACTOR_ASLEEP;
                body->action_callback.handler = nyuel_action_resume_address;
                return;
            }
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_timer = 6;
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        shade = sprite->color.c.b + 0xC;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        cleared_flags_2 = entity->flags1C & ~ACTOR_NO_STATUS_TINT;
        entity->flags1C = cleared_flags_2 & ~ACTOR_ASLEEP;
        body->action_callback.handler = nyuel_action_resume_address;

        return;
    }
}
