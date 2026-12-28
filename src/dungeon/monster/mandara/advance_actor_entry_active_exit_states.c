#include "dungeon/monster/kewne.h"
#include "shared/sprite_part_command.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/node/allocation.h"
#include "sdk/libgpu.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"



#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/mandara_frames.h"

#include "dungeon/actor/state.h"

/* Runs Mandara's sleep: changes its palette when it falls asleep and wakes, waits for its turns to pass in between,
 * and then goes back to its behavior. */
void update_sleeping_mandara(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 record_index;
    MandaraEntryEffectBody *effect_state;

    switch (body->action_phase) {
    case MANDARA_SLEEP_BEGIN:
    {
        SpritePartCommand *record;
        u8 *direction_table;
        ObjectNodeHeader *effect;
        u16 facing;

        record_index = 0;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        body->tail.scratch.mandara.palette = sprite->clut;
        record = sprite->source;
        while (1) {
            if (!(record[record_index].flags & SPRITE_PART_CALLBACK)) {
                record = sprite->source;
                body->tail.scratch.mandara.part_clut_row = record[record_index].clut & 0xFFC0;
                break;
            }
            record_index++;
        }

        direction_table = mandara_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        effect = allocate_list_node(NODE_POSITION, &scene_object_list_anchor.next);
        effect_state = NODE_BODY(effect);
        if (effect != 0) {
            effect->update_callback = mandara_object_callback;
            effect_state->source_rect.x = 0;
            facing = body->tail.scratch.mandara.part_clut_row;
            effect_state->source_rect.w = 0x100;
            effect_state->source_rect.h = 1;
            effect_state->duration = 8;
            effect_state->source_rect.y = (s16)facing >> 6;
            body->action_timer = 8;
            effect_state->frame = 0;
            effect_state->reverse_blend = 0;
        }
        body->action_phase++;
        return;
    }

    case MANDARA_SLEEP_CHANGE_COLOURS:
    {
        s32 angle_shifted;
        s32 signed_angle;
        s32 rounded_angle;
        s32 angle_remainder;
        u16 timer;

        angle_shifted = (unsigned short)body->tail.scratch.mandara.palette << 16;
        signed_angle = angle_shifted >> 16;
        rounded_angle = signed_angle;
        angle_remainder = signed_angle - ((rounded_angle / 8) << 3);
        sprite->clut =
            GetClut(
                ((((s16)angle_remainder >> 2) << 6) + 0x340),
                ((angle_shifted >> 19) + 0x100)) -
            body->tail.scratch.mandara.part_clut_row;

        timer = --body->action_timer;
        if ((s16)timer > 0) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        sprite->clut = body->tail.scratch.mandara.palette - 0x40;
        body->action_phase++;
        return;
    }

    case MANDARA_SLEEP_WAIT:
    {
        u32 actor_flags;
        SpritePartCommand *record;
        u8 *direction_table;
        u8 *exit_table;
        ObjectNodeHeader *effect;
        void *check_actor;
        u16 facing;

        if (body->tail.scratch.mandara.part_clut_row == 0) {
            record_index = 0;
            record = sprite->source;
            while (1) {
                if (!(record[record_index].flags & SPRITE_PART_CALLBACK)) {
                    record = sprite->source;
                    body->tail.scratch.mandara.part_clut_row = record[record_index].clut & 0xFFC0;
                    break;
                }
                record_index++;
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            direction_table = mandara_sleep_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);

            effect = allocate_list_node(NODE_POSITION, &scene_object_list_anchor.next);
            effect_state = NODE_BODY(effect);
            if (effect != 0) {
                effect->update_callback = mandara_object_callback;
                effect_state->source_rect.x = 0;
                facing = body->tail.scratch.mandara.part_clut_row;
                effect_state->source_rect.w = 0x100;
                effect_state->source_rect.h = 1;
                effect_state->duration = 8;
                effect_state->source_rect.y = (s16)facing >> 6;
                body->action_timer = 8;
                effect_state->frame = 0;
                effect_state->reverse_blend = 1;
            }

            body->tail.scratch.mandara.palette = sprite->clut + CLUT_ROWS(1);
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            body->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, 0) != 0) {
                return;
            }
        }

        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, position, sprite, actor);
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            func_80174250(body, position, sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(
                    actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            s8 tile;

            check_actor = &reference_tile_object;
            tile = sprite->room_index;
            if ((tile != reference_tile_object.room_index) || (tile < 0)) {
                s32 distance;

                distance = get_tile_chebyshev_distance(&reference_tile_object, sprite);
                check_actor = &actor->creature;
                if (distance >= 2) {
                    goto second_call;
                }
            }
            if (!(generate_random_value() & 7)) {
                end_actor_status_effects(actor, STATUS_SLEEP);
            }
        }

        check_actor = &actor->creature;
second_call:
        if (get_entity_effect_value(check_actor, STATUS_SLEEP) != 0) {
            return;
        }

        exit_table = mandara_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, exit_table, actor->creature.facing);

        effect = allocate_list_node(NODE_POSITION, &scene_object_list_anchor.next);
        effect_state = NODE_BODY(effect);
        if (effect != 0) {
            s16 angle;
            effect->update_callback = mandara_object_callback;
            effect_state->source_rect.x = 0;
            angle = body->tail.scratch.mandara.part_clut_row;
            effect_state->source_rect.w = 0x100;
            effect_state->source_rect.h = 1;
            effect_state->duration = 8;
            effect_state->source_rect.y = angle >> 6;
            body->action_timer = 8;
            effect_state->frame = 0;
            effect_state->reverse_blend = 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        body->tail.scratch.mandara.palette = sprite->clut + CLUT_ROWS(1);
        return;
    }

    case MANDARA_SLEEP_END:
    {
        s32 angle_shifted;
        s32 signed_angle;
        s32 angle_remainder;

        angle_shifted = (unsigned short)body->tail.scratch.mandara.palette << 16;
        signed_angle = angle_shifted >> 16;
        angle_remainder = signed_angle - ((signed_angle / 8) << 3);
        sprite->clut =
            GetClut(
                ((((s16)angle_remainder >> 2) << 6) + 0x340),
                ((angle_shifted >> 19) + 0x102)) -
            body->tail.scratch.mandara.part_clut_row;

        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer--;
            if (body->action_timer > 0) {
                return;
            }
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = update_mandara_behavior;
        sprite->clut = body->tail.scratch.mandara.palette;
    }
    }

}
