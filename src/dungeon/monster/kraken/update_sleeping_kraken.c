#include "dungeon/monster/kewne.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/kraken.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "sdk/libc.h"
#include "dungeon/monster/kraken_frames.h"
#include "engine/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"



#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Keeps Kraken asleep, animating its separate part and handling hits, pushes, lifts and turns, until it wakes; then
 * it rises and resumes its actions. */
void update_sleeping_kraken(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    BlockSpriteBody *body_part;
    SpriteFrameState *part_anim;
    DungeonGlobalStatus *dungeon_status;
    ObjectNodeHeader *child_node;
    s32 actor_flags;
    s32 rest_phase;

    child_node = entity->action_data.nodes[0];
    rest_phase = entity->action_phase;
    body_part = NODE_BODY(child_node);
    part_anim = body_part->entries;
    switch (rest_phase) {
    case ACTOR_REST_BEGIN:
        entity->height_offset.value += 0x80000;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kraken_sleep_direction_frames, actor->creature.facing);
        entity->action_timer = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        entity->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(entity, motion, sprite, 0) != 0) {
                    return;
                }
            }
            if (actor->creature.mp == 0) {
                if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(entity, motion, sprite, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(entity, motion, sprite, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(entity, motion, sprite, actor);
                entity->tail.scratch.kraken.unk_A8 = 0;
                update_carried_monster(entity, motion, sprite, actor);
                return;
            }

            entity->action_timer--;
            if (entity->action_timer <= 0) {
                body_part->flags &= ~BLOCK_SPRITES_HIDDEN;
                select_sprite_entry(part_anim, KRAKEN_SLEEP_CHILD_GROUP, 0);
                entity->action_timer = (rand() & 0xF) + 0x20;
            }
            if (part_anim->flags & SPRITE_ANIM_DONE) {
                body_part->flags |= BLOCK_SPRITES_HIDDEN;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                ActorRecord *primary_actor = primary_actor_record;

                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 room_index = sprite->room_index;

                if (((room_index == origin->room_index) && (room_index >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < WAKE_RANGE_TILES)) {
                    if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, kraken_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            body_part->flags |= BLOCK_SPRITES_HIDDEN;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                entity->action_timer = 3;
                entity->action_state_flags &= 0xBFFF;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                entity->action_phase++;
                return;
            }
            break;
        } else {
            SELECT_VIEW_FRAMES(sprite, kraken_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            body_part->flags |= BLOCK_SPRITES_HIDDEN;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                entity->action_timer = 3;
                entity->action_state_flags &= 0xBFFF;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                entity->action_phase++;
                return;
            }
            break;
        }
    case ACTOR_REST_END:
        entity->action_timer--;
        if (entity->action_timer <= 0) {
            entity->action_state_flags |= 0x4000; /* set and cleared, nothing reads it */
            motion->velocity_z.v = WORLD_UNITS(-8);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        entity->tail.scratch.kraken.unk_A8 = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        break;
    default:
        return;
    }
    actor->creature.state_flags &= ~ACTOR_ASLEEP;
    entity->action_callback.handler = update_actor_animation_and_dispatch;
}
