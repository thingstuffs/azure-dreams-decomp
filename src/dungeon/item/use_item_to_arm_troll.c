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
#include "dungeon/system.h"
#include "engine/menu.h"
#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"

struct DungeonItemEntry;
#include "shared/dungeon_floor.h"
#include "dungeon/level/movement_limits.h"

struct DroppedObjectMotionBody;
/* Arms a Troll with the item, dropping its old one, also on half of the throws at it. Other monsters eat it. */
s32 use_item_to_arm_troll(ActorRecord *entity, DungeonItemEntry *item, s16 action,
    struct DroppedObjectMotionBody *thrown) {
    u8 *entity_value;
    u8 *event_value;
    u8 *external_entity_value;
    u8 *external_event_value;
    void *script;
    ObjectPosition *position;

    if (action == 0xD) {
        if ((entity->creature.species != MONSTER_TROLL) || ((generate_random_value() & 1) != 0)) {
            return resolve_item_attack(item, thrown);
        }
    }
    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = item;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if ((u32)entity < KSEG1_BASE) {
        u8 *node_offset;
        u8 *result;

        if (entity->creature.species != MONSTER_TROLL) {
            display_actor_item_status_message(entity, item);
            if (feed_actor_restore_mp(entity, (species_feed_gains[entity->creature.species] >> FEED_EQUIPMENT_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
                place_actor_item(entity, item);
                return 1;
            }
            clear_item_slot(item);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            return 1;

        }
        position = NODE_HEADER(entity)->position;
        entity->creature.carried_item.flags &= ~ITEM_IN_USE;
        place_item_at_valid_floor_position((u16) position->x.w.i >> TILE_SHIFT, (u16) position->y.w.i >> TILE_SHIFT, position->z.w.i,
            lookup_item_category_mapped_value(entity->creature.carried_item.kind,
            entity->creature.carried_item.subtype), &entity->creature.carried_item);
        entity->creature.carried_item.subtype = item->subtype;
        entity->creature.carried_item.flags |= ITEM_IN_USE;
        script = get_unused_text_buffer();
        entity_value = append_entity_display_text(entity, script);
        event_value = expand_text_control_codes(monster_equipment_lead_text, entity_value);

        external_entity_value = append_article_a_and_two_sevens(event_value);
        result = expand_text_control_codes(monster_equipment_space_text, external_entity_value);
        node_offset = external_entity_value - 2;
        external_entity_value = result;
        result = append_item_name_with_value(item, external_entity_value);

        entity_value = external_entity_value;
        external_entity_value = result;
        append_article_n_before_fullwidth_vowel(node_offset, entity_value);
        clear_byte_and_advance(expand_text_control_codes(monster_equipment_period, external_entity_value));
        display_text_with_fullwidth_adjustment(script);
        clear_item_slot(item);
    } else {
        u8 *node_offset;
        u8 *result;

        script = get_unused_text_buffer();
        external_entity_value = append_entity_display_text(entity, script);
        external_event_value = expand_text_control_codes(monster_equipment_other_target_lead_text, external_entity_value);

        external_entity_value = append_article_a_and_two_sevens(external_event_value);
        result = expand_text_control_codes(monster_equipment_space_text, external_entity_value);
        node_offset = external_entity_value - 2;
        external_entity_value = result;
        result = append_item_name_with_value(item, external_entity_value);

        entity_value = external_entity_value;
        external_entity_value = result;
        append_article_n_before_fullwidth_vowel(node_offset, entity_value);
        clear_byte_and_advance(expand_text_control_codes(monster_equipment_period, external_entity_value));
        display_text_with_fullwidth_adjustment(script);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
