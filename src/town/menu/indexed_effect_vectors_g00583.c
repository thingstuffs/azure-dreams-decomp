/* Creates indexed effect objects and copies adjusted vectors while their state references match. */
/* inferred-strong indexed_effect_vectors_g00583; joins CL:town/func_800AAAE8; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AAAE8. */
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
    IndexedEffectObject *state;
    SpriteFrameState *data;
    ObjectNodeHeader *object;
    s32 saved_kind = kind;

    object = create_town_effect_object(0, 0, &D_800A8248, 0);
    state = NODE_BODY(object);
    if (object != NULL) {
        position = object->position;
        data = object->sprite;
        state->record_index = index;
        state->category = saved_kind;
        {
            s32 dispatch_result;

            if ((saved_kind & 0xFF) == 0x12) {
                dispatch_result = (s32)&item_effect_descriptor;
            } else {
                dispatch_result = lookup_item_category_mapped_value(state->category, state->record_index);
            }
            data->source = dispatch_result;
        }
        register_node_if_unregistered(state, project_sprite_chain);
        follow_view_reference_or_retire(state, position, data);
    }
}

/* Copy the adjusted vector when state references match; otherwise process and flag the object. */
void follow_view_reference_or_retire(IndexedEffectObject *object, ObjectPosition *position, SpriteFrameState *unused)
{
    TownPlayerRecord *player = &scene_object_payload_alias;

    if ((player->action_callback != invoke_object_state_callback) ||
        (player->sub_callback != forward_state_callback_dispatch)) {
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    position->x.v = view_reference_entity.x.v;
    position->y.v = view_reference_entity.y.v;
    position->z.v = view_reference_entity.z.v + town_target_height_offset;
}
