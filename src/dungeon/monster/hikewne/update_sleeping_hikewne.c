#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity/effect_slots.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon.h"
#include "dungeon/level.h"


extern s32 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/hikewne_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"

/* Advances the actor state sequence and selects effects for its facing direction. */
/* Animates Hikewne's status-slot-1 entry and recovery, updates MP and turns while active, then restores
 * its normal callback. */
void update_sleeping_hikewne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {

    switch (body->action_phase) {
    case 0:
    {
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        sprite->frameTable = hikewne_sleep_transition_direction_frames;
        select_sprite_entry(sprite, hikewne_sleep_transition_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    }

    case 1:
    {
        if (body->height_offset.parts.high != 0) {
            return;
        }

        sprite->frameTable = hikewne_frame_set_1;
        select_sprite_entry(sprite, hikewne_frame_set_1[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case 2:
    {
        if (body->action_timer++ < 2) {
            return;
        }

        sprite->frameTable = hikewne_frame_set_2;
        select_sprite_entry(sprite, hikewne_frame_set_2[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case 3:
    {
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            DungeonGlobalStatus *dungeon_state = &g_dungeon_status;
            s32 actor_flags;

            if ((dungeon_state->flags & 0x1000) != 0) {
                return;
            }

            if ((actor->hp_delta != 0) &&
                begin_ready_actor_directional_action(body, position, sprite, 0)) {
                return;
            }

            if (actor->mp == 0) {
                if ((dungeon_state->flags & 0x2008) != 0) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }

            if ((s16)has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            actor_flags = actor->flags1C;
            if ((actor_flags & ACTOR_PUSH_PENDING) != 0) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if ((actor_flags & 0x80000) != 0) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                body->height_offset.parts.high -= body->action_work.parts.high;
                body->action_work.parts.high = 0;
                body->action_count = 0;
                update_directional_sprite_state_and_signals(body, position, sprite, actor);
                return;
            }

            if (actor->pending_turn_updates == 0) {
                return;
            }

            if ((s16)has_pending_actor_or_turn_action(actor) != 0) {
                ActorRecord *owner = primary_actor_record;

                if ((s16)check_entity_relation(actor,
                        NODE_BODY(owner->previous_actor_header)) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                SpriteFrameState *room_base = &reference_tile_object;
                s8 room_id = sprite->room_index;

                if ((room_id == room_base->room_index && room_id >= 0) || (s16)get_tile_chebyshev_distance(room_base, sprite) < 2) {
                    if ((generate_random_value() & 7) == 0) {
                        clear_slots_of_type(actor, STATUS_SLEEP);
                    }
                }
            }
            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
        }

        sprite->frameTable = hikewne_frame_set_3;
        select_sprite_entry(sprite, hikewne_frame_set_3[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
            break;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;
    }

    case 4:
    {

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        actor->flags1C |= 0x40000;
        sprite->frameTable = hikewne_sleep_transition_direction_frames;
        select_sprite_entry(sprite, hikewne_sleep_transition_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case 5:
    {
        if (body->action_timer++ < 4) {
            return;
        }

        sprite->frameTable = hikewne_frame_set;
        select_sprite_entry(sprite, hikewne_frame_set[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        break;
    }
    default:
        return;
    }

    body->action_callback.handler = update_hikewne_actor_behavior;
}
