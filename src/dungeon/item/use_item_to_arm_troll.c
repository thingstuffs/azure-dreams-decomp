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
#include "dungeon/player.h"

struct DroppedObjectMotionBody;
/* A Troll drops its old weapon and equips this one. Other monsters eat or drop it. Throws attack unless a Troll
 * catches and equips the item on a one-in-two roll. */
s32 use_item_to_arm_troll(ActorRecord *entity, DungeonItemEntry *item, s16 action_type,
                          struct DroppedObjectMotionBody *thrown) {
    u8 *text_end;
    u8 *name_start;
    u8 *article_start;
    u8 *text_cursor;
    u8 *other_article_start;
    void *message_start;
    ObjectPosition *position;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        if ((entity->creature.species != MONSTER_TROLL) || ((generate_random_value() & 1) != 0)) {
            return resolve_item_attack(item, thrown);
        }
    }
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        u8 *article_end;
        u8 *result;

        if (entity->creature.species != MONSTER_TROLL) {
            display_actor_item_status_message(entity, item);
            if (feed_actor_restore_mp(
                    entity, (species_feed_gains[entity->creature.species] >> FEED_EQUIPMENT_SHIFT) & FEED_GAIN_MASK,
                    NULL) == 0) {
                place_actor_item(entity, item);
                return 1;
            }
            clear_item_slot(item);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            return 1;
        }
        position = NODE_HEADER(entity)->position;
        entity->creature.carried_item.flags &= ~ITEM_IN_USE;
        place_item_at_valid_floor_position(
            (u16)position->x.w.i >> TILE_SHIFT, (u16)position->y.w.i >> TILE_SHIFT, position->z.w.i,
            get_item_icon(entity->creature.carried_item.kind, entity->creature.carried_item.subtype),
            &entity->creature.carried_item);
        entity->creature.carried_item.subtype = item->subtype;
        entity->creature.carried_item.flags |= ITEM_IN_USE;
        message_start = get_unused_text_buffer();
        text_end = append_entity_display_text(entity, message_start);
        article_start = expand_text_control_codes(monster_equipment_lead_text, text_end);

        text_cursor = append_article_a_and_two_sevens(article_start);
        result = expand_text_control_codes(monster_equipment_space_text, text_cursor);
        article_end = text_cursor - 2;
        text_cursor = result;
        result = append_item_name_with_value(item, text_cursor);

        name_start = text_cursor;
        text_cursor = result;
        append_article_n_before_fullwidth_vowel(article_end, name_start);
        clear_byte_and_advance(expand_text_control_codes(monster_equipment_period, text_cursor));
        display_text_with_fullwidth_adjustment(message_start);
        clear_item_slot(item);
    } else {
        u8 *article_end;
        u8 *result;

        message_start = get_unused_text_buffer();
        text_cursor = append_entity_display_text(entity, message_start);
        other_article_start = expand_text_control_codes(monster_equipment_other_target_lead_text, text_cursor);

        text_cursor = append_article_a_and_two_sevens(other_article_start);
        result = expand_text_control_codes(monster_equipment_space_text, text_cursor);
        article_end = text_cursor - 2;
        text_cursor = result;
        result = append_item_name_with_value(item, text_cursor);

        name_start = text_cursor;
        text_cursor = result;
        append_article_n_before_fullwidth_vowel(article_end, name_start);
        clear_byte_and_advance(expand_text_control_codes(monster_equipment_period, text_cursor));
        display_text_with_fullwidth_adjustment(message_start);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
