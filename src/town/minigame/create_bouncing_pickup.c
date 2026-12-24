#include "town/data.h"
#include "town/minigame/create_bouncing_pickup.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame.h"
#include "shared/slus_callbacks.h"

/* Creates a bouncing pickup from copied source and motion data and initializes its sprite. */
void create_bouncing_pickup(minigame_pickup_source *source_data, ObjectPosition *source_motion)
{
    ObjectNodeHeader *allocated;
    minigame_pickup_source *payload;
    SpriteFrameState *part;
    const u8 *interaction_script;

    interaction_script = casino_empty_interaction_script;
    allocated = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (allocated != 0) {
        payload = NODE_BODY(allocated);
        *payload = *source_data;
        allocated->update_callback = update_bouncing_pickup;
        *allocated->position = *source_motion;
        register_node(allocated, project_sprite_chain);
        part = allocated->sprite;
        part->scale_x = part->scale_y = ONE;
        part->source = minigame_pickup_sprite_sources[source_data->x];
        part->frame_index = 0;
        part->frame_ticks = 0;
        part->color.word = COLOR_NEUTRAL;
        part->flags |= SPRITE_HIDDEN;
        payload->interaction_script = interaction_script;
        init_scene_node_mode_1(&payload->scene, allocated->position, minigame_source_bounds);
    }
}
