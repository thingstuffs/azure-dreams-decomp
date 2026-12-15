#include "dungeon/actor/status.h"
#include "shared/monster_ids.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "dungeon/system.h"
#include "engine/menu.h"
#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"

   /* counter_base in apply_monster_equipment_item */

 /* Unprototyped: zero, one or three arguments; retail replaces all incoming arguments. */
struct DungeonItemEntry;
#include "shared/dungeon_floor.h"

struct DroppedObjectMotionBody;
/* Applies an entity action to a target and updates the pending count. */
s32 apply_monster_equipment_item(ActorRecord *entity, DungeonItemEntry *target, s16 action,
    struct DroppedObjectMotionBody *context) {
    u8 *entity_value;
    u8 *event_value;
    u8 *external_entity_value;
    u8 *external_event_value;
    u8 *compare_ptr;
    void *script;
    ObjectPosition *position;

    if (action == 0xD) {
        if ((entity->species != MONSTER_TROLL) || ((generate_random_value() & 1) != 0)) {
            return resolve_item_attack(target, context);
        }
    }
    if (entity == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)entity)->pending_item_action = target;
        begin_mode_selected_item_action(entity, ((&view_reference_entity)), ((&reference_tile_object)), entity);
        return 0;
    }
    compare_ptr = (u8 *) 0x9FFFFFFF;
    if ((u32) entity <= (u32) compare_ptr) {
        if (entity->species != MONSTER_TROLL) {
            display_actor_item_status_message(entity, target);
            if (feed_actor_restore_mp(entity, (entity_action_selectors[entity->species] >> 4) & 3, 0) == 0) {
                place_actor_item(entity, target);
                return 1;
            }
            clear_item_slot(target);
            g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
            return 1;

        }
        position = NODE_HEADER(entity)->position;
        entity->carried_item.flags = (u8) (entity->carried_item.flags & 0xDF);
        place_item_at_valid_floor_position((u16) position->x.w.i >> 6, (u16) position->y.w.i >> 6, position->z.w.i,
            lookup_item_category_mapped_value(entity->carried_item.kind,
            entity->carried_item.subtype), (s32 *)&entity->carried_item);
        entity->carried_item.subtype = (u8) target->subtype;
        entity->carried_item.flags = (u8) (entity->carried_item.flags | 0x20);
        script = get_unused_text_buffer();
        entity_value = append_entity_display_text(entity, script);
        event_value = expand_text_control_codes(monster_equipment_lead_text, entity_value);
        {
            u8 *node_offset;
            u8 *result;

            external_entity_value = append_value_seven_suffix(event_value);
            result = expand_text_control_codes(monster_equipment_space_text, external_entity_value);
            node_offset = external_entity_value - 2;
            external_entity_value = result;
            result = append_item_name_with_value(target, external_entity_value);
            {

                entity_value = external_entity_value;
                external_entity_value = result;
                copy_fullwidth_vowel_bytes(node_offset, entity_value);
            }
            clear_byte_and_advance(expand_text_control_codes(monster_equipment_period, external_entity_value));
        }
        display_text_with_fullwidth_adjustment(script);
        clear_item_slot(target);
    } else {
        script = get_unused_text_buffer();
        external_entity_value = append_entity_display_text(entity, script);
        external_event_value = expand_text_control_codes(monster_equipment_other_target_lead_text, external_entity_value);
        {
            u8 *node_offset;
            u8 *result;

            external_entity_value = append_value_seven_suffix(external_event_value);
            result = expand_text_control_codes(monster_equipment_space_text, external_entity_value);
            node_offset = external_entity_value - 2;
            external_entity_value = result;
            result = append_item_name_with_value(target, external_entity_value);
            {

                entity_value = external_entity_value;
                external_entity_value = result;
                copy_fullwidth_vowel_bytes(node_offset, entity_value);
            }
            clear_byte_and_advance(expand_text_control_codes(monster_equipment_period, external_entity_value));
        }
        display_text_with_fullwidth_adjustment(script);
    }
    {
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
    }
    return 1;
}
