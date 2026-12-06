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

typedef struct S_800C0E88_2_pre {
    u8 * unk_00;
    u8 pad_04[0x10];
} S_800C0E88_2_pre;   /* the 0x14 bytes before object in use_magic_ball, addressed as object[-1] */



#include "dungeon/player/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
struct DungeonItemEntry;


/* Applies data to an object, updates its slots, and handles delayed consumption. */
s32 use_magic_ball(ActorRecord *object, DungeonItemEntry *data, s16 action, void *context)
{
    u8 *slot_scan;
    u8 *object_record;
    DungeonGlobalStatus *status;
    ActorRecord *current_object;
    DungeonGlobalStatus *tail_status;
    u8 *status_page;
    ActorRecord *active_object;
    ActorRecord *search_actor;
    void *search_body;
    ObjectPosition *callback;
    u8 *message_table;
    void *message_start;
    s32 slot;
    s32 scan_slot;
    s32 slot_count;
    void *message_end;
    s16 delay_timer;
    u32 flags;


    if (action == 13) {
        return resolve_item_attack(data, context);
    }

    current_object = dungeon_actor_ring_anchor;
    if (object == current_object) {
        callback = &view_reference_entity;
        data->flags |= 0x20;
        active_object = dungeon_actor_ring_anchor;
        ((PlayerRecord *)active_object)->pending_item_action = data;
        begin_mode_selected_item_action(active_object, callback, ((&reference_tile_object)), active_object);
        return 0;
    }

    if ((u32)object <= 0x9FFFFFFF) {
        display_actor_item_status_message(object, data);

        if (data->amount >= 10 && data->subtype < 16) {
            slot = ((data->subtype - 1) * 3) + 1;
            if ((s16)find_slot_by_item_group(object, slot) >= 0) {
                clear_item_slot(data);
                /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
                status_page = (u8 *)0x80080000;
            } else {
                message_table = item_action_definitions;
                slot_scan = (u8 *)object;
scan_next:
                if (slot_scan[8] == 0) {
                    flags = object->flags14;
                    if (flags & ACTOR_ELEMENT_FIRE) {
                        scan_slot = ((data->subtype - 1) * 3) + 1;
                        slot_scan[8] = scan_slot;
                    } else if (flags & ACTOR_ELEMENT_WATER) {
                        scan_slot = ((data->subtype - 1) * 3) + 2;
                        slot_scan[8] = scan_slot;
                    } else if (flags & ACTOR_ELEMENT_WIND) {
                        scan_slot = ((data->subtype - 1) * 3) + 3;
                        slot_scan[8] = scan_slot;
                    }

                    slot_count = data->amount;
                    slot_count /= 10;
                    ((ActorRecord *)slot_scan)->abilities[0].stored_level = slot_count;
                    ((ActorRecord *)slot_scan)->abilities[0].effective_level = slot_count;

                    if (object->flags14 & 0x4000) {
                        message_start = get_unused_text_buffer();
                        message_end = append_entity_display_text(object, message_start);
                        message_end = expand_text_control_codes(magic_ball_effect_lead_text, message_end);
                        message_end = expand_text_control_codes(
                            *(void **)(message_table + (slot_scan[8] * 20)), message_end);
                        message_end = expand_text_control_codes(magic_ball_effect_suffix_text, message_end);
                        clear_byte_and_advance(message_end);
                        display_text_with_fullwidth_adjustment(message_start);
                    }
                } else {
                    slot_scan += 3;
                    if ((s32)slot_scan < (s32)object + 9) {
                        goto scan_next;
                    }
                }
                clear_item_slot(data);
                /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
                status_page = (u8 *)0x80080000;
            }
        } else {
            ActorRecord *body = object;
            ActorRecord *actor = body;

            if (feed_actor_restore_mp(actor,
                              entity_action_selectors[actor->species] & 3, 0) == 0) {
                place_actor_item(object, data);
                return 1;
            }
            clear_item_slot(data);
            /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
            status_page = (u8 *)0x80080000;
        }
        tail_status = (DungeonGlobalStatus *)(status_page + 0x3460);
        tail_status->activity_counts.parts.pending_action_count--;
    } else if (data->amount == 0) {
        display_formatted_context_message(magic_ball_no_charge_message);
        tail_status = &g_dungeon_status;
        data->flags &= 0xDF;
        tail_status->activity_counts.parts.pending_action_count--;
    } else {
        current_object->action_state_flags &= 0xFF7F;
        object->abilities[0].effective_level = 0xFF;

        slot = (data->subtype - 1) * 3;
        object->abilities[0].id = slot + 1;
        flags = item_category_tables[0][data->subtype].flags;
        if (flags & 2) {
            object->abilities[0].id = slot + 2;
        } else if (flags & 4) {
            object->abilities[0].id = slot + 3;
        }

        object_record = ((S_800C0E88_2_pre *)object)[-1].unk_00;
        object = (ActorRecord *)((u32)object & 0xDFFFFFFF);
        search_body = object;
        search_actor = search_body;
        object->target = scan_actor_along_heading(
            search_actor, object_record[0x24], object_record[0x25], object->facing, 16);

        object->target_tile_x = abs(object->target_tile_x);
        object->target_tile_y = abs(object->target_tile_y);

        if (data->flags & 0x20) {
            if (create_actor_spell_effect(object, &object->abilities[0].id, 0,
                              &dungeon_actor_ring_anchor->action_state_flags) == 0) {
                return 0;
            }
            magic_ball_delay[0] = 16;
            data->flags &= 0xDF;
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

        status = &g_dungeon_status;
        status->active_actor = object;
        primary_actor_record->action_state_flags |= 0x80;
        /* BYTES: read the unsigned charge byte before decrementing it. */
        data->amount = (u8)data->amount - 1;

        message_start = get_unused_text_buffer();
        message_end = copy_selected_text_without_terminator(data, message_start);
        message_end = expand_text_control_codes(magic_ball_use_message, message_end);
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
        status->activity_counts.parts.pending_action_count--;
    }
    return 1;
}
