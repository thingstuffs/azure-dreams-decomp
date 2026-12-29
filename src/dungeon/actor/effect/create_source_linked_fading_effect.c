#include "shared/entity.h"
#include "slus.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "engine/node.h"

#include "shared/sprite_source.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect.h"

/* Creates an object with shared or copied source coordinates and initializes its display state. */
void *create_source_linked_fading_effect(ObjectNodeHeader *source_node, s16 copy_position) {
    s32 source_color;
    SpriteFrameState *display;
    ObjectNodeHeader *object;
    SourceLinkedFadeEffectBody *fade;
    SpriteFrameState *source_display;
    ObjectPosition *position;

    object = allocate_list_node(NODE_ANIMATION, &source_node->next);
    if (object != NULL) {
        object->update_callback = &fade_effect_primitive;
        register_node(object, project_sprite_chain);
        display = object->sprite;
        select_record_entry_and_value(display, &source_linked_fading_effect_sprite_sources, 0);
        display->scale_x = display->scale_y = ONE * 5 / 4;
        display->tpage_abr = BLEND_ADD;
        display->flags = display->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        if (copy_position == 0) {
            object->position = source_node->position;
        } else {
            position = object->position;
            position->x.w.i = source_node->position->x.w.i;
            position->y.w.i = source_node->position->y.w.i;
            position->z.w.i = source_node->position->z.w.i;
            source_display = source_node->sprite;
            source_color = source_display->color.word;
            display->tpage_abr = BLEND_ADD_QUARTER;
            display->color.word = source_color;
        }

        display->depth_bias = -1;
        fade = NODE_BODY(object);
        fade->source_node = source_node;
        fade->copy_position = copy_position;
        fade->fade_steps_left = 8;
    }
    return object;
}
