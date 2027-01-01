/* Check whether the selected item can be carried and start the corresponding player action when the menu closes. */
#include "slus/map_state.h"
#include "town/player/record.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "town/player/item/selected_item_carry.h"
#include "town/scene/collision.h"
#include "town/player.h"
#include "town/menu.h"
#include "town/player/item.h"
#include "shared/item_ids.h"
#include "town/map/town_map_calls.h"
#include "engine/script/opcodes.h"

/* Returns whether the scene is a place with map index 6, 8, 9, 12, 42 or 43. */
s32 is_item_drop_refused_on_map(void) {
    s32 is_refused;
    s16 scene_selector;
    s16 map_index;

    is_refused = 0;
    scene_selector = map_runtime_state.scene_selector;
    if (scene_selector == SCENE_PLACE) {
        map_index = map_runtime_state.map_index;
        if (map_index == 6 ||
            map_index == 8 ||
            map_index == 9 ||
            map_index == 42 ||
            map_index == 12 ||
            map_index == 43) {
            is_refused = 1;
        }
    }
    return is_refused;
}

void return_town_player_to_standing(void) {
    ObjectNodeHeader *player_node = &scene_object_list_anchor;
    start_player_standing(NODE_BODY(player_node),
                          player_node->position,
                          player_node->sprite);
}

/* In phase 3, show a rejection message, carry the selected item or return to standing if allocation fails.
 * Otherwise run the pending player action. */
void check_and_carry_selected_item(void) {
    TownSelectionWork selection;
    ObjectNodeHeader *player_node;
    TownPlayerRecord *player;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *created_entry;
    u32 item_kind;
    s32 kind_offset;
    s32 egg_or_familiar;
    s32 in_monster_hut;
    s32 use_alternate;
    s32 capacity_index;

    player_node = &scene_object_list_anchor;
    player = NODE_BODY(player_node);
    position = player_node->position;
    sprite = player_node->sprite;

    if (item_menu_scene_state.phase == 3) {
        DungeonItemEntry *source = item_menu_scene_state.item;

        selection.item.subtype = source->subtype;
        item_kind = source->kind;
        selection.item.kind = item_kind;
        selection.item.amount = source->amount;
        selection.item.flags = source->flags;
        kind_offset = item_kind - ITEM_KIND_EGG;
        egg_or_familiar = (u32)kind_offset < 2;
        in_monster_hut = is_in_monster_hut_map() == 1;

        switch (in_monster_hut) {
        case 0:
            if (is_item_drop_refused_on_map() != 0) {
                write_resource_command(town_drop_place_rejected_message, SCRIPT_OP_WAIT_BUTTON);
            } else if (count_live_item_links() >= 0x12) {
                write_resource_command(town_drop_item_limit_message, SCRIPT_OP_WAIT_BUTTON);
            } else if (selection.item.kind == ITEM_KIND_FAMILIAR) {
                write_resource_command(town_drop_monster_rejected_message, SCRIPT_OP_WAIT_BUTTON);
            } else {
                break;
            }
            set_deferred_dispatch_handler(player, position, sprite);
            town_player_action_callback = start_player_standing;
            town_interaction_pending = 0;
            return;
        default:
            if (selection.item.kind != ITEM_KIND_FAMILIAR) {
                if (selection.item.kind == ITEM_KIND_EGG) {
                    capacity_index = get_monster_hut_size_index();
                    if (find_free_entry_index(GAME_STATE->town_monster_entries,
                                              town_record_capacities[capacity_index]) == -1) {
                        write_resource_command(town_monster_entries_full_message, SCRIPT_OP_WAIT_BUTTON);
                        set_deferred_dispatch_handler(player, position, sprite);
                        town_player_action_callback = start_player_standing;
                        town_interaction_pending = 0;
                        return;
                    }
                } else {
                    write_resource_command(town_special_range_item_rejected_message, SCRIPT_OP_WAIT_BUTTON);
                    set_deferred_dispatch_handler(player, position, sprite);
                    town_player_action_callback = start_player_standing;
                    town_interaction_pending = 0;
                    return;
                }
            }
            break;
        }

        selection.position.x.v = position->x.v;
        selection.position.y.v = position->y.v;
        selection.position.z.v = position->z.v + town_target_height_offset;
        use_alternate = 0;
        if (egg_or_familiar) {
            use_alternate = in_monster_hut != 0;
        }
        created_entry =
            move_inventory_item_into_town_object(item_menu_scene_state.item, &selection.position, use_alternate);
        if (created_entry != NULL) {
            MovingCollider *collider = &town_actor_control.collider;
            TownObjectRecord *created_body;

            created_body = NODE_BODY(created_entry);
            player->carried_object = created_body;
            collider->head.selected = &created_body->collider.head;
            collider->selected_face = CONTACT_MIN_Z;
            begin_town_player_carry(player, position, sprite);
            return;
        }
        start_player_standing(player, position, sprite);
        return;
    }

    town_player_action_callback(player, position, sprite);
}
