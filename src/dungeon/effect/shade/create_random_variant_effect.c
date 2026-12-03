#include "slus.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"

#include "records/Rec_D_80082E80.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/data.h"

typedef struct {
    s32 words[4];
} Copy16;

#define MULT_HI(a, b) (0)

void func_80024C48(void *effect, void *motion, Rec_D_80082E80 *visual);
#include "dungeon/effect/shade.h"

/* Creates an object with randomized state and initializes its rendering and data. */
s32 create_random_variant_effect(DirectedMovementSpell *owner, ObjectPosition *source_data) {
    s32 scale;
    s32 variant_random;
    s32 angle_random;
    char color_value;
    SpriteFrameState *render_data;
    ColorCyclingBurstEffect *state;
    ObjectNodeHeader *object;
    ObjectPosition *object_data;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        state = NODE_BODY(object);
        object->update_callback = &func_80024C48;
        state->owner = owner;
        state->phase = 0;
        state->elapsed_ticks = 0;
        variant_random = rand();
        state->color_step = (s16)(variant_random % 7);
        color_value = 0x80;
        state->duration = owner->duration;
        render_data = object->sprite;
        render_data->color.c.b = color_value;
        render_data->color.c.g = color_value;
        render_data->color.c.r = color_value;
        render_data->clut = 0x7DCF;
        render_data->flags = render_data->flags | 0xC;
        render_data->tpage_abr = render_data->tpage_abr | 0x20;
        render_data->flags = render_data->flags | 0x100;
        select_record_entry_and_value(render_data, &random_variant_sprite_entries, 0);
        angle_random = rand();
        render_data->angle_z = angle_random % 0x1000;
        scale = 0x1400 / state->duration;
        render_data->scale_y = scale;
        render_data->scale_x = scale;
        register_node(object, draw_linked_sprites_clipped);
        object_data = object->position;
        *object_data = *source_data;
        return (s32)object;
    }
    return 0;
}
