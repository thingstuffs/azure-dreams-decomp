#include "dungeon/level.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "engine/node/allocation.h"
#include "shared/dungeon_height_query.h"
#include "shared/actor_property_flags.h"
#include "shared/object_node_flags.h"
#include "shared/monster_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_action_flags.h"
#include "shared/item_ids.h"
#include "dungeon/effect/screen/fullscreen_fade.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/object.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "dungeon/item/message.h"
#include "engine/town.h"
#include "slus.h"
#include "dungeon/effect.h"
#include "engine/entity.h"
#include "engine/util.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "shared/record_ptrs.h"
#include "dungeon/item/effect/spawn_radial_particle_burst.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/bomb_trap_quad_source.h"
#include "shared/entity.h"
#include "dungeon/effect/screen/tile_height_upload_rect.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/movement_limits.h"
#include "shared/tile_object.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/system/random.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/spell_ids.h"
#include "town/player/overlay_height_data.h"

struct S_8003E2D8;
typedef struct S_8003E2D8 S_8003E2D8;

/* Draw a full-screen fade and mark the effect complete when its countdown ends. */
void draw_fullscreen_fade(void *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    DR_MODE *mode;
    s32 intensity;
    s16 color_value;
    void *packet;
    TILE *tile;
    GameWork *render_context;

    packet = g_game_work.draw_buffer->packetCursor;
    tile = packet;
    g_game_work.draw_buffer->packetCursor = tile + 1;
    tile->w = 320;
    tile->x0 = 0;
    tile->y0 = 0;
    tile->h = OVERLAY_BUFFER_HEIGHT;
    intensity = (0xC0 / sprite->depth_bias) * sprite->frame_ticks;
    color_value = intensity;
    render_context = &g_game_work;
    if (sprite->frame_index != FULLSCREEN_FADE_RED) {
        tile->r0 = tile->g0 = tile->b0 = color_value;
    } else {
        /* BYTES: The color and command are stored together before SetTile. */
        *(s32 *)&tile->r0 = color_value;
    }
    SetTile(packet);
    tile = packet;
    tile->code |= GPU_CODE_SEMI_TRANS;
    AddPrim(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], tile);

    packet = render_context->draw_buffer->packetCursor;
    mode = packet;
    render_context->draw_buffer->packetCursor = mode + 1;
    /* Preserve the ordering link while setting the command count. */
    setlen(mode, GPU_DRAW_TPAGE_LENGTH);
    mode->code[0] = 0xE1000020;
    AddPrim(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);
    sprite->frame_ticks--;
    if (sprite->frame_ticks == 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Starts an additive full-screen flash that fades out over the given number of updates: white if grayscale is nonzero,
 * else red. */
void create_fullscreen_fade(s32 grayscale, s8 frames) {
    void *owner_body;
    ObjectNodeHeader *owner;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;

    owner_body = &dungeon_player_actor->actor;
    owner = NODE_HEADER(owner_body);
    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner->next);
    if (object != NULL) {
        sprite = object->sprite;
        object->update_callback = &draw_fullscreen_fade;
        sprite->frame_ticks = frames;
        sprite->depth_bias = frames;
        object->sprite->frame_index = (s16)grayscale != FULLSCREEN_FADE_RED;
    }
}

/* A Live Shield sometimes (1 in 4) turns a quarter of the wearer's HP loss back on the attacker, with a popup and a
 * message. */
void pass_quarter_damage_to_target(ActorRecord *shield_bearer, ActorRecord *target) {
    u16 direction_aux[2];
    s32 amount;
    s16 signed_amount;
    void *message_start;
    void *message_end;
    DungeonItemEntry *shield;
    SpriteFrameState *source_sprite;
    SpriteFrameState *target_sprite;

    shield = shield_bearer->creature.shield;
    if (shield != NULL && shield->subtype == ITEM_LIVE_SHIELD && !(generate_random_value() & 3)) {
        amount = shield_bearer->creature.hp_delta >> 2;
        signed_amount = amount;
        target->creature.hp_delta += amount;
        if (signed_amount != 0) {
            source_sprite = NODE_HEADER(shield_bearer)->sprite;
            target_sprite = NODE_HEADER(target)->sprite;
            target->creature.target = shield_bearer;
            target->creature.movement_facing = get_rounded_facing_and_rounding_flag(
                source_sprite->tile_x,
                source_sprite->tile_y,
                target_sprite->tile_x,
                target_sprite->tile_y,
                &direction_aux[0]);
            create_actor_value_popup(POPUP_NUMBER | POPUP_PALETTE_DAMAGE, target, -amount, POPUP_FADE_OUT);
            message_end = get_unused_text_buffer();
            message_start = message_end;
            message_end = expand_text_control_codes(dungeon_shield_damage_power_lead_message, message_start);
            message_end = format_fullwidth_decimal(-signed_amount, message_end);
            message_end = expand_text_control_codes(dungeon_shield_damage_to_infix_message, message_end);
            message_end = append_entity_display_text(target, message_end);
            message_end = expand_text_control_codes(dungeon_shield_damage_suffix_text, message_end);
            clear_byte_and_advance(message_end);
            display_text_with_fullwidth_adjustment(message_start);
        }
    }
}

/* Resolve an attack on the attacker's target and return the target on a hit, else 0; with no target, the player's
 * swing can reveal a hidden trap. */
void *resolve_attack_damage_and_effects(ActorRecord *attacker, SpriteFrameState *sprite, s16 attack_facing,
                                        s16 distance) {
    ActorRecord *target;
    u8 *message;
    u8 *cursor;
    SpriteFrameState *target_sprite;
    s32 attack_elements;
    s32 target_elements;
    s16 message_mode;
    s16 modifier;
    s16 guarded;
    s16 ground_z_diff;
    s16 trap_index;
    s32 strength_familiar_count;
    s32 attacker_in_party;
    ActorRecord *notice_actor;
    s32 direction_index;
    s32 opposite;
    s32 x;
    s32 y;
    s32 offset_x;
    s32 offset_y;
    s16 delta;
    s8 species;

    attacker->creature.target_tile_x = attacker->creature.target_tile_y = 0;
    target = attacker->creature.target;
    modifier = 0;
    message_mode = 0;
    if (target == NULL) {
        if (attacker == &dungeon_player_actor->actor) {
            trap_index = reveal_hidden_trap_in_direction(sprite->tile_x, sprite->tile_y, attack_facing,
                                                         attacker->creature.ground_height);
            if (trap_index >= 0) {
                message = get_unused_text_buffer();
                cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message);
                cursor = append_item_name_with_affixes(&floor_objects[trap_index], cursor);
                cursor = expand_text_control_codes(dungeon_battle_trap_discovered_tail_message, cursor);
                clear_byte_and_advance(cursor);
                display_text_with_fullwidth_adjustment(message);
                play_sound_if_enabled(AUDIO_SPECIAL_SUCCESS);
                accumulate_experience_award(attacker, 8);
                create_actor_value_popup(POPUP_EXPERIENCE | POPUP_PALETTE_PLAYER_SIDE, attacker, 8, POPUP_SHRINK_OUT);
            }
        }
        return NULL;
    }
    cursor = get_unused_text_buffer();
    message = cursor;
    species = attacker->creature.species;
    if (species >= 0) {
        target_sprite = NODE_HEADER(target)->sprite;
        if (!(sprite->flags & target_sprite->flags & SPRITE_OFFSCREEN) ||
            (attacker->creature.species == MONSTER_STEALTH && attacker->action_data.halves.high != 0 &&
             !(target_sprite->flags & SPRITE_OFFSCREEN))) {
            cursor = append_entity_display_text(attacker, cursor);
            cursor = expand_text_control_codes(dungeon_battle_attack_possessive_tail_message, cursor);
            cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, cursor);
        } else if ((attacker_in_party = attacker->creature.property_flags & ACTOR_PARTY_MEMBER) ||
                   (target->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            notice_actor = target;
            if (attacker_in_party) {
                notice_actor = attacker;
            }
            cursor = append_entity_display_text(notice_actor, cursor);
            cursor = expand_text_control_codes(dungeon_battle_in_battle_tail_message, cursor);
            message_mode = 1;
        } else {
            message_mode = -1;
        }
    }
    target->creature.property_flags |= ACTOR_ATTACK_ARRIVED;
    if (attacker->creature.property_flags & ACTOR_ATTACK_MISSED) {
        create_actor_value_popup(POPUP_NUMBER | POPUP_PALETTE_DAMAGE, target, POPUP_LABEL_MISS, POPUP_FADE_OUT);
        species = attacker->creature.species;
        if (species >= 0) {
            if (message_mode == 0) {
                cursor = append_entity_display_text(target, cursor);
                cursor = expand_text_control_codes(dungeon_battle_deflected_attack_tail_message, cursor);
            }
            if (message_mode >= 0) {
                clear_byte_and_advance(cursor);
                display_text_with_fullwidth_adjustment(message);
            }
        }
        return NULL;
    }
    if (attacker->creature.weapon != NULL &&
        *(u16 *)attacker->creature.weapon == ((ITEM_KIND_SWORD << ITEM_KIND_SHIFT) | ITEM_TROLL_SWORD)) {
        target->creature.defense_power = target->creature.current_defense;
    } else {
        target->creature.defense_power = target->creature.current_defense + get_clamped_defense_bonus(target);
    }
    if (get_entity_effect_value(&target->creature, STATUS_FROG) != 0) {
        target->creature.defense_power >>= 1;
    }
    if (target->creature.defense_power == 0) {
        target->creature.defense_power++;
    }
    attack_elements = get_actor_and_equipment_elements(attacker, ACTOR_ELEMENT_MASK, ELEMENTS_WITH_WEAPON);
    target_elements = get_actor_and_equipment_elements(target, ACTOR_ELEMENT_MASK, ELEMENTS_WITH_SHIELD);
    if (attack_elements & ACTOR_ELEMENT_FIRE) {
        if (get_entity_effect_value(&target->creature, STATUS_WATER_PROTECT) != 0) {
            attacker->creature.attack_power >>= 2;
        } else {
            if (target_elements & ACTOR_ELEMENT_WIND) {
                modifier++;
            }
            if (target_elements & ACTOR_ELEMENT_WATER) {
                modifier -= 2;
            }
        }
    }
    if (attack_elements & ACTOR_ELEMENT_WATER) {
        if (get_entity_effect_value(&target->creature, STATUS_WIND_PROTECT) != 0) {
            attacker->creature.attack_power >>= 2;
        } else {
            if (target_elements & ACTOR_ELEMENT_FIRE) {
                modifier++;
            }
            if (target_elements & ACTOR_ELEMENT_WIND) {
                modifier -= 2;
            }
        }
    }
    if (attack_elements & ACTOR_ELEMENT_WIND) {
        if (get_entity_effect_value(&target->creature, STATUS_FIRE_PROTECT) != 0) {
            attacker->creature.attack_power >>= 2;
        } else {
            if (target_elements & ACTOR_ELEMENT_WATER) {
                modifier++;
            }
            if (target_elements & ACTOR_ELEMENT_FIRE) {
                modifier -= 2;
            }
        }
    }
    ground_z_diff = attacker->creature.ground_height - target->creature.ground_height;
    if (ground_z_diff >= HEIGHT_STEP) {
        modifier--;
    } else if (ground_z_diff <= -HEIGHT_STEP) {
        modifier++;
    }
    attacker->creature.attack_power += (attacker->creature.attack_power * modifier) >> 3;
    strength_familiar_count = count_familiars_for_strength_talent(attacker);
    if (strength_familiar_count != 0) {
        attacker->creature.attack_power += (attacker->creature.attack_power >> 3) * strength_familiar_count;
    }
    if (attacker->creature.state_flags & ACTOR_CRITICAL_HIT) {
        delta = (target->creature.defense_power - attacker->creature.attack_power) / 2;
        target->creature.hp_delta = delta + delta / 2;
    } else {
        target->creature.hp_delta = (target->creature.defense_power - attacker->creature.attack_power) / 2;
    }
    if (target->creature.hp_delta >= 0) {
        target->creature.hp_delta = -1;
    }
    guarded = get_entity_effect_value(&target->creature, STATUS_DAMAGE_GUARD);
    if (message_mode == 0) {
        cursor = append_entity_display_text(target, cursor);
        if (attacker->creature.property_flags & ACTOR_BASE_PLAYER_SIDE) {
            cursor = expand_text_control_codes(dungeon_battle_damage_infix_message, cursor);
        } else {
            cursor = expand_text_control_codes(dungeon_battle_suffered_infix_message, cursor);
        }
        if (guarded != 0) {
            cursor = format_fullwidth_decimal(0, cursor);
        } else {
            cursor = format_fullwidth_decimal(-target->creature.hp_delta, cursor);
        }
        cursor = expand_text_control_codes(dungeon_battle_damage_tail_message, cursor);
    }
    if (message_mode >= 0) {
        clear_byte_and_advance(cursor);
        display_text_with_fullwidth_adjustment(message);
    }
    if (distance == ATTACK_ADJACENT_TILE) {
        prepare_quarter_damage_return(attacker, target);
    }
    target->creature.state_flags &= ~ACTOR_HURT_BY_EFFECT;
    if (target == &dungeon_player_actor->actor) {
        pass_quarter_damage_to_target(target, attacker);
    }
    create_actor_value_popup(POPUP_NUMBER | POPUP_PALETTE_DAMAGE, target, guarded != 0 ? 0 : -target->creature.hp_delta,
                             POPUP_FADE_OUT);
    if (target == &dungeon_player_actor->actor) {
        clear_player_linked_action_flags();
    }
    target->creature.target = attacker;
    attacker->creature.target = target;
    g_dungeon_status.pending_display_owner = NODE_HEADER(target);
    if (attacker->creature.state_flags & ACTOR_CRITICAL_HIT) {
        play_sound_if_enabled(AUDIO_SPECIAL_SUCCESS);
        create_fullscreen_fade((s16)(attacker->creature.property_flags & ACTOR_BASE_PLAYER_SIDE), 4);
    }
    play_sound_if_enabled(AUDIO_IMPACT_1);
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        start_camera_shake(8, 0x10);
    }
    if (attacker == &dungeon_player_actor->actor && attacker->tail.player.attack_spell_id != SPELL_NONE) {
        return target;
    }
    direction_index = FACING_DIRECTION(attack_facing);
    x = sprite->tile_x + dir_step_x[direction_index] * distance;
    opposite = (direction_index + DIRECTION_COUNT / 2) & DIRECTION_MASK;
    offset_x = (dir_step_x[opposite] << 5) + TILE_SIZE / 2;
    y = sprite->tile_y + dir_step_y[direction_index] * distance;
    offset_y = (dir_step_y[opposite] << 5) + TILE_SIZE / 2;
    transition_effect_legacy((s16)((x << TILE_SHIFT) + offset_x), (s16)((y << TILE_SHIFT) + offset_y),
                             (s16)(attacker->creature.target->creature.ground_height - 48), (s16)attack_elements,
                             attacker->creature.facing);
    return target;
}

/* Uses the supplied target or looks for one at the given distance ahead (zero: on the own tile), updates facing and
 * sets the miss and dodge flags. An accuracy miss skips the attack power, and only a target out of MP, blind,
 * paralyzed or asleep gets a dodge roll. */
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance,
                                        ActorRecord *target) {
    s32 accuracy_roll;
    u8 accuracy;
    s32 low_bit;
    s32 second_bit;
    s32 second_bit_set;
    s32 bit_sum;
    s32 zero = 0;
    u16 attack_facing;
    s32 saved_range_tiles;
    s32 direction_index;
    s32 facing_bits;
    s32 value;
    s32 base_accuracy;
    s32 attack_power;
    ObjectNodeHeader *attacker_node;

    attack_facing = facing;
    saved_range_tiles = distance;
    if (target == NULL) {
        s32 property_flags;
        u32 random_facing;

        attacker_node = NODE_HEADER(actor);
        if ((actor->creature.state_flags & ACTOR_CONFUSED) != 0 &&
            ((property_flags = actor->creature.property_flags) & ACTOR_CONFUSION_ROLLED) == 0) {
            property_flags |= ACTOR_CONFUSION_ROLLED;
            actor->creature.property_flags = property_flags;
            random_facing = facing + ((generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT);
            attack_facing = random_facing;
            actor->creature.facing = random_facing;
        }
    }
    attacker_node = NODE_HEADER(actor);
    facing_bits = attack_facing >> 8;
    direction_index = (facing_bits & DIR_STEP_BYTE_MASK) >> 1;

    start_camera_tracking_of_point_if_near(
        attacker_node, tile_origin(sprite->tile_x) + ((s16)direction_x_offsets[direction_index] >> 1) + TILE_SIZE / 2,
        tile_origin(sprite->tile_y) + ((s16)direction_y_offsets[direction_index] >> 1) + TILE_SIZE / 2,
        actor->creature.ground_height, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    actor->creature.target = target;
    actor->creature.property_flags &= ~ACTOR_ATTACK_MISSED;
    if (target == NULL) {
        /*
         * BUG: The Salamander passes distance zero and no explicit target. The diagonal corner check can still
         * reject a wall beside this same-tile attack, leaving target null and dealing no damage.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if ((check_diagonal_side_height(FACING_DIRECTION(actor->creature.facing), sprite->tile_x, sprite->tile_y,
                                        actor->creature.ground_height - HEIGHT_STEP)
             << 16) != 0) {
            target = find_eligible_actor_at_tile_and_height(
                actor, (u16)(sprite->tile_x + (u16)dir_step_x[direction_index] * saved_range_tiles),
                (u16)(sprite->tile_y + (u16)dir_step_y[direction_index] * saved_range_tiles),
                actor->creature.ground_height);
            actor->creature.target = target;
            if (target == NULL) {
                return NULL;
            }
        } else {
            return NULL;
        }
    }
    target->creature.movement_facing = actor->creature.facing;
    if (target->creature.species != MONSTER_PLAYER &&
        (target->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) == 0 &&
        (target->creature.action_flags & ACTOR_ACTION_PENDING) == 0) {
        target->creature.facing = actor->creature.facing + ANGLE_HALF_TURN;
    }
    actor->creature.property_flags |= ACTOR_ATTACK_MISSED;
    target->creature.property_flags = (target->creature.property_flags | ACTOR_ATTACK_DODGED) & ~ACTOR_ATTACK_ARRIVED;

    accuracy = actor->creature.accuracy;
    value = accuracy;
    accuracy_roll = generate_random_value() & 0xFFFF;

    base_accuracy = (s16)value;
    if (actor->creature.luck != 0) {
        accuracy_roll %= actor->creature.luck;
        accuracy_roll <<= 2;
        value = base_accuracy + accuracy_roll;
    } else {
        value = base_accuracy;
    }

    if (target->creature.species == MONSTER_PLAYER) {
        DungeonItemEntry *shield = target->creature.shield;

        if (shield != NULL && shield->subtype == ITEM_LEATHER_SHIELD) {
            value -= (s16)value >> 2;
        }
    }
    if ((target->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) == 0 &&
        (s16)value < 0x80) {
        return target;
    }
    value = generate_random_value();

    low_bit = value & 1;
    second_bit = value & 2;
    second_bit_set = second_bit != 0;
    bit_sum = low_bit + second_bit_set;

    attack_power = bit_sum + (actor->creature.current_attack + get_clamped_attack_bonus(actor)) * 2;
    actor->creature.attack_power = attack_power;
    if (actor->creature.state_flags & ACTOR_ANGRY) {
        value = actor->creature.luck >> 1;
    } else {
        value = actor->creature.luck >> 6;
    }
    if ((s16)value >= (generate_random_value() & 0x7F)) {
        actor->creature.state_flags |= ACTOR_CRITICAL_HIT;
    } else {
        actor->creature.state_flags &= ~ACTOR_CRITICAL_HIT;
    }
    /*
     * BUG: the luck dodge roll is limited to incapacitated targets and adds an evasion byte left at zero.
     * Capable targets skip the roll entirely.
     * Found and documented by the Azure Dreams community
     * (adrando.com/guide/bugs.html).
     */
    if ((target->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) != 0) {
        s32 dodge_score;
        u8 luck;
        s32 dodge_random;

        dodge_random = generate_random_value() & 0xFFFF;
        luck = target->creature.luck;

        if (luck != 0) {
            value = (dodge_random % target->creature.luck) + zero;
        } else {
            value = 0;
        }
        dodge_score = value + target->creature.evasion;
        if (((s16)dodge_score >> 7) > 0) {
            return target;
        }
    }
    actor->creature.property_flags &= ~ACTOR_ATTACK_MISSED;
    target->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
    if (actor == &dungeon_player_actor->actor) {
        set_packed_2bit_flag(target->creature.species, CATALOG_MARK_AVAILABLE);
    }
    return target;
}

/* Returns an actor's flags under the mask, adding the element of its sword or wand if use_weapon is set, else of its
 * shield. */
s32 get_actor_and_equipment_elements(ActorRecord *actor, s32 mask, s32 use_weapon) {
    s32 shifted_mode;
    s32 base_flags;
    s32 combined_elements;
    s32 bit_or_subtype;
    DungeonItemEntry *shield;
    s32 subtype;
    DungeonItemEntry *weapon;

    base_flags = (u16)actor->creature.property_flags & mask;
    shifted_mode = use_weapon << 16;
    combined_elements = base_flags;
    if (shifted_mode != ELEMENTS_WITH_SHIELD) {
        weapon = actor->creature.weapon;
        if (weapon != NULL) {
            if (weapon->kind == ITEM_KIND_SWORD) {
                subtype = weapon->subtype;
                if (subtype == ITEM_FIRE_SWORD) {
                    bit_or_subtype = mask & ACTOR_ELEMENT_FIRE;
                } else if (subtype == ITEM_BLIZZARD_SWORD) {
                    bit_or_subtype = mask & ACTOR_ELEMENT_WATER;
                } else {
                    bit_or_subtype = ITEM_GULFWIND_SWORD;
                    if (subtype != bit_or_subtype) {
                        return combined_elements;
                    }
                    bit_or_subtype = mask & ACTOR_ELEMENT_WIND;
                }
            } else {
                subtype = weapon->subtype;
                if (subtype == ITEM_SCARLET_WAND) {
                    bit_or_subtype = mask & ACTOR_ELEMENT_FIRE;
                } else if (subtype == ITEM_STREAM_WAND) {
                    bit_or_subtype = mask & ACTOR_ELEMENT_WATER;
                } else {
                    bit_or_subtype = ITEM_GULF_WAND;
                    if (subtype != bit_or_subtype) {
                        return combined_elements;
                    }
                    bit_or_subtype = mask & ACTOR_ELEMENT_WIND;
                }
            }
            combined_elements = base_flags | bit_or_subtype;
        }
        return combined_elements;
    }
    shield = actor->creature.shield;
    if (shield != NULL) {
        subtype = shield->subtype;
        if (subtype == ITEM_SCORCH_SHIELD) {
            bit_or_subtype = mask & ACTOR_ELEMENT_FIRE;
        } else if (subtype == ITEM_ICE_SHIELD) {
            bit_or_subtype = mask & ACTOR_ELEMENT_WATER;
        } else {
            bit_or_subtype = ITEM_EARTH_SHIELD;
            if (subtype != bit_or_subtype) {
                return combined_elements;
            }
            bit_or_subtype = mask & ACTOR_ELEMENT_WIND;
        }
        combined_elements = base_flags | bit_or_subtype;
    }
    return combined_elements;
}

/* Deal elemental damage to a target and start its hit response, unless a mirror status or a Mirror Shield reflects
 * it. */
void apply_attack_power_and_element_effects(ActorRecord *target, s16 base_power, s16 bonus_or_level_marker,
                                            s16 element_hit_flags, s16 hit_angle, ActorRecord *tagged_attacker,
                                            u16 hit_kind) {
    s32 impact_sound;
    s16 affinity_product;
    s32 shown_damage;
    s16 bonus;
    s16 affinity_adjust;
    s32 power;
    s32 target_elements;
    s16 raw_hp_delta;
    s32 direction_offset;
    s32 affinity;
    s32 affinity_shift;
    SpriteFrameState *target_sprite;
    u16 base = base_power;
    s32 base_shift;

    bonus = bonus_or_level_marker;
    affinity = 0;
    if ((target != NULL) && (try_reflect_spell_with_mirror(target, element_hit_flags, tagged_attacker) == 0)) {
        if (bonus_or_level_marker == SPELL_VARIANT_MAGIC_BALL) {
            s32 scaled_base_shift;

            bonus = dungeon_player_actor->actor.creature.level * 4;
            if (bonus >= 0x64) {
                bonus = 0x63;
            }
            scaled_base_shift = base << 16;
            base_shift = scaled_base_shift;
        } else {
            s32 fixed_base_shift;
            fixed_base_shift = base << 16;
            base_shift = fixed_base_shift;
        }
        power = ((base_shift >> 16) + bonus) * 2;
        target->creature.movement_facing = hit_angle;
        if ((target->creature.species != MONSTER_PLAYER) &&
            !(target->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_BLIND | ACTOR_MP_EMPTY)) &&
            !(target->creature.action_flags & ACTOR_ACTION_PENDING)) {
            target->creature.facing = hit_angle + ANGLE_HALF_TURN;
        }
        target->creature.defense_power = (target->creature.current_defense +
                                          get_clamped_defense_bonus(target));
        if (get_entity_effect_value(&target->creature, STATUS_FROG) != 0) {
            target->creature.defense_power >>= 1;
        }
        if (target->creature.defense_power == 0) {
            target->creature.defense_power++;
        }
        target_elements = get_actor_and_equipment_elements(target, ACTOR_ELEMENT_MASK, ELEMENTS_WITH_SHIELD);
        if (element_hit_flags & ACTOR_ELEMENT_FIRE) {
            if (get_entity_effect_value(&target->creature, STATUS_WATER_PROTECT) != 0) {
                power >>= 2;
            } else {
                if (target_elements & ACTOR_ELEMENT_WIND) {
                    affinity += 1;
                }
                if (target_elements & ACTOR_ELEMENT_WATER) {
                    affinity -= 1;
                }
            }
        }
        if (element_hit_flags & ACTOR_ELEMENT_WATER) {
            if (get_entity_effect_value(&target->creature, STATUS_WIND_PROTECT) != 0) {
                power >>= 2;
            } else {
                if (target_elements & ACTOR_ELEMENT_FIRE) {
                    affinity += 1;
                }
                if (target_elements & ACTOR_ELEMENT_WIND) {
                    affinity -= 1;
                }
            }
        }
        if (element_hit_flags & ACTOR_ELEMENT_WIND) {
            if (get_entity_effect_value(&target->creature, STATUS_FIRE_PROTECT) != 0) {
                power >>= 2;
            } else {
                if (target_elements & ACTOR_ELEMENT_WATER) {
                    affinity += 1;
                }
                if (target_elements & ACTOR_ELEMENT_FIRE) {
                    affinity -= 1;
                }
            }
        }
        affinity_shift = affinity << 16;
        affinity_product = power * (affinity_shift >> 16);
        /*
         * BUG: Possible original bug: only negative affinity products are divided by four. A +1 affinity doubles power
         * instead of adding the quarter suggested by the negative branch.
         */
        affinity_adjust = affinity_product;
        if (affinity_product < 0) {
            affinity_adjust = (affinity_product + 3) >> 2;
        }
        power += affinity_adjust;
        raw_hp_delta = (target->creature.defense_power - power) / 2;
        target->creature.hp_delta = raw_hp_delta;
        if (raw_hp_delta >= 0) {
            target->creature.hp_delta = -1;
        }
        target->creature.state_flags |= ACTOR_HURT_BY_EFFECT;
        if (get_entity_effect_value(&target->creature, STATUS_DAMAGE_GUARD) == 0) {
            shown_damage = (s16)(0 - target->creature.hp_delta);
        } else {
            shown_damage = 0;
        }
        create_actor_value_popup(POPUP_NUMBER | POPUP_PALETTE_DAMAGE, target, shown_damage, POPUP_FADE_OUT);
        if (target == &dungeon_player_actor->actor) {
            pending_player_damage_kind = hit_kind;
            clear_player_linked_action_flags();
        }
        target->creature.target = tagged_attacker;
        g_dungeon_status.pending_display_owner = NODE_HEADER(target);
        if (!(NODE_HEADER(target)->sprite->flags & SPRITE_OFFSCREEN)) {
            start_camera_shake(8, 0x10);
        }
        impact_sound = AUDIO_IMPACT_1;
        if (tagged_attacker != NULL && !ATTACKER_HAS_IMPACT_1(tagged_attacker)) {
            impact_sound = AUDIO_IMPACT_2;
        }
        play_sound_if_enabled(impact_sound);
        target_sprite = NODE_HEADER(target)->sprite;
        direction_offset = (target->creature.facing >> 8) & DIR_STEP_BYTE_MASK;
        transition_effect_halfwords((u16)(tile_origin(target_sprite->tile_x) +
                                          ((dir_step_x[direction_offset >> 1] * (TILE_SIZE / 2)) + TILE_SIZE / 2)),
                                    (u16)(tile_origin(target_sprite->tile_y) +
                                          ((dir_step_y[direction_offset >> 1] * (TILE_SIZE / 2)) + TILE_SIZE / 2)),
                                    target->creature.ground_height - 48, element_hit_flags, hit_angle);
    }
}

/* Returns 1 and starts the reflection effect if the target throws the spell back: by a water mirror status, by a
 * wind mirror against water, by a fire mirror against wind, or three times in four by a Mirror Shield. Returns 0 for
 * a hit that cannot be reflected, that has no attacker or that was reflected before (species 0xFF). */
s32 try_reflect_spell_with_mirror(ActorRecord *target, u16 element_hit_flags, ActorRecord *attacker) {
    ActorRecord *defender = target;
    ActorRecord *attacking_actor = attacker;
    DungeonItemEntry *shield;

    if (!(element_hit_flags & HIT_NOT_REFLECTED) && (attacking_actor != NULL)) {
        if (element_hit_flags & ACTOR_ELEMENT_FIRE) {
            if ((get_entity_effect_value(&defender->creature, STATUS_WATER_MIRROR) != 0) &&
                ((s8)attacking_actor->creature.species >= 0)) {
                create_reflected_spell_effect(NODE_HEADER(defender)->position, defender, attacking_actor);
                return 1;
            }
        } else if (element_hit_flags & ACTOR_ELEMENT_WATER) {
            if (((get_entity_effect_value(&defender->creature, STATUS_WATER_MIRROR) != 0) ||
                 (get_entity_effect_value(&defender->creature, STATUS_WIND_MIRROR) != 0)) &&
                ((s8)attacking_actor->creature.species >= 0)) {
                create_reflected_spell_effect(NODE_HEADER(defender)->position, defender, attacking_actor);
                return 1;
            }
        } else if ((element_hit_flags & ACTOR_ELEMENT_WIND) &&
                   ((get_entity_effect_value(&defender->creature, STATUS_WATER_MIRROR) != 0) ||
                    (get_entity_effect_value(&defender->creature, STATUS_FIRE_MIRROR) != 0)) &&
                   ((s8)attacking_actor->creature.species >= 0)) {
            create_reflected_spell_effect(NODE_HEADER(defender)->position, defender, attacking_actor);
            return 1;
        }
        if (attacking_actor != NULL) {
            shield = defender->creature.shield;
            if (shield != NULL) {
                if ((shield->subtype == ITEM_MIRROR_SHIELD) && ((s8)attacking_actor->creature.species >= 0) &&
                    (generate_random_value() & 3)) {
                    create_reflected_spell_effect(NODE_HEADER(defender)->position, defender, attacking_actor);
                    return 1;
                }
                return 0;
            }
            return 0;
        }
        return 0;
    }
    return 0;
}

/* Clears all packed tile heights (0x200 words) and fills in those of the player's room and its border, or outside a
 * room those of the eight tiles around the player. */
void rebuild_packed_tile_heights(void) {
    zero_words(packed_tile_heights, 0x200);
    update_packed_map_levels();
}

/* Update packed map levels for the current region or neighboring tiles, then submit the map. */
void update_packed_map_levels(void) {
    UnalignedRect map_params = { 768, 128, 16, 64 };
    MapGrid *grid;
    SpriteFrameState *reference_sprite;
    DungeonRoom *room;
    DungeonGenerationCell *tile;
    u8 *cell;
    s32 index;
    s16 level;
    s32 lv;
    u8 packed;
    s16 x;
    s16 y;
    s16 x_end_or_direction;   /* the room scan's x end, or the neighbour scan's direction */
    s16 y_end;
    GameWork *gw;

    gw = &g_game_work;
    grid = &gw->map;
    reference_sprite = &reference_tile_object;
    if (reference_sprite->room_index >= 0) {
        room = &dungeon_rooms[reference_sprite->room_index];
        y = room->y - 1;
        x_end_or_direction = room->x + room->w + 1;
        y_end = room->h + y + 2;
        for (; y < y_end; y++) {
            for (x = room->x - 1; x < x_end_or_direction; x++) {
                index = (y << grid->shiftX) + x;
                tile = &generation_cells[index];
                if (tile->kind != CELL_KIND_EMPTY && tile->kind != CELL_KIND_BLOCK) {
                    cell = &packed_tile_heights[index / 2];
                    level = (s16)(tile->height + 0x200) / 64;
                    if (level >= 16) {
                        level = 15;
                    } else if (level <= 0) {
                        level = 1;
                    }
                    lv = level;
                    packed = *cell;
                    if (x & 1) {
                        *cell = packed | (lv << 4);
                    } else {
                        *cell = packed | lv;
                    }
                }
            }
        }
    } else {
        for (x_end_or_direction = 7; x_end_or_direction >= 0; x_end_or_direction--) {
            x = reference_tile_object.tile_x + dir_step_x[x_end_or_direction];
            y = reference_tile_object.tile_y + dir_step_y[x_end_or_direction];
            index = (y << grid->shiftX) + x;
            tile = &generation_cells[index];
            if (tile->kind != CELL_KIND_EMPTY && tile->kind != CELL_KIND_BLOCK) {
                cell = &packed_tile_heights[index / 2];
                level = (s16)(tile->height + 0x200) / 64;
                if (level >= 16) {
                    level = 15;
                } else if (level <= 0) {
                    level = 1;
                }
                lv = level;
                packed = *cell;
                if (x & 1) {
                    *cell = packed | (lv << 4);
                } else {
                    *cell = packed | lv;
                }
            }
        }
    }
    LoadImage(&map_params, (u32 *)packed_tile_heights);
}

/* Recomputes the nonzero packed tile heights from the cells, as 1 to 15, and uploads them. */
void refresh_packed_grid_nibbles(void) {
    UnalignedRect upload_rect;
    UnalignedRect *source_rect;
    u8 *packed_heights;
    u8 *cursor;
    GameWork *game_work;
    MapGrid *grid_dims;
    DungeonGenerationCell *cells;
    s32 first_col;
    s32 dimension_unit;
    s16 next_row;
    s16 row_index;
    s32 row;
    u8 packed_output;
    u8 packed_input;

    source_rect = &tile_height_upload_rect;
    upload_rect = *source_rect;
    packed_input = 0;
    packed_heights = packed_tile_heights;
    cursor = packed_heights;
    row_index = 0;
    game_work = &g_game_work;
    grid_dims = &game_work->map;
    if ((1 << grid_dims->shiftY) > 0) {
        s32 col_index;
        s32 row_bits;
        s32 nibble;
        s32 parity;
        s32 next_col;

        first_col = 0;
        dimension_unit = 1;
        cells = generation_cells;
        do {
            col_index = 0;
            if (first_col < (dimension_unit << grid_dims->shiftX)) {
                row_bits = row_index << 16;
                row = row_bits >> 16;
                do {
                    parity = col_index & 1;
                    if (parity == 0) {
                        packed_input = *cursor;
                        *cursor = 0;
                        nibble = packed_input & 0xF;
                    } else {
                        nibble = packed_input & 0xF0;
                    }
                    if (nibble != 0) {
                        s32 level_bits;
                        s32 packed_pair;
                        s32 raw_level;
                        s32 level;
                        s16 clamped_level;
                        s32 col;

                        col = (s16)col_index;
                        raw_level = (s16)(cells[(row << grid_dims->shiftX) + col].height + 0x200) / 64;
                        clamped_level = raw_level;
                        level = raw_level;
                        if (level >= 0x10) {
                            clamped_level = 15;
                        } else {
                            if (level <= 0) {
                                clamped_level = 1;
                            }
                        }
                        level_bits = clamped_level << 16;
                        level = level_bits >> 16;
                        packed_output = *cursor;
                        if (col_index & 1) {
                            packed_pair = packed_output | (level << 4);
                        } else {
                            packed_pair = packed_output | level;
                        }
                        *cursor = packed_pair;
                    }
                    if (col_index & 1) {
                        next_col = col_index + 1;
                        cursor += 1;
                        col_index = next_col;
                    } else {
                        next_col = col_index + 1;
                        col_index = next_col;
                    }
                } while ((s16)next_col < (dimension_unit << grid_dims->shiftX));
            }
            next_row = row_index + 1;
            row_index = next_row;
        } while (next_row < (dimension_unit << grid_dims->shiftY));
    }
    LoadImage(&upload_rect, (u32 *)packed_heights);
}

/* Pack the height levels of the map's cells into nibbles, upload them and start a white flash of 32 updates. */
void pack_and_submit_cell_height_levels(void) {
    UnalignedRect upload_rect = { 768, 128, 16, 64 };
    MapGrid *config;
    GameWork *dungeon_data;
    u8 *packed_heights;
    u8 *write_ptr;
    DungeonGenerationCell *cells;
    s32 zero;
    s32 one;
    s32 map_size;
    s16 row;
    s32 column;
    s16 next_row;
    s32 row_offset;
    s32 level;
    u16 cell_type;
    s32 packed_levels;
    u8 old_pair;
    s32 level_value;
    s32 next_column;
    s32 next_row_index;
    s32 packed_pair;
    packed_heights = packed_tile_heights;
    write_ptr = packed_heights;
    dungeon_data = &g_game_work;
    config = &dungeon_data->map;
    row = 0;
    if ((1 << config->shiftY) > 0) {
        zero = 0;
        one = 1;
        cells = generation_cells;
        do {
            s32 first_width_shift;
            u16 stride_shift;
            u16 clamped_level;
            s32 row_index;

            column = 0;
            first_width_shift = config->shiftX;
            stride_shift = config->shiftX;
            if (zero < (one << first_width_shift)) {
                row_index = row;
                row_index = (s16)row_index;
                row_offset = row_index << stride_shift;
                while (1) {
                    s32 odd_column_2;

                    row_offset += (s16)column;
                    cell_type = cells[row_offset].kind;
                    if ((cell_type != CELL_KIND_EMPTY) && (cell_type != CELL_KIND_BLOCK)) {
                        s16 raw_level;

                        level_value = (s16)(cells[row_offset].height + 0x200) / 64;
                        clamped_level = level_value;
                        raw_level = level_value;
                        if (raw_level >= 0x10) {
                            clamped_level = 15;
                        } else if (raw_level <= 0) {
                            clamped_level = 1;
                        }
                        level_value = (u32)clamped_level << 16;
                        level = level_value >> 16;
                        packed_levels = *write_ptr;
                        if (column & 1) {
                            packed_pair = packed_levels | (level << 4);
                            *write_ptr = packed_pair;
                        } else {
                            packed_pair = packed_levels | level;
                            *write_ptr = packed_pair;
                        }
                    } else {
                        s32 odd_column;

                        old_pair = *write_ptr;
                        odd_column = column & 1;
                        if (odd_column) {
                            packed_pair = old_pair & 0xF;
                        } else {
                            packed_pair = old_pair & 0xF0;
                        }
                        *write_ptr = packed_pair;
                    }
                    odd_column_2 = column & 1;
                    if (odd_column_2) {
                        write_ptr += 1;
                        next_column = column + 1;
                    } else {
                        next_column = column + 1;
                    }
                    column = next_column;
                    next_column <<= 16;
                    next_column >>= 16;
                    map_size = config->shiftX;
                    stride_shift = config->shiftX;
                    map_size = one << map_size;
                    if (next_column >= map_size) {
                        break;
                    }
                    row_offset = row_index << stride_shift;
                }
            }
            next_row = row + 1;
            row = next_row;
            next_row_index = next_row << 16;
            next_row_index >>= 16;
            map_size = config->shiftY;
            map_size = one << map_size;
        } while (next_row_index < map_size);
    }
    LoadImage(&upload_rect, (u32 *)packed_heights);
    create_fullscreen_fade(FULLSCREEN_FADE_WHITE, 32);
}
