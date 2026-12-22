#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "engine/entity.h"


extern s32 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"

#include "dungeon/monster/cyclone.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_status_flags.h"

/* Updates actor behavior and directional animation through three states, then sets its next callback. */
void wait_cyclone_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    
    s32 actor_flags;
    u16 current_value;
    u16 value_adjustment;
    DungeonGlobalStatus *global_base;
    s32 state;

    state = body->action_phase;
    switch (state) {
    case 0:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            break;
        }
        sprite->frameTable = cyclone_direction_frames;
        select_sprite_entry(sprite,
            cyclone_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        break;
    case 1:
        if ((get_entity_effect_value(actor, STATUS_SLEEP) << 16) == 0) {
        sprite->frameTable = cyclone_frame_set_1;
        select_sprite_entry(sprite,
            cyclone_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        actor->flags1C = ((actor->flags1C) | (0x40000));
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->unk_8C.handler = dispatch_cyclone_actions;
            break;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        break;
        } else {
            global_base = &g_dungeon_status;
            if (global_base->flags & 0x1000) {
                break;
            }
            if (actor->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                    break;
                }
            }
            if (actor->mp == 0) {
                if (global_base->flags & 0x2008) {
                    break;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                break;
            }
            if ((has_pending_actor_or_turn_action(actor) << 16) != 0) {
                break;
            }
            actor_flags = actor->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                break;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                current_value = body->height_offset.parts.high;
                value_adjustment = body->unk_A4.halves.high;
                body->unk_A4.halves.high = 0;
                body->tail.scratch.cyclone.correction_count = 0;
                body->height_offset.parts.high = current_value - value_adjustment;
                func_80174520(body, position, sprite, actor);
                break;
            }
            if (actor->pending_turn_updates == 0) {
                break;
            }
            if ((has_pending_actor_or_turn_action(actor) << 16) != 0) {
                void *previous_body;
                ActorRecord *previous_actor;
                ActorRecord *owner = primary_actor_record;

                previous_body = NODE_BODY(owner->previous_actor_header);
                previous_actor = previous_body;
                if ((check_entity_relation(actor,
                        previous_actor) << 16) != 0) {
                    break;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if ((get_entity_effect_value(actor, STATUS_SLEEP) << 16) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = ((sprite->room_index));

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    ((s16)get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(actor, STATUS_SLEEP);
                    }
                }
            }
            if ((get_entity_effect_value(actor, STATUS_SLEEP) << 16) != 0) {
                break;
            }
        }
        sprite->frameTable = cyclone_frame_set_1;
        select_sprite_entry(sprite,
            cyclone_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        actor->flags1C = ((actor->flags1C) | (0x40000));
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->unk_8C.handler = dispatch_cyclone_actions;
            break;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        break;
    case 2:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *counter_base;

            counter_base = &g_dungeon_status;
            counter_base->activity_counts.parts.pending_action_count--;
            body->unk_8C.handler = dispatch_cyclone_actions;
        } else {
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
        }
        break;
    }

    return;
}
