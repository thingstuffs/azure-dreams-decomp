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






#include "dungeon/monster/baloon.h"

/* Creates an object from a template, selects its direction, and positions it at the anchor. */
/* Copies a sprite template into a timed Baloon effect, selects anchored directional frames, and links it
 * to the origin. */
void create_anchored_directional_object(ActorRecord *unused_actor, ObjectPosition *source_motion, SpriteFrameState *source_sprite,
                   ActorRecord *facing_source, s32 initial_value)
{
    ObjectNodeHeader *object;
    SpriteFrameState *object_data;
    ObjectPosition *position;
    AnchoredDirectionalObjectBody *object_work;

    (void)unused_actor;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != NULL) {
        u8 *direction_table;

        object_work = NODE_BODY(object);
        object_work->remaining = initial_value;
        object_work->duration = initial_value;
        object->update_callback = update_effect_countdown;
        object_work->source_position = source_motion;
        object_data = object->sprite;
        *object_data = *source_sprite;

        object_data->scale_x = object_data->scale_y = ONE;
        object_data->color.c.r = object_data->color.c.g = object_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        object_data->tpage_abr = BLEND_ADD;
        object_data->clut = 0xFF80;
        object_data->depth_bias = -6;
        object_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(object, project_sprite_chain);

        direction_table = baloon_anchored_frames;

        object_data->frameTable = direction_table;
        select_sprite_entry(object_data,
            direction_table[VIEW_DIRECTION(facing_source->facing)],
            0);

        position = object->position;
        position->x.w.i = source_motion->x.w.i;
        position->y.w.i = source_motion->y.w.i;
        position->z.w.i =
            source_motion->z.w.i + source_motion->velocity_z.w.i;
    }
}
