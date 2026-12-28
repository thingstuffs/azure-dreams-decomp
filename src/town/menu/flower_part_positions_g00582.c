/* Creates flower gift objects and updates their linked part positions. */
#include "shared/item_ids.h"
#include "town/menu/flower_part_positions_g00582.h"
#include "shared/object_flags.h"
#include "town/event/state.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "engine/script.h"
#include "town/menu.h"

#include "shared/object_node.h"
#include "shared/direction.h"
/* Creates a sprite of roses that follows the object in the given slot, and draws and places it at once. */
void present_flower_set(s32 initial_value) {
    ObjectPosition *position;
    TownObjectRecord *state;
    SpriteFrameState *callback_data;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, 0, update_linked_part_position, 0);
    if (object != 0) {
        position = object->position;
        callback_data = object->sprite;
        state = NODE_BODY(object);
        state->slot = initial_value;
        callback_data->source = lookup_item_category_mapped_value(ITEM_KIND_GIFT, ITEM_ROSES);
        register_node_if_unregistered(state, project_sprite_chain);
        update_linked_part_position(state, position, callback_data);
    }
}

/* Keep the part just off its anchor object along the anchor's heading, 46 units above it; mark it for removal once no
 * script or map change is pending. */
void update_linked_part_position(TownObjectRecord *part, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    u8 index = part->slot;
    ObjectNodeHeader *anchor;
    TownObjectRecord *anchor_body;
    ObjectPosition *anchor_position;

    if (is_runtime_script_or_map_change_pending() == 0) {
        unlink_node_if_registered(part);
        NODE_MARK_REMOVE(part);
        return;
    }

    if (index != 0) {
        anchor = object_index_slots[index].node;
        if (anchor != 0) {
            anchor_body = NODE_BODY(anchor);
            anchor_position = anchor->position;
            position->x.w.i = anchor_position->x.w.i + rsin(anchor_body->heading + ANGLE_STEP) / 170;
            position->y.w.i = anchor_position->y.w.i + rcos(anchor_body->heading + ANGLE_STEP) / 170;
            position->z.w.i = anchor_position->z.w.i - 46;
        }
    }
}
