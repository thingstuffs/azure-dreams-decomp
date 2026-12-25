#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"

#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

struct Dst;
struct Elem;

#include "dungeon/effect/sprite/flash_entries.h"

/* Creates a colored object, copies its transform, and applies a vertical offset. */
ObjectNodeHeader *create_channel_tinted_effect(ColorCyclingShrinkEffect *source, ObjectPosition *transform, s16 color_index, s32 y_offset) {
    s16 color_channel;
    u16 pos_y;
    void *data_ptr;
    ObjectPosition *transform_ptr;
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    ChannelTintedFlashBody *state;
    s32 saved_y_offset;

    saved_y_offset = y_offset;
    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &func_800248C0;
        state = NODE_BODY(object);
        state->owner = source->owner;
        state->ticks = 0;
        state->unk_08 = 0;
        visual = object->sprite;
        color_channel = color_index % 3;
        switch (color_channel) {
        case 0:
            visual->color.c.r = COLOR_NEUTRAL_LEVEL;
            visual->color.c.g = visual->color.c.b = 0;
            break;
        case 1:
            visual->color.c.g = COLOR_NEUTRAL_LEVEL;
            visual->color.c.r = visual->color.c.b = 0;
            break;
        case 2:
            visual->color.c.b = COLOR_NEUTRAL_LEVEL;
            visual->color.c.r = visual->color.c.g = 0;
            break;
        }
        data_ptr = visual;
        visual->clut = CLUT_ID(240, 503);
        visual->flags = visual->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        visual->tpage_abr |= BLEND_ADD_QUARTER;
        visual->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(data_ptr, &flash_sprite_entries, 0);
        visual->angle_z = rand() % 4096;
        visual->scale_x = visual->scale_y = ONE * 2;
        register_node(object, project_sprite_chain);
        transform_ptr = object->position;
        *transform_ptr = *transform;
        pos_y = transform_ptr->z.w.i;
        pos_y -= saved_y_offset;
        transform_ptr->z.w.i = pos_y;
        return object;
    }
    return NULL;
}
