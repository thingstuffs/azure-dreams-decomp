#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "slus/jtbl_80042BDC.h"
#include "shared/object_flags.h"

#include "common.h"

/* Rodata owner: the row's switch emits its jump table(s) into this object's .rodata,
 * placed at the retail address by config/slus_modules.json (assets/800.bin carve). */

#include "engine/cd.h"
#include "engine/entity.h"
#include "engine/message.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

/* Applies status-ending changes to actor flags, form and tile occupancy, with messages when enabled. */
void end_status_effect_message(ActorRecord *actor, s16 action) {
    u8 *spawn_result;
    ActorRecord *spawn_result_2;
    u8 *message_ctx;
    SpriteFrameState *child;
    s32 action_index;
    action_index = (s16)(action - 1);
    switch (action_index) {
    case STATUS_SLEEP - 1:
        actor->flags1C &= ~ACTOR_ASLEEP;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_1_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_CONFUSION - 1:
        actor->flags1C &= ~ACTOR_CONFUSED;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_2_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_BLIND - 1:
        actor->flags1C &= ~ACTOR_BLIND;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_3_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        if (actor->species != 0) {
            refresh_actor_proximity_state(actor);
        }
        break;
    case STATUS_PARALYSIS - 1:
        actor->flags1C &= ~ACTOR_PARALYZED;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_4_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_POISON - 1:
        actor->flags1C &= ~ACTOR_POISONED;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_5_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_MAGIC_BIND - 1:
        actor->flags1C &= ~ACTOR_MAGIC_BOUND;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_6_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_SPEED - 1:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_7_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_CURSE - 1:
        actor->flags1C &= ~ACTOR_CURSED;
        break;
    case STATUS_ANGER - 1:
        actor->flags1C &= ~ACTOR_ANGRY;
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_9_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_FROG - 1:
    {
        s32 spawn_mode;
        int is_registered;
        int tile_mask;
        s16 has_owner;
        Ctor_80042BDC create_entity;
        u32 entity_flags;

        if (actor->species == MONSTER_FROG || actor->species == 0) {
            create_colored_effect_with_event(NODE_HEADER(actor), 0x20A0A0, 0x613);
        }
        if (actor->species != 0) {
            spawn_mode = 1;
            if (actor->species == MONSTER_FROG) {
            child = NODE_HEADER(actor)->sprite;
            entity_flags = actor->flags14;
            actor->species = actor->unk_A8;
            if (entity_flags & 0x4000) {
                spawn_mode = 3;
            }
            {
                u8 *resource = find_or_retain_sprite_resource_slot(actor->species, spawn_mode);
                tile_mask = 0x3000;
                {
                    actor->flags1C |= ((u32)(0x10000));
                }
                spawn_result = resource;
            }
            is_registered = (actor->flags14 >> 14) & 1;
            {
                int tile_x = child->tile_x;
                int tile_y = child->tile_y;
                if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                    tile_mask = 0x300;
                }
                update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
            }
            set_troll_spawn_variant_code(actor);

            create_entity = load_monster_code_module(actor->species, spawn_result, 1);
            drain_cd_command_queue();
            spawn_result_2 = create_entity(is_registered, child->tile_x, child->tile_y, actor->ground_height);

            spawn_result_2->flags14 = 0;
            spawn_result_2->flags1C = 0;
            has_owner = (actor->flags1C >> 19) & 1;
            copy_entity_record(spawn_result_2, actor);
            update_owner_class_bits(spawn_result_2);

            if (g_dungeon_status.flags & 0x1000) {
                if (actor->movement_queue_state > actor->unk_8A) {
                    g_dungeon_status.activity_counts.parts.pending_movement_count -= (actor->movement_queue_state - actor->unk_8A);
                }
            }
            update_actor_status_and_mp(spawn_result_2);
            spawn_result_2->flags1C &= ~0x10000;

            if (actor->flags14 & ACTOR_PARTY_MEMBER) {
                u8 *slot_base;
                DungeonItemEntry *slot_data;
                int entity_index;
                spawn_mode = find_linked_object_slot_index(actor);
                slot_base = (u8 *)((s16)spawn_mode * 4 + (unsigned long)dungeon_actor_ring_anchor);
                slot_data = *(DungeonItemEntry **)(slot_base + 0xD0);
                entity_index = slot_data->flags & 0x1F;
                familiar_record_slots[entity_index] = spawn_result_2;
                *(ActorRecord **)(slot_base + 0xAC) = spawn_result_2;
            }

            {
                int attach_owner = has_owner;
                if (attach_owner) {
                    ActorRecord *owned_ent = spawn_result_2;
                    PlayerRecord *owner_data;
                    owner_data = (PlayerRecord *)dungeon_actor_ring_anchor;
                    owner_data->unk_124 = spawn_result_2;
                    spawn_result_2->target = &owner_data->actor;
                    spawn_result_2->flags1C |= ACTOR_LIFTED;
                    /*
                     * BUG: the lifted replacement shares Koh's tile. This lift setup clears that tile again
                     * after the constructor marked it occupied. Reattach without clearing Koh's occupancy.
                     * Found and documented by the Azure Dreams community
                     * (adrando.com/guide/bugs.html).
                     */
                    begin_actor_move_to_target_facing(owned_ent, NODE_HEADER(spawn_result_2)->position,
                        NODE_HEADER(spawn_result_2)->sprite, spawn_result_2);
                    update_actor_transform_from_parent(spawn_result_2, NODE_HEADER(spawn_result_2)->position,
                        NODE_HEADER(spawn_result_2)->sprite, spawn_result_2);
                } else {
                    if (spawn_result_2->mp == 0) {
                        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
                        spawn_result_2->flags1C &= ~ACTOR_MP_EMPTY;
                    }
                }
            }
            actor->flags14 |= 0x20000000;
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);
            NODE_HEADER(actor)->flags|= NODE_REMOVE;
            D_800814A0 |= OBJECT_REMOVE_PENDING;
            actor = spawn_result_2;
        }
        }
L_print4B:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_10_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    }
    case STATUS_NO_TILE_OCCUPANCY - 1:
        child = NODE_HEADER(actor)->sprite;
        cycle_map_cell_flags(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        try_move_actor_to_valid_position(actor, NODE_HEADER(actor)->position, child, actor);
        break;
    case STATUS_PLAYER_SIDE - 1:
        child = NODE_HEADER(actor)->sprite;
        update_map_cell_flags_with_item_limit(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        actor->flags1C &= ~ACTOR_PLAYER_SIDE;
        cycle_map_cell_flags(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        break;
    case STATUS_BRAINWASH - 1:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_12_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        child = NODE_HEADER(actor)->sprite;
        update_map_cell_flags_with_item_limit(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        actor->flags1C |= ACTOR_PLAYER_SIDE;
        cycle_map_cell_flags(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        break;
    case 25:
        child = NODE_HEADER(actor)->sprite;
        actor->action_state_flags &= 0x7FFF;
        update_map_cell_flags_with_item_limit(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        if (actor->action_state_flags & 0x4000) {
            actor->flags1C |= ACTOR_PLAYER_SIDE;
        }
        cycle_map_cell_flags(child->tile_x, child->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        child->clut = actor->unk_A4.halves.high;
        break;
    case STATUS_NO_MP_DRAIN - 1:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_32_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case 20:
    case 21:
    case 22:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_21_to_23_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_FIRE_PROTECT - 1:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_18_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_WATER_PROTECT - 1:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_19_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_WIND_PROTECT - 1:
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_20_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }

    }

    apply_entity_effects(actor);
}
