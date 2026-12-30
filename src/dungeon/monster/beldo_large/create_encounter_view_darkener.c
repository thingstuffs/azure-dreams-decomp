#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/node.h"

/* Create the node updated by darken_encounter_view_color, which dims the view tint; its own sprite is black and of
 * zero size. */
void create_encounter_view_darkener(void) {
    ObjectNodeHeader *object;
    EncounterDarkenerBody *effect;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        object->update_callback = darken_encounter_view_color;
        register_node(object, draw_linked_sprites);

        position = object->position;
        position->x.w.i = position->y.w.i = position->z.w.i = 0;

        sprite = object->sprite;
        sprite->scale_y = 0;
        sprite->scale_x = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;

        effect = NODE_BODY(object);
        effect->command = encounter_overlay_part_command;
        sprite->source = &effect->command;
    }
}
