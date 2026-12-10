#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"

#ifndef NULL
#define NULL 0
#endif



   /* position in create_anchored_directional_object */



#include "dungeon/monster/baloon.h"

/* Creates an object from a template, selects its direction, and positions it at the anchor. */
/* Copies a sprite template into a timed Baloon effect, selects anchored directional frames, and links it
 * to the origin. */
void create_anchored_directional_object(ActorRecord *unused, ObjectPosition *anchor, SpriteFrameState *object_template,
                   ActorRecord *facing_source, s32 initial_value)
{
    ObjectNodeHeader *object;
    SpriteFrameState *object_data;
    ObjectPosition *position;
    AnchoredDirectionalObjectBody *object_work;

    (void)unused;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != NULL) {
        object_work = NODE_BODY(object);
        object_work->remaining = initial_value;
        object_work->duration = initial_value;
        object->update_callback = D_800D6FEC;
        object_work->source_position = anchor;
        object_data = object->sprite;
        *object_data = *object_template;

        object_data->scale_y = 0x1000;
        object_data->scale_x = 0x1000;
        object_data->color.c.b = 0x80;
        object_data->color.c.g = 0x80;
        object_data->color.c.r = 0x80;
        object_data->tpage_abr = 0x20;
        object_data->clut = 0xFF80;
        object_data->depth_bias = -6;
        object_data->flags |= 0xC;
        register_node(object, project_sprite_chain);

        {
            u8 *direction_table = baloon_anchored_frames;

            object_data->frameTable = direction_table;
            select_sprite_entry(object_data,
                direction_table[((g_game_work.view.camera_rotation.parts.viewAngle + facing_source->facing + 0x100) >> 9) & 7],
                0);
        }

        position = object->position;
        position->x.w.i = anchor->x.w.i;
        position->y.w.i = anchor->y.w.i;
        position->z.w.i =
            anchor->z.w.i + anchor->velocity_z.w.i;
    }
}
