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
s32 create_dimmed_copy_effect(ColorCyclingBurstEffect *source, ObjectPosition *source_data, SpriteFrameState *visual_template) {
    u16 angle;
    void *init_data;
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    DimmedCopyBody *object_state;
    ObjectPosition *object_data;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        object->update_callback = D_80024A08;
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
        visual->tpage_abr = visual->tpage_abr | 0x60;
        select_record_entry_and_value(visual, shaded_quad_frame_set, 0);
        init_data = draw_linked_sprites_clipped;
        angle = visual_template->angle_z;
        visual->scale_y = 0x1400;
        visual->scale_x = 0x1400;
        visual->angle_z = angle;
        register_node(object, init_data);
        object_data = object->position;
        *object_data = *source_data;
        return (s32)object;
    }
    return 0;
}
