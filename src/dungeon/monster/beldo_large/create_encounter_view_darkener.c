#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/node.h"

/* Create the node updated by darken_encounter_view_color, which dims the view tint; its own sprite is black and of
 * zero size. */
void create_encounter_view_darkener(void)
{
    ObjectNodeHeader *object;
    EncounterDarkenerBody *effect;
    ObjectPosition *axis_state;
    SpriteFrameState *data_state;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != 0) {
        object->update_callback = darken_encounter_view_color;
        register_node(object, draw_linked_sprites);

        axis_state = object->position;
        axis_state->x.w.i = axis_state->y.w.i = axis_state->z.w.i = 0;

        data_state = object->sprite;
        data_state->scale_y = 0;
        data_state->scale_x = 0;
        data_state->color.c.b = 0;
        data_state->color.c.g = 0;
        data_state->color.c.r = 0;

        effect = NODE_BODY(object);
        effect->command = encounter_overlay_part_command;
        data_state->source = &effect->command;
    }
}
