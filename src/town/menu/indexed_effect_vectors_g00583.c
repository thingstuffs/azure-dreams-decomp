/* Creates indexed effect objects and copies adjusted vectors while their state references match. */
#include "town/menu/indexed_effect_vectors_g00583.h"
#include "town/player/record.h"
#include "shared/object_flags.h"
#include "town/event/state.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "town/menu.h"

#include "shared/object_node.h"/* Creates an object, selects its data, and initializes its state. */
#include "town/player.h"
/*
 * Creates a town effect storing the byte-sized category/index, using item_effect_descriptor for
 * category 0x12 or the category lookup otherwise. Registers sprite projection and initializes its
 * adjusted vector.
 */
void create_item_category_effect(s32 index, s32 kind) {
    ObjectPosition *position;
    TownObjectRecord *state;
    SpriteFrameState *data;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, 0, &follow_view_reference_or_retire, 0);
    state = NODE_BODY(object);
    if (object != NULL) {
        void *dispatch_result;

        position = object->position;
        data = object->sprite;
        state->item.subtype = index;
        state->item.kind = kind;

        if ((kind & 0xFF) == 0x12) {
            dispatch_result = item_effect_descriptor;
        } else {
            dispatch_result = lookup_item_category_mapped_value(state->item.kind, state->item.subtype);
        }
        data->source = dispatch_result;
        register_node_if_unregistered(state, project_sprite_chain);
        follow_view_reference_or_retire(state, position, data);
    }
}

/* Keeps the object at the player's position plus a height offset while both player callbacks are the state ones; else
 * removes it. */
void follow_view_reference_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    TownPlayerRecord *player = &town_player_record;

    if ((player->action_callback != invoke_object_state_callback) ||
        (player->sub_callback != forward_state_callback_dispatch)) {
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    position->x.v = view_reference_entity.x.v;
    position->y.v = view_reference_entity.y.v;
    position->z.v = view_reference_entity.z.v + town_target_height_offset;
}
