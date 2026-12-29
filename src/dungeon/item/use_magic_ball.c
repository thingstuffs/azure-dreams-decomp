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
/* Uses a magic ball: handles a throw, casts the player's spell for one charge, or has another actor learn the spell
 * or take the ball in for MP. */
s32 use_magic_ball(ActorRecord *actor, DungeonItemEntry *item, s16 action_type, struct DroppedObjectMotionBody *thrown)
{
    SpriteFrameState *object_sprite;
    ActorRecord *active_object;
    void *message_start;
    s32 first_spell_id;
    s32 spell_offset;
    s32 scan_slot;
    void *message_end;
    s16 delay_timer;
    u32 flags;


    if (action_type == 13) {
        return resolve_item_attack(item, thrown);
    }

    if (actor == dungeon_player_actor) {
        item->flags |= ITEM_IN_USE;
        active_object = dungeon_player_actor;
        ((PlayerRecord *)active_object)->pending_item_action = item;
        begin_mode_selected_item_action(active_object, &view_reference_entity, &reference_tile_object, active_object);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(actor)) {
        display_actor_item_status_message(actor, item);

        if (item->amount >= 10 && item->subtype < 16) {
            first_spell_id = ((item->subtype - 1) * 3) + 1;
            if (find_ability_slot_by_group(actor, first_spell_id) >= 0) {
                clear_item_slot(item);
            } else {
                for (scan_slot = 0; scan_slot < 3; scan_slot++) {
                    if (actor->creature.abilities[scan_slot].id == 0) {
                        if (actor->creature.property_flags & ACTOR_ELEMENT_FIRE) {
                            actor->creature.abilities[scan_slot].id = ((item->subtype - 1) * 3) + 1;
                        } else if (actor->creature.property_flags & ACTOR_ELEMENT_WATER) {
                            actor->creature.abilities[scan_slot].id = ((item->subtype - 1) * 3) + 2;
                        } else if (actor->creature.property_flags & ACTOR_ELEMENT_WIND) {
                            actor->creature.abilities[scan_slot].id = ((item->subtype - 1) * 3) + 3;
                        }
                        actor->creature.abilities[scan_slot].effective_level = actor->creature.abilities[scan_slot].stored_level = item->amount / 10;
                        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                            message_start = get_unused_text_buffer();
                            message_end = append_entity_display_text(actor, message_start);
                            message_end = expand_text_control_codes(magic_ball_effect_lead_text, message_end);
                            message_end = expand_text_control_codes(
                                spell_definitions[actor->creature.abilities[scan_slot].id].normal_name, message_end);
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
            if (feed_actor_restore_mp(actor, species_feed_gains[actor->creature.species] & FEED_GAIN_MASK, 0) == 0) {
                place_actor_item(actor, item);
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
        actor->creature.abilities[0].effective_level = 0xFF;

        spell_offset = (item->subtype - 1) * 3;
        actor->creature.abilities[0].id = spell_offset + 1;
        flags = item_category_tables[0][item->subtype].flags;
        if (flags & 2) {
            actor->creature.abilities[0].id = spell_offset + 2;
        } else if (flags & 4) {
            actor->creature.abilities[0].id = spell_offset + 3;
        }

        object_sprite = NODE_HEADER(actor)->sprite;
        actor = ITEM_TARGET_PLAIN(actor);
        actor->creature.target = scan_actor_along_heading(
            actor, object_sprite->tile_x, object_sprite->tile_y, actor->creature.facing, SPELL_CAST_SCAN_TILES);

        actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
        actor->creature.target_tile_y = abs(actor->creature.target_tile_y);

        if (item->flags & ITEM_IN_USE) {
            if (create_actor_spell_effect(actor, &actor->creature.abilities[0], 0,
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

        g_dungeon_status.active_actor = actor;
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
