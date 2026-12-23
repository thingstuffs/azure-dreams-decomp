#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/dragon/transition_effect.h"



#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/blume.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/glacier.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"



/* Updates an actor's dungeon behavior, facing, and animation. */
/* Selects Blume's movement, target actions, spells, and turn processing, restoring directional idle frames
 * when ready. */
void dispatch_blume_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 initial_flags = g_dungeon_status.flags;
    s16 distance;
    s32 status_flags;
    s8 tile_id;
    s16 facing;
    u16 action_flags;
    u8 *anim_table;
    ActorRecord *player;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        func_80172384(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        u8 *early_anim_table;

        advance_actor_pending_action(body, position, sprite, actor);
        if (sprite->frameTable == blume_direction_frames_2) {
            return;
        }
        early_anim_table = blume_wait_direction_frames;
        sprite->frameTable = early_anim_table;
        select_sprite_entry(
            sprite,
            early_anim_table[VIEW_DIRECTION(actor->facing)],
            0);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == blume_direction_frames_2) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, blume_wait_direction_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            anim_table = blume_direction_frames;
            if (sprite->frameTable != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(
                    sprite,
                    anim_table[VIEW_DIRECTION(actor->facing)],
                    0);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, blume_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            func_80174890(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, position, sprite, actor);
        }
    }

    tile_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_id;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            set_action_sprite_frame(body, position, sprite, actor);
            return;
        }
        action_flags = actor->action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(
                        actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(body, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                set_action_sprite_frame(body, position, sprite, actor);
            return;
            }
        }

        switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (try_dragon_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_dragon_attack(body, position, sprite, actor);
            return;
        case TURN_ACTION_SPECIAL:
            begin_actor_directional_target_action(body, position, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
            player = primary_actor_record;
            actor->facing = facing;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, blume_spell_direction_frames, dispatch_blume_actions);
                return;
            }
            /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, blume_spell_direction_frames, dispatch_blume_actions);
            return;
        default:
            set_action_sprite_frame(body, position, sprite, actor);
            return;
        }
    }

    status_flags = actor->flags1C;
    if (!(status_flags & ACTOR_PLAYER_SIDE)) {
        if ((tile_id < 0) ||
            !(dungeon_rooms[tile_id].flags & ROOM_HOLY_BEAM)) {
            if (!(status_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    anim_table = blume_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }

    sprite->frameTable = anim_table;
    select_sprite_entry(
        sprite,
        anim_table[VIEW_DIRECTION(actor->facing)],
        0);
}
