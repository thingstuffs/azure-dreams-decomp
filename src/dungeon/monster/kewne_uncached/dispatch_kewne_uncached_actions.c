#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/kewne.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"

#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Update dungeon actor animation, behavior, and facing. */
void dispatch_kewne_uncached_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 distance;
    s8 room_id;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_and_facing(actor, position, sprite, entity);
        return;
    }
    if (entity->mp == 0) {
        u8 *anim_table;

        advance_actor_pending_action(actor, position, sprite, entity);
        if (sprite->frameTable == kewne_uncached_sleep_direction_frames) {
            return;
        }
        anim_table = kewne_uncached_reset_direction_frames;
        sprite->frameTable = anim_table;
        select_sprite_entry(sprite,
            anim_table[VIEW_DIRECTION(entity->facing)],
            0);
        return;
    }

    if (entity->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == kewne_uncached_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, kewne_uncached_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        u32 idle_state;
        void *current_anim;
        u8 *anim_table;

        if (entity->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }

        idle_state = ACTOR_STATE_NO_OP;

        if (actor->action_id != idle_state) {
            actor->action_id = idle_state;
            actor->tail.scratch.kewne_uncached.unk_B6 = 0;
        }
        current_anim = sprite->frameTable;
        if (current_anim == kewne_uncached_turn_direction_frames) {
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                u8 *idle_anim; /* idle_anim is a separate local to match the original. */
                idle_anim = kewne_uncached_frame_set_1;
                sprite->frameTable = idle_anim;
                select_sprite_entry(sprite,
                    idle_anim[VIEW_DIRECTION(entity->facing)],
                    0);
                sprite->frame_ticks = 1;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
            }
        } else {
            anim_table = kewne_uncached_frame_set_1;
            if (current_anim != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(entity->facing)],
                    0);
                sprite->frame_ticks = 1;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
            }
        }

        entity->flags1C |= ACTOR_HOVERING;
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, sprite, kewne_uncached_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (entity->flags1C & ACTOR_LIFTED) {
            s16 adjusted_angle;

            begin_actor_move_to_target_facing(actor, position, sprite, entity);
            adjusted_angle = actor->height_offset.parts.high - actor->action_work.parts.high;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
            actor->height_offset.parts.high = adjusted_angle;
            update_kewne_uncached_parent_motion(actor, position, sprite, entity);
            return;
        }

        if (can_entity_gain_level(entity) != 0) {
            process_selected_actor_record(actor, position, sprite, entity);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (entity->pending_turn_updates > 0) {
        if (entity->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            select_zu_movement(actor, position, sprite, entity);
            return;
        }
        if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (check_entity_relation(entity,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(actor, position, sprite, 0) == 0) {
                return;
            }
            entity->action_flags |=
                ACTOR_ACTION_AUTOMATIC;
        }

        if (entity->action_flags & ACTOR_ACTION_PENDING) {
            switch ((entity->action_flags & ACTOR_ACTION_CODE_MASK) - 1) {
            case TURN_ACTION_ATTACK - 1:
            case TURN_ACTION_SPECIAL - 1:
                if (try_kewne_attack(actor, position, sprite, entity) != 0) {
                    return;
                }
                start_kewne_attack_action(actor, position, sprite, entity);
                return;

            case TURN_ACTION_COMBINED_1 - 1:
            case TURN_ACTION_COMBINED_2 - 1:
            case TURN_ACTION_COMBINED_3 - 1:
            {
                ActorRecord *player;
                s16 heading;

                heading = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &distance);
                player = primary_actor_record;
                entity->facing = heading;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(actor, position, sprite, kewne_uncached_spell_direction_frames,
                                             dispatch_kewne_uncached_actions);
                    return;
                }
            }

            /* fallthrough */
            case TURN_ACTION_WAIT - 1:
                update_actor_status_and_mp(entity);
                return;

            case TURN_ACTION_ABILITY_1 - 1:
            case TURN_ACTION_ABILITY_2 - 1:
            case TURN_ACTION_ABILITY_3 - 1:
                begin_actor_spell_action(actor, position, sprite, kewne_uncached_spell_direction_frames,
                                         dispatch_kewne_uncached_actions);
                return;

            case TURN_ACTION_UNUSED - 1:
            case TURN_ACTION_SPECIAL_2 - 1:
            case TURN_ACTION_MOVE - 1:
            default:
                break;
            }
        }
        select_zu_movement(actor, position, sprite, entity);
        return;
    }

    if (!(entity->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(entity->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    entity->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }
}
