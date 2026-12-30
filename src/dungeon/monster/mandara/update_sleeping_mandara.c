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
#include "dungeon/actor/awareness.h"

/* Runs Mandara's sleep: changes its palette when it falls asleep and wakes, waits for its turns to pass in between,
 * and then goes back to its behavior. */
void update_sleeping_mandara(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 record_index;
    MandaraEntryEffectBody *effect_state;

    switch (body->action_phase) {
    case MANDARA_SLEEP_BEGIN: {
        SpritePartCommand *entry_parts;
        ObjectNodeHeader *effect;
        u16 clut_row_bits;

        record_index = 0;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        body->tail.scratch.mandara.palette = sprite->clut;
        entry_parts = sprite->source;
        while (1) {
            if (!(entry_parts[record_index].flags & SPRITE_PART_CALLBACK)) {
                entry_parts = sprite->source;
                body->tail.scratch.mandara.part_clut_row = entry_parts[record_index].clut & CLUT_Y_MASK;
                break;
            }
            record_index++;
        }

        SELECT_VIEW_FRAMES(sprite, mandara_sleep_direction_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        effect = alloc_list_node(NODE_POSITION, &scene_object_list_anchor.next);
        effect_state = NODE_BODY(effect);
        if (effect != NULL) {
            effect->update_callback = mandara_object_callback;
            effect_state->source_rect.x = 0;
            clut_row_bits = body->tail.scratch.mandara.part_clut_row;
            effect_state->source_rect.w = MANDARA_PALETTE_COLORS;
            effect_state->source_rect.h = 1;
            effect_state->duration = 8;
            effect_state->source_rect.y = (s16)clut_row_bits >> CLUT_Y_SHIFT;
            body->action_timer = 8;
            effect_state->frame = 0;
            effect_state->reverse_blend = MANDARA_BLEND_TO_SLEEP;
        }
        body->action_phase++;
        return;
    }

    case MANDARA_SLEEP_CHANGE_COLOURS: {
        s16 palette = body->tail.scratch.mandara.palette;
        s16 column = palette % 8;
        u16 timer;

        sprite->clut = GetClut(((column >> 2) << 6) + MANDARA_BLEND_X, (palette >> 3) + MANDARA_BLEND_SLEEP_Y) -
                       body->tail.scratch.mandara.part_clut_row;

        timer = --body->action_timer;
        if ((s16)timer > 0) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        sprite->clut = body->tail.scratch.mandara.palette - CLUT_ROWS(1);
        body->action_phase++;
        return;
    }

    case MANDARA_SLEEP_WAIT: {
        u32 actor_flags;
        SpritePartCommand *sleep_parts;
        ObjectNodeHeader *effect;
        u16 clut_row_bits;

        if (body->tail.scratch.mandara.part_clut_row == 0) {
            record_index = 0;
            sleep_parts = sprite->source;
            while (1) {
                if (!(sleep_parts[record_index].flags & SPRITE_PART_CALLBACK)) {
                    sleep_parts = sprite->source;
                    body->tail.scratch.mandara.part_clut_row = sleep_parts[record_index].clut & CLUT_Y_MASK;
                    break;
                }
                record_index++;
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, mandara_sleep_direction_frames, actor->creature.facing);

            effect = alloc_list_node(NODE_POSITION, &scene_object_list_anchor.next);
            effect_state = NODE_BODY(effect);
            if (effect != NULL) {
                effect->update_callback = mandara_object_callback;
                effect_state->source_rect.x = 0;
                clut_row_bits = body->tail.scratch.mandara.part_clut_row;
                effect_state->source_rect.w = MANDARA_PALETTE_COLORS;
                effect_state->source_rect.h = 1;
                effect_state->duration = 8;
                effect_state->source_rect.y = (s16)clut_row_bits >> CLUT_Y_SHIFT;
                body->action_timer = 8;
                effect_state->frame = 0;
                effect_state->reverse_blend = MANDARA_BLEND_TO_WAKE;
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
            if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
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
            update_carried_monster(body, position, sprite, actor);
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
            s8 room_index;

            room_index = sprite->room_index;
            if ((room_index == reference_tile_object.room_index && room_index >= 0) ||
                get_tile_chebyshev_distance(&reference_tile_object, sprite) < WAKE_RANGE_TILES) {
                if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, mandara_sleep_direction_frames, actor->creature.facing);

        effect = alloc_list_node(NODE_POSITION, &scene_object_list_anchor.next);
        effect_state = NODE_BODY(effect);
        if (effect != NULL) {
            s16 clut_bits;
            effect->update_callback = mandara_object_callback;
            effect_state->source_rect.x = 0;
            clut_bits = body->tail.scratch.mandara.part_clut_row;
            effect_state->source_rect.w = MANDARA_PALETTE_COLORS;
            effect_state->source_rect.h = 1;
            effect_state->duration = 8;
            effect_state->source_rect.y = clut_bits >> CLUT_Y_SHIFT;
            body->action_timer = 8;
            effect_state->frame = 0;
            effect_state->reverse_blend = MANDARA_BLEND_TO_WAKE;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        body->tail.scratch.mandara.palette = sprite->clut + CLUT_ROWS(1);
        return;
    }

    case MANDARA_SLEEP_END: {
        s16 palette = body->tail.scratch.mandara.palette;
        s16 column = palette % 8;

        sprite->clut = GetClut(((column >> 2) << 6) + MANDARA_BLEND_X, (palette >> 3) + MANDARA_BLEND_WAKE_Y) -
                       body->tail.scratch.mandara.part_clut_row;

        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer--;
            if (body->action_timer > 0) {
                return;
            }
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = update_mandara_turn;
        sprite->clut = body->tail.scratch.mandara.palette;
    }
    }
}
