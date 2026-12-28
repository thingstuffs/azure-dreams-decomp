#include "dungeon/actor/status.h"
#include "shared/actor_property_flags.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/def_table.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/dungeon_status.h"
#include "engine/cd.h"
#include "engine/item/category_tables_data.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"
#include "dungeon/player/item.h"
#include "sdk/libc.h"



#include "dungeon/player/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
struct DungeonItemEntry;


struct DroppedObjectMotionBody;
/* Applies data to an object, updates its slots, and handles delayed consumption. */
s32 use_magic_ball(ActorRecord *object, DungeonItemEntry *item, s16 action, struct DroppedObjectMotionBody *thrown)
{
    SpriteFrameState *object_sprite;
    ActorRecord *active_object;
    void *message_start;
    s32 slot;
    s32 scan_slot;
    void *message_end;
    s16 delay_timer;
    u32 flags;


    if (action == 13) {
        return resolve_item_attack(item, thrown);
    }

    if (object == dungeon_player_actor) {
        item->flags |= ITEM_IN_USE;
        active_object = dungeon_player_actor;
        ((PlayerRecord *)active_object)->pending_item_action = item;
        begin_mode_selected_item_action(active_object, &view_reference_entity, &reference_tile_object, active_object);
        return 0;
    }

    if ((u32)object < KSEG1_BASE) {
        display_actor_item_status_message(object, item);

        if (item->amount >= 10 && item->subtype < 16) {
            slot = ((item->subtype - 1) * 3) + 1;
            if (find_ability_slot_by_group(object, slot) >= 0) {
                clear_item_slot(item);
            } else {
                for (scan_slot = 0; scan_slot < 3; scan_slot++) {
                    if (object->creature.abilities[scan_slot].id == 0) {
                        if (object->creature.property_flags & ACTOR_ELEMENT_FIRE) {
                            object->creature.abilities[scan_slot].id = ((item->subtype - 1) * 3) + 1;
                        } else if (object->creature.property_flags & ACTOR_ELEMENT_WATER) {
                            object->creature.abilities[scan_slot].id = ((item->subtype - 1) * 3) + 2;
                        } else if (object->creature.property_flags & ACTOR_ELEMENT_WIND) {
                            object->creature.abilities[scan_slot].id = ((item->subtype - 1) * 3) + 3;
                        }
                        object->creature.abilities[scan_slot].effective_level = object->creature.abilities[scan_slot].stored_level = item->amount / 10;
                        if (object->creature.property_flags & ACTOR_PARTY_MEMBER) {
                            message_start = get_unused_text_buffer();
                            message_end = append_entity_display_text(object, message_start);
                            message_end = expand_text_control_codes(magic_ball_effect_lead_text, message_end);
                            message_end = expand_text_control_codes(
                                spell_definitions[object->creature.abilities[scan_slot].id].normal_name, message_end);
                            message_end = expand_text_control_codes(magic_ball_effect_suffix_text, message_end);
                            clear_byte_and_advance(message_end);
                            display_text_with_fullwidth_adjustment(message_start);
                        }
                        break;
                    }
                }
                clear_item_slot(item);
            }
        } else {
            if (feed_actor_restore_mp(object, species_feed_gains[object->creature.species] & FEED_GAIN_MASK, 0) == 0) {
                place_actor_item(object, item);
                return 1;
            }
            clear_item_slot(item);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else if (item->amount == 0) {
        display_formatted_context_message(magic_ball_no_charge_message);
        item->flags &= ~ITEM_IN_USE;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else {
        dungeon_player_actor->action_state_flags &= ~ACTION_SPELL_RELEASED;
        object->creature.abilities[0].effective_level = 0xFF;

        slot = (item->subtype - 1) * 3;
        object->creature.abilities[0].id = slot + 1;
        flags = item_category_tables[0][item->subtype].flags;
        if (flags & 2) {
            object->creature.abilities[0].id = slot + 2;
        } else if (flags & 4) {
            object->creature.abilities[0].id = slot + 3;
        }

        object_sprite = NODE_HEADER(object)->sprite;
        object = (ActorRecord *)((u32)object & ~0x20000000);
        object->creature.target = scan_actor_along_heading(
            object, object_sprite->tile_x, object_sprite->tile_y, object->creature.facing, SPELL_CAST_SCAN_TILES);

        object->creature.target_tile_x = abs(object->creature.target_tile_x);
        object->creature.target_tile_y = abs(object->creature.target_tile_y);

        if (item->flags & ITEM_IN_USE) {
            if (create_actor_spell_effect(object, &object->creature.abilities[0], 0,
                              &dungeon_player_actor->action_state_flags) == 0) {
                return 0;
            }
            magic_ball_delay[0] = 16;
            item->flags &= ~ITEM_IN_USE;
        }

        delay_timer = magic_ball_delay[0] - 1;
        magic_ball_delay[0] = delay_timer;
        if (delay_timer >= 0) {
            return 0;
        }

        magic_ball_delay[0] = 0;
        if (get_cd_command_queue_depth() != 0) {
            return 0;
        }

        g_dungeon_status.active_actor = object;
        primary_actor_record->action_state_flags |= ACTION_SPELL_RELEASED;
        item->amount--;

        message_start = get_unused_text_buffer();
        message_end = copy_selected_text_without_terminator(item, message_start);
        message_end = expand_text_control_codes(magic_ball_use_message, message_end);
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
    return 1;
}
