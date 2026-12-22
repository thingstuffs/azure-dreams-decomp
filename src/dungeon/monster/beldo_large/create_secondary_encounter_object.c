#include "shared/object_node.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"
#include "engine/graphics.h"
#include "engine/node.h"


/* Creates an object from the current object's data and initializes its position and appearance. */
void create_secondary_encounter_object(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    s32 data_index;
    ObjectPosition *position;
    SpriteFrameState *source_data;
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    SecondaryEncounterObjectBody *body;

    source_data = beldo_actor_nodes->sprite;
    object = allocate_flagged_object_node(0x112);
    if (object != NULL) {
        render_data = object->sprite;
        body = NODE_BODY(object);
        body->frame = 0;
        object->update_callback = advance_timed_blink_effect;
        *render_data = *source_data;
        render_data->flags =
            (render_data->flags & 0xFF7F) | 0x400;
        register_node(object, project_sprite_chain);
        data_index = *(&encounter_overlay_work[0x3A80]);
        render_data->frameTable = encounter_overlay_work + 0x3A80;
        select_sprite_entry(render_data, data_index, 0);
        render_data->depth_bias = 6;
        render_data->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        position = object->position;
        position->x.w.i = ((u16)view_reference_entity.x.w.i);
        position->y.w.i = ((u16)view_reference_entity.y.w.i) - 0x400;
        position->z.w.i = ((u16)view_reference_entity.z.w.i);
        render_data->scale_y = 0x1000;
        render_data->scale_x = 0x1000;
        render_data->color.c.b = 0x80;
        render_data->color.c.g = 0x80;
        render_data->color.c.r = 0x80;
        secondary_encounter_object = object;
    }
}
