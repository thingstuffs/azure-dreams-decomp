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
#include "shared/tile_object.h"



struct S_8003E2D8;
typedef struct S_8003E2D8 S_8003E2D8;
extern s32 AddPrim(void *, void *);
extern s32 SetTile(void *, s32);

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
    intensity = (0xC0 / sprite->depth_bias) * (s8)sprite->frame_ticks;
    color_value = intensity;
    render_context = &g_game_work;
    if (sprite->frame_index != 0) {
        tile->r0 = tile->g0 = tile->b0 = color_value;
    } else {
        /* BYTES: The color and command are stored together before SetTile. */
        *(s32 *)&tile->r0 = color_value;
    }
    SetTile(packet, intensity);
    tile = packet;
    tile->code |= 2;
    AddPrim(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], tile);

    packet = render_context->draw_buffer->packetCursor;
    mode = packet;
    render_context->draw_buffer->packetCursor = mode + 1;
    /* Preserve the ordering link while setting the command count. */
    ((GpuLinkTag *)&mode->tag)->len = 1;
    mode->code[0] = 0xE1000020;
    AddPrim(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);
    sprite->frame_ticks--;
    if ((s8)((s8)sprite->frame_ticks) == 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}


/* Creates a type 0x212 object and initializes its flag and value. */
void create_fullscreen_fade(s32 flag, s8 frames) {
    void *owner_body;
    ObjectNodeHeader *owner;
    SpriteFrameState *state;
    ObjectNodeHeader *object;

    owner_body = dungeon_actor_ring_anchor;
    owner = NODE_HEADER(owner_body);
    object = allocate_list_node(0x212, &owner->next);
    if (object != NULL) {
        state = object->sprite;
        object->update_callback = &draw_fullscreen_fade;
        state->frame_ticks = frames;
        state->depth_bias = frames;
        object->sprite->frame_index = (s16)flag != 0;
    }
}


s32 generate_random_value(void);


/* Randomly adds a quarter of the source value to the target and reports the change. */
void pass_quarter_damage_to_target(ActorRecord *body, ActorRecord *target) {
    u16 direction_aux[2];
    s32 amount;
    s16 signed_amount;
    void *message_start;
    void *message_end;
    DungeonItemEntry *shield;
    SpriteFrameState *source_sprite;
    SpriteFrameState *target_sprite;

    shield = body->shield;
    if (shield != NULL && shield->subtype == 0xB && !(generate_random_value() & 3)) {
        amount = (s16)((u16)body->hp_delta) >> 2;
        signed_amount = amount;
        target->hp_delta += amount;
        if (signed_amount != 0) {
            source_sprite = NODE_HEADER(body)->sprite;
            target_sprite = NODE_HEADER(target)->sprite;
            target->target = body;
            target->movement_facing = get_rounded_facing_and_rounding_flag(
                source_sprite->tile_x,
                source_sprite->tile_y,
                target_sprite->tile_x,
                target_sprite->tile_y,
                &direction_aux[0]
                );
            create_actor_value_popup(3, target, -amount, 0);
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


extern u8 D_800E0000[];

/* Resolve an attack against the linked target and display its damage and effects. */
void *resolve_attack_damage_and_effects(ActorRecord *attacker, SpriteFrameState *sprite, s16 direction, s16 distance) {
    s16 tile_result;
    s16 height_diff;
    s32 damage;
    s16 message_state;
    s32 d;
    s32 opp;
    s32 x;
    s32 y;
    s32 ox;
    s32 oy;
    s32 target_elements;
    u32 attack_elements;
    void *message_start;
    s32 attack_bonus;
    s8 attacker_kind;
    s32 attacker_blocked;
    void *message_cursor;
    s32 modifier;
    u16 *attack_script;
    u16 target_traits;
    void *target_data;
    ActorRecord *target;
    void *blocked_actor;

    modifier = 0;
    attacker->target_tile_x = attacker->target_tile_y = 0;
    target = attacker->target;
    message_state = 0;
    if (target == NULL) {
        if (attacker == dungeon_actor_ring_anchor) {
            tile_result = find_directional_entry_and_clear_flag(sprite->tile_x, sprite->tile_y,
                direction, attacker->ground_height);
            if (tile_result >= 0) {
                message_start = get_unused_text_buffer();
                message_cursor = write_text_byte_and_advance(8, message_start);
                message_cursor = append_item_name_with_affixes(&floor_objects[tile_result], message_cursor);
                message_cursor = expand_text_control_codes(dungeon_battle_trap_discovered_tail_message, message_cursor);
                clear_byte_and_advance(message_cursor);
                display_text_with_fullwidth_adjustment(message_start);
                play_sound_if_enabled(0x700);
                accumulate_experience_award(attacker, 8);
                create_actor_value_popup(0x82, attacker, 8, 1);
            }
        }
        return NULL;
    }
    message_start = get_unused_text_buffer();
    message_cursor = message_start;
    attacker_kind = attacker->species;
    if (attacker_kind >= 0) {
        target_data = NODE_HEADER(target)->sprite;
        target_traits = ((SpriteFrameState *)target_data)->flags;
        if (!(sprite->flags & target_traits & SPRITE_OFFSCREEN)
            || (((u8)attacker->species == MONSTER_STEALTH) && (attacker->action_data.halves.high != 0) && !(target_traits & 0x8000))) {
            message_cursor = append_entity_display_text(attacker, message_start);
            message_cursor = expand_text_control_codes(dungeon_battle_attack_possessive_tail_message, message_cursor);
            message_cursor = write_text_byte_and_advance(0xA, message_cursor);
        } else {
            attacker_blocked = attacker->flags14 & ACTOR_PARTY_MEMBER;
            if ((attacker_blocked != 0) || (message_state = -1, ((target->flags14 & ACTOR_PARTY_MEMBER) != 0))) {
                blocked_actor = target;
                if (attacker_blocked != 0) {
                    blocked_actor = attacker;
                }
                message_cursor = append_entity_display_text(blocked_actor, message_cursor);
                message_cursor = expand_text_control_codes(dungeon_battle_in_battle_tail_message, message_cursor);
                message_state = 1;
            }
        }
        target->flags14 |= 0x01000000;
    } else {
        target->flags14 |= 0x01000000;
    }
    if (attacker->flags14 & ACTOR_ATTACK_MISSED) {
        create_actor_value_popup(3, target, -1, 0);
        if ((s8)attacker->species >= 0) {
            if (message_state == 0) {
                message_cursor = append_entity_display_text(target, message_cursor);
                message_cursor = expand_text_control_codes(dungeon_battle_deflected_attack_tail_message, message_cursor);
            }
            if (message_state >= 0) {
                clear_byte_and_advance(message_cursor);
                display_text_with_fullwidth_adjustment(message_start);
            }
        }
        return NULL;
    }
    attack_script = (u16 *)attacker->weapon;
    if ((attack_script != NULL) && (*attack_script == 0xF0D)) {
        target->defense_power = target->current_defense;
    } else {
        target->defense_power = target->current_defense + get_shield_defense_bonus(target);
    }
    if ((s16)get_entity_effect_value(target, STATUS_FROG) != 0) {
        target->defense_power = (s16)target->defense_power >> 1;
    }
    if (target->defense_power == 0) {
        target->defense_power++;
    }
    attack_elements = get_masked_record_flags(attacker, 7, 1);
    target_elements = get_masked_record_flags(target, 7, 0);
    if (attack_elements & 1) {
        if ((s16)get_entity_effect_value(target, STATUS_WATER_PROTECT) != 0) {
            attacker->attack_power = (s16)attacker->attack_power >> 2;
        } else {
            if (target_elements & 4) {
                modifier += 1;
            }
            if (target_elements & 2) {
                modifier -= 2;
            }
        }
    }
    if (attack_elements & 2) {
        if ((s16)get_entity_effect_value(target, STATUS_WIND_PROTECT) != 0) {
            attacker->attack_power = (s16)attacker->attack_power >> 2;
        } else {
            if (target_elements & 1) {
                modifier += 1;
            }
            if (target_elements & 4) {
                modifier -= 2;
            }
        }
    }
    if (attack_elements & 4) {
        if ((s16)get_entity_effect_value(target, STATUS_FIRE_PROTECT) != 0) {
            attacker->attack_power = (s16)attacker->attack_power >> 2;
        } else {
            if (target_elements & 2) {
                modifier += 1;
            }
            if (target_elements & 1) {
                modifier -= 2;
            }
        }
    }
    height_diff = attacker->ground_height - target->ground_height;
    if (height_diff >= 0x20) {
        modifier--;
    } else if (height_diff < -0x1F) {
        modifier++;
    }
    attacker->attack_power += ((s16)attacker->attack_power * (s16)modifier) >> 3;
    attack_bonus = count_occupied_entity_slots(attacker);
    if (attack_bonus != 0) {
        attacker->attack_power += ((s16)attacker->attack_power >> 3) * attack_bonus;
    }
    if (attacker->flags1C & ACTOR_CRITICAL_HIT) {
        height_diff = (target->defense_power - (s16)attacker->attack_power) / 2;
        target->hp_delta = height_diff + height_diff / 2;
    } else {
        target->hp_delta = (target->defense_power - (s16)attacker->attack_power) / 2;
    }
    if (target->hp_delta >= 0) {
        target->hp_delta = -1;
    }
    modifier = get_entity_effect_value(target, STATUS_DAMAGE_GUARD);
    if (message_state == 0) {
        message_cursor = append_entity_display_text(target, message_cursor);
        if (attacker->flags14 & ACTOR_CLASS_ENABLED) {
            message_cursor = expand_text_control_codes(dungeon_battle_damage_infix_message, message_cursor);
        } else {
            message_cursor = expand_text_control_codes(dungeon_battle_suffered_infix_message, message_cursor);
        }
        if ((s16)modifier != 0) {
            message_cursor = format_fullwidth_decimal(0, message_cursor);
        } else {
            message_cursor = format_fullwidth_decimal(-target->hp_delta, message_cursor);
        }
        message_cursor = expand_text_control_codes(dungeon_battle_damage_tail_message, message_cursor);
    }
    if (message_state >= 0) {
        clear_byte_and_advance(message_cursor);
        display_text_with_fullwidth_adjustment(message_start);
    }
    if (distance == 1) {
        prepare_quarter_damage_return(attacker, target);
    }
    /* BYTES: This use loads dungeon_actor_ring_anchor through the page base. Naming it here makes the later test share the address. */
    target_data = *(ActorRecord **)(D_800E0000 + 0x3D7C);
    target->flags1C &= 0xDFFFFFFF;
    if (target == target_data) {
        pass_quarter_damage_to_target(target, attacker);
    }
    damage = 0;
    if ((s16)modifier == 0) {
        damage = (s16)-target->hp_delta;
    }
    create_actor_value_popup(3, target, damage, 0);
    if (target == dungeon_actor_ring_anchor) {
        clear_player_linked_action_flags();
    }
    target->target = attacker;
    attacker->target = target;
    g_dungeon_status.pending_display_owner = NODE_HEADER(target);
    if (attacker->flags1C & ACTOR_CRITICAL_HIT) {
        play_sound_if_enabled(0x700);
        create_fullscreen_fade((s16)attacker->flags14 & ACTOR_CLASS_ENABLED, 4);
    }
    play_sound_if_enabled(0x601);
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        initialize_timed_motion_step(8, 0x10);
    }
    if (attacker == dungeon_actor_ring_anchor && attacker->tail.player.attack_spell_id != 0) {
        return target;
    }
    d = (u16)direction >> 9 & 7;
    x = sprite->tile_x + dir_step_x[d] * distance;
    opp = (d + 4) & 7;
    ox = (dir_step_x[opp] << 5) + 0x20;
    y = sprite->tile_y + dir_step_y[d] * distance;
    oy = (dir_step_y[opp] << 5) + 0x20;
    transition_effect_legacy((s16)((x << 6) + ox), (s16)((y << 6) + oy),
        (s16)(attacker->target->ground_height - 0x30), (s16)attack_elements,
        attacker->facing);
    return target;
}

extern s32 generate_random_value(void);
extern void *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 height);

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
        if ((actor->flags1C & ACTOR_CONFUSED) != 0 && ((f = actor->flags14) & 0x80000000) == 0) {
            f |= ACTOR_CONFUSION_ROLLED;
            actor->flags14 = f;
            nc = coordArg + ((generate_random_value() & 7) << 9);
            coord = nc;
            actor->facing = nc;
        }
    }
    base = NODE_HEADER(actor);
    shifted = coord >> 8;
    direction_index = (shifted & 0xE) >> 1;

    setup_object_within_planar_range(base,
                  (sprite->tile_x << 6) + ((s16)direction_x_offsets[direction_index] >> 1) + 0x20,
                  (sprite->tile_y << 6) + ((s16)direction_y_offsets[direction_index] >> 1) + 0x20,
                  actor->ground_height, 8, 0x300);
    actor->target = target;
    actor->flags14 &= ~0x4000000;
    if (target == 0) {
        /*
         * BUG: The Salamander passes distance zero and no explicit target. The diagonal corner check can still
         * reject a wall beside this same-tile attack, leaving target null and dealing no damage.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if ((check_diagonal_side_height((actor->facing >> 9) & 7, sprite->tile_x, sprite->tile_y,
                           ((u16)(actor->ground_height)) - 0x20) << 16) != 0) {
            target = find_eligible_actor_at_tile_and_height(actor,
                                 (u16)(sprite->tile_x + (u16)dir_step_x[direction_index] * savedMult),
                                 (u16)(sprite->tile_y + (u16)dir_step_y[direction_index] * savedMult),
                                 actor->ground_height);
            actor->target = target;
            if (target == 0) {
                return 0;
            }
        } else {
            return 0;
        }
    }
    target->movement_facing = actor->facing;
    if (target->species != 0 && (target->flags1C & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) == 0 && (target->action_flags & ACTOR_ACTION_PENDING) == 0) {
        target->facing = actor->facing + 0x800;
    }
    actor->flags14 |= ACTOR_ATTACK_MISSED;
    target->flags14 = (target->flags14 | ACTOR_ATTACK_DODGED) & ~0x1000000;

    dance = actor->accuracy;
    value = dance;
    r = generate_random_value() & 0xFFFF;

    step = (s16)value;
    if (actor->luck != 0) {
        r %= actor->luck;
        r <<= 2;
        value = step + r;
    } else {
        value = step;
    }

    if (target->species == 0) {
        DungeonItemEntry *p = target->shield;

        if (p != 0 && p->subtype == 2) {
            value -= (s16)value >> 2;
        }
    }
    if ((target->flags1C & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) == 0 && (s16)value < 0x80) {
        return target;
    }
    value = generate_random_value();

    low_bit = value & 1;
    masked = value & 2;
    flag = masked != 0;
    sum_2 = low_bit + flag;
        
    step = sum_2 + (actor->current_attack + (s16)get_clamped_adjusted_value(actor)) * 2;
    actor->attack_power = step;
    if (actor->flags1C & ACTOR_ANGRY) {
        value = actor->luck >> 1;
    } else {
        value = actor->luck >> 6;
    }
    if ((s16)value >= (s32)(generate_random_value() & 0x7F)) {
        actor->flags1C |= ACTOR_CRITICAL_HIT;
    } else {
        actor->flags1C &= ~0x1000000;
    }
    /*
     * BUG: the luck dodge roll is limited to incapacitated targets and adds an evasion byte left at zero.
     * Capable targets skip the roll entirely.
     * Found and documented by the Azure Dreams community
     * (adrando.com/guide/bugs.html).
     */
    if ((target->flags1C & (ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP)) != 0) {
        s32 sum;
        u8 d;
        s32 rnd;

        rnd = generate_random_value() & 0xFFFF;
        d = target->luck;

        if (d != 0) {
            value = (rnd % target->luck) + zero;
        } else {
            value = 0;
        }
        sum = value + target->unk_70;
        if (((s16)sum >> 7) > 0) {
            return target;
        }
    }
    actor->flags14 &= ~0x4000000;
    target->flags14 &= ~0x20000;
    if (actor == dungeon_actor_ring_anchor) {
        set_packed_2bit_flag(target->species, 0);
    }
    return target;
}



/* Returns masked record flags augmented by the selected kind. */
s32 get_masked_record_flags(ActorRecord *actor, s32 mask, s32 mode) {
    s32 shifted_mode;
    s32 base_flags;
    s32 flags;
    s32 third_kind;
    DungeonItemEntry *kind_ptr;
    s32 kind;
    DungeonItemEntry *detail;

    base_flags = (u16)actor->flags14 & mask;
    shifted_mode = mode << 16;
    flags = base_flags;
    if (shifted_mode != 0) {
        detail = actor->weapon;
        if (detail != NULL) {
            if (detail->kind == ITEM_KIND_SWORD) {
                kind = detail->subtype;
                if (kind == 5) {
                    third_kind = mask & 1;
                } else if (kind == 6) {
                    third_kind = mask & 2;
                } else {
                    third_kind = 7;
                    if (kind != third_kind) {
                        return flags;
                    }
                    third_kind = mask & 4;
                }
            } else {
                kind = detail->subtype;
                if (kind == 6) {
                    third_kind = mask & 1;
                } else if (kind == 7) {
                    third_kind = mask & 2;
                } else {
                    third_kind = 8;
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
    kind_ptr = actor->shield;
    if (kind_ptr != NULL) {
        kind = kind_ptr->subtype;
        if (kind == 8) {
            third_kind = mask & 1;
        } else if (kind == 9) {
            third_kind = mask & 2;
        } else {
            third_kind = 10;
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
                   s16 hit_angle, void *attacker, u16 hit_kind) {
    s32 event_id;
    s16 affinity_product;
    s32 shown_damage;
    s16 bonus;
    s16 affinity_adjust;
    s32 power;
    s32 target_elements;
    s32 damage_delta;
    s32 direction_offset;
    s32 affinity;
    s32 affinity_shift;
    SpriteFrameState *position;
    s32 source_bits;
    u16 base = base_power;
    s32 base_shift;

    bonus = power_bonus;
    affinity = 0;
    if ((target != 0) && (try_trigger_target_record_effect(target, (u16) elements, attacker) == 0)) {
        if (power_bonus == 0xFF) {
            s32 scaled_base_shift;

            bonus = dungeon_actor_ring_anchor->level * 4;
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
        target->movement_facing = hit_angle;
        if ((target->species != 0)
            && !(target->flags1C & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_BLIND | ACTOR_MP_EMPTY))
            && !(target->action_flags & ACTOR_ACTION_PENDING)) {
            target->facing = hit_angle + 0x800;
        }
        target->defense_power = (target->current_defense
            + get_shield_defense_bonus(target));
        if ((s16)get_entity_effect_value(target, STATUS_FROG) != 0) {
            target->defense_power = ((s16)((u16)target->defense_power) >> 1);
        }
        if (target->defense_power == 0) {
            target->defense_power++;
        }
        target_elements = get_masked_record_flags(target, 7, 0);
        if (elements & 1) {
            if ((s16)get_entity_effect_value(target, STATUS_WATER_PROTECT) != 0) {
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
            if ((s16)get_entity_effect_value(target, STATUS_WIND_PROTECT) != 0) {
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
            if ((s16)get_entity_effect_value(target, STATUS_FIRE_PROTECT) != 0) {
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
            affinity_adjust = (s16) ((u32) (affinity_product + 3) >> 2);
        }
        power += affinity_adjust;
        damage_delta = (s32) (target->defense_power - power) / 2;
        target->hp_delta = damage_delta;
        if ((s16) damage_delta >= 0) {
            target->hp_delta = -1;
        }
        target->flags1C |= 0x20000000;
        if ((s16)get_entity_effect_value(target, STATUS_DAMAGE_GUARD) == 0) {
            shown_damage = (s16) (0 - target->hp_delta);
        } else {
            shown_damage = 0;
        }
        create_actor_value_popup(3, target, shown_damage, 0);
        if (target == dungeon_actor_ring_anchor) {
            pending_player_damage_kind = (u8) hit_kind;
            clear_player_linked_action_flags();
        }
        /* The saved source word also supplies the flag for choosing the hit sound. */
        source_bits = (unsigned long)attacker;
        target->target = (ActorRecord *)attacker;
        g_dungeon_status.pending_display_owner = NODE_HEADER(target);
        if (!(NODE_HEADER(target)->sprite->flags & SPRITE_OFFSCREEN)) {
            initialize_timed_motion_step(8, 0x10);
        }
        event_id = 0x601;
        if ((source_bits != 0) && !(source_bits & 0x20000000)) {
            event_id = 0x602;
        }
        play_sound_if_enabled(event_id);
        position = NODE_HEADER(target)->sprite;
        direction_offset = (target->facing >> 8) & 0xE;
        transition_effect_halfwords(
            (u16) ((position->tile_x << 6) + ((dir_step_x[(u32) direction_offset >> 1] * 0x20) + 0x20)),
            (u16) ((position->tile_y << 6) + ((dir_step_y[(u32) direction_offset >> 1] * 0x20) + 0x20)),
            (s16) (target->ground_height - 0x30),
            elements, hit_angle);
    }
}

s32 generate_random_value(void);


/*
 * Tests actor effects and a linked item chance, creating a pulsing effect and returning 1 when an
 * effect is triggered.
 */
s32 try_trigger_target_record_effect(ActorRecord *actor, s32 flags, void *record_in) {
    ActorRecord *entity = actor;
    ActorRecord *record = record_in;
    DungeonItemEntry *value_ptr;

    if (!(flags & 8) && (record != NULL)) {
        if (flags & 1) {
            if (((s16)get_entity_effect_value(entity, 0x16) != 0) && ((s8)record->species >= 0)) {
                create_owner_linked_pulsing_effect(NODE_HEADER(entity)->position, entity, record);
                return 1;
            }
        } else if (flags & 2) {
            if ((((s16)get_entity_effect_value(entity, 0x16) != 0) || ((s16)get_entity_effect_value(entity, 0x17) != 0))
                && ((s8)record->species >= 0)) {
                create_owner_linked_pulsing_effect(NODE_HEADER(entity)->position, entity, record);
                return 1;
            }
        } else if ((flags & 4) && (((s16)get_entity_effect_value(entity, 0x16) != 0) || ((s16)get_entity_effect_value(entity, 0x15) != 0)) && ((s8)record->species >= 0)) {
            create_owner_linked_pulsing_effect(NODE_HEADER(entity)->position, entity, record);
            return 1;
        }
        if (record != NULL) {
            value_ptr = entity->shield;
            if (value_ptr != NULL) {
                if ((value_ptr->subtype == 3) && ((s8)record->species >= 0) && (generate_random_value() & 3)) {
                    create_owner_linked_pulsing_effect(NODE_HEADER(entity)->position, entity, record);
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
void process_global_buffer_and_submit(void) {
    zero_words(packed_tile_heights, 0x200);
    update_packed_map_levels();
}

/* Update packed map levels for the current region or neighboring tiles, then submit the map. */
void update_packed_map_levels(void) {
    UnalignedRect map_params;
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

    map_params = tile_height_upload_rect;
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
                    level = (s16)(tile->value + 0x200) / 64;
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
                level = (s16)(tile->value + 0x200) / 64;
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
    LoadImage(&map_params, packed_tile_heights);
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
                        value_bits_2 = (s16) (table[(row << grid_dims->shiftX) + col].value + 0x200) / 64;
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
    LoadImage(&saved_data, base);
}
struct Other;

/* Pack dungeon cell height levels into nibbles and submit the buffer. */
void pack_and_submit_cell_height_levels(void) {
    UnalignedRect upload_pair;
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
    upload_pair = tile_height_upload_rect;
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

                        value = (s16) (cells[row_offset].value + 0x200) / 64;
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
                        if ((s32) column & 1) {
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
                    value = (u32)value << 16;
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
            value = (u32)next_row << 16;
            value >>= 16;
            width_shift = config->shiftY;
            width_shift = one << width_shift;
        } while (value < width_shift);
    }
    LoadImage(&upload_pair, buffer);
    create_fullscreen_fade(1, 0x20);
}
