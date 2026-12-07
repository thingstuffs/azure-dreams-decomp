#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"

typedef struct S_818BCFB0_0 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    void * unk_10;
    u8 pad_14[0xC];
    FacingTravelSpell *owner;
} S_818BCFB0_0;   /* obj in create_offset_color_effect */


/* Create an object, initialize its state, and copy data with a scaled component offset. */
s32 create_offset_color_effect(ColorCyclingShrinkEffect *source_effect, ObjectPosition *source_data, s16 offset)
{
    s32 offset_numerator;
    ObjectPosition *object_data;
    ObjectNodeHeader *obj;
    SpriteFrameState *scale_state;

    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        obj->update_callback = D_80024088;
        register_node(obj, D_800241CC);

        {
            OffsetColorEffectBody *init_state;
            s32 init_value;

            init_value = 0x7DCF;
            ((S_818BCFB0_0 *)obj)->owner = source_effect->owner;
            init_state = NODE_BODY(obj);
            init_state->elapsed_ticks.s16 = 0;
            init_state->unk_06 = 0;
            init_state->extent = 0;
            init_state->max_extent = offset;
            init_state->clut = init_value;
            init_state->brightness = 0;
        }

        scale_state = obj->sprite;
        scale_state->scale_y = 0x1000;
        scale_state->scale_x = 0x1000;

        object_data = obj->position;
        offset_numerator = offset * 3;
        *object_data = *source_data;

        if (offset_numerator < 0) {
            offset_numerator += 3;
        }
        {
            s32 object_addr;
            s32 component;
            s32 component_offset;

            object_addr = (s32)obj;
            component = (u16)object_data->z.w.i;
            component_offset = offset_numerator >> 2;
            component += component_offset;
            object_data->z.w.i = component;
            return object_addr;
        }
    }
    return 0;
}
