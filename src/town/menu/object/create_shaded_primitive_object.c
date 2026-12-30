#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/menu/object.h"
#include "town/menu/state.h"
#include "engine/node.h"

/* Creates one child of the door transition effect, set up by init_door_projection_sprite; returns it, or 0. */
ObjectNodeHeader *create_shaded_primitive_object(struct DoorTransitionEffect *parent, s32 index,
                                                 struct ObjectPosition *unused_origin) {
    ObjectNodeHeader *object;
    SpriteFrameState *display;
    DoorProjectionChild *payload;

    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == NULL) {
        return NULL;
    }

    object->update_callback = update_door_projection_sprite;
    display = object->sprite;
    payload = NODE_BODY(object);
    payload->update = init_door_projection_sprite;
    payload->parent = parent;
    payload->index = index;

    display->scale_x = display->scale_y = 0xAAA;
    display->depth_bias = 9;
    return object;
}
