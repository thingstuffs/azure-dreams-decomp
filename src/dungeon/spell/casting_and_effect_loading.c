#include "slus/stream_cue.h"
#include "dungeon/data.h"
#include "shared/entity.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
/* Resolves spell resource IDs and creates the corresponding actor effect. */
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/effect/camera_follow.h"
#include "engine/cd_commands.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "shared/disc_layout.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"

#define SPELL_CACHE_ID_MASK 0x3F

/*
 * Returns the effect module of a spell put on the weapon. The finger spells belong to the bare hand: with a weapon in the
 * hand their module is the one of the sword of the same element.
 */
s16 resolve_spell_effect_resource_id(s16 spell_or_module) {
    s32 module_id;

    spell_or_module = spell_resource_ids[spell_or_module];
    if (dungeon_player_actor->actor.creature.weapon->kind != ITEM_KIND_NONE) {
        module_id = spell_or_module;
        if (module_id == SPELL_MODULE_FLAY_FINGER) {
            return SPELL_MODULE_FLAME_SWORD;
        }
        if (module_id == SPELL_MODULE_ICE_FINGER) {
            return SPELL_MODULE_BLIZZARD_SWORD;
        }
        if (module_id == SPELL_MODULE_THUNDER_FINGER) {
            return SPELL_MODULE_WIND_CUTTER;
        }
    }
    return spell_or_module;
}

/* Returns the spell whose alternate name and element apply to a spell put on the weapon: a finger spell gives its
 * element's Breath (bare hand) or Brid (weapon). */

s16 get_weapon_spell_id(s32 spell_id) {
    s16 weapon_spell_id;
    s32 module_id;

    weapon_spell_id = spell_id;
    module_id = *(spell_resource_ids + (s16)spell_id);

    if (dungeon_player_actor->actor.creature.weapon->kind != ITEM_KIND_NONE) {
        if (module_id == SPELL_MODULE_FLAY_FINGER) {
            return SPELL_BRID;
        }
        if (module_id == SPELL_MODULE_ICE_FINGER) {
            return SPELL_NEABRID;
        }
        if (module_id == SPELL_MODULE_THUNDER_FINGER) {
            return SPELL_NOABRID;
        }
    } else {
        if (module_id == SPELL_MODULE_FLAY_FINGER) {
            return SPELL_BREATH;
        }
        if (module_id == SPELL_MODULE_ICE_FINGER) {
            return SPELL_NEABREATH;
        }
        if (module_id == SPELL_MODULE_THUNDER_FINGER) {
            return SPELL_NOABREATH;
        }
    }

    return weapon_spell_id;
}

/* Creates an actor's spell effect; for a monster also spends the MP and shows the cast message. Returns the effect,
 * or 0 if it fails. */
ObjectNodeHeader *create_actor_spell_effect(ActorRecord *actor, ActorAbility *ability, s16 mode, u16 *spell_context) {
    void *message;
    const unsigned char *name_text;
    SpellEffectUpdate update;
    s32 roll;
    u8 *message_start;
    s32 direction_index;
    s32 effect_mode;
    u16 effect_flags;
    s32 global_flags;
    u8 variant;
    s16 effect_id;
    ObjectPosition *effect_position;
    SpriteFrameState *caster_sprite;
    ObjectNodeHeader *effect;
    SpellEffectHeader *effect_state;
    ActorRecord *target;
    ObjectPosition *actor_position;
    SpriteFrameState *reference_sprite;

    caster_sprite = NODE_HEADER(actor)->sprite;
    effect = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (effect != NULL) {
        u8 entry_variant;

        effect_mode = mode;
        effect_id = ability->id;
        entry_variant = ability->effective_level;
        current_spell_effect_variant = entry_variant;
        update = load_spell_effect_code(effect_id, effect_mode, actor->creature.species);
        if (update == NULL) {
            effect_flags = effect->flags | NODE_REMOVE;
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            effect->flags = effect_flags;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        effect->update_callback = update;
        effect_state = NODE_BODY(effect);
        effect_state->caster = actor;
        effect_state->context = spell_context;
        effect_state->spell_id = effect_id;
        active_spell_parameters.spell_id = effect_id;
        variant = ability->effective_level;
        effect_state->variant = variant;
        active_spell_parameters.effective_level = variant;
        if (mode == SPELL_CAST_NORMAL) {
            actor_position = NODE_HEADER(actor)->position;
            effect_position = effect->position;
            effect_position->x.w.i = actor_position->x.w.i;
            effect_position->y.w.i = actor_position->y.w.i;
            effect_position->z.w.i = actor_position->z.w.i;
            roll = rand();
            if (!(system_update_flags & LOG_PLAYBACK)) {
                target = actor->creature.target;
                if (target != NULL) {
                    get_tile_chebyshev_distance(NODE_HEADER(actor)->sprite,
                                                NODE_HEADER(target)->sprite);
                    start_camera_tracking_if_near(effect, effect_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
                } else {
                    start_camera_tracking_if_near(effect, effect_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
                }
            } else {
                start_camera_tracking_if_near(effect, effect_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            }
            /* BYTES: the original tests this value but the branch left no code; the assignment inside is a stand-in that nothing reads. */
            if (roll) {
                effect_mode = 0;
            }
        } else {
            reference_sprite = &reference_tile_object;
            if (!(caster_sprite->flags & SPRITE_OFFSCREEN) && !(reference_sprite->flags & SPRITE_OFFSCREEN)) {
                process_nearby_object_midpoint(
                    reference_sprite, caster_sprite, dungeon_player_actor->actor.creature.ground_height,
                    actor->creature.ground_height, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            } else {
                direction_index = FACING_DIRECTION(dungeon_player_actor->actor.creature.facing);
                start_camera_tracking_of_point_if_near(
                    NODE_HEADER(actor),
                    tile_origin(reference_sprite->tile_x) + ((s16)direction_x_offsets[direction_index] >> 1) +
                        TILE_SIZE / 2,
                    tile_origin(reference_sprite->tile_y) + ((s16)direction_y_offsets[direction_index] >> 1) +
                        TILE_SIZE / 2,
                    dungeon_player_actor->actor.creature.ground_height, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            }
        }
        if (mode != SPELL_CAST_NORMAL) {
            spend_actor_mp(actor, alternate_spell_mp_costs[effect_id] << 6);
        } else {
            spend_actor_mp(actor, spell_mp_costs[effect_id] << 8);
        }
        if ((effect != NULL) && ((s8)actor->creature.species > MONSTER_PLAYER)) {
            message_start = get_unused_text_buffer();
            message = append_entity_display_text(actor, message_start);
            message = expand_text_control_codes(spell_cast_verb_text, message);
            if (mode != SPELL_CAST_NORMAL) {
                effect_id = get_weapon_spell_id(effect_id);
                name_text = spell_definitions[effect_id].alternate_name;
                message = expand_text_control_codes(name_text, message);
            } else {
                name_text = spell_definitions[effect_id].normal_name;
                message = expand_text_control_codes(name_text, message);
            }
            clear_byte_and_advance(expand_text_control_codes(spell_period, message));
            display_text_with_fullwidth_adjustment(message_start);
            return effect;
        }
    }
    return effect;
}

/* Values of spell_resource_load_state. */
enum SpellLoadState {
    SPELL_LOAD_IDLE = 0, /* Check the cached spell, queue a read if it changed and set up the sound cue */
    /* The CD callback marks the code ready so the next poll clears the flag and returns the update function */
    SPELL_LOAD_READY = 1,
    SPELL_LOAD_PENDING = 2, /* Return no update function while the spell code read awaits its CD callback */
};

/* Queues a CD read of the spell-effect code when the spell or table changes and sets the spell's sound cue.
 * Returns the module's update function once the code is loaded, else NULL. */
SpellEffectUpdate load_spell_effect_code(s16 selection_id, s16 alternate_table, s32 unused) {
    register s32 changed;
    s32 change_result;
    u32 index_hi;
    s32 doubled_index;
    s32 *audio_cues;
    SpellEffectModule *module;
    struct CdReadCommand *read_descriptor;
    s32 start_sector;
    s32 cue_base;

    module = SPELL_EFFECT_MODULE;
    if (spell_resource_load_state == SPELL_LOAD_IDLE) {
        changed = 0;
        if ((selection_id != (spell_effect_selector_cache & SPELL_CACHE_ID_MASK)) ||
            (((spell_effect_selector_cache >> 6) & 1) != alternate_table)) {
            changed = 1;
        }
        change_result = changed;
        if (change_result != 0) {
            if (alternate_table != SPELL_CAST_NORMAL) {
                start_sector =
                    (resolve_spell_effect_resource_id(selection_id) * SPELL_EFFECT_SECTORS) + DISC_SPELL_EFFECTS;
            } else {
                start_sector = ((selection_id - 1) * SPELL_EFFECT_SECTORS) + DISC_SPELL_EFFECTS;
            }
            read_descriptor = &spell_effect_module_read_descriptor;
            pack_tagged_resource_descriptor(SPELL_EFFECT_SECTORS, module, read_descriptor, start_sector);
            Control_CD(CdlReadN, read_descriptor, NULL);
            Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &spell_resource_load_state);
            spell_effect_selector_cache = selection_id | (alternate_table << 6);
        }

        if (alternate_table != SPELL_CAST_NORMAL) {
            audio_cues = alternate_spell_audio_cues;
            index_hi = get_weapon_spell_id(selection_id) << 16;
            doubled_index = index_hi >> 15;
            cue_base = cd_cue_base;
        } else {
            audio_cues = spell_audio_cues;
            index_hi = selection_id << 16;
            doubled_index = index_hi >> 15;
            cue_base = cd_cue_base;
        }
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cue_base, audio_cues[(s16)doubled_index],
                                    audio_cues[(s16)doubled_index + 1]);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);

        change_result = changed;
        if (change_result != 0) {
            spell_resource_load_state = SPELL_LOAD_PENDING;
            return NULL;
        }
    } else {
        if (spell_resource_load_state != SPELL_LOAD_READY) {
            return NULL;
        }
        spell_resource_load_state = SPELL_LOAD_IDLE;
    }
    return module->update;
}
