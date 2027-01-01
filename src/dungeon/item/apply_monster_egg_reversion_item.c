#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_ids.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/actor/effect.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/item_ids.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/monster_ids.h"

/* Defer player use. Turn monsters from Dragon through Maximum into eggs and remove them. For other species try to
 * drop the original item at or near the actor. */
s32 apply_monster_egg_reversion_item(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    DungeonItemEntry spawn_data;
    void *text_buffer;
    u8 *text_end;
    s32 entity_index;
    DungeonItemEntry *familiar_item;
    s32 tile_mask;
    u8 entity_type;
    s32 species;
    ObjectNodeHeader *owner_node;
    u8 tile_x;
    u8 tile_y;
    ObjectPosition *position;
    SpriteFrameState *map_position;
    s32 *town_monster_entries;

    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);
    }

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        text_buffer = get_unused_text_buffer();
        if (entity->creature.species >= MONSTER_DRAGON && entity->creature.species <= MONSTER_MAXIMUM) {
            text_end = append_entity_display_text(entity, text_buffer);
            text_end = expand_text_control_codes(egg_reversion_message, text_end);
        } else {
            text_end = append_entity_display_text(entity, text_buffer);
            text_end = expand_text_control_codes(egg_reversion_wrong_target_lead_text, text_end);
            text_end = append_item_name_with_value(item, text_end);
            text_end = expand_text_control_codes(egg_reversion_period, text_end);
        }
        clear_byte_and_advance(text_end);
        display_text_with_fullwidth_adjustment(text_buffer);
    }

    entity_type = entity->creature.species;
    if (entity_type >= MONSTER_DRAGON && entity_type <= MONSTER_MAXIMUM) {
        spawn_data.subtype = entity_type;
        species = entity->creature.species;
        if ((species == MONSTER_DRAGON) || (species == MONSTER_IFRIT) || (species == MONSTER_GRINEUT) ||
            (species == MONSTER_SABER) || (species == MONSTER_ASHRA) || (species == MONSTER_BATTNEL) ||
            (species == MONSTER_DEATH) || (species == MONSTER_UNIVERN) || (species == MONSTER_METAL)) {
            spawn_data.subtype++;
        }
        spawn_data.kind = ITEM_KIND_EGG;
        spawn_data.amount = (generate_random_value() & 0xF) + 0xA;
        spawn_data.flags = 0;
        unmark_selected_item(&spawn_data);

        position = NODE_HEADER(entity)->position;
        create_item_drop_effect(
            position->x.w.i,
            position->y.w.i,
            position->z.w.i,
            &spawn_data);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }

        familiar_item = detach_record_and_update_slot_state(entity);
        if (familiar_item != NULL) {
            entity_index = release_familiar_and_clear_item(familiar_item, RELEASE_SLOT_SKIP_DETACH);
            if (entity_index < TOWN_MONSTER_COUNT) {
                town_monster_entries = (s32 *)GAME_STATE->town_monster_entries;
                GAME_STATE->town_monsters[entity_index].species = TOWN_SLOT_EMPTY_SPECIES;
                town_monster_entries[entity_index] = 0;
            }
        }

        if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            map_position = NODE_HEADER(entity)->sprite;
            tile_x = map_position->tile_x;
            tile_y = map_position->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (entity->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            /*
             * BUG: a lifted familiar shares Koh's tile. Roche removes the familiar but this clear also removes
             * Koh's occupancy; preserve the shared tile.
             * Found and documented by the Azure Dreams community
             * (adrando.com/guide/bugs.html).
             */
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }

        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
    } else {
        place_actor_item(entity, item);
        return 1;
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
