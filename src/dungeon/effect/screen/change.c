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
#include "dungeon/effect/screen/change.h"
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
#include "modules/dungeon_engine_transition_effects_abi_views.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "modules/trap_effects_candidate.h"
#include "shared/entity.h"
#include "modules/dungeon_engine_transition_effects_fragment_b7c20.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/movement_limits.h"
#include "shared/tile_object.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/system/random.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "sdk/libgpu.h"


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
    tile->w = 0x140;
    tile->x0 = 0;
    tile->y0 = 0;
    tile->h = 0xE0;
    intensity = (0xC0 / sprite->depth_bias) * sprite->frame_ticks;
    color_value = intensity;
    render_context = &g_game_work;
    if (sprite->frame_index != 0) {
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


/* Starts an additive full-screen flash that fades out over the given number of updates: white if flag is nonzero,
 * else red. */
void create_fullscreen_fade(s32 flag, s8 frames) {
    void *owner_body;
    ObjectNodeHeader *owner;
    SpriteFrameState *state;
    ObjectNodeHeader *object;

    owner_body = dungeon_player_actor;
    owner = NODE_HEADER(owner_body);
    object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner->next);
    if (object != NULL) {
        state = object->sprite;
        object->update_callback = &draw_fullscreen_fade;
        state->frame_ticks = frames;
        state->depth_bias = frames;
        object->sprite->frame_index = (s16)flag != 0;
    }
}




/* A Live Shield sometimes (1 in 4) turns a quarter of the wearer's HP loss back on the attacker, with a popup and a
 * message. */
void pass_quarter_damage_to_target(ActorRecord *body, ActorRecord *target) {
    u16 direction_aux[2];
    s32 amount;
    s16 signed_amount;
    void *message_start;
    void *message_end;
    DungeonItemEntry *shield;
    SpriteFrameState *source_sprite;
    SpriteFrameState *target_sprite;

    shield = body->creature.shield;
    if (shield != NULL && shield->subtype == ITEM_LIVE_SHIELD && !(generate_random_value() & 3)) {
        amount = body->creature.hp_delta >> 2;
        signed_amount = amount;
        target->creature.hp_delta += amount;
        if (signed_amount != 0) {
            source_sprite = NODE_HEADER(body)->sprite;
            target_sprite = NODE_HEADER(target)->sprite;
            target->creature.target = body;
            target->creature.movement_facing = get_rounded_facing_and_rounding_flag(
                source_sprite->tile_x,
                source_sprite->tile_y,
                target_sprite->tile_x,
                target_sprite->tile_y,
                &direction_aux[0]
                );
            create_actor_value_popup(POPUP_NUMBER | 3, target, -amount, 0);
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



/* Resolve an attack against the linked target and display its damage and effects. */
void *resolve_attack_damage_and_effects(ActorRecord *attacker, SpriteFrameState *sprite, s16 direction, s16 distance) {
    ActorRecord *target;
    u8 *message;
    u8 *cursor;
    SpriteFrameState *target_sprite;
    s32 attack_elements;
    s32 target_elements;
    s16 silent;
    s16 modifier;
    s16 guarded;
    s16 height;
    s16 item;
    s32 slots;
    s32 confused;
    ActorRecord *speaker;
    s32 heading;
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
    silent = 0;
    if (target == NULL) {
        if (attacker == dungeon_player_actor) {
            item = reveal_hidden_trap_in_direction(sprite->tile_x, sprite->tile_y, direction,
                                                         attacker->creature.ground_height);
            if (item >= 0) {
                message = get_unused_text_buffer();
                cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message);
                cursor = append_item_name_with_affixes(&floor_objects[item], cursor);
                cursor = expand_text_control_codes(dungeon_battle_trap_discovered_tail_message, cursor);
                clear_byte_and_advance(cursor);
                display_text_with_fullwidth_adjustment(message);
                play_sound_if_enabled(0x700);
                accumulate_experience_award(attacker, 8);
                create_actor_value_popup(POPUP_EXPERIENCE | 2, attacker, 8, 1);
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
        } else if ((confused = attacker->creature.property_flags & ACTOR_PARTY_MEMBER) || (target->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            speaker = target;
            if (confused) {
                speaker = attacker;
            }
            cursor = append_entity_display_text(speaker, cursor);
            cursor = expand_text_control_codes(dungeon_battle_in_battle_tail_message, cursor);
            silent = 1;
        } else {
            silent = -1;
        }
    }
    target->creature.property_flags |= ACTOR_ATTACK_ARRIVED;
    if (attacker->creature.property_flags & ACTOR_ATTACK_MISSED) {
        create_actor_value_popup(POPUP_NUMBER | 3, target, POPUP_LABEL_MISS, 0);
        species = attacker->creature.species;
        if (species >= 0) {
            if (silent == 0) {
                cursor = append_entity_display_text(target, cursor);
                cursor = expand_text_control_codes(dungeon_battle_deflected_attack_tail_message, cursor);
            }
            if (silent >= 0) {
                clear_byte_and_advance(cursor);
                display_text_with_fullwidth_adjustment(message);
            }
        }
        return NULL;
    }
    if (attacker->creature.weapon != NULL && *(u16 *)attacker->creature.weapon == 0xF0D) {
        target->creature.defense_power = target->creature.current_defense;
    } else {
        target->creature.defense_power = target->creature.current_defense + get_clamped_defense_bonus(target);
    }
    if (get_entity_effect_value(&target->creature, STATUS_FROG) != 0) {
        target->creature.defense_power = target->creature.defense_power >> 1;
    }
    if (target->creature.defense_power == 0) {
        target->creature.defense_power++;
    }
    attack_elements = get_actor_and_equipment_elements(attacker, 7, 1);
    target_elements = get_actor_and_equipment_elements(target, 7, 0);
    if (attack_elements & 1) {
        if (get_entity_effect_value(&target->creature, STATUS_WATER_PROTECT) != 0) {
            attacker->creature.attack_power = attacker->creature.attack_power >> 2;
        } else {
            if (target_elements & 4) {
                modifier++;
            }
            if (target_elements & 2) {
                modifier -= 2;
            }
        }
    }
    if (attack_elements & 2) {
        if (get_entity_effect_value(&target->creature, STATUS_WIND_PROTECT) != 0) {
            attacker->creature.attack_power = attacker->creature.attack_power >> 2;
        } else {
            if (target_elements & 1) {
                modifier++;
            }
            if (target_elements & 4) {
                modifier -= 2;
            }
        }
    }
    if (attack_elements & 4) {
        if (get_entity_effect_value(&target->creature, STATUS_FIRE_PROTECT) != 0) {
            attacker->creature.attack_power = attacker->creature.attack_power >> 2;
        } else {
            if (target_elements & 2) {
                modifier++;
            }
            if (target_elements & 1) {
                modifier -= 2;
            }
        }
    }
    height = attacker->creature.ground_height - target->creature.ground_height;
    if (height >= 0x20) {
        modifier--;
    } else if (height < -0x1F) {
        modifier++;
    }
    attacker->creature.attack_power += (attacker->creature.attack_power * modifier) >> 3;
    slots = count_familiars_for_strength_talent(attacker);
    if (slots != 0) {
        attacker->creature.attack_power += (attacker->creature.attack_power >> 3) * slots;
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
    if (silent == 0) {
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
    if (silent >= 0) {
        clear_byte_and_advance(cursor);
        display_text_with_fullwidth_adjustment(message);
    }
    if (distance == 1) {
        prepare_quarter_damage_return(attacker, target);
    }
    target->creature.state_flags &= ~ACTOR_HURT_BY_EFFECT;
    if (target == dungeon_player_actor) {
        pass_quarter_damage_to_target(target, attacker);
    }
    create_actor_value_popup(POPUP_NUMBER | 3, target, guarded != 0 ? 0 : -target->creature.hp_delta, 0);
    if (target == dungeon_player_actor) {
        clear_player_linked_action_flags();
    }
    target->creature.target = attacker;
    attacker->creature.target = target;
    g_dungeon_status.pending_display_owner = NODE_HEADER(target);
    if (attacker->creature.state_flags & ACTOR_CRITICAL_HIT) {
        play_sound_if_enabled(0x700);
        create_fullscreen_fade((s16)(attacker->creature.property_flags & ACTOR_BASE_PLAYER_SIDE), 4);
    }
    play_sound_if_enabled(AUDIO_IMPACT_1);
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        start_camera_shake(8, 0x10);
    }
    if (attacker == dungeon_player_actor && attacker->tail.player.attack_spell_id != 0) {
        return target;
    }
    heading = (direction >> 9) & 7;
    x = sprite->tile_x + dir_step_x[heading] * distance;
    opposite = (heading + 4) & 7;
    offset_x = (dir_step_x[opposite] << 5) + TILE_SIZE / 2;
    y = sprite->tile_y + dir_step_y[heading] * distance;
    offset_y = (dir_step_y[opposite] << 5) + TILE_SIZE / 2;
    transition_effect_legacy((s16)((x << TILE_SHIFT) + offset_x), (s16)((y << TILE_SHIFT) + offset_y),
                             (s16)(attacker->creature.target->creature.ground_height - 0x30), (s16)attack_elements, attacker->creature.facing);
    return target;
}

/* Finds a directional attack target, updates facing and hit flags, and rolls attack and evasion values. */
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 coordArg, s32 mult, ActorRecord *target) {
    s32 r;
    u8 dance;
    s32 low_bit;
    s32 masked;
    s32 flag;
    s32 sum_2;
    s32 zero = 0;
    u16 coord;
    s32 savedMult;
    s32 direction_index;
    s32 shifted;
    s32 value;
    s32 step;
    ObjectNodeHeader *base;

    coord = coordArg;
    savedMult = mult;
    if (target == 0) {
        s32 f;
        u32 nc;

        base = NODE_HEADER(actor);
        if ((actor->creature.state_flags & ACTOR_CONFUSED) != 0 && ((f = actor->creature.property_flags) & ACTOR_CONFUSION_ROLLED) == 0) {
            f |= ACTOR_CONFUSION_ROLLED;
            actor->creature.property_flags = f;
            nc = coordArg + ((generate_random_value() & 7) << 9);
            coord = nc;
            actor->creature.facing = nc;
        }
    }
    base = NODE_HEADER(actor);
    shifted = coord >> 8;
    direction_index = (shifted & 0xE) >> 1;

    start_camera_tracking_of_point_if_near(base,
                  tile_origin(sprite->tile_x) + ((s16)direction_x_offsets[direction_index] >> 1) + TILE_SIZE / 2,
                  tile_origin(sprite->tile_y) + ((s16)direction_y_offsets[direction_index] >> 1) + TILE_SIZE / 2,
                  actor->creature.ground_height, 8, 0x300);
    actor->creature.target = target;
    actor->creature.property_flags &= ~ACTOR_ATTACK_MISSED;
    if (target == 0) {
        /*
         * BUG: The Salamander passes distance zero and no explicit target. The diagonal corner check can still
         * reject a wall beside this same-tile attack, leaving target null and dealing no damage.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if ((check_diagonal_side_height(FACING_DIRECTION(actor->creature.facing), sprite->tile_x, sprite->tile_y,
                           actor->creature.ground_height - HEIGHT_STEP) << 16) != 0) {
            target = find_eligible_actor_at_tile_and_height(actor,
                                 (u16)(sprite->tile_x + (u16)dir_step_x[direction_index] * savedMult),
                                 (u16)(sprite->tile_y + (u16)dir_step_y[direction_index] * savedMult),
                                 actor->creature.ground_height);
            actor->creature.target = target;
            if (target == 0) {
                return 0;
            }
        } else {
            return 0;
        }
    }
    target->creature.movement_facing = actor->creature.facing;
    if (target->creature.species != 0 && (target->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) == 0 && (target->creature.action_flags & ACTOR_ACTION_PENDING) == 0) {
        target->creature.facing = actor->creature.facing + ANGLE_HALF_TURN;
    }
    actor->creature.property_flags |= ACTOR_ATTACK_MISSED;
    target->creature.property_flags = (target->creature.property_flags | ACTOR_ATTACK_DODGED) & ~ACTOR_ATTACK_ARRIVED;

    dance = actor->creature.accuracy;
    value = dance;
    r = generate_random_value() & 0xFFFF;

    step = (s16)value;
    if (actor->creature.luck != 0) {
        r %= actor->creature.luck;
        r <<= 2;
        value = step + r;
    } else {
        value = step;
    }

    if (target->creature.species == 0) {
        DungeonItemEntry *p = target->creature.shield;

        if (p != 0 && p->subtype == ITEM_LEATHER_SHIELD) {
            value -= (s16)value >> 2;
        }
    }
    if ((target->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) == 0 && (s16)value < 0x80) {
        return target;
    }
    value = generate_random_value();

    low_bit = value & 1;
    masked = value & 2;
    flag = masked != 0;
    sum_2 = low_bit + flag;

    step = sum_2 + (actor->creature.current_attack + get_clamped_attack_bonus(actor)) * 2;
    actor->creature.attack_power = step;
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
        s32 sum;
        u8 d;
        s32 rnd;

        rnd = generate_random_value() & 0xFFFF;
        d = target->creature.luck;

        if (d != 0) {
            value = (rnd % target->creature.luck) + zero;
        } else {
            value = 0;
        }
        sum = value + target->creature.evasion;
        if (((s16)sum >> 7) > 0) {
            return target;
        }
    }
    actor->creature.property_flags &= ~ACTOR_ATTACK_MISSED;
    target->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
    if (actor == dungeon_player_actor) {
        set_packed_2bit_flag(target->creature.species, 0);
    }
    return target;
}


/* Returns an actor's flags under the mask, adding the element of its sword or wand (mode 1) or of its shield (mode
 * 0). */
s32 get_actor_and_equipment_elements(ActorRecord *actor, s32 mask, s32 mode) {
    s32 shifted_mode;
    s32 base_flags;
    s32 flags;
    s32 third_kind;
    DungeonItemEntry *kind_ptr;
    s32 kind;
    DungeonItemEntry *detail;

    base_flags = (u16)actor->creature.property_flags & mask;
    shifted_mode = mode << 16;
    flags = base_flags;
    if (shifted_mode != 0) {
        detail = actor->creature.weapon;
        if (detail != NULL) {
            if (detail->kind == ITEM_KIND_SWORD) {
                kind = detail->subtype;
                if (kind == ITEM_FIRE_SWORD) {
                    third_kind = mask & 1;
                } else if (kind == ITEM_BLIZZARD_SWORD) {
                    third_kind = mask & 2;
                } else {
                    third_kind = ITEM_GULFWIND_SWORD;
                    if (kind != third_kind) {
                        return flags;
                    }
                    third_kind = mask & 4;
                }
            } else {
                kind = detail->subtype;
                if (kind == ITEM_SCARLET_WAND) {
                    third_kind = mask & 1;
                } else if (kind == ITEM_STREAM_WAND) {
                    third_kind = mask & 2;
                } else {
                    third_kind = ITEM_GULF_WAND;
                    if (kind != third_kind) {
                        return flags;
                    }
                    third_kind = mask & 4;
                }
            }
            flags = base_flags | third_kind;
        }
        return flags;
    }
    kind_ptr = actor->creature.shield;
    if (kind_ptr != NULL) {
        kind = kind_ptr->subtype;
        if (kind == ITEM_SCORCH_SHIELD) {
            third_kind = mask & 1;
        } else if (kind == ITEM_ICE_SHIELD) {
            third_kind = mask & 2;
        } else {
            third_kind = ITEM_EARTH_SHIELD;
            if (kind != third_kind) {
                return flags;
            }
            third_kind = mask & 4;
        }
        flags = base_flags | third_kind;
    }
    return flags;
}

/* Compute elemental damage for a target and trigger its hit response. */
void apply_attack_power_and_element_effects(ActorRecord *target, s16 base_power, s16 power_bonus, s16 elements,
                   s16 hit_angle, ActorRecord *attacker, u16 hit_kind) {
    s32 event_id;
    s16 affinity_product;
    s32 shown_damage;
    s16 bonus;
    s16 affinity_adjust;
    s32 power;
    s32 target_elements;
    s16 damage_delta;
    s32 direction_offset;
    s32 affinity;
    s32 affinity_shift;
    SpriteFrameState *position;
    s32 source_bits;
    u16 base = base_power;
    s32 base_shift;

    bonus = power_bonus;
    affinity = 0;
    if ((target != 0) && (try_reflect_spell_with_mirror(target, elements, attacker) == 0)) {
        if (power_bonus == 0xFF) {
            s32 scaled_base_shift;

            bonus = dungeon_player_actor->creature.level * 4;
            if (bonus >= 0x64) {
                bonus = 0x63;
            }
            scaled_base_shift = base << 0x10;
            base_shift = scaled_base_shift;
        } else {
            s32 fixed_base_shift;
            fixed_base_shift = base << 0x10;
            base_shift = fixed_base_shift;
        }
        power = ((base_shift >> 0x10) + bonus) * 2;
        target->creature.movement_facing = hit_angle;
        if ((target->creature.species != 0)
            && !(target->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_BLIND | ACTOR_MP_EMPTY))
            && !(target->creature.action_flags & ACTOR_ACTION_PENDING)) {
            target->creature.facing = hit_angle + ANGLE_HALF_TURN;
        }
        target->creature.defense_power = (target->creature.current_defense
            + get_clamped_defense_bonus(target));
        if (get_entity_effect_value(&target->creature, STATUS_FROG) != 0) {
            target->creature.defense_power >>= 1;
        }
        if (target->creature.defense_power == 0) {
            target->creature.defense_power++;
        }
        target_elements = get_actor_and_equipment_elements(target, 7, 0);
        if (elements & 1) {
            if (get_entity_effect_value(&target->creature, STATUS_WATER_PROTECT) != 0) {
                power >>= 2;
            } else {
                if (target_elements & 4) {
                    affinity += 1;
                }
                if (target_elements & 2) {
                    affinity -= 1;
                }
            }
        }
        if (elements & 2) {
            if (get_entity_effect_value(&target->creature, STATUS_WIND_PROTECT) != 0) {
                power >>= 2;
            } else {
                if (target_elements & 1) {
                    affinity += 1;
                }
                if (target_elements & 4) {
                    affinity -= 1;
                }
            }
        }
        if (elements & 4) {
            if (get_entity_effect_value(&target->creature, STATUS_FIRE_PROTECT) != 0) {
                power >>= 2;
            } else {
                if (target_elements & 2) {
                    affinity += 1;
                }
                if (target_elements & 1) {
                    affinity -= 1;
                }
            }
        }
        affinity_shift = affinity << 0x10;
        affinity_product = power * (affinity_shift >> 0x10);
        /*
         * BUG: Possible original bug: only negative affinity products are divided by four. A +1 affinity doubles power
         * instead of adding the quarter suggested by the negative branch.
         */
        affinity_adjust = affinity_product;
        if (affinity_product < 0) {
            affinity_adjust = (affinity_product + 3) >> 2;
        }
        power += affinity_adjust;
        damage_delta = (target->creature.defense_power - power) / 2;
        target->creature.hp_delta = damage_delta;
        if (damage_delta >= 0) {
            target->creature.hp_delta = -1;
        }
        target->creature.state_flags |= ACTOR_HURT_BY_EFFECT;
        if (get_entity_effect_value(&target->creature, STATUS_DAMAGE_GUARD) == 0) {
            shown_damage = (s16) (0 - target->creature.hp_delta);
        } else {
            shown_damage = 0;
        }
        create_actor_value_popup(POPUP_NUMBER | 3, target, shown_damage, 0);
        if (target == dungeon_player_actor) {
            pending_player_damage_kind = hit_kind;
            clear_player_linked_action_flags();
        }
        /* A caller marks the attacker pointer with bit 29 to choose the other hit sound. */
        source_bits = (unsigned long)attacker;
        target->creature.target = attacker;
        g_dungeon_status.pending_display_owner = NODE_HEADER(target);
        if (!(NODE_HEADER(target)->sprite->flags & SPRITE_OFFSCREEN)) {
            start_camera_shake(8, 0x10);
        }
        event_id = AUDIO_IMPACT_1;
        if ((source_bits != 0) && !(source_bits & 0x20000000)) {
            event_id = AUDIO_IMPACT_2;
        }
        play_sound_if_enabled(event_id);
        position = NODE_HEADER(target)->sprite;
        direction_offset = (target->creature.facing >> 8) & 0xE;
        transition_effect_halfwords(
            (u16) (tile_origin(position->tile_x) + ((dir_step_x[direction_offset >> 1] * (TILE_SIZE / 2)) + TILE_SIZE / 2)),
            (u16) (tile_origin(position->tile_y) + ((dir_step_y[direction_offset >> 1] * (TILE_SIZE / 2)) + TILE_SIZE / 2)),
            target->creature.ground_height - 0x30,
            elements, hit_angle);
    }
}



/*
 * Tests actor effects and a linked item chance, creating a pulsing effect and returning 1 when an
 * effect is triggered.
 */
s32 try_reflect_spell_with_mirror(ActorRecord *actor, u16 flags, ActorRecord *record_in) {
    ActorRecord *entity = actor;
    ActorRecord *record = record_in;
    DungeonItemEntry *value_ptr;

    if (!(flags & 8) && (record != NULL)) {
        if (flags & 1) {
            if ((get_entity_effect_value(&entity->creature, STATUS_WATER_MIRROR) != 0) && ((s8)record->creature.species >= 0)) {
                create_reflected_spell_effect(NODE_HEADER(entity)->position, entity, record);
                return 1;
            }
        } else if (flags & 2) {
            if (((get_entity_effect_value(&entity->creature, STATUS_WATER_MIRROR) != 0) || (get_entity_effect_value(&entity->creature, STATUS_WIND_MIRROR) != 0))
                && ((s8)record->creature.species >= 0)) {
                create_reflected_spell_effect(NODE_HEADER(entity)->position, entity, record);
                return 1;
            }
        } else if ((flags & 4) && ((get_entity_effect_value(&entity->creature, STATUS_WATER_MIRROR) != 0) || (get_entity_effect_value(&entity->creature, STATUS_FIRE_MIRROR) != 0)) && ((s8)record->creature.species >= 0)) {
            create_reflected_spell_effect(NODE_HEADER(entity)->position, entity, record);
            return 1;
        }
        if (record != NULL) {
            value_ptr = entity->creature.shield;
            if (value_ptr != NULL) {
                if ((value_ptr->subtype == ITEM_MIRROR_SHIELD) && ((s8)record->creature.species >= 0) && (generate_random_value() & 3)) {
                    create_reflected_spell_effect(NODE_HEADER(entity)->position, entity, record);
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

/* Process the 0x200-byte global buffer and run the follow-up routine. */
void rebuild_packed_tile_heights(void) {
    zero_words(packed_tile_heights, 0x200);
    update_packed_map_levels();
}

/* Update packed map levels for the current region or neighboring tiles, then submit the map. */
void update_packed_map_levels(void) {
    UnalignedRect map_params = { 768, 128, 16, 64 };
    MapGrid *grid;
    SpriteFrameState *obj;
    DungeonRoom *room;
    DungeonGenerationCell *tile;
    u8 *cell;
    s32 index;
    s16 level;
    s32 lv;
    u8 packed;
    s16 x;
    s16 y;
    s16 n;   /* the room scan's x end, then the neighbour scan's direction */
    s16 y_end;
    GameWork *gw;

    gw = &g_game_work;
    grid = &gw->map;
    obj = &reference_tile_object;
    if (obj->room_index >= 0) {
        room = &dungeon_rooms[obj->room_index];
        y = room->y - 1;
        n = room->x + room->w + 1;
        y_end = room->h + y + 2;
        for (; y < y_end; y++) {
            for (x = room->x - 1; x < n; x++) {
                index = (y << grid->shiftX) + x;
                tile = &generation_cells[index];
                if (tile->kind != 0 && tile->kind != 3) {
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
        for (n = 7; n >= 0; n--) {
            x = reference_tile_object.tile_x + dir_step_x[n];
            y = reference_tile_object.tile_y + dir_step_y[n];
            index = (y << grid->shiftX) + x;
            tile = &generation_cells[index];
            if (tile->kind != 0 && tile->kind != 3) {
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

/* Refresh nonzero packed grid nibbles from clamped table values, then pass on the saved data. */
void refresh_packed_grid_nibbles(void) {
    UnalignedRect saved_data;
    UnalignedRect *data_source;
    u8 *base;
    u8 *cursor;
    GameWork *state;
    MapGrid *grid_dims;
    DungeonGenerationCell *table;
    s32 first_col;
    s32 dimension_unit;
    s16 next_row;
    s16 row_index;
    s32 row;
    u8 packed_output;
    u8 packed_input;

    data_source = &tile_height_upload_rect;
    saved_data = *data_source;
    packed_input = 0;
    base = packed_tile_heights;
    cursor = base;
    row_index = 0;
    state = &g_game_work;
    grid_dims = &state->map;
    if ((1 << grid_dims->shiftY) > 0) {
        s32 col_index;
        s32 nibble_mask;
        s32 next_col;

        first_col = 0;
        dimension_unit = 1;
        table = generation_cells;
        do {
            col_index = 0;
            if (first_col < (dimension_unit << grid_dims->shiftX)) {
                nibble_mask = row_index << 16;
                row = nibble_mask >> 16;
                do {
                    nibble_mask = col_index & 1;
                    if (nibble_mask == 0) {
                        packed_input = *cursor;
                        *cursor = 0;
                        nibble_mask = packed_input & 0xF;
                    } else {
                        nibble_mask = packed_input & 0xF0;
                    }
                    if (nibble_mask != 0) {
                        s32 value_bits;
                        s32 value_bits_2;
                        s32 level;
                        s16 clamped_level;
                        s32 col;

                        col = (s16) col_index;
                        value_bits_2 = (s16) (table[(row << grid_dims->shiftX) + col].height + 0x200) / 64;
                        clamped_level = value_bits_2;
                        level = value_bits_2;
                        if (level >= 0x10) {
                            clamped_level = 15;
                        } else {
                            if (level <= 0) {
                                clamped_level = 1;
                            }
                        }
                        value_bits = clamped_level << 0x10;
                        level = value_bits >> 0x10;
                        packed_output = *cursor;
                        if (col_index & 1) {
                            value_bits = packed_output | (level << 4);
                        } else {
                            value_bits = packed_output | level;
                        }
                        *cursor = value_bits;
                    }
                    if (col_index & 1) {
                        next_col = col_index + 1;
                        cursor += 1;
                        col_index = next_col;
                    } else {
                        next_col = col_index + 1;
                        col_index = next_col;
                    }
                } while ((s16) next_col < (dimension_unit << grid_dims->shiftX));
            }
            next_row = row_index + 1;
            row_index = next_row;
        } while (next_row < (dimension_unit << grid_dims->shiftY));
    }
    LoadImage(&saved_data, (u32 *)base);
}
struct Other;

/* Pack dungeon cell height levels into nibbles and submit the buffer. */
void pack_and_submit_cell_height_levels(void) {
    UnalignedRect upload_pair = { 768, 128, 16, 64 };
    MapGrid *config;
    GameWork *dungeon_data;
    u8 *buffer;
    u8 *write_ptr;
    DungeonGenerationCell *cells;
    s32 zero;
    s32 one;
    s32 width_shift;
    s16 row;
    s32 column;
    s16 next_row;
    s32 row_offset;
    s32 level;
    u16 cell_type;
    s32 packed_levels;
    u8 packed_empty;
    s32 value;
    buffer = packed_tile_heights;
    write_ptr = buffer;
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

                    row_offset += (s16) column;
                    cell_type = cells[row_offset].kind;
                    if ((cell_type != 0) && (cell_type != 3)) {
                        s16 raw_level;

                        value = (s16) (cells[row_offset].height + 0x200) / 64;
                        stride_shift = value;
                        raw_level = value;
                        if (raw_level >= 0x10) {
                            stride_shift = 15;
                        } else if (raw_level <= 0) {
                            stride_shift = 1;
                        }
                        value = (u32) stride_shift << 16;
                        level = value >> 16;
                        packed_levels = *write_ptr;
                        if (column & 1) {
                            value = packed_levels | (level << 4);
                            *write_ptr = value;
                        } else {
                            value = packed_levels | level;
                            *write_ptr = value;
                        }
                    } else {
                        s32 odd_column;

                        packed_empty = *write_ptr;
                        odd_column = column & 1;
                        if (odd_column) {
                            value = packed_empty & 0xF;
                        } else {
                            value = packed_empty & 0xF0;
                        }
                        *write_ptr = value;
                    }
                    odd_column_2 = column & 1;
                    if (odd_column_2) {
                        write_ptr += 1;
                        value = column + 1;
                    } else {
                        value = column + 1;
                    }
                    column = value;
                    value <<= 16;
                    value >>= 16;
                    width_shift = config->shiftX;
                    stride_shift = config->shiftX;
                    width_shift = one << width_shift;
                    if (value >= width_shift) {
                        break;
                    }
                    row_offset = row_index << stride_shift;
                }
            }
            next_row = row + 1;
            row = next_row;
            value = next_row << 16;
            value >>= 16;
            width_shift = config->shiftY;
            width_shift = one << width_shift;
        } while (value < width_shift);
    }
    LoadImage(&upload_pair, (u32 *)buffer);
    create_fullscreen_fade(1, 0x20);
}
