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
#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/monster/kewne_uncached_frames.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Updates Kewne's behavior: walking, sleeping, reacting to being hurt, pushed or lifted, and attacking, casting a
 * spell or moving when a turn is due. */
void dispatch_kewne_uncached_actions_slot_e(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 distance;
    s8 room_id;
    u16 behavior;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_and_facing(actor, position, sprite, entity);
        return;
    }
    if (entity->creature.mp == 0) {
        u8 *anim_table;

        begin_actor_out_of_mp(actor, position, sprite, entity);
        if (sprite->frameTable == kewne_uncached_slot_e_sleep_direction_frames) {
            return;
        }
        anim_table = kewne_uncached_slot_e_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite, anim_table, entity->creature.facing);
        return;
    }

    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == kewne_uncached_slot_e_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, position, sprite, kewne_uncached_slot_e_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        void *current_anim;

        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            actor->action_id = ACTOR_STATE_NO_OP;
            actor->tail.scratch.kewne_uncached.unk_B6 = 0;
        }
        current_anim = sprite->frameTable;
        if (current_anim == kewne_uncached_slot_e_turn_direction_frames) {
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                SELECT_VIEW_FRAMES(sprite, kewne_uncached_slot_e_idle_direction_frames, entity->creature.facing);
                sprite->frame_ticks = 1;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
            }
        } else {
            u8 *idle_anim = kewne_uncached_slot_e_idle_direction_frames;
            if (current_anim != idle_anim) {
                SELECT_VIEW_FRAMES(sprite, idle_anim, entity->creature.facing);
                sprite->frame_ticks = 1;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
            }
        }

        entity->creature.state_flags |= ACTOR_HOVERING;
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, sprite, kewne_uncached_slot_e_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            s16 movement_delta;

            begin_carried_actor_state(actor, position, sprite, entity);
            movement_delta = actor->height_offset.parts.high - actor->action_work.parts.high;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
            actor->height_offset.parts.high = movement_delta;
            func_80169078(actor, position, sprite, entity);
            return;
        }

        if (can_entity_gain_level(entity) != 0) {
            apply_pending_actor_level_up(actor, position, sprite, entity);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ( (sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y)) {
            if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                    if (move_actor_after_in_turn_order(entity,
                            NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (resolve_monster_turn_choice(actor, position, sprite, 0) == 0) {
                    return;
                }
                entity->creature.action_flags |=
                    ACTOR_ACTION_AUTOMATIC;
            }

            if (entity->creature.action_flags & ACTOR_ACTION_PENDING) {
                behavior = entity->creature.action_flags & ACTOR_ACTION_CODE_MASK;
                switch (behavior) {
                case TURN_ACTION_ATTACK:
                case TURN_ACTION_SPECIAL:
                    if (try_kewne_attack(actor, position, sprite, entity) != 0) {
                        return;
                    }
                    start_kewne_attack_action(actor, position, sprite, entity);
                    return;

                case TURN_ACTION_COMBINED_1:
                case TURN_ACTION_COMBINED_2:
                case TURN_ACTION_COMBINED_3:
                {
                    ActorRecord *player;
                    s16 facing_angle;

                    facing_angle = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                    player = primary_actor_record;
                    entity->creature.facing = facing_angle;
                    if (player->action_id == ACTOR_STATE_ATTACK) {
                        begin_actor_spell_action(actor, position, sprite, kewne_uncached_slot_e_spell_direction_frames, dispatch_kewne_uncached_actions_slot_e);
                        return;
                    }
                }

                /* fallthrough */
                case TURN_ACTION_WAIT:
                    update_actor_status_and_mp(entity);
                    return;

                case TURN_ACTION_ABILITY_1:
                case TURN_ACTION_ABILITY_2:
                case TURN_ACTION_ABILITY_3:
                    begin_actor_spell_action(actor, position, sprite, kewne_uncached_slot_e_spell_direction_frames, dispatch_kewne_uncached_actions_slot_e);
                    return;

                case TURN_ACTION_MOVE:
                default:
                    break;
                }
            }
        }

        select_zu_movement(actor, position, sprite, entity);
        return;
    }

    if (!(entity->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(entity->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    entity->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }
}
