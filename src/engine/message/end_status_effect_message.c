#include "shared/actor_property_flags.h"
#include "dungeon/level/tile_flags.h"
#include "shared/monster_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "slus/jtbl_80042BDC.h"
#include "shared/object_flags.h"

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/audio_commands.h"
#include "dungeon/level/tile.h"

#include "engine/cd.h"
#include "engine/entity.h"
#include "engine/message.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "dungeon/monster/tyrant/actions.h"

/* Applies status-ending changes to actor flags, form and tile occupancy, with messages when enabled. */
void end_actor_status_effect(ActorRecord *actor, s16 action) {
    ActorRecord *created_actor;
    u8 *message_ctx;
    SpriteFrameState *child;
    switch ((s16)action) {
    case STATUS_SLEEP:
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_1_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_CONFUSION:
        actor->creature.state_flags &= ~ACTOR_CONFUSED;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_2_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_BLIND:
        actor->creature.state_flags &= ~ACTOR_BLIND;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_3_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        if (actor->creature.species != 0) {
            refresh_actor_proximity_state(actor);
        }
        break;
    case STATUS_PARALYSIS:
        actor->creature.state_flags &= ~ACTOR_PARALYZED;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_4_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_POISON:
        actor->creature.state_flags &= ~ACTOR_POISONED;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_5_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_MAGIC_BIND:
        actor->creature.state_flags &= ~ACTOR_MAGIC_BOUND;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_6_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_SPEED:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_7_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_CURSE:
        actor->creature.state_flags &= ~ACTOR_CURSED;
        break;
    case STATUS_ANGER:
        actor->creature.state_flags &= ~ACTOR_ANGRY;
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_9_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_FROG:
    {
        s16 spawn_mode;
        int is_registered;
        int tile_mask;
        s16 has_owner;
        MonsterFactory create_entity;
        u32 entity_flags;

        if (actor->creature.species == MONSTER_FROG || actor->creature.species == 0) {
            create_colored_effect_with_event(NODE_HEADER(actor), 0x20A0A0, AUDIO_FROG);
        }
        if (actor->creature.species != 0) {
            spawn_mode = MONSTER_SLOT_FLOOR;
            if (actor->creature.species == MONSTER_FROG) {
                MonsterResourceSlot *resource;
                int tile_x;
                int tile_y;
                int attach_owner;

                child = NODE_HEADER(actor)->sprite;
                entity_flags = actor->creature.property_flags;
                actor->creature.species = actor->tail.scratch.common.unk_A8;
                if (entity_flags & ACTOR_PARTY_MEMBER) {
                    spawn_mode = MONSTER_SLOT_FAMILIAR;
                }
                resource = find_or_retain_sprite_resource_slot(actor->creature.species, spawn_mode);
                tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
                actor->creature.state_flags |= ACTOR_UNAVAILABLE;
                is_registered = (actor->creature.property_flags >> 14) & 1;
                tile_x = child->tile_x;
                tile_y = child->tile_y;
                if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
                    tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
                }
                update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
                set_troll_spawn_variant_code(actor);

                create_entity = load_monster_code_module(actor->creature.species, resource, 1);
                drain_cd_command_queue();
                created_actor = create_entity(is_registered, child->tile_x, child->tile_y, actor->creature.ground_height);

                created_actor->creature.property_flags = 0;
                created_actor->creature.state_flags = 0;
                has_owner = (actor->creature.state_flags >> 19) & 1;
                copy_entity_record(created_actor, &actor->creature);
                set_monster_sprite_clut_by_class(created_actor);

                if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                    if (actor->creature.movement_queue_state > actor->creature.action_param) {
                        g_dungeon_status.activity_counts.parts.pending_movement_count -= (actor->creature.movement_queue_state - actor->creature.action_param);
                    }
                }
                update_actor_status_and_mp(created_actor);
                created_actor->creature.state_flags &= ~ACTOR_UNAVAILABLE;

                if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    PlayerRecord *player;

                    spawn_mode = find_player_familiar_slot(actor);
                    player = (PlayerRecord *)dungeon_player_actor;
                    familiar_record_slots[player->familiar_items[spawn_mode]->flags & FAMILIAR_RECORD_MASK] = created_actor;
                    player->actor.tail.player.familiars[spawn_mode] = created_actor;
                }

                attach_owner = has_owner;
                if (attach_owner) {
                    PlayerRecord *owner_data;
                    owner_data = (PlayerRecord *)dungeon_player_actor;
                    owner_data->carried_or_pushed_object = created_actor;
                    created_actor->creature.target = &owner_data->actor;
                    created_actor->creature.state_flags |= ACTOR_LIFTED;
                    /*
                     * BUG: the lifted replacement shares Koh's tile. This lift setup clears that tile again
                     * after the constructor marked it occupied. Reattach without clearing Koh's occupancy.
                     * Found and documented by the Azure Dreams community
                     * (adrando.com/guide/bugs.html).
                     */
                    begin_carried_actor_state(created_actor, NODE_HEADER(created_actor)->position,
                        NODE_HEADER(created_actor)->sprite, created_actor);
                    update_carried_actor(created_actor, NODE_HEADER(created_actor)->position,
                        NODE_HEADER(created_actor)->sprite, created_actor);
                } else {
                    if (created_actor->creature.mp == 0) {
                        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
                        created_actor->creature.state_flags &= ~ACTOR_MP_EMPTY;
                    }
                }
                actor->creature.property_flags |= ACTOR_STAND_IN;
                detach_record_and_update_slot_state(actor);
                unlink_entity_node(actor);
                NODE_HEADER(actor)->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                actor = created_actor;
            }
        }
L_print4B:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_10_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    }
    case STATUS_NO_TILE_OCCUPANCY:
        child = NODE_HEADER(actor)->sprite;
        set_tile_flags_or_count_occupant(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        try_move_actor_to_valid_position(actor, NODE_HEADER(actor)->position, child, actor);
        break;
    case STATUS_PLAYER_SIDE:
        child = NODE_HEADER(actor)->sprite;
        update_map_cell_flags_with_item_limit(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
        set_tile_flags_or_count_occupant(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        break;
    case STATUS_BRAINWASH:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_12_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        child = NODE_HEADER(actor)->sprite;
        update_map_cell_flags_with_item_limit(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        set_tile_flags_or_count_occupant(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        break;
    case STATUS_GO_WILD:
        child = NODE_HEADER(actor)->sprite;
        actor->action_state_flags &= ~TYRANT_WILD;
        update_map_cell_flags_with_item_limit(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        if (actor->action_state_flags & TYRANT_PLAYER_SIDE) {
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }
        set_tile_flags_or_count_occupant(child->tile_x, child->tile_y, (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        child->clut = actor->action_data.halves.high;
        break;
    case STATUS_NO_MP_DRAIN:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_32_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_FIRE_MIRROR:
    case STATUS_WATER_MIRROR:
    case STATUS_WIND_MIRROR:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_21_to_23_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_FIRE_PROTECT:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_18_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_WATER_PROTECT:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_19_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }
        break;
    case STATUS_WIND_PROTECT:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_ctx = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(status_end_action_20_text, append_entity_display_text(actor, message_ctx)));
            display_text_with_fullwidth_adjustment(message_ctx);
        }

    }

    apply_entity_effects(&actor->creature);
}
