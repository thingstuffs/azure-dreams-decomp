#include "town/data.h"
#include "town/minigame/create_bouncing_pickup.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame.h"
#include "shared/slus_callbacks.h"

/* Creates a bouncing pickup from copied source and motion data and initializes its sprite. */
void create_bouncing_pickup(minigame_pickup_source *source_data, ObjectPosition *initial_data)
{
    ObjectNodeHeader *object;
    ObjectNodeHeader *allocated;
    minigame_pickup_source *payload;
    SpriteFrameState *part;
    u8 *table;

    table = casino_minigame_callback_data;
    allocated = allocate_flagged_object_node(0x136);
    object = allocated;
    if (object != 0) {
        payload = NODE_BODY(object);
        *payload = *source_data;
        object->update_callback = update_bouncing_pickup;
        *object->position = *initial_data;
        register_node(object, project_sprite_chain);
        part = object->sprite;
        part->scale_y = 0x1000;
        part->scale_x = 0x1000;
        part->source = minigame_pickup_sprite_sources[source_data->x];
        part->frame_index = 0;
        part->frame_ticks = 0;
        part->color.word = 0x808080;
        part->flags |= 0x80;
        payload->callback_data = table;
        init_scene_node_mode_1(&payload->scene, object->position, minigame_source_bounds);
    }
}
