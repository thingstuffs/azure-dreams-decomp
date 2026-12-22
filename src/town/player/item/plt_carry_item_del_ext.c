#include "town/player/initialize_record_and_select_active_data.h"
#include "town/player/record.h"
#include "town/player/carry_item.h"
#include "shared/object_node.h"
#include "town/player.h"
#include "town/player/item.h"
#include "town/event/state.h"
#include "shared/item_ids.h"

/* plt_carry_item_del_ext: Updates the carried object and detaches it when its type or state matches. */
void plt_carry_item_del_ext(void) {
    TownPlayerRecord *base;
    ObjectNodeHeader *input_values;
    struct ObjectPosition *position;
    struct SpriteFrameState *sprite;
    TownObjectRecord *saved_object;
    void *context;

    base = &scene_object_payload_alias;
    context = base;
    input_values = NODE_HEADER(base);
    position = input_values->position;
    sprite = input_values->sprite;
    saved_object = base->carried_object;

    if (get_linked_carry_item_data(context, position, sprite) != 0) {
        TownObjectRecord *linked_object;

        initialize_record_and_select_active_data(base, position, sprite);
        do {
            linked_object = base->carried_object;
        } while (0);
        if (linked_object != 0 && (linked_object->collider.head.mode == 4 || linked_object->item.kind == ITEM_KIND_TOWN_ITEM)) {
            saved_object->state_callback = unlink_and_remove_scene_object;
            base->carried_object = 0;
        }
    }
}
