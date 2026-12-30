#include "town/player/save_player_pose_and_schedule_mode_dispatch.h"
#include "town/player/record.h"
#include "town/player/carry_item.h"
#include "shared/object_node.h"
#include "town/player.h"
#include "town/player/item.h"
#include "town/event/state.h"
#include "shared/item_ids.h"

/* For a carried mode 4 collider or town item, save the player pose, schedule the object's removal and clear the
 * carry link. */
void plt_carry_item_del_ext(void) {
    TownPlayerRecord *player;
    ObjectNodeHeader *player_node;
    struct ObjectPosition *position;
    struct SpriteFrameState *sprite;
    TownObjectRecord *saved_object;
    TownPlayerRecord *player_alias;

    player = &town_player_record;
    player_alias = player;
    player_node = NODE_HEADER(player);
    position = player_node->position;
    sprite = player_node->sprite;
    saved_object = player->carried_object;

    if (get_linked_carry_item_data(player_alias, position, sprite) != NULL) {
        TownObjectRecord *linked_object;

        save_player_pose_and_schedule_mode_dispatch(player, position, sprite);
        do {
            linked_object = player->carried_object;
        } while (0);
        if (linked_object != NULL &&
            (linked_object->collider.head.mode == COLLIDER_ITEM || linked_object->item.kind == ITEM_KIND_TOWN_ITEM)) {
            saved_object->state_callback = unlink_and_remove_scene_object;
            player->carried_object = NULL;
        }
    }
}
