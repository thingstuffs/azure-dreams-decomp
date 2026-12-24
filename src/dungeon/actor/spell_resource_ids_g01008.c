#include "slus/stream_cue.h"
#include "dungeon/data.h"
#include "shared/entity.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
/* Resolves spell resource IDs and creates the corresponding actor effect. */
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/effect/camera_follow.h"
#include "engine/cd_commands.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "dungeon/level/terrain_surface_height_api.h"

/*
 * Looks up the spell resource and, when the player's weapon has a nonzero kind, substitutes 0x33,
 * 0x3A, and 0x42 for IDs 0x32, 0x39, and 0x40.
 */
s16 resolve_spell_effect_resource_id(s16 index) {
    s32 compare;

    index = spell_resource_ids[index];
    if (dungeon_actor_ring_anchor->weapon->kind != 0) {
        compare = index;
        if (compare == 0x32) {
            return 0x33;
        }
        if (compare == 0x39) {
            return 0x3A;
        }
        if (compare == 0x40) {
            return 0x42;
        }
    }
    return index;
}

/* Maps special tile codes to mode-dependent values, otherwise returning the tile index. */

s16 resolve_alternate_spell_id(s32 tile_index)
{
    s16 index;
    s32 tile_code;

    index = tile_index;
    tile_code = *(spell_resource_ids + (s16)tile_index);

    if (dungeon_actor_ring_anchor->weapon->kind != 0) {
        if (tile_code == 0x32) {
            return 7;
        }
        if (tile_code == 0x39) {
            return 8;
        }
        if (tile_code == 0x40) {
            return 9;
        }
    } else {
        if (tile_code == 0x32) {
            return 1;
        }
        if (tile_code == 0x39) {
            return 2;
        }
        if (tile_code == 0x40) {
            return 3;
        }
    }

    return index;
}

/* Creates an effect for an actor, sets its position and scale, and builds its message. */
void *create_actor_spell_effect(ActorRecord *actor, void *record_data, s16 mode, void *action_flags) {
    u8 *effect_record = record_data;
    void *message;
    const unsigned char *name_text;
    s32 effect_data;
    s32 text_context;
    void *new_text_context;
    s32 direction_index;
    s32 effect_mode;
    u16 effect_flags;
    s32 global_flags;
    u8 variant;
    s16 effect_id;
    ObjectPosition *effect_position;
    SpriteFrameState *actor_state;
    ObjectNodeHeader *effect;
    SpellEffectHeader *effect_state;
    void *linked_object;
    ObjectPosition *actor_position;
    SpriteFrameState *map_state;

    actor_state = NODE_HEADER(actor)->sprite;
    effect = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s32 mode_arg;
        u8 entry_variant;

        effect_mode = mode;
        mode_arg = effect_mode;
        effect_id = effect_record[0];
        entry_variant = effect_record[1];
        current_spell_effect_variant = entry_variant;
        effect_data = load_spell_effect_code(effect_id, mode_arg, actor->species);
        if (effect_data == 0) {
            effect_flags = effect->flags | NODE_REMOVE;
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            effect->flags = effect_flags;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        effect->update_callback = effect_data;
        effect_state = NODE_BODY(effect);
        effect_state->caster = actor;
        effect_state->context = action_flags;
        effect_state->spell_id = effect_id;
        active_spell_parameters[0] = effect_id;
        variant = effect_record[1];
        effect_state->variant = variant;
        active_spell_parameters[1] = variant;
        if (mode == 0) {
            actor_position = NODE_HEADER(actor)->position;
            effect_position = effect->position;
            effect_position->x.w.i = actor_position->x.w.i;
            effect_position->y.w.i = actor_position->y.w.i;
            effect_position->z.w.i = actor_position->z.w.i;
            text_context = rand();
            if (!(system_update_flags & LOG_PLAYBACK)) {
                linked_object = actor->target;
                if (linked_object != NULL) {
                    get_tile_chebyshev_distance(NODE_HEADER(actor)->sprite,
                        NODE_HEADER(linked_object)->sprite);
                    select_nearby_target_and_initialize_slot(effect, effect_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
                } else {
                    select_nearby_target_and_initialize_slot(effect, effect_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
                }
            } else {
                select_nearby_target_and_initialize_slot(effect, effect_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            }
            /* BYTES: the original tests this value but the branch left no code; the assignment inside is a stand-in that nothing reads. */
            if (text_context) {
                effect_mode = 0;
            }
        } else {
            map_state = &reference_tile_object;
            if (!(actor_state->flags & SPRITE_OFFSCREEN) && !(map_state->flags & SPRITE_OFFSCREEN)) {
                process_nearby_object_midpoint(map_state, actor_state, dungeon_actor_ring_anchor->ground_height,
                    actor->ground_height, 8, 0x300);
            } else {
                direction_index = FACING_DIRECTION(dungeon_actor_ring_anchor->facing);
                setup_object_within_planar_range(NODE_HEADER(actor),
                    tile_origin(map_state->tile_x) + ((s16)direction_x_offsets[direction_index] >> 1) + 0x20,
                    tile_origin(map_state->tile_y) + ((s16)direction_y_offsets[direction_index] >> 1) + 0x20,
                    dungeon_actor_ring_anchor->ground_height, 8, 0x300);
            }
        }
        if (mode != 0) {
            spend_actor_mp(actor, alternate_spell_mp_costs[effect_id] << 6);
        } else {
            spend_actor_mp(actor, spell_mp_costs[effect_id] << 8);
        }
        if ((effect != NULL) && ((s8) actor->species > 0)) {
            new_text_context = get_unused_text_buffer();
            message = append_entity_display_text(actor, new_text_context);
            message = expand_text_control_codes(spell_cast_verb_text, message);
            if (mode != 0) {
                effect_id = resolve_alternate_spell_id(effect_id);
                name_text = item_action_definitions[effect_id].alternate_name;
                message = expand_text_control_codes(name_text, message);
            } else {
                name_text = item_action_definitions[effect_id].normal_name;
                message = expand_text_control_codes(name_text, message);
            }
            clear_byte_and_advance(expand_text_control_codes(spell_period, message));
            display_text_with_fullwidth_adjustment(new_text_context);
            return effect;
        }
    }
    return effect;
}

/* Caches the selection and, when it changes, queues a CD read of the new spell-effect code. */
/* Requests changed spell-effect code from CD, sets its sound cue, and returns the loaded entry when ready. */
s32 load_spell_effect_code(selection_id, alternate_table, unused)
    s16 selection_id, alternate_table;
    s32 unused; {
    register s32 changed;
    s32 change_result;
    u32 index_hi;
    s32 doubled_index;
    s32 *selection_table;
    s32 *resource_data;
    s32 *message_data;
    s32 message_offset;
    s32 state_value;

    resource_data = SPELL_EFFECT_CODE;
    if (spell_resource_load_state == 0) {
        changed = 0;
        if ((selection_id != (spell_effect_selector_cache & 0x3F)) ||
            (((spell_effect_selector_cache >> 6) & 1) != alternate_table)) {
            changed = 1;
        }
        change_result = changed;
        if (change_result != 0) {
            if (alternate_table != 0) {
                message_offset = (resolve_spell_effect_resource_id(selection_id) * 0xC) + 0x607F;
            } else {
                message_offset = ((selection_id - 1) * 0xC) + 0x607F;
            }
            message_data = spell_effect_module_read_descriptor;
            pack_tagged_resource_descriptor(0xC, resource_data, message_data, message_offset);
            Control_CD(CdlReadN, message_data, 0);
            Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &spell_resource_load_state);
            spell_effect_selector_cache = selection_id | (alternate_table << 6);
        }

        if (alternate_table != 0) {
            selection_table = alternate_spell_audio_cues;
            index_hi = resolve_alternate_spell_id(selection_id) << 16;
            doubled_index = index_hi >> 15;
            state_value = cd_cue_base;
        } else {
            selection_table = spell_audio_cues;
            index_hi = selection_id << 16;
            doubled_index = index_hi >> 15;
            state_value = cd_cue_base;
        }
        sound_set_cd_cue_parameters(0, state_value, selection_table[(s16)doubled_index], selection_table[(s16)doubled_index + 1]);
        Control_CD(CdlSeekL, (void *)read_stream_cue_start_offset(), 0);

        change_result = changed;
        if (change_result != 0) {
            spell_resource_load_state = 2;
            return 0;
        }
    } else {
        if (spell_resource_load_state != 1) {
            return 0;
        }
        spell_resource_load_state = 0;
    }
    return resource_data[0];
}
