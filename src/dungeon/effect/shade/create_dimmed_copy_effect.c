#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus.h"
#include "engine/node.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/shade/color_cycling_sprite_burst.h"
#include "dungeon/data.h"

/* Creates an object with the supplied identifier, data, and visual template. */
ObjectNodeHeader *create_dimmed_copy_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin, SpriteFrameState *visual_template) {
    u16 angle;
    void *init_data;
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    DimmedCopyBody *object_state;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = update_fading_drift_effect;
        object_state = NODE_BODY(object);
        object_state->owner = source->owner;
        object_state->elapsed_ticks = 0;
        object_state->unk_06 = 0;
        visual = object->sprite;
        visual->color.word = visual_template->color.word;
        if ((u8)visual->color.word != 0) {
            visual->color.c.r = 0xC0;
        }
        if (visual->color.c.g != 0) {
            visual->color.c.g = 0xC0;
        }
        if (visual->color.c.b != 0) {
            visual->color.c.b = 0xC0;
        }
        visual->flags = visual->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        visual->tpage_abr |= BLEND_ADD_QUARTER;
        select_record_entry_and_value(visual, shaded_quad_frame_set, 0);
        init_data = draw_linked_sprites_clipped;
        angle = visual_template->angle_z;
        visual->scale_x = visual->scale_y = ONE * 5 / 4;
        visual->angle_z = angle;
        register_node(object, init_data);
        *object->position = *origin;
        return object;
    }
    return NULL;
}
