/* Creates flower gift objects and updates their linked part positions. */
/* inferred-strong flower_part_positions_g00582; joins CL:town/func_800AA910; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AA910. */
#include "town/menu/flower_part_positions_g00582.h"
#include "shared/object_flags.h"
#include "town/event/state.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "engine/script.h"
#include "town/menu.h"

#include "shared/object_node.h"/* present_flower_set: create a flower gift object and initialize its state and callback data. */
/*
 * Creates a town effect with update_linked_part_position, saves the supplied state value, selects
 * category 0xB/index two sprite data, and registers and invokes its part update.
 */
void present_flower_set(s32 initial_value) {
    ObjectPosition *position;
    TownObjectRecord *state;
    SpriteFrameState *callback_data;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, 0, (s32)(&update_linked_part_position), 0);
    if (object != 0) {
        position = object->position;
        callback_data = object->sprite;
        state = NODE_BODY(object);
        state->slot = initial_value;
        callback_data->source = lookup_item_category_mapped_value(0xB, 2);
        register_node_if_unregistered(state, project_sprite_chain);
        update_linked_part_position((u16 *)state, position, callback_data);
    }
}

/* Place the part's follow coordinates: when the mode query is off, detach it and raise its busy flags; otherwise offset the output from the anchor object's position by the anchor's angle. */
void update_linked_part_position(u16 *part, ObjectPosition *position, SpriteFrameState *unused)
{
    u8 index = ((u8 *)part)[0x60];
    Object *object;
    Inner *inner;
    u16 *coords;

    if (service_script_controller() == 0) {
        unlink_node_if_registered(part);
        NODE_HEADER(part)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    if (index != 0) {
        object = object_index_slots[index].object;
        if (object != 0) {
            inner = &object->inner;
            coords = object->coords;
            position->x.w.i = coords[1] + rsin(inner->angle + 0x200) / 170;
            position->y.w.i = coords[3] + rcos(inner->angle + 0x200) / 170;
            position->z.w.i = coords[5] - 46;
        }
    }
}
